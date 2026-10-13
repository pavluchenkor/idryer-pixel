// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// iDryer Pixel — информационная светодиодная панель экосистемы iDryer.
//
// Wi-Fi, привязку к аккаунту, MQTT и локальный доступ поднимает ядро
// (idryer-core). Здесь — описание устройства и экран.
//
// Отрисовка идёт в отдельном потоке: ядро подключается к брокеру в основном
// цикле и может задержать его на секунды, экран при этом замирать не должен.

#include <Arduino.h>
#include <WiFi.h>
#include <iDryer.h>

#include <pixel_board.h>
#include <pixelkit.h>
#include <pixelkit_transition.h>

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyRegular5.h>
#include <BusyRegular7.h>

#include "feed.h"
#include "screens.h"
#include "settings.h"

namespace {
using pk::Rgb;

const iDryer::Config kConfig = {
    .deviceType = iDryer::DeviceType::Pixel,
    .unitsCount = 1,
    .hardwareVersion = PIXEL_BOARD_NAME,
    .firmwareVersion = PIXEL_FW_VERSION,
    .model = "iDryer Pixel",
};
iDryer::Link s_link(kConfig);

constexpr uint32_t kFrameMs = 33;          // 30 кадров/с
constexpr uint32_t kPageMs = 6000;         // время показа одного экрана

// Состояние связи: что устройство ждёт от пользователя или от сети.
enum class LinkState : uint8_t { WifiSetup, Unbound, Connecting, Online };

struct StateView {
  const char *title;
  const char *hint;
  Rgb color;
};

constexpr StateView kStateViews[] = {
    {"WI-FI SETUP", "OPEN THE IDRYER APP", {10, 132, 255}},
    {"NOT LINKED", "ADD DEVICE IN THE APP", {255, 159, 10}},
    {"CONNECTING", "PORTAL.IDRYER.ORG", {110, 110, 118}},
    {"ONLINE", "WAITING FOR DATA", {48, 209, 88}},
};

MatrixPanel_I2S_DMA *display = nullptr;
pk::Canvas canvas;
pk::Canvas fromCanvas; // снимок прежнего экрана на время перехода
PanelGamma gammaTable;

LinkState shownState = LinkState::WifiSetup;
uint32_t stateSinceMs = 0;
bool inTransition = false;
uint32_t transitionStartMs = 0;
pk::Transition transitionType = pk::Transition::CrossDissolve;

// Что сейчас на экране: состояние связи или экран камеры из ленты.
// row < 0 — состояние связи.
struct Shown {
  int row = -1;
  screens::Page page = screens::Page::Main;
  bool operator!=(const Shown &o) const { return row != o.row || page != o.page; }
};
Shown shown;
uint32_t pageSinceMs = 0;

LinkState currentState() {
  if (s_link.isOnline()) return LinkState::Online;
  if (WiFi.status() != WL_CONNECTED) return LinkState::WifiSetup;
  return s_link.isBound() ? LinkState::Connecting : LinkState::Unbound;
}

// Текст в прямоугольнике: по центру по вертикали, с выравниванием по горизонтали.
void textIn(const GFXfont *font, int x, int y, int w, int h, const char *str, Rgb color,
            pk::Align align = pk::Align::Center, int opacity = 255) {
  const pk::TextBounds b = pk::measureText(font, str);
  const int top = y + (h - b.height) / 2;
  const int left = align == pk::Align::Center ? x + (w - b.width) / 2
                 : align == pk::Align::Right ? x + w - b.width : x;
  pk::drawText(canvas, font, left, top, str, color, opacity);
}

// Уровень сигнала Wi-Fi: 0…4 столбика.
int signalLevel() {
  if (WiFi.status() != WL_CONNECTED) return 0;
  const int rssi = WiFi.RSSI();
  return rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
}

// Экран состояния связи. Первая строка — название и сигнал, ниже плашка
// состояния и подсказка, что делать.
void drawStatus(LinkState state, uint32_t now) {
  const StateView &view = kStateViews[(uint8_t)state];

  textIn(&BusyRegular7, 2, 0, 90, 10, "iDryer Pixel", {190, 190, 190}, pk::Align::Left);
  pk::drawLevel(canvas, 116, 1, 4, signalLevel(), 2, 8, {48, 209, 88}, {58, 58, 60});

  pk::PlateStyle plate;
  plate.radius = 4;
  plate.fill = pk::Paint::fromBase(view.color);
  plate.bevel = 40;
  pk::drawPlate(canvas, 0, 11, 128, 13, plate);
  // Перелив — один раз при смене состояния.
  if (now - stateSinceMs < 1600) {
    pk::Shine shine;
    shine.dir = pk::Dir::Horizontal;
    shine.pauseMs = 60000;
    pk::drawShine(canvas, 0, 11, 128, 13, 4, shine, now - stateSinceMs);
  }
  textIn(&BusyBold10, 0, 11, 128, 13, view.title, pk::kWhite);
  textIn(&BusyRegular5, 0, 25, 128, 7, view.hint, {130, 130, 136});
}

// Следующий экран по кругу: сначала экраны той же камеры, затем следующая
// камера. Камеры не в сети и экраны без данных пропускаются.
// Вызывать под замком ленты.
Shown nextShown(Shown from, uint32_t now) {
  if (from.row >= 0 && feed::visible(from.row, now)) {
    for (int p = (int)from.page + 1; p < screens::kPageCount; ++p)
      if (screens::available((screens::Page)p, feed::row(from.row))) return {from.row, (screens::Page)p};
  }
  for (int step = 1; step <= feed::kMaxRows; ++step) {
    const int index = ((from.row < 0 ? -1 : from.row) + step) % feed::kMaxRows;
    if (feed::visible(index, now)) return {index, screens::Page::Main};
  }
  return {};
}

// Что показывать в этом кадре. Вызывать под замком ленты.
Shown chooseShown(LinkState state, uint32_t now) {
  if (state != LinkState::Online) return {};
  // Смена режима у камеры показывается вне очереди.
  const int changed = feed::takeChanged();
  if (changed >= 0 && feed::visible(changed, now)) return {changed, screens::Page::Main};
  const bool gone = shown.row >= 0 && !feed::visible(shown.row, now);
  if (shown.row < 0 || gone || now - pageSinceMs >= kPageMs) return nextShown(shown, now);
  return shown;
}

// Яркость и гамма по настройкам меню. Выключенная индикация — яркость 0.
void applyDisplaySettings() {
  const settings::Display d = settings::display();
  const uint8_t brightness = d.on ? d.brightnessPct : 0;
  panelSetBrightnessPercent(display, brightness);
  gammaTable.generateForBrightness(brightness);
}

void renderTask(void *) {
  TickType_t wake = xTaskGetTickCount();
  uint32_t appliedRevision = settings::displayRevision();
  for (;;) {
    const uint32_t now = millis();
    if (settings::displayRevision() != appliedRevision) {
      appliedRevision = settings::displayRevision();
      applyDisplaySettings();
    }
    // Индикация выключена: панель погашена, рисовать нечего.
    if (!settings::display().on) {
      canvas.clear();
      canvas.present(display, gammaTable.lut);
      vTaskDelayUntil(&wake, pdMS_TO_TICKS(kFrameMs));
      continue;
    }
    const LinkState state = currentState();

    feed::lock();
    const Shown next = chooseShown(state, now);
    const bool restart = next.row >= 0 && next.row == shown.row && next.page == shown.page &&
                         now - pageSinceMs >= kPageMs; // одна камера, один экран
    if (next != shown || (next.row < 0 && state != shownState)) {
      fromCanvas.copyFrom(canvas);
      // Экраны одной камеры перетекают друг в друга, смена камеры — шторкой.
      transitionType = next.row >= 0 && shown.row >= 0 && next.row != shown.row
                           ? pk::Transition::DiagonalWipe
                           : pk::Transition::CrossDissolve;
      if (next.row < 0 && (shown.row >= 0 || state != shownState)) stateSinceMs = now;
      shown = next;
      shownState = state;
      pageSinceMs = now;
      transitionStartMs = now;
      inTransition = true;
    } else if (restart) {
      pageSinceMs = now;
    }

    canvas.clear();
    if (shown.row >= 0) screens::draw(canvas, shown.page, feed::row(shown.row), now);
    else drawStatus(shownState, now);
    feed::unlock();

    if (inTransition) {
      const float progress = (float)(now - transitionStartMs) / pk::transitionMs(transitionType);
      if (progress >= 1) inTransition = false;
      else pk::applyTransition(canvas, fromCanvas, transitionType, progress);
    }
    canvas.present(display, gammaTable.lut);
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(kFrameMs));
  }
}

// Карточка устройства: включение и выключение панели. Состояние карточка
// берёт из режима юнита: панель включена — LIGHT_ANIMATION, выключена — IDLE.
void cardDisplayOn(uint8_t, JsonObjectConst) { settings::setDisplayOn(true); }
void cardDisplayOff(uint8_t, JsonObjectConst) { settings::setDisplayOn(false); }

void declareCard() {
  auto &card = s_link.card();
  card.action("display_on", "LIGHT_ANIMATION", cardDisplayOn)
      .name("ru", "Включить").name("en", "Turn on");
  card.action("display_off", "IDLE", cardDisplayOff)
      .name("ru", "Выключить").name("en", "Turn off");
}

// Режим юнита следует за настройкой индикации, откуда бы её ни изменили:
// с карточки или из меню. Смену режима ядро публикует само.
void syncUnitMode() {
  s_link.status.mode[0] = settings::display().on ? iDryer::UnitMode::LightAnimation
                                                 : iDryer::UnitMode::Idle;
}

// Команды портала. Лента приходит действием display.device.
void onInvoke(JsonObjectConst data) {
  const char *action = data["action"] | "";
  if (settings::handleInvoke(action)) return;
  if (strcmp(action, "display.device") == 0) feed::onDevice(data["args"]);
}
} // namespace

void setup() {
  Serial.begin(115200);

  // До любых обращений к NVS: иначе Arduino пишет настройки Wi-Fi в NVS
  // во время привязки и конфликтует с открытым хранилищем меню.
  WiFi.persistent(false);

  feed::begin();
  s_link.begin();
  settings::begin(s_link);
  display = panelCreate();
  applyDisplaySettings();

  // Отвязка в приложении или на портале: ядро стирает секрет и снова ждёт привязки.
  s_link.onCommand("revoke", [](JsonObjectConst) { s_link.handleRevoke(); });
  s_link.onCommand("invoke", onInvoke);
  declareCard();
  syncUnitMode();

  stateSinceMs = millis();
  xTaskCreatePinnedToCore(renderTask, "render", 8192, nullptr, 2, nullptr, 1);
}

void loop() {
#ifdef PIXEL_FORGET_BINDING
  // Стендовая сборка: один раз стереть привязку к порталу, чтобы плату можно
  // было привязать к другому (локальному стенду). Wi-Fi сохраняется.
  // Собирается только с -DPIXEL_FORGET_BINDING=1, в обычных окружениях кода нет.
  static bool forgotten = false;
  if (!forgotten && millis() > 5000) {
    forgotten = true;
    s_link.handleRevoke();
    Serial.println("[STAND] binding erased");
  }
#endif
  s_link.loop();
  settings::loop();
  syncUnitMode();
}
