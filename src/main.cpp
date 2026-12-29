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
#include <http_printers.h>
#include <iDryer.h>
#include <ota_receiver.h>
#include <platform/arduino/EspTouchProvisioner.h>
#include <hal/hal_types.h>
#include <hal/brownout_hal.h>
#include <menu_cache.h>
#include <menu_ids.h>
#include <menu_meta.h>
#include <card/card_menu_bridge.h>

#include <pixel_board.h>
#include <pixelkit.h>
#include <pixelkit_anim.h>
#include <pixelkit_transition.h>

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyRegular5.h>
#include <BusyRegular7.h>

#include "alerts.h"
#include "assets.h"
#include "boot_confirm.h"
#include "feed.h"
#include "printer_probe.h"
#include "printers_seed.h"
#include "qr_setup.h"
#include "screens.h"
#include "settings.h"
#include "sound.h"
#include "version.h"

namespace {
using pk::Rgb;

const iDryer::Config kConfig = {
    .deviceType = iDryer::DeviceType::Pixel,
    .unitsCount = 1,
    // Датчиков у панели нет, телеметрию слать незачем. Отключить её в ядре
    // нельзя, поэтому период — раз в час.
    .telemetryPeriodMs = 3600000,
    .telemetryPeriodIdleMs = 3600000,
    // Панель только показывает: обновление прерывает показ и ничего не портит.
    .otaInterrupt = iDryer::OTA_INTERRUPT_PIXEL,
    .hardwareVersion = PIXEL_BOARD_NAME,
    .firmwareVersion = VERSION_STR,
    .model = "iDryer Pixel",
    .firmwareName = "iDryer Pixel", // как name в манифесте установщика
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
    {"WI-FI SETUP", "SCAN THE CODE", {10, 132, 255}},
    {"CONNECTING", "WI-FI", {110, 110, 118}},
    {"NOT LINKED", "ADD DEVICE IN THE APP", {255, 159, 10}},
    {"CONNECTING", "PORTAL.IDRYER.ORG", {110, 110, 118}},
    {"ONLINE", "WAITING FOR DATA", {48, 209, 88}},
};

MatrixPanel_I2S_DMA *display = nullptr;
pk::Canvas canvas;
pk::Snapshot fromScreen; // прежний экран на время перехода
PanelGamma gammaTable;

LinkState shownState = LinkState::WifiConnecting;
uint32_t stateSinceMs = 0;
bool inTransition = false;
uint32_t transitionStartMs = 0;
pk::Transition transitionType = pk::Transition::CrossDissolve;

// Что сейчас на экране: состояние связи или экран элемента ленты.
// item == false — состояние связи.
struct Shown {
  bool item = false;
  uint32_t generation = 0; // какой по счёту пакет ленты
  int page = 0;            // номер экрана элемента
  bool operator!=(const Shown &o) const { return item != o.item || generation != o.generation || page != o.page; }
};
// Фон экрана — анимация. Проигрыватель один на всё время, буфер кадра (4 КБ)
// выделен при запуске. Нет файла — фон чёрный.
pk::AnimPlayer animPlayer;
char animName[32] = ""; // какой фон сейчас выбран (открыт или ещё ждёт файла)
uint32_t animRetryMs = 0; // файла нет — когда проверить снова

void closeAnim() {
  animPlayer.close();
  animName[0] = 0;
}

// Открыть анимацию экрана (фон или ячейка), если она сменилась. Файла ещё нет
// (портал его доставляет) — проверка раз в 5 с, пока экран на панели.
void useAnimation(const char *name, uint32_t now) {
  const bool same = strcmp(name, animName) == 0;
  if (same && (animPlayer.isOpen() || !*name || (int32_t)(now - animRetryMs) < 0)) return;
  closeAnim();
  if (!*name) return;
  strlcpy(animName, name, sizeof(animName));
  char path[assets::kPathLen];
  if (!assets::pathOf(name, path)) {
    if (!same) HAL_LOG_WARN("FEED", "animation %s: no file yet", name);
    animRetryMs = now + 5000;
    return;
  }
  if (animPlayer.open(path)) {
    HAL_LOG_INFO("FEED", "animation %s", name);
    return;
  }
  HAL_LOG_WARN("FEED", "animation %s: no memory or bad file", name);
  animRetryMs = now + 5000;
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

// QR на страницу настройки: светлый квадрат 32×32 слева, модуль — один
// светодиод, вокруг кода поле в 3–4 модуля. Фон — половина яркости белого:
// на полной камера телефона ловит засветку.
constexpr Rgb kQrLight = {128, 128, 128};

void drawSetupQr() {
  for (int y = 0; y < 32; y++)
    for (int x = 0; x < 32; x++) canvas.put(x, y, kQrLight);
  for (int y = 0; y < qr::kSize; y++)
    for (int x = 0; x < qr::kSize; x++)
      if (qr::kSetupRows[y] >> (qr::kSize - 1 - x) & 1) canvas.put(3 + x, 3 + y, {0, 0, 0});
}

// Экран состояния связи. Первая строка — название и сигнал, ниже плашка
// состояния и подсказка, что делать. Ждём сеть из приложения — слева QR.
void drawStatus(LinkState state, uint32_t now) {
  const StateView &view = kStateViews[(uint8_t)state];
  const bool qrShown = state == LinkState::WifiSetup;
  const int left = qrShown ? 34 : 0;
  const int width = 128 - left;
  if (qrShown) drawSetupQr();

  textIn(&BusyRegular7, left + 2, 0, 90 - left, 10, "iDryer Pixel", {190, 190, 190}, pk::Align::Left);
  // Версия прошивки — по центру первой строки, между названием и сигналом, на
  // базовой линии названия. Отладочный суффикс не помещается — только номер.
  {
    const pk::TextBounds title = pk::measureText(&BusyRegular7, "iDryer Pixel");
    const int baseline = (10 - title.height) / 2 - title.top;
    const int from = left + 2 + title.width + 4, to = 112;
    const char *ver = VERSION_STR;
    pk::TextBounds vb = pk::measureText(&BusyRegular7, ver);
    char num[16];
    if (vb.width > to - from) {
      snprintf(num, sizeof(num), "%d.%d.%d", VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH);
      ver = num;
      vb = pk::measureText(&BusyRegular7, ver);
    }
    int vx = left + width / 2 - vb.width / 2;
    if (vx + vb.width > to) vx = to - vb.width;
    if (vx < from) vx = from;
    pk::drawText(canvas, &BusyRegular7, vx, baseline + vb.top, ver, {130, 130, 136});
  }
  pk::drawLevel(canvas, 116, 1, 4, signalLevel(), 2, 8, {48, 209, 88}, {58, 58, 60});

  pk::PlateStyle plate;
  plate.radius = 4;
  plate.fill = pk::Paint::fromBase(view.color);
  plate.bevel = 40;
  pk::drawPlate(canvas, left, 11, width, 13, plate);
  // Перелив — один раз при смене состояния.
  if (now - stateSinceMs < 1600) {
    pk::Shine shine;
    shine.dir = pk::Dir::Horizontal;
    shine.pauseMs = 60000;
    pk::drawShine(canvas, left, 11, width, 13, 4, shine, now - stateSinceMs);
  }
  textIn(&BusyBold10, left, 11, width, 13, view.title, pk::kWhite);
  textIn(&BusyRegular5, left, 25, width, 7, view.hint, {130, 130, 136});
}

// Идёт обновление прошивки: onOtaBegin ставит, onOtaAbort снимает.
volatile bool s_otaActive = false;

// Экран обновления: раскладка экрана связи, перелив непрерывный.
void drawUpdating(uint32_t now) {
  textIn(&BusyRegular7, 2, 0, 88, 10, "iDryer Pixel", {190, 190, 190}, pk::Align::Left);
  pk::PlateStyle plate;
  plate.radius = 4;
  plate.fill = pk::Paint::fromBase({255, 159, 10});
  plate.bevel = 40;
  pk::drawPlate(canvas, 0, 11, 128, 13, plate);
  pk::Shine shine;
  shine.dir = pk::Dir::Horizontal;
  shine.pauseMs = 400;
  pk::drawShine(canvas, 0, 11, 128, 13, 4, shine, now);
  textIn(&BusyBold10, 0, 11, 128, 13, "UPDATE", pk::kWhite);
  textIn(&BusyRegular5, 0, 25, 128, 7, "DO NOT POWER OFF", {130, 130, 136});
}

bool isLastPage(const feed::Item &item, int page) { return screens::nextPage(item, page) < 0; }

// Начать показ элемента: первый экран, у которого выполнено условие. Ни один не
// подошёл — элемент пропускается; все элементы пропущены — показывать нечего,
// а следующий пакет запрашивается заранее.
Shown startItem(uint32_t now) {
  for (int tries = 0; tries < 3; ++tries) {
    const int page = screens::nextPage(feed::current(), -1);
    if (page >= 0) return {true, feed::generation(), page};
    if (!feed::advance(now)) break;
  }
  feed::wantNext();
  return {};
}

// Перейти к следующему элементу, у которого есть что показать. Подходящие
// экраны не нашлись — элемент пропускается без смены кадра: до прихода нужного
// на панели остаётся текущий, а не экран связи. false — идти некуда.
bool advanceUsable(uint32_t now) {
  for (int tries = 0; tries < 3; ++tries) {
    const feed::Item *next = feed::peekNext(now);
    if (!next) return false;
    if (screens::nextPage(*next, -1) >= 0) return feed::advance(now);
    HAL_LOG_INFO("FEED", "skip %s: no screen for mode %s", next->cursor, next->mode);
    feed::skipNext();
  }
  return false;
}

// Что показывать в этом кадре. Вызывать под замком ленты.
Shown chooseShown(LinkState state, uint32_t now) {
  if (state != LinkState::Online) return {};
  // Пакета на экране нет — берём первый, как только он придёт.
  if (!feed::current().valid) {
    if (!advanceUsable(now)) return {};
    return startItem(now);
  }
  if (!shown.item) return startItem(now);
  // У устройства сменился режим — его пакет показывается вне очереди.
  if (feed::urgent() && advanceUsable(now)) return startItem(now);

  const feed::Item &item = feed::current();
  // На последнем экране элемента следующий пакет запрашивается заранее.
  if (isLastPage(item, shown.page)) feed::wantNext();
  if (now - pageSinceMs < settings::pageMs()) return shown;

  const int page = screens::nextPage(item, shown.page);
  if (page >= 0) return {true, shown.generation, page};
  // Экраны элемента кончились: следующий элемент, а если он ещё не пришёл —
  // экраны текущего по второму кругу.
  if (advanceUsable(now)) return startItem(now);
  return startItem(now);
}

// Яркость и гамма по настройкам меню. Выключенная индикация — яркость 0.
void applyDisplaySettings() {
  const settings::Display d = settings::display();
  const uint8_t brightness = d.on ? d.brightnessPct : 0;
  panelSetBrightnessPercent(display, brightness);
  gammaTable.generateForBrightness(brightness);
  HAL_LOG_INFO("DISP", "on=%d menu=%u%% psu=%uW -> %u%% raw=%u/255 (max %u%%) gamma=%.2f", d.on, d.menuPct,
               d.psuWatts, brightness, panelBrightnessRaw(brightness), PIXEL_BRIGHTNESS_MAX_PCT, gammaTable.gamma);
}

// Кольцо на каждую ноту мотива: доходит до углов за время ноты, цвет по ступени.
constexpr Rgb kNoteColors[7] = {
    {255, 40, 40}, {255, 140, 0}, {255, 220, 0}, {40, 210, 60},
    {0, 190, 255}, {40, 80, 255}, {170, 60, 255},
};

void drawTuneRing(uint32_t now) {
  uint8_t degree;
  uint32_t since;
  uint16_t ms;
  if (!sound::tuneNote(now, degree, since, ms) || degree < 1 || degree > 7) return;
  pk::Ring ring;
  ring.strength = 110;
  ring.travelMs = ms;
  ring.pauseMs = 0;
  ring.color = kNoteColors[degree - 1];
  pk::drawRing(canvas, 0, 0, 128, 32, ring, since);
}

#ifdef PIXEL_DRAW_TEST
// Стендовая проверка: 'd' по UART останавливает отрисовку и вывод матрицы, 'e' возвращает.
static volatile bool s_drawOff = false;
#endif

void renderTask(void *) {
  TickType_t wake = xTaskGetTickCount();
  uint32_t appliedRevision = settings::displayRevision();
  for (;;) {
    sound::tick();
#ifdef PIXEL_DRAW_TEST
    if (s_drawOff) {
      vTaskDelay(pdMS_TO_TICKS(50));
      wake = xTaskGetTickCount();
      continue;
    }
#endif
    const uint32_t now = millis();
    if (settings::displayRevision() != appliedRevision) {
      appliedRevision = settings::displayRevision();
      applyDisplaySettings();
    }
    // Индикация выключена: панель погашена, рисовать нечего.
    if (!settings::display().on) {
      canvas.clear();
      canvas.present(display, gammaTable.lut);
      boot_confirm::frameShown();
      vTaskDelayUntil(&wake, pdMS_TO_TICKS(kFrameMs));
      continue;
    }
    // Обновление прошивки: анимация закрыта, на экране только надпись.
    if (s_otaActive) {
      useAnimation("", now);
      canvas.clear();
      drawUpdating(now);
      canvas.present(display, gammaTable.lut);
      vTaskDelayUntil(&wake, pdMS_TO_TICKS(kFrameMs));
      continue;
    }
    const LinkState state = currentState();

    feed::lock();
    const Shown next = chooseShown(state, now);
    const bool turn = next.item && now - pageSinceMs >= settings::pageMs(); // тот же экран заново
    if (next != shown || (!next.item && state != shownState)) {
      fromScreen.take(canvas);
      // Экраны одного элемента перетекают друг в друга, смена элемента — шторкой.
      transitionType = next.item && shown.item && next.generation != shown.generation
                           ? pk::Transition::DiagonalWipe
                           : pk::Transition::CrossDissolve;
      if (!next.item && (shown.item || state != shownState)) stateSinceMs = now;
      if (next.item && next.generation != shown.generation) alerts::onItemShown(feed::current(), next.generation);
      if (next.item)
        HAL_LOG_INFO("FEED", "show %s screen %d/%u mode %s", feed::current().cursor, next.page, feed::current().screenCount,
                     feed::current().mode);
      // Экран появился — его звук.
      if (next.item && (!shown.item || next.generation != shown.generation || next.page != shown.page)) {
        const char *name = screens::soundOf(feed::current(), next.page);
        if (*name) sound::play(name);
      }
      shown = next;
      shownState = state;
      pageSinceMs = now;
      transitionStartMs = now;
      inTransition = true;
    } else if (turn) {
      pageSinceMs = now;
    }
    // Анимация экрана (фон или ячейка): открыть при смене экрана, закрыть, когда не нужна.
    layout::Box animBox{0, 0, 128, 32};
    useAnimation(shown.item ? screens::animationOf(feed::current(), shown.page, animBox) : "", now);

    canvas.clear();
    if (shown.item) {
      // Время расчёта кадра (фоны математикой, анимация, ячейки) — в журнал
      // раз в 30 с, наибольшее. Бюджет кадра — 33 мс.
      static uint32_t frameMaxUs = 0, frameLogMs = 0;
      const uint32_t t0 = micros();
      screens::drawBackdrop(canvas, feed::current(), shown.page, now);
      if (animPlayer.isOpen()) {
        animPlayer.update(now);
        animPlayer.drawAt(canvas, animBox.x, animBox.y);
      }
      screens::draw(canvas, shown.page, feed::current(), now);
      screens::drawEffect(canvas, feed::current(), shown.page, now);
      const uint32_t spent = micros() - t0;
      if (spent > frameMaxUs) frameMaxUs = spent;
      if (now - frameLogMs >= 30000) {
        HAL_LOG_INFO("FEED", "frame max %lu us", (unsigned long)frameMaxUs);
        frameMaxUs = 0;
        frameLogMs = now;
      }
    } else {
      drawStatus(shownState, now);
    }
    feed::unlock();

    if (inTransition) {
      const float progress = (float)(now - transitionStartMs) / pk::transitionMs(transitionType);
      if (progress >= 1) inTransition = false;
      else pk::applyTransition(canvas, fromScreen, transitionType, progress);
    }
    drawTuneRing(now);
    canvas.present(display, gammaTable.lut);
    boot_confirm::frameShown();
    // Самый долгий кадр за минуту — в журнал: кадр дольше 33 мс оставляет без
    // времени основной цикл (MQTT), и брокер считает панель пропавшей.
    static uint32_t worstMs = 0, worstSince = 0;
    const uint32_t spent = millis() - now;
    if (spent > worstMs) worstMs = spent;
    if (millis() - worstSince >= 60000) {
      HAL_LOG_INFO("RENDER", "longest frame %lu ms", (unsigned long)worstMs);
      worstMs = 0;
      worstSince = millis();
    }
    // Не успели в 33 мс — vTaskDelayUntil не ждёт; уступаем хотя бы тик, чтобы
    // основной цикл (связь) не стоял.
    if (spent >= kFrameMs) {
      vTaskDelay(1);
      wake = xTaskGetTickCount();
    } else {
      vTaskDelayUntil(&wake, pdMS_TO_TICKS(kFrameMs));
    }
  }
}

// Карточка устройства: включение и выключение панели. Состояние карточка
// берёт из режима юнита: панель включена — LIGHT_ANIMATION, выключена — IDLE.
void cardDisplayOn(uint8_t, JsonObjectConst) { settings::setDisplayOn(true); }
void cardDisplayOff(uint8_t, JsonObjectConst) { settings::setDisplayOn(false); }
// Ядро уже зажало значение в пределы пункта меню.
void cardBrightness(uint8_t, JsonObjectConst args) {
  settings::setBrightness((uint8_t)(args["brightness"] | 0.0f));
}
void cardVolume(uint8_t, JsonObjectConst args) {
  settings::setVolume((uint8_t)(args["volume"] | 0.0f));
  // Звук-образец: слышно, насколько громко.
  sound::play("info");
}
// Вызов прибора: мотив с кольцами, как при включении.
void cardFind(uint8_t, JsonObjectConst) { sound::play("boot"); }

void declareCard() {
  auto &card = s_link.card();
  // Параметры из меню: пределы, шаг и текущее значение — у пункта меню.
  idryer::card_menu::attach(card);
  card.action("display_on", "LIGHT_ANIMATION", cardDisplayOn)
      .name("ru", "Включить").name("en", "Turn on");
  card.action("display_off", "IDLE", cardDisplayOff)
      .name("ru", "Выключить").name("en", "Turn off");
  // Яркость меняется на ходу, в том числе у включённой панели.
  card.action("brightness", nullptr, cardBrightness)
      .name("ru", "Яркость").name("en", "Brightness")
      .live()
      .param("brightness", "brightness", MENU_BRIGHTNESS);
  card.action("volume", nullptr, cardVolume)
      .name("ru", "Громкость").name("en", "Volume")
      .live()
      .param("volume", "volume", MENU_VOLUME);
  // Без смены режима — постоянная кнопка шапки карточки.
  card.action("find", nullptr, cardFind).deviceClass("identify");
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
  // Пока выводы I2S висят в воздухе, усилитель шумит.
  sound::begin();
  Serial.begin(115200);
  // До Wi-Fi и TLS: свободный блок памяти ещё большой.
  if (!animPlayer.reserve()) Serial.println("[ANIM] no memory for frame buffer");

  // Порог детектора просадки питания — 2,84 В. Значение сборки по умолчанию
  // (2,44 В) ниже рабочего диапазона чипа: при питании панели от USB радио
  // переставало передавать, а детектор молчал, и это выглядело как потеря
  // связи. С 2,84 В такая просадка перезагружает плату с причиной BROWNOUT
  // (замер 2026-10-20, белая панель 5–30 %). Задаётся здесь, а не в
  // custom_sdkconfig: библиотеки ESP-IDF в общем core_dir пересобирать не нужно.
  // Сброс делает обработчик прерывания ESP-IDF, как и при штатном пороге.
  // Радио при просадке не выключаем: короткий провал ниже порога отключал бы
  // передачу без перезагрузки — панель оставалась бы без связи. Пусть лучше
  // перезагрузится по BROWNOUT.
  brownout_hal_config_t bod = {};
  bod.threshold        = 4;     // ESP32-S3: 4 — 2,84 В (Kconfig.power ESP-IDF)
  bod.enabled          = true;
  bod.reset_enabled    = false;
  bod.flash_power_down = true;
  bod.rf_power_down    = false;
  brownout_hal_config(&bod);

  // До любых обращений к NVS: иначе Arduino пишет настройки Wi-Fi в NVS
  // во время привязки и конфликтует с открытым хранилищем меню.
  WiFi.persistent(false);

  feed::begin(s_link);
#ifdef PIXEL_MATRIX_FIRST
  // ТЕСТ: матрица и звук поднимаются до ядра (Link::begin), то есть до Wi-Fi.
  settings::begin(s_link);
  assets::begin(s_link);
  display = panelCreate();
  applyDisplaySettings();
  sound::play("boot");
  stateSinceMs = millis();
  xTaskCreatePinnedToCore(renderTask, "render", 5120, nullptr, 2, nullptr, 1);
  Serial.printf("[TEST] matrix+sound first, at %lums\n", (unsigned long)millis());
#endif
  // HTTP-принтеры в локальной сети: список и ключи — в NVS панели.
  // Проба опроса меряет соединения сама — модуль ядра ей не мешает.
#ifndef PIXEL_PRINTER_PROBE
  s_link.enableHttpPrinters(iDryer::PRINTERS_HTTP_MAX_PIXEL);
#if IDRYER_WITH_BAMBU_PRINTERS
  // Звук и рукопожатие с Bambu вместе не помещаются в память.
  sound::holdWhile([] {
    const auto *p = s_link.httpPrinters();
    return p && p->bambuBusy();
  });
#endif
#endif
  s_link.begin();
  // Приём OTA. Новую прошивку подтверждает boot_confirm, когда она поработала.
  idryer::OtaReceiver::instance().begin(&s_link, iDryer::FIRMWARE_PRODUCT_IDRYER_PIXEL);
  boot_confirm::begin();
  s_link.onOtaBegin([]() { s_otaActive = true; });
  s_link.onOtaAbort([]() { s_otaActive = false; });
#ifndef PIXEL_MATRIX_FIRST
  settings::begin(s_link);
  assets::begin(s_link);
#endif
#if !defined(PIXEL_LATE_MATRIX) && !defined(PIXEL_MATRIX_FIRST)
  display = panelCreate();
  applyDisplaySettings();
#endif
#ifndef PIXEL_MATRIX_FIRST
  sound::play("boot");
#endif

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
#if !defined(PIXEL_LATE_MATRIX) && !defined(PIXEL_MATRIX_FIRST)
  // Стек по замеру: занято до 3,2 КБ, с анимацией тоже.
  xTaskCreatePinnedToCore(renderTask, "render", 5120, nullptr, 2, nullptr, 1);
#endif
#ifdef PIXEL_PRINTER_PROBE
  printer_probe::begin();
#endif
#ifdef PIXEL_PRINTERS_SEED
  printers_seed::apply(s_link);
#endif
}

// Сторож связи. На стенде видели: Wi-Fi подключён (сигнал хороший), а брокер
// недоступен минутами и панель не видна даже по ping — помогала только
// перезагрузка. Нет брокера 90 с при живом Wi-Fi — переподключить Wi-Fi;
// не помогло за 5 минут — перезагрузка (показу это не вредит). Пока прошивка не
// подтверждена, перезагрузка вернула бы прежнюю: решает boot_confirm.
void watchLink(uint32_t now) {
  static uint32_t lostSince = 0, lastWifiKick = 0;
  // Счёт сбрасывает только связь с брокером: собственное переподключение Wi-Fi
  // (и короткий обрыв Wi-Fi) его не обнуляет — иначе до перезагрузки не дойдёт.
  if (s_link.isOnline() || !s_link.isBound()) {
    lostSince = 0;
    return;
  }
  if (!lostSince) lostSince = now;
  if (!boot_confirm::pending() && now - lostSince >= 5UL * 60 * 1000) {
    HAL_LOG_WARN("LINK", "no broker for 5 min: restart");
    delay(200);
    ESP.restart();
  }
  if (WiFi.status() != WL_CONNECTED) return; // Wi-Fi поднимается сам; ждём, счёт идёт
  if (now - lostSince >= 90UL * 1000 && now - lastWifiKick >= 90UL * 1000) {
    lastWifiKick = now;
    HAL_LOG_WARN("LINK", "no broker for %lus with Wi-Fi up: reconnect Wi-Fi", (unsigned long)((now - lostSince) / 1000));
    WiFi.reconnect();
  }
}

void loop() {
#ifdef PIXEL_LATE_MATRIX
  // ТЕСТ: матрица запускается через PIXEL_LATE_MATRIX мс после подключения Wi-Fi.
  static uint32_t wifiUpAt = 0;
  if (!display) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!wifiUpAt) wifiUpAt = millis();
    } else {
      wifiUpAt = 0;
    }
    if (wifiUpAt && millis() - wifiUpAt >= (uint32_t)PIXEL_LATE_MATRIX) {
      display = panelCreate();
      applyDisplaySettings();
      stateSinceMs = millis();
      xTaskCreatePinnedToCore(renderTask, "render", 5120, nullptr, 2, nullptr, 1);
      Serial.printf("[TEST] matrix started at %lus\n", (unsigned long)(millis() / 1000));
    }
  }
#endif
#ifdef PIXEL_DRAW_TEST
  while (Serial.available()) {
    const int ch = Serial.read();
    if (ch == 'd' && !s_drawOff) {
      s_drawOff = true;
      delay(120);
      display->stopDMAoutput();
      Serial.println("[TEST] draw OFF");
    } else if (ch == 'e' && s_drawOff) {
      display->resumeDMAoutput();
      s_drawOff = false;
      Serial.println("[TEST] draw ON");
    }
  }
#endif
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
#ifdef PIXEL_MEM_PROBE
  // Стендовая сборка: память раз в 5 с для замеров интеграций.
  // Собирается только с -DPIXEL_MEM_PROBE=1.
  static uint32_t memLogAt = 0;
  if (millis() - memLogAt >= 5000) {
    memLogAt = millis();
    TaskHandle_t render = xTaskGetHandle("render");
    HAL_LOG_INFO("MEMP", "free=%u largest=%u min=%u stack_left loop=%u render=%u",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_DEFAULT),
                 (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT),
                 (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT),
                 (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                 render ? (unsigned)uxTaskGetStackHighWaterMark(render) : 0u);
  }
  // Раз в минуту: запас стека каждой задачи (минимум свободного стека за всё
  // время, байт) и куча по типам памяти. Через Serial: список длиннее строки журнала.
  static uint32_t taskLogAt = 0;
  if (millis() - taskLogAt >= 60000) {
    taskLogAt = millis();
    static char list[2048];
    vTaskList(list);
    Serial.printf("[TASKS] name state prio stack_left num core\n%s[TASKS] end\n", list);
    multi_heap_info_t hi;
    heap_caps_get_info(&hi, MALLOC_CAP_INTERNAL);
    Serial.printf("[HEAPI] internal free=%u alloc=%u largest=%u min=%u blocks=%u free_blocks=%u\n",
                  (unsigned)hi.total_free_bytes, (unsigned)hi.total_allocated_bytes,
                  (unsigned)hi.largest_free_block, (unsigned)hi.minimum_free_bytes,
                  (unsigned)hi.allocated_blocks, (unsigned)hi.free_blocks);
    heap_caps_get_info(&hi, MALLOC_CAP_DMA);
    Serial.printf("[HEAPI] dma free=%u alloc=%u largest=%u\n", (unsigned)hi.total_free_bytes,
                  (unsigned)hi.total_allocated_bytes, (unsigned)hi.largest_free_block);
  }
#endif
  s_link.loop();
#ifdef PIXEL_PRINTER_PROBE
  printer_probe::loop();
#endif
#ifdef PIXEL_PRINTERS_SEED
  printers_seed::loop(s_link);
#endif
  settings::loop();
  // Во время OTA ленту не запрашиваем: ядро отклоняет команды и шлёт предупреждения.
  if (!s_otaActive) {
    feed::loop(millis());
    assets::loop(millis());
  }
  syncUnitMode();
  boot_confirm::loop(millis(), s_link);
  watchLink(millis());
}
