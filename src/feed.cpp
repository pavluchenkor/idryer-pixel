// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "feed.h"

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
// Сколько ждать графики после пакета, прежде чем показать его без них.
constexpr uint32_t kGraphWaitMs = 1500;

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

Item &cur() { return s_items[s_current]; }
Item &next() { return s_items[s_current ^ 1]; }

bool ready(const Item &item, uint32_t now) {
  return item.valid &&
         (item.graphsReceived >= item.graphsExpected || now - item.receivedMs >= kGraphWaitMs);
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
  const uint32_t retry = s_ringEmpty ? kEmptyRetryMs : kRetryMs;
  unlock();

  if (!need || (s_everRequested && now - s_lastRequestMs < retry)) return;
  StaticJsonDocument<128> doc;
  doc["after"] = after;
  doc["points"] = kGraphPoints;
  s_link->mqttClient()->publishProduct("display/request", doc);
  s_lastRequestMs = now;
  s_everRequested = true;
}

void onItem(JsonObjectConst args) {
  const char *cursor = args["cur"] | "";
  JsonArrayConst members = args["items"];
  lock();
  s_ringEmpty = !*cursor || members.size() == 0;
  if (s_ringEmpty) {
    cur().valid = false;
    next().valid = false;
    unlock();
    return;
  }

  // Экран показывает одного участника; остальные — для экранов групп.
  JsonObjectConst m = members[0];
  Item &item = next();
  item = Item();
  s_urgent = args["ev"] | false;
  item.valid = true;
  item.receivedMs = millis();
  strlcpy(item.cursor, cursor, sizeof(item.cursor));
  item.index = args["i"] | 0;
  strlcpy(item.id, m["id"] | "", sizeof(item.id));
  strlcpy(item.name, m["name"] | "?", sizeof(item.name));
  strlcpy(item.type, m["type"] | "", sizeof(item.type));
  strlcpy(item.mode, m["mode"] | "UNKNOWN", sizeof(item.mode));
  item.hasTemp = !m["t"].isNull();
  item.hasTarget = !m["tt"].isNull();
  item.hasHum = !m["h"].isNull();
  item.hasHeaterTemp = !m["ht"].isNull();
  item.hasPower = !m["p"].isNull();
  item.hasFan = !m["fan"].isNull();
  item.hasVent = !m["vent"].isNull();
  item.temp = m["t"] | 0.0f;
  item.target = m["tt"] | 0.0f;
  item.hum = m["h"] | 0.0f;
  item.heaterTemp = m["ht"] | 0.0f;
  item.power = m["p"] | 0.0f;
  item.fan = m["fan"] | false;
  item.vent = m["vent"] | false;
  for (JsonVariantConst w : m["w"].as<JsonArrayConst>()) {
    if (item.weightCount >= kMaxWeights) break;
    item.weight[item.weightCount++] = w | 0.0f;
  }
  item.elapsedS = m["el"] | -1;
  item.durationMin = m["dur"] | -1;
  item.graphsExpected = m["g"] | 0;
  unlock();
}

void onGraph(JsonObjectConst args) {
  const GraphKind kind = graphKind(args["k"] | "");
  const char *data = args["d"] | "";
  if (kind == kGraphCount || (args["m"] | 0) != 0) return;

  lock();
  // График относится к пакету с тем же курсором: к следующему или, если тот
  // уже на экране, к текущему.
  const char *cursor = args["cur"] | "";
  Item *item = next().valid && strcmp(next().cursor, cursor) == 0 ? &next()
             : cur().valid && strcmp(cur().cursor, cursor) == 0 ? &cur() : nullptr;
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
