// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "feed.h"
#include "assets.h"
#include <hal/hal_types.h>

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <mbedtls/base64.h>
#include <mqtt/mqtt_client.h>

namespace feed {
namespace {
// Повтор запроса, если портал не ответил.
constexpr uint32_t kRetryMs = 5000;
// Портал ответил, что показывать нечего: спрашиваем реже.
constexpr uint32_t kEmptyRetryMs = 15000;
// Сколько ждать остальные сообщения пакета (графики, экраны, участники
// группы), прежде чем показать его без них.
constexpr uint32_t kPartsWaitMs = 1500;

iDryer::Link *s_link = nullptr;
SemaphoreHandle_t s_mutex = nullptr;
Item s_items[2];
uint8_t s_current = 0; // индекс показываемого пакета; второй — следующий
uint32_t s_generation = 0;
bool s_wantNext = false;
bool s_urgent = false;
bool s_ringEmpty = false;
// Между запросами всегда пауза, что бы портал ни ответил: без неё панель,
// получив «показывать нечего», переспрашивала бы без остановки.
uint32_t s_lastRequestMs = 0;
bool s_everRequested = false;
// Запросов подряд без ответа портала: пауза между ними растёт (5, 10, 20, 40 с,
// дальше раз в минуту) — при «замёрзшей» связи панель не забивает память.
uint8_t s_unanswered = 0;
// Запрос не уходит, если свободной кучи меньше этого: память нужна сетевому
// стеку (ему хватает мелких буферов), иначе связь не восстанавливается. Смотрим
// на всю свободную кучу, а не на самый большой блок: пока играет анимация,
// блок бывает мал, а запросы нужны — иначе лента застынет.
constexpr uint32_t kRequestMinFree = 12 * 1024;

Item &cur() { return s_items[s_current]; }
Item &next() { return s_items[s_current ^ 1]; }

bool ready(const Item &item, uint32_t now) {
  if (!item.valid) return false;
  const bool complete = item.graphsReceived >= item.graphsExpected &&
                        item.membersReceived >= item.memberCount &&
                        (!item.screensExpected || item.screensReceived);
  return complete || now - item.receivedMs >= kPartsWaitMs;
}

GraphKind graphKind(const char *key) {
  if (strcmp(key, "t") == 0) return GraphTemp;
  if (strcmp(key, "ht") == 0) return GraphHeaterTemp;
  if (strcmp(key, "h") == 0) return GraphHum;
  if (strcmp(key, "w") == 0) return GraphWeight;
  return kGraphCount;
}
} // namespace

bool isActive(const char *mode) {
  return strcmp(mode, "DRYING") == 0 || strcmp(mode, "PROFILE") == 0 ||
         strcmp(mode, "HEATING") == 0 || strcmp(mode, "STORAGE") == 0;
}

void begin(iDryer::Link &link) {
  s_link = &link;
  s_mutex = xSemaphoreCreateMutex();
}
void lock() { xSemaphoreTake(s_mutex, portMAX_DELAY); }
void unlock() { xSemaphoreGive(s_mutex); }

void loop(uint32_t now) {
  if (!s_link->isOnline()) return;

  char after[sizeof(Item::cursor)] = "";
  lock();
  // Данные устарели — портал давно не отвечает. Убираем их с экрана.
  if (cur().valid && now - cur().receivedMs >= kStaleMs && !next().valid) cur().valid = false;
  const bool need = !next().valid && (!cur().valid || s_wantNext);
  if (cur().valid) strlcpy(after, cur().cursor, sizeof(after));
  const uint32_t base = s_ringEmpty ? kEmptyRetryMs : kRetryMs;
  const uint32_t retry = s_unanswered ? min<uint32_t>(base << min<uint8_t>(s_unanswered, 4), 60000) : base;
  unlock();

  if (!need || (s_everRequested && now - s_lastRequestMs < retry)) return;
  s_lastRequestMs = now;
  s_everRequested = true;
  if (heap_caps_get_free_size(MALLOC_CAP_DEFAULT) < kRequestMinFree) {
    HAL_LOG_WARN("FEED", "request skipped: low memory");
    return;
  }
  StaticJsonDocument<384> doc;
  doc["after"] = after;
  doc["points"] = kGraphPoints;
  doc["al"] = assets::list();
  doc["il"] = assets::iconList();
  // QoS 0: запрос повторяемый, подтверждение брокера не нужно — при плохой связи
  // он не копится в памяти клиента MQTT в ожидании PUBACK.
  s_link->mqttClient()->publishProduct("display/request", doc, 0);
  if (s_unanswered < 255) ++s_unanswered;
}

namespace {
// Значения участника из сообщения display.item.
void fillMember(Member &m, JsonObjectConst a) {
  m = Member();
  strlcpy(m.name, a["name"] | "?", sizeof(m.name));
  strlcpy(m.type, a["type"] | "", sizeof(m.type));
  strlcpy(m.mode, a["mode"] | "UNKNOWN", sizeof(m.mode));
  strlcpy(m.error, a["er"] | "", sizeof(m.error));
  m.hasTemp = !a["t"].isNull();
  m.hasTarget = !a["tt"].isNull();
  m.hasHum = !a["h"].isNull();
  m.hasHeaterTemp = !a["ht"].isNull();
  m.hasPower = !a["p"].isNull();
  m.hasFan = !a["fan"].isNull();
  m.hasVent = !a["vent"].isNull();
  m.hasRssi = !a["rs"].isNull();
  m.rssi = a["rs"] | 0;
  strlcpy(m.source, a["sv"] | "", sizeof(m.source));
  m.temp = a["t"] | 0.0f;
  m.target = a["tt"] | 0.0f;
  m.hum = a["h"] | 0.0f;
  m.heaterTemp = a["ht"] | 0.0f;
  m.power = a["p"] | 0.0f;
  m.fan = a["fan"] | false;
  m.vent = a["vent"] | false;
  for (JsonVariantConst w : a["w"].as<JsonArrayConst>()) {
    if (m.weightCount >= kMaxWeights) break;
    m.weight[m.weightCount++] = w | 0.0f;
  }
  m.elapsedS = a["el"] | -1;
  m.durationMin = a["dur"] | -1;
}

// Значения принтера моста из сообщения display.item.
void fillPrinter(Item &item, JsonObjectConst a) {
  item.isPrinter = strcmp(item.type, "PRINTER") == 0;
  if (!item.isPrinter) return;
  Printer &p = item.printer;
  p.e = a["e"] | NAN;
  p.et = a["et"] | NAN;
  p.hb = a["hb"] | NAN;
  p.hbt = a["hbt"] | NAN;
  p.ch = a["ch"] | NAN;
  p.progress = a["pg"] | -1;
  p.remainS = a["rm"] | -1;
  p.agoS = a["ago"] | -1;
  strlcpy(p.error, a["er"] | "", sizeof(p.error));
  strlcpy(p.job, a["fn"] | "", sizeof(p.job));
}

// Значения полей-путей v1…v12 из сообщения display.item.
void fillSlots(Item &item, JsonObjectConst a) {
  char key[4];
  for (int i = 0; i < kMaxSlots; ++i) {
    snprintf(key, sizeof(key), "v%d", i + 1);
    JsonVariantConst v = a[key];
    SlotValue &s = item.slots[i];
    s = SlotValue();
    if (v.is<const char *>()) {
      s.has = s.isText = true;
      strlcpy(s.text, v.as<const char *>(), sizeof(s.text));
    } else if (v.is<float>()) {
      s.has = true;
      s.num = v.as<float>();
    }
  }
}

// Пакет, к которому относится сообщение с этим курсором: следующий или, если
// тот уже на экране, текущий.
Item *itemOf(const char *cursor) {
  if (next().valid && strcmp(next().cursor, cursor) == 0) return &next();
  if (cur().valid && strcmp(cur().cursor, cursor) == 0) return &cur();
  return nullptr;
}
} // namespace

void onItem(JsonObjectConst args) {
  const char *cursor = args["cur"] | "";
  const uint8_t member = args["m"] | 0;
  lock();
  // Остальные участники группы дописываются в уже начатый пакет.
  if (member > 0) {
    Item *item = itemOf(cursor);
    if (item && member < kMaxMembers && member < item->memberCount) {
      fillMember(item->extra[member - 1], args);
      ++item->membersReceived;
    }
    unlock();
    return;
  }

  s_unanswered = 0; // портал ответил — прежний темп запросов
  s_ringEmpty = !*cursor || (args["n"] | 0) == 0;
  if (s_ringEmpty) {
    cur().valid = false;
    next().valid = false;
    unlock();
    return;
  }

  Item &item = next();
  item = Item();
  fillMember(item, args);
  fillPrinter(item, args);
  fillSlots(item, args);
  s_urgent = args["ev"] | false;
  item.outOfTurn = s_urgent;
  item.valid = true;
  item.receivedMs = millis();
  strlcpy(item.cursor, cursor, sizeof(item.cursor));
  item.index = args["i"] | 0;
  item.memberCount = constrain((int)(args["mc"] | 1), 1, kMaxMembers);
  item.membersReceived = 1;
  item.graphsExpected = args["g"] | 0;
  item.screensExpected = (args["sc"] | 0) > 0;
  unlock();
}

void onScreens(JsonObjectConst args) {
  lock();
  Item *item = itemOf(args["cur"] | "");
  if (item) {
    // Экраны приходят порциями: o — номер первого экрана в порции, t — всего.
    if ((args["o"] | 0) == 0) item->screenCount = item->screensSeen = 0;
    for (JsonVariantConst text : args["s"].as<JsonArrayConst>()) {
      ++item->screensSeen;
      if (item->screenCount >= layout::kMaxScreens) continue;
      // Негодное описание пропускается; остальные экраны показываются.
      const char *line = text | "";
      if (layout::parse(line, item->screens[item->screenCount])) ++item->screenCount;
      else HAL_LOG_WARN("FEED", "bad screen skipped: %.60s", line);
    }
    item->screensReceived = item->screensSeen >= (args["t"] | 0);
  }
  unlock();
}

void onGraph(JsonObjectConst args) {
  const GraphKind kind = graphKind(args["k"] | "");
  const char *data = args["d"] | "";
  if (kind == kGraphCount || (args["m"] | 0) != 0) return;

  lock();
  Item *item = itemOf(args["cur"] | "");
  if (item) {
    Graph &g = item->graph[kind];
    size_t length = 0;
    if (mbedtls_base64_decode(g.points, sizeof(g.points), &length, (const unsigned char *)data,
                              strlen(data)) == 0 && length >= 2) {
      g.count = length;
      g.lo = args["lo"] | 0.0f;
      g.hi = args["hi"] | 1.0f;
      g.has = true;
    }
    ++item->graphsReceived;
  }
  unlock();
}

const Item &current() { return cur(); }
uint32_t generation() { return s_generation; }
bool urgent() { return s_urgent; }
void wantNext() { s_wantNext = true; }

bool advance(uint32_t now) {
  if (!ready(next(), now)) return false;
  cur().valid = false;
  s_current ^= 1;
  s_wantNext = false;
  s_urgent = false;
  ++s_generation;
  return true;
}

} // namespace feed
