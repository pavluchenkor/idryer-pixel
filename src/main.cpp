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
#include <new>
#include <iDryer.h>
#include <platform/arduino/EspTouchProvisioner.h>
#include <hal/hal_types.h>

#include <pixel_board.h>
#include <pixelkit.h>
#include <pixelkit_gif.h>
#include <pixelkit_transition.h>

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyRegular5.h>
#include <BusyRegular7.h>

#include "assets.h"
#include "feed.h"
#include "screens.h"
#include "settings.h"

namespace {
using pk::Rgb;

const iDryer::Config kConfig = {
    .deviceType = iDryer::DeviceType::Pixel,
    .unitsCount = 1,
    // Датчиков у панели нет, телеметрию слать незачем. Отключить её в ядре
    // нельзя, поэтому период — раз в час.
    .telemetryPeriodMs = 3600000,
    .telemetryPeriodIdleMs = 3600000,
    .hardwareVersion = PIXEL_BOARD_NAME,
    .firmwareVersion = PIXEL_FW_VERSION,
    .model = "iDryer Pixel",
};
iDryer::Link s_link(kConfig);

constexpr uint32_t kFrameMs = 33;          // 30 кадров/с

// Состояние связи: что устройство ждёт от пользователя или от сети.
enum class LinkState : uint8_t { WifiSetup, WifiConnecting, Unbound, Connecting, Online };

struct StateView {
  const char *title;
  const char *hint;
  Rgb color;
};

constexpr StateView kStateViews[] = {
    {"WI-FI SETUP", "OPEN THE IDRYER APP", {10, 132, 255}},
    {"CONNECTING", "WI-FI", {110, 110, 118}},
    {"NOT LINKED", "ADD DEVICE IN THE APP", {255, 159, 10}},
    {"CONNECTING", "PORTAL.IDRYER.ORG", {110, 110, 118}},
    {"ONLINE", "WAITING FOR DATA", {48, 209, 88}},
};

MatrixPanel_I2S_DMA *display = nullptr;
pk::Canvas canvas;
pk::Canvas fromCanvas; // снимок прежнего экрана на время перехода
PanelGamma gammaTable;

LinkState shownState = LinkState::WifiConnecting;
uint32_t stateSinceMs = 0;
bool inTransition = false;
uint32_t transitionStartMs = 0;
pk::Transition transitionType = pk::Transition::CrossDissolve;

// Что сейчас на экране: состояние связи, экран элемента ленты или анимация.
// item == false — состояние связи. Анимация показывается перед первым
// экраном элемента, с которого начинается новый круг ленты.
struct Shown {
  bool item = false;
  uint32_t generation = 0; // какой по счёту пакет ленты
  int page = 0;            // номер экрана элемента
  bool gif = false;        // на экране анимация
  bool gifItem = false;    // элемент ленты — анимация (иначе — заставка перед кругом)
  bool operator!=(const Shown &o) const {
    return item != o.item || generation != o.generation || page != o.page || gif != o.gif || gifItem != o.gifItem;
  }
};
constexpr uint32_t kGifMs = 8000; // время показа анимации
// Проигрыватель занимает около 37 КБ, поэтому живёт в куче только пока
// анимация на экране. Не хватило памяти — анимация пропускается.
pk::GifPlayer *gifPlayer = nullptr;

bool openGif(const char *path) {
  gifPlayer = new (std::nothrow) pk::GifPlayer();
  if (gifPlayer && gifPlayer->open(path)) return true;
  delete gifPlayer;
  gifPlayer = nullptr;
  return false;
}

void closeGif() {
  if (!gifPlayer) return;
  gifPlayer->close();
  delete gifPlayer;
  gifPlayer = nullptr;
}
Shown shown;
uint32_t pageSinceMs = 0;

// Ядро ждёт пароль сети из приложения. Не то же самое, что «Wi-Fi ещё не
// подключён»: при каждой загрузке сеть подключается несколько секунд, и
// экран настройки в это время не нужен.
volatile bool wifiSetupActive = false;

LinkState currentState() {
  if (s_link.isOnline()) return LinkState::Online;
  if (WiFi.status() != WL_CONNECTED) return wifiSetupActive ? LinkState::WifiSetup : LinkState::WifiConnecting;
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

bool isLastPage(const feed::Item &item, int page) { return screens::nextPage(item, page) < 0; }

// Начать показ элемента: анимация из ленты или первый экран. Файла анимации
// на панели нет — элемент пропускается: на экране пусто, следующий уже запрошен.
Shown startItem() {
  const feed::Item &item = feed::current();
  if (!item.gif[0]) return {true, feed::generation(), 0};
  char path[48];
  snprintf(path, sizeof(path), "/gif/%s", item.gif);
  closeGif();
  if (openGif(path)) {
    HAL_LOG_INFO("FEED", "animation %s", item.gif);
    return {true, feed::generation(), 0, true, true};
  }
  HAL_LOG_WARN("FEED", "animation %s: no file or memory, skipped", item.gif);
  feed::wantNext();
  return {true, feed::generation(), 0, false, true};
}

// Следующий элемент уже текущий. С него начинается новый круг — перед ним
// заставка-анимация, если лента не ставит анимации сама.
Shown nextItem() {
  const feed::Item &item = feed::current();
  if (item.index == 0 && item.autoGif && !item.gif[0]) {
    const char *path = assets::nextPath();
    closeGif();
    if (*path && openGif(path)) return {true, feed::generation(), 0, true};
  }
  return startItem();
}

// Что показывать в этом кадре. Вызывать под замком ленты.
Shown chooseShown(LinkState state, uint32_t now) {
  if (state != LinkState::Online) return {};
  // Пакета на экране нет — берём первый, как только он придёт.
  if (!feed::current().valid) {
    if (!feed::advance(now)) return {};
    return startItem();
  }
  if (!shown.item) return startItem();
  // У устройства сменился режим — его пакет показывается вне очереди.
  if (feed::urgent() && feed::advance(now)) return startItem();

  const feed::Item &item = feed::current();
  // Анимация — элемент ленты: идёт столько же, сколько экран, затем следующий
  // элемент. Следующий не пришёл — анимация идёт дальше.
  if (shown.gifItem) {
    feed::wantNext();
    if (shown.gif && now - pageSinceMs < settings::pageMs()) return shown;
    if (feed::advance(now)) return nextItem();
    return shown;
  }
  // Заставка перед кругом отыграла — первый экран элемента.
  if (shown.gif) {
    if (now - pageSinceMs < kGifMs) return shown;
    return {true, shown.generation, 0};
  }
  // На последнем экране элемента следующий пакет запрашивается заранее.
  if (isLastPage(item, shown.page)) feed::wantNext();
  if (now - pageSinceMs < settings::pageMs()) return shown;

  const int page = screens::nextPage(item, shown.page);
  if (page >= 0) return {true, shown.generation, page};
  // Экраны элемента кончились: следующий элемент, а если он ещё не пришёл —
  // экраны текущего по второму кругу.
  if (feed::advance(now)) return nextItem();
  return {true, feed::generation(), 0};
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
    const bool turn = next.item && now - pageSinceMs >= settings::pageMs(); // тот же экран заново
    if (next != shown || (!next.item && state != shownState)) {
      fromCanvas.copyFrom(canvas);
      // Экраны одного элемента перетекают друг в друга, смена элемента — шторкой.
      transitionType = next.item && shown.item && next.generation != shown.generation
                           ? pk::Transition::DiagonalWipe
                           : pk::Transition::CrossDissolve;
      if (!next.item && (shown.item || state != shownState)) stateSinceMs = now;
      shown = next;
      shownState = state;
      pageSinceMs = now;
      transitionStartMs = now;
      inTransition = true;
    } else if (turn && !shown.gif) {
      pageSinceMs = now;
    }
    if (!shown.gif) closeGif();

    canvas.clear();
    if (shown.gif && gifPlayer) {
      gifPlayer->update(now);
      gifPlayer->draw(canvas);
    } else if (shown.item && !shown.gifItem) screens::draw(canvas, shown.page, feed::current(), now);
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

// Команды портала. Лента приходит действиями display.item и display.graph.
void onInvoke(JsonObjectConst data) {
  const char *action = data["action"] | "";
  if (settings::handleInvoke(action)) return;
  if (strcmp(action, "display.item") == 0) feed::onItem(data["args"]);
  else if (strcmp(action, "display.graph") == 0) feed::onGraph(data["args"]);
  else if (strcmp(action, "display.screens") == 0) feed::onScreens(data["args"]);
  else if (strcmp(action, "display.asset.delete") == 0) assets::onDelete(data["args"]);
}
} // namespace

void setup() {
  Serial.begin(115200);

  // До любых обращений к NVS: иначе Arduino пишет настройки Wi-Fi в NVS
  // во время привязки и конфликтует с открытым хранилищем меню.
  WiFi.persistent(false);

  feed::begin(s_link);
  s_link.begin();
  settings::begin(s_link);
  assets::begin(s_link);
  display = panelCreate();
  applyDisplaySettings();

  // Отвязка в приложении или на портале: ядро стирает секрет и снова ждёт привязки.
  s_link.onCommand("revoke", [](JsonObjectConst) { s_link.handleRevoke(); });
  s_link.onCommand("invoke", onInvoke);

  // Режим настройки сети — из ядра. Если он уже начался внутри begin(),
  // колбэк вызывается сразу при регистрации.
  auto &provisioner = idryer::EspTouchProvisioner::instance();
  provisioner.onNotice([](void *, idryer::EspTouchProvisioner::Notice) { wifiSetupActive = true; }, nullptr);
  provisioner.onConnected([](void *) { wifiSetupActive = false; }, nullptr);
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
  feed::loop(millis());
  assets::loop(millis());
  syncUnitMode();
}
