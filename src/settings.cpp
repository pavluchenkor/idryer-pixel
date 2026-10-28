// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "settings.h"

#include <ArduinoJson.h>
#include <local_access/device_publisher.h>

#include <menu_bindings.h>
#include <menu_cache.h>
#include <menu_commands.h>
#include <menu_ids.h>
#include <menu_meta.h>
#include <menu_nvs_io.h>
#include <menu_state.h>

namespace settings {
namespace {

// Потребление панели 128×32 при полной физической яркости и белом экране, Вт.
// Оценка по паспортным данным панелей P4 64×32 (до 4 А на панель), не замер.
constexpr float kPanelFullWatts = 40.0f;
// Запас блока питания на контроллер и потери, Вт.
constexpr float kReserveWatts = 2.0f;

iDryer::Link *s_link = nullptr;
volatile bool s_publishPending = false;
volatile uint32_t s_revision = 0;
uint16_t s_deltaRev = 0;

// Наибольшая яркость по шкале, которую выдержит блок питания.
uint8_t brightnessCapPct(uint16_t psuWatts) {
  const float allowedPhysicalPct = (psuWatts - kReserveWatts) / kPanelFullWatts * 100.0f;
  const float span = PIXEL_BRIGHTNESS_MAX_PCT - PIXEL_BRIGHTNESS_MIN_PCT;
  if (span <= 0) return 100;
  const float cap = (allowedPhysicalPct - PIXEL_BRIGHTNESS_MIN_PCT) / span * 100.0f;
  return cap <= 0 ? 0 : cap >= 100 ? 100 : (uint8_t)cap;
}

void publishFull() {
  static char buf[MENU_FULL_JSON_BUF_SIZE];
  const size_t len = menu_buildFullJson(buf, sizeof(buf));
  if (len) s_link->devicePublisher()->publishConfigRaw(buf, len);
}

// Подтверждение правки: изменившийся пункт уходит в config/delta.
void publishDelta(uint16_t id) {
  if (id >= MENU_META_COUNT) return;
  StaticJsonDocument<96> doc;
  doc["rev"] = ++s_deltaRev;
  JsonObject d = doc.createNestedObject("d");
  char key[8];
  snprintf(key, sizeof(key), "%u", (unsigned)id);
  if (g_menu_meta[id].type == META_TOGGLE) d[key] = g_menu_cache.getBool(id, 0);
  else d[key] = g_menu_cache.getFloat(id, 0);
  char buf[96];
  const size_t len = serializeJson(doc, buf, sizeof(buf));
  if (len) s_link->devicePublisher()->publishConfigDelta(buf, len);
}

// Команда set: {id, val} или {bind, val}. Значение вне границ не применяется,
// но в config/delta уходит текущее — поле портала возвращается к нему.
void onSet(JsonObjectConst data) {
  int id = data["id"] | -1;
  if (id < 0 && data["bind"].is<const char *>()) {
    const MenuBinding *mb = menu_find_bind(data["bind"].as<const char *>());
    if (mb) id = mb->id;
  }
  int val = -1;
  if (data["val"].is<bool>()) val = data["val"].as<bool>() ? 1 : 0;
  else if (data["val"].is<int>()) val = data["val"].as<int>();
  else if (data["val"].is<float>()) val = (int)data["val"].as<float>();
  const auto reject = [&] { publishDelta((uint16_t)id); };
  if (val < 0) return reject();

  switch (id) {
  case MENU_DISPLAY_ON:
    menu_apply_by_bind("display_on", val ? 1.0f : 0.0f);
    break;
  case MENU_BRIGHTNESS:
    if (val > 100) return reject();
    menu_apply_by_bind("brightness", (float)val);
    break;
  case MENU_PSU_W:
    if (val < 5 || val > 100) return reject();
    menu_apply_by_bind("psu_w", (float)val);
    break;
  case MENU_PAGE_SEC:
    if (val < g_menu_meta[MENU_PAGE_SEC].min_val || val > g_menu_meta[MENU_PAGE_SEC].max_val) return reject();
    menu_apply_by_bind("page_sec", (float)val);
    break;
  case MENU_VOLUME:
    if (val > 100) return reject();
    menu_apply_by_bind("volume", (float)val);
    break;
  case MENU_VOLUME_LIMIT:
    if (val < 10 || val > 100) return reject();
    menu_apply_by_bind("volume_limit", (float)val);
    break;
  case MENU_IGNORE_EXTERNAL_CMD:
    menu_apply_by_bind("ign_ext_cmd", val ? 1.0f : 0.0f);
    s_link->setIgnoreExternalCmd(val != 0);
    break;
  default:
    return;
  }
  ++s_revision;
  publishDelta((uint16_t)id);
}

} // namespace

void begin(iDryer::Link &link) {
  s_link = &link;

  menu_nvs_begin();
  menu.initDefaults();
  uint32_t magic = 0, version = 0;
  ee_read(NVS_KEY_MAGIC, magic);
  ee_read(NVS_KEY_VERSION, version);
  if (magic != NVS_MENU_MAGIC || version != (uint32_t)NVS_MENU_VERSION) {
    ee_write(NVS_KEY_MAGIC, (uint32_t)NVS_MENU_MAGIC);
    ee_write(NVS_KEY_VERSION, (uint32_t)NVS_MENU_VERSION);
  }
  menu.loadFromNVS();
  // Без этого get_config вернёт значения по умолчанию вместо сохранённых.
  menu_sync_state_to_cache();

  bool ignoreExternal = false;
  if (menu_read_by_bind("ign_ext_cmd", &ignoreExternal)) link.setIgnoreExternalCmd(ignoreExternal);

  // Меню собирается не в обработчике: он вызван глубоко в стеке разбора
  // входящего сообщения. Здесь только флаг, публикация — из loop().
  link.onCommand("get_config", [](JsonObjectConst) { s_publishPending = true; });
  link.onCommand("set", onSet);
}

void loop() {
  // Портал получает меню при каждом выходе устройства в сеть.
  static bool wasOnline = false;
  const bool online = s_link->isOnline();
  if (online && !wasOnline) s_publishPending = true;
  wasOnline = online;

  if (s_publishPending && online) {
    s_publishPending = false;
    publishFull();
  }
}

void setDisplayOn(bool on) {
  menu_apply_by_bind("display_on", on ? 1.0f : 0.0f);
  ++s_revision;
  publishDelta(MENU_DISPLAY_ON);
}

void setBrightness(uint8_t pct) {
  if (pct > 100) pct = 100;
  menu_apply_by_bind("brightness", (float)pct);
  ++s_revision;
  publishDelta(MENU_BRIGHTNESS);
}

void setVolume(uint8_t pct) {
  if (pct > 100) pct = 100;
  menu_apply_by_bind("volume", (float)pct);
  publishDelta(MENU_VOLUME);
}

bool handleInvoke(const char *action) {
  if (strcmp(action, "device.getConfig") != 0) return false;
  s_publishPending = true;
  return true;
}

Display display() {
  const uint8_t cap = brightnessCapPct(menu.psu_w);
  return {menu.display_on, menu.brightness < cap ? menu.brightness : cap, menu.brightness, menu.psu_w};
}

uint32_t pageMs() {
  const uint16_t minSec = (uint16_t)g_menu_meta[MENU_PAGE_SEC].min_val;
  const uint16_t seconds = menu.page_sec < minSec ? minSec : menu.page_sec;
  return (uint32_t)seconds * 1000;
}

uint32_t displayRevision() { return s_revision; }

uint8_t soundGainPct() {
  const uint8_t volume = menu.volume > 100 ? 100 : menu.volume;
  const uint8_t limit = menu.volume_limit > 100 ? 100 : menu.volume_limit;
  return (uint8_t)((uint16_t)volume * limit / 100);
}

} // namespace settings
