// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "feed.h"
#include "assets.h"
#include "feed_skip_rule.h"
#include <hal/hal_types.h>

#include <LittleFS.h>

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
constexpr uint32_t kPartsWaitMs = 3000;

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
char s_skipCursor[sizeof(Item::cursor)] = ""; // пропущенный элемент: следующий запрашивается после него
SkipRule s_skips;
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

// Кэш разметки: файл на элемент в LittleFS — первая строка хеш экранов, дальше
// экраны по строке. Имя от хеша курсора. Хеш из пакета совпал — экраны берутся
// из файла, иначе панель просит их у портала.
constexpr char kCacheDir[] = "/lay";
constexpr char kCachePart[] = "/lay/.part";
constexpr int kCacheMax = 48;
constexpr size_t kScreenCap = 720; // экран длиннее панель не принимает (предел сообщения)

uint32_t fnv1a(const char *data, size_t length, uint32_t h = 0x811c9dc5u) {
  for (size_t i = 0; i < length; ++i) h = (h ^ (uint8_t)data[i]) * 0x01000193u;
  return h;
}

void cachePath(const char *cursor, char *out, size_t size) {
  snprintf(out, size, "%s/%08x.lay", kCacheDir, (unsigned)fnv1a(cursor, strlen(cursor)));
}

// Экраны из файла в пакет. false — файла нет или хеш другой.
bool loadCache(Item &item) {
  char path[32];
  cachePath(item.cursor, path, sizeof(path));
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  char line[kScreenCap + 1];
  size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
  line[n] = 0;
  if (strcmp(line, item.hash) != 0) return false;
  item.screenCount = item.screensSeen = 0;
  while (f.available() && item.screenCount < layout::kMaxScreens) {
    n = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[n] = 0;
    if (layout::parse(line, item.screens[item.screenCount])) ++item.screenCount;
    else HAL_LOG_WARN("FEED", "bad cached screen skipped: %.60s", line);
  }
  return true;
}

// Не больше kCacheMax файлов: переполнение — кэш сбрасывается целиком.
void trimCache() {
  File d = LittleFS.open(kCacheDir);
  if (!d) return;
  char names[kCacheMax][24];
  int count = 0;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    if (count < kCacheMax) snprintf(names[count], sizeof(names[0]), "%s/%s", kCacheDir, f.name());
    ++count;
  }
  d.close();
  if (count < kCacheMax) return;
  for (int i = 0; i < kCacheMax; ++i) LittleFS.remove(names[i]);
}

void saveCache(const char *cursor, const char *hash, const String &body) {
  if (!LittleFS.exists(kCacheDir)) LittleFS.mkdir(kCacheDir);
  char path[32];
  cachePath(cursor, path, sizeof(path));
  if (LittleFS.exists(path)) {
    // Тот же хеш уже лежит в файле — флеш не трогаем.
    File old = LittleFS.open(path, "r");
    char head[9] = "";
    if (old) head[old.readBytes(head, sizeof(head) - 1)] = 0;
    if (strcmp(head, hash) == 0) return;
  } else {
    trimCache();
  }
  LittleFS.remove(kCachePart);
  File f = LittleFS.open(kCachePart, "w");
  if (!f) return;
  const bool ok = f.print(hash) == strlen(hash) && f.print('\n') == 1 &&
                  f.write((const uint8_t *)body.c_str(), body.length()) == body.length();
  f.close();
  if (ok) {
    LittleFS.remove(path);
    if (LittleFS.rename(kCachePart, path)) return;
  }
  LittleFS.remove(kCachePart);
}

// Экраны, принимаемые порциями: строки через перевод строки — как в хеше.
String s_rawScreens;
char s_rawCursor[48] = "";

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
         strcmp(mode, "HEATING") == 0 || strcmp(mode, "STORAGE") == 0 ||
         strcmp(mode, "PRINTING") == 0;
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
  if (s_skipCursor[0]) strlcpy(after, s_skipCursor, sizeof(after));
  const uint32_t base = s_ringEmpty ? kEmptyRetryMs : kRetryMs;
  const uint32_t retry = s_unanswered ? min<uint32_t>(base << min<uint8_t>(s_unanswered, 4), 60000) : base;
  unlock();

  // Экранов элемента нет в кэше — просим их у портала, один раз на пакет.
  char wantScreens[sizeof(Item::cursor)] = "";
  lock();
  for (Item *item : {&next(), &cur()}) {
    if (item->valid && item->screensExpected && !item->screensReceived && !item->screensRequested) {
      item->screensRequested = true;
      strlcpy(wantScreens, item->cursor, sizeof(wantScreens));
      break;
    }
  }
  unlock();
  if (*wantScreens && heap_caps_get_free_size(MALLOC_CAP_DEFAULT) >= kRequestMinFree) {
    StaticJsonDocument<384> doc;
    doc["sc"] = wantScreens;
    doc["points"] = kGraphPoints;
    doc["al"] = assets::list();
    doc["il"] = assets::iconList();
    s_link->mqttClient()->publishProduct("display/request", doc, 1);
  }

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
  lock();
  s_skipCursor[0] = 0;
  unlock();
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
  s_skips.ring = args["n"] | 1;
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
  strlcpy(item.hash, args["hs"] | "", sizeof(item.hash));
  const uint32_t loadStartUs = micros();
  if (item.screensExpected && item.hash[0] && loadCache(item)) item.screensReceived = true;
  if (item.screensExpected)
    HAL_LOG_INFO("FEED", "%s screens: %s (hash %s, %u, %lu us)", item.cursor, item.screensReceived ? "cache hit" : "cache miss",
                 item.hash, item.screenCount, (unsigned long)(micros() - loadStartUs));
  unlock();
}

void onScreens(JsonObjectConst args) {
  // Запись во флеш — после unlock(): поток отрисовки не ждёт её под замком.
  char saveCursor[sizeof(Item::cursor)] = "", saveHash[sizeof(Item::hash)] = "";
  String toSave;
  lock();
  Item *item = itemOf(args["cur"] | "");
  if (item) {
    // Экраны приходят порциями: o — номер первого экрана в порции, t — всего.
    if ((args["o"] | 0) == 0) {
      item->screenCount = item->screensSeen = 0;
      s_rawScreens = "";
      strlcpy(s_rawCursor, item->cursor, sizeof(s_rawCursor));
    }
    const bool keepRaw = strcmp(s_rawCursor, item->cursor) == 0;
    for (JsonVariantConst text : args["s"].as<JsonArrayConst>()) {
      ++item->screensSeen;
      if (item->screenCount >= layout::kMaxScreens) continue;
      // Негодное описание пропускается; остальные экраны показываются.
      const char *line = text | "";
      if (keepRaw) {
        if (s_rawScreens.length()) s_rawScreens += '\n';
        s_rawScreens += line;
      }
      if (layout::parse(line, item->screens[item->screenCount])) ++item->screenCount;
      else HAL_LOG_WARN("FEED", "bad screen skipped: %.60s", line);
    }
    item->screensReceived = item->screensSeen >= (args["t"] | 0);
    // Все экраны пришли — в кэш; хеш считаем сами: он же придёт в следующем пакете.
    if (item->screensReceived && keepRaw) {
      snprintf(item->hash, sizeof(item->hash), "%08x", (unsigned)fnv1a(s_rawScreens.c_str(), s_rawScreens.length()));
      strlcpy(saveCursor, item->cursor, sizeof(saveCursor));
      strlcpy(saveHash, item->hash, sizeof(saveHash));
      toSave = std::move(s_rawScreens);
      s_rawScreens = "";
      s_rawCursor[0] = 0;
    }
  }
  unlock();
  if (*saveCursor) {
    const uint32_t saveStartUs = micros();
    saveCache(saveCursor, saveHash, toSave);
    HAL_LOG_INFO("FEED", "%s screens saved (hash %s, %u bytes, %lu us)", saveCursor, saveHash, (unsigned)toSave.length(),
                 (unsigned long)(micros() - saveStartUs));
  }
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

const Item *peekNext(uint32_t nowMs) { return ready(next(), nowMs) ? &next() : nullptr; }

void skipNext() {
  strlcpy(s_skipCursor, next().cursor, sizeof(s_skipCursor));
  next().valid = false;
  s_wantNext = true;
  if (s_skips.skip()) s_everRequested = false; // запрос — сразу, не ждать повтора
}

bool advance(uint32_t now) {
  if (!ready(next(), now)) return false;
  cur().valid = false;
  s_current ^= 1;
  s_skips.shown();
  s_wantNext = false;
  s_urgent = false;
  ++s_generation;
  return true;
}

} // namespace feed
