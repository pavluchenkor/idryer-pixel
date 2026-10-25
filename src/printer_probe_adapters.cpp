// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// Адаптеры стендовой пробы опроса принтеров. Только с -DPIXEL_PRINTER_PROBE=1.
// Каждый адаптер открывает соединение, забирает состояние и закрывает его.
// WebSocket и MQTT — минимальные клиенты поверх WiFiClient: замер показывает
// цену протокола без буферов библиотек.
//
// Форматы протоколов — tools/emulators/README.md.

#ifdef PIXEL_PRINTER_PROBE

#include "printer_probe_adapters.h"

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <MD5Builder.h>
#include <string.h>

namespace printer_probe {

// Цели опроса. Эмуляторы — на Mac стенда (tools/emulators), принтеры Klipper — настоящие.
const Target kTargets[] = {
    {Kind::Moonraker, "192.168.1.6", 7125, nullptr, nullptr, 1},
    {Kind::Moonraker, "192.168.1.37", 7125, nullptr, nullptr, 1},
    {Kind::FlashForge, "192.168.1.107", 8898, "SNMOMC9900728", "0e35a229", 1},
    {Kind::FlashForge, "192.168.1.107", 8902, "SNMOMC9900728", "0e35a229", 1},
    {Kind::FlashForge, "192.168.1.107", 8904, "SNMOMC9900728", "0e35a229", 1},
    {Kind::FlashForge, "192.168.1.107", 8906, "SNMOMC9900728", "0e35a229", 1},
    {Kind::PrusaLink, "192.168.1.107", 8180, "maker", "pass1234", 1},
    {Kind::PrusaLink, "192.168.1.107", 8181, "maker", "pass1234", 1},
    {Kind::PrusaLink, "192.168.1.107", 8182, "maker", "pass1234", 1},
    {Kind::PrusaLink, "192.168.1.107", 8183, "maker", "pass1234", 1},
};
#ifndef PROBE_HTTP_COUNT
#define PROBE_HTTP_COUNT 99
#endif
// Число опрашиваемых целей из таблицы: PROBE_HTTP_COUNT, не больше её размера.
const int kTargetCount = PROBE_HTTP_COUNT < (int)(sizeof(kTargets) / sizeof(kTargets[0]))
                             ? PROBE_HTTP_COUNT
                             : (int)(sizeof(kTargets) / sizeof(kTargets[0]));

namespace {

constexpr uint32_t kTimeoutMs = 1500;

char s_body[2048];        // тело ответа или кадр
char s_authHeader[256];   // WWW-Authenticate из последнего ответа
char s_nonce[12][40];     // nonce PrusaLink у каждой цели, живёт до 300 с

void setSummary(Result &r, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(r.summary, sizeof(r.summary), fmt, ap);
  va_end(ap);
}

// Чтение ровно n байт до срока. buf == nullptr — пропустить.
bool readExact(WiFiClient &c, uint8_t *buf, size_t n, uint32_t deadline) {
  size_t got = 0;
  while (got < n) {
    if ((int32_t)(millis() - deadline) > 0) return false;
    const int avail = c.available();
    if (avail <= 0) {
      if (!c.connected()) return false;
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    const int b = c.read();
    if (b < 0) continue;
    if (buf) buf[got] = (uint8_t)b;
    got++;
  }
  return true;
}

// ---------------------------------------------------------------- HTTP

// Один HTTP/1.0-запрос: сервер сам закрывает соединение, тело без chunked.
// Возвращает код ответа (0 — нет ответа); тело — в s_body, длина — в bodyLen.
int httpRequest(const char *host, uint16_t port, const char *method, const char *path,
                const char *extraHeaders, const char *body, int &bodyLen) {
  bodyLen = 0;
  s_authHeader[0] = '\0';
  WiFiClient client;
  if (!client.connect(host, port, kTimeoutMs)) return 0;

  client.printf("%s %s HTTP/1.0\r\nHost: %s\r\n", method, path, host);
  if (extraHeaders) client.print(extraHeaders);
  if (body) {
    client.printf("Content-Type: application/json\r\nContent-Length: %u\r\n\r\n", (unsigned)strlen(body));
    client.print(body);
  } else {
    client.print("\r\n");
  }

  const uint32_t start = millis();
  char line[300];
  int lineLen = 0;
  int status = 0;
  bool inBody = false;
  while ((client.connected() || client.available()) && millis() - start < kTimeoutMs) {
    if (!client.available()) {
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    const int c = client.read();
    if (inBody) {
      if (bodyLen < (int)sizeof(s_body) - 1) s_body[bodyLen++] = (char)c;
      continue;
    }
    if (c == '\r') continue;
    if (c != '\n') {
      if (lineLen < (int)sizeof(line) - 1) line[lineLen++] = (char)c;
      continue;
    }
    line[lineLen] = '\0';
    if (lineLen == 0) {
      inBody = true;
    } else if (!status && strncmp(line, "HTTP/", 5) == 0) {
      const char *sp = strchr(line, ' ');
      status = sp ? atoi(sp + 1) : 0;
    } else if (strncasecmp(line, "WWW-Authenticate:", 17) == 0) {
      strlcpy(s_authHeader, line + 17, sizeof(s_authHeader));
    }
    lineLen = 0;
  }
  client.stop();
  s_body[bodyLen] = '\0';
  return status;
}

// ---------------------------------------------------------------- WebSocket

bool wsConnect(WiFiClient &c, const char *host, uint16_t port, const char *path) {
  if (!c.connect(host, port, kTimeoutMs)) return false;
  c.printf("GET %s HTTP/1.1\r\nHost: %s:%u\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
           "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n",
           path, host, (unsigned)port);
  // Заголовки ответа до пустой строки; нужен код 101.
  const uint32_t deadline = millis() + kTimeoutMs;
  char line[128];
  int len = 0;
  bool first = true, ok = false;
  for (;;) {
    uint8_t b;
    if (!readExact(c, &b, 1, deadline)) return false;
    if (b == '\r') continue;
    if (b != '\n') {
      if (len < (int)sizeof(line) - 1) line[len++] = (char)b;
      continue;
    }
    line[len] = '\0';
    if (first) {
      ok = strstr(line, " 101") != nullptr;
      first = false;
    }
    if (len == 0) return ok;
    len = 0;
  }
}

// Текстовый кадр клиента (с маской).
void wsSendText(WiFiClient &c, const char *text) {
  const size_t n = strlen(text);
  uint8_t hdr[8];
  size_t h = 0;
  hdr[h++] = 0x81;
  if (n < 126) {
    hdr[h++] = 0x80 | (uint8_t)n;
  } else {
    hdr[h++] = 0x80 | 126;
    hdr[h++] = (uint8_t)(n >> 8);
    hdr[h++] = (uint8_t)n;
  }
  const uint8_t mask[4] = {0x12, 0x34, 0x56, 0x78};
  memcpy(hdr + h, mask, 4);
  h += 4;
  c.write(hdr, h);
  uint8_t chunk[64];
  for (size_t i = 0; i < n;) {
    size_t k = 0;
    for (; k < sizeof(chunk) && i < n; ++k, ++i) chunk[k] = (uint8_t)text[i] ^ mask[i & 3];
    c.write(chunk, k);
  }
}

void wsClose(WiFiClient &c) {
  const uint8_t frame[6] = {0x88, 0x80, 0x12, 0x34, 0x56, 0x78};
  c.write(frame, sizeof(frame));
  c.stop();
}

// Кадр сервера (без маски) в s_body. Возвращает опкод или -1.
int wsReadFrame(WiFiClient &c, int &len, uint32_t deadline) {
  uint8_t h[2];
  if (!readExact(c, h, 2, deadline)) return -1;
  size_t n = h[1] & 0x7F;
  if (n == 126) {
    uint8_t e[2];
    if (!readExact(c, e, 2, deadline)) return -1;
    n = ((size_t)e[0] << 8) | e[1];
  } else if (n == 127) {
    return -1;  // кадры больше 64 КБ не ждём
  }
  const size_t keep = n < sizeof(s_body) - 1 ? n : sizeof(s_body) - 1;
  if (!readExact(c, (uint8_t *)s_body, keep, deadline)) return -1;
  if (n > keep && !readExact(c, nullptr, n - keep, deadline)) return -1;
  s_body[keep] = '\0';
  len = (int)n;
  return h[0] & 0x0F;
}

// ---------------------------------------------------------------- MQTT 3.1.1

void mqttPutStr(uint8_t *buf, size_t &p, const char *s) {
  const size_t n = strlen(s);
  buf[p++] = (uint8_t)(n >> 8);
  buf[p++] = (uint8_t)n;
  memcpy(buf + p, s, n);
  p += n;
}

// Пакет: тип, затем тело. Длина тела до 16383 байт.
void mqttSend(WiFiClient &c, uint8_t type, const uint8_t *body, size_t n) {
  uint8_t hdr[3];
  size_t h = 0;
  hdr[h++] = type;
  if (n < 128) {
    hdr[h++] = (uint8_t)n;
  } else {
    hdr[h++] = (uint8_t)(0x80 | (n & 0x7F));
    hdr[h++] = (uint8_t)(n >> 7);
  }
  c.write(hdr, h);
  c.write(body, n);
}

void mqttPublish(WiFiClient &c, const char *topic, const char *payload) {
  uint8_t buf[256];
  size_t p = 0;
  mqttPutStr(buf, p, topic);
  const size_t n = strlen(payload);
  memcpy(buf + p, payload, n);
  p += n;
  mqttSend(c, 0x30, buf, p);
}

// Пакет сервера. Для PUBLISH: тема — в topic, полезная нагрузка — в s_body.
int mqttRead(WiFiClient &c, char *topic, size_t topicCap, int &len, uint32_t deadline) {
  uint8_t type;
  if (!readExact(c, &type, 1, deadline)) return -1;
  size_t n = 0;
  for (int shift = 0; shift < 21; shift += 7) {
    uint8_t b;
    if (!readExact(c, &b, 1, deadline)) return -1;
    n |= (size_t)(b & 0x7F) << shift;
    if (!(b & 0x80)) break;
  }
  len = 0;
  if ((type >> 4) != 3) {
    const size_t keep = n < sizeof(s_body) ? n : sizeof(s_body);
    if (!readExact(c, (uint8_t *)s_body, keep, deadline)) return -1;
    if (n > keep && !readExact(c, nullptr, n - keep, deadline)) return -1;
    len = (int)n;
    return type >> 4;
  }
  uint8_t tl[2];
  if (!readExact(c, tl, 2, deadline)) return -1;
  const size_t tn = ((size_t)tl[0] << 8) | tl[1];
  const size_t tkeep = tn < topicCap - 1 ? tn : topicCap - 1;
  if (!readExact(c, (uint8_t *)topic, tkeep, deadline)) return -1;
  if (tn > tkeep && !readExact(c, nullptr, tn - tkeep, deadline)) return -1;
  topic[tkeep] = '\0';
  size_t rest = n - 2 - tn;
  if (type & 0x06) {  // QoS > 0: идентификатор пакета
    if (!readExact(c, nullptr, 2, deadline)) return -1;
    rest -= 2;
  }
  const size_t keep = rest < sizeof(s_body) - 1 ? rest : sizeof(s_body) - 1;
  if (!readExact(c, (uint8_t *)s_body, keep, deadline)) return -1;
  if (rest > keep && !readExact(c, nullptr, rest - keep, deadline)) return -1;
  s_body[keep] = '\0';
  len = (int)rest;
  return 3;
}

// ---------------------------------------------------------------- адаптеры

bool fetchMoonraker(const Target &t, Result &r) {
  static const char kPath[] =
      "/printer/objects/query?gcode_macro%20iDryerDataSource"
      "&webhooks=state,state_message&print_stats=state,message,filename";
  int len = 0;
  const int code = httpRequest(t.host, t.port, "GET", kPath, nullptr, nullptr, len);
  r.bytes = len;
  if (code != 200) {
    setSummary(r, "http %d", code);
    return false;
  }
  StaticJsonDocument<1024> doc;
  if (deserializeJson(doc, s_body, len)) {
    setSummary(r, "bad json");
    return false;
  }
  JsonObjectConst st = doc["result"]["status"];
  JsonObjectConst m = st["gcode_macro iDryerDataSource"];
  setSummary(r, "%s/%s p=%d noz=%.1f bed=%.1f ch=%.1f",
             st["webhooks"]["state"] | "?", st["print_stats"]["state"] | "?",
             m["progress"] | -1, m["nozzle"] | 0.0f, m["bed"] | 0.0f, m["chamber"] | -1.0f);
  return true;
}

bool fetchFlashForge(const Target &t, Result &r) {
  char body[128];
  snprintf(body, sizeof(body), "{\"serialNumber\":\"%s\",\"checkCode\":\"%s\"}", t.user, t.secret);
  int len = 0;
  const int code = httpRequest(t.host, t.port, "POST", "/detail", nullptr, body, len);
  r.bytes = len;
  if (code != 200) {
    setSummary(r, "http %d", code);
    return false;
  }
  StaticJsonDocument<256> filter;
  filter["code"] = true;
  filter["message"] = true;
  JsonObject f = filter.createNestedObject("detail");
  f["status"] = true;
  f["printProgress"] = true;
  f["estimatedTime"] = true;
  f["rightTemp"] = true;
  f["platTemp"] = true;
  StaticJsonDocument<384> doc;
  if (deserializeJson(doc, s_body, len, DeserializationOption::Filter(filter))) {
    setSummary(r, "bad json");
    return false;
  }
  if ((doc["code"] | -99) != 0) {
    setSummary(r, "code %d %s", doc["code"] | -99, doc["message"] | "");
    return false;
  }
  JsonObjectConst d = doc["detail"];
  setSummary(r, "%s p=%.0f%% left=%ds noz=%.1f bed=%.1f", d["status"] | "?",
             (d["printProgress"] | 0.0f) * 100, d["estimatedTime"] | -1,
             d["rightTemp"] | 0.0f, d["platTemp"] | 0.0f);
  return true;
}

// Значение параметра из заголовка Digest: name="value".
bool digestParam(const char *hdr, const char *name, char *out, size_t cap) {
  char key[24];
  snprintf(key, sizeof(key), "%s=\"", name);
  const char *p = strstr(hdr, key);
  if (!p) return false;
  p += strlen(key);
  const char *e = strchr(p, '"');
  if (!e) return false;
  const size_t n = (size_t)(e - p) < cap - 1 ? (size_t)(e - p) : cap - 1;
  memcpy(out, p, n);
  out[n] = '\0';
  return true;
}

void md5Hex(const char *s, char out[33]) {
  MD5Builder md5;
  md5.begin();
  md5.add(s);
  md5.calculate();
  md5.getChars(out);
}

// PrusaLink: Digest без qop (RFC 2069), как в прошивке Buddy.
bool fetchPrusaLink(const Target &t, Result &r) {
  char *nonce = s_nonce[(&t - kTargets) % 12];
  static const char kPath[] = "/api/v1/status";
  static char realm[32] = "Printer API";
  int len = 0;
  int code = 0;
  for (int attempt = 0; attempt < 2; ++attempt) {
    char auth[300] = {};
    if (nonce[0]) {
      char ha1[33], ha2[33], resp[33], tmp[160];
      snprintf(tmp, sizeof(tmp), "%s:%s:%s", t.user, realm, t.secret);
      md5Hex(tmp, ha1);
      snprintf(tmp, sizeof(tmp), "GET:%s", kPath);
      md5Hex(tmp, ha2);
      snprintf(tmp, sizeof(tmp), "%s:%s:%s", ha1, nonce, ha2);
      md5Hex(tmp, resp);
      snprintf(auth, sizeof(auth),
               "Authorization: Digest username=\"%s\", realm=\"%s\", nonce=\"%s\", uri=\"%s\", response=\"%s\"\r\n",
               t.user, realm, nonce, kPath, resp);
    }
    code = httpRequest(t.host, t.port, "GET", kPath, auth[0] ? auth : nullptr, nullptr, len);
    if (code != 401) break;
    // Новый вызов: nonce устарел или ещё не получен.
    if (!digestParam(s_authHeader, "nonce", nonce, sizeof(s_nonce[0]))) break;
    digestParam(s_authHeader, "realm", realm, sizeof(realm));
  }
  r.bytes = len;
  if (code != 200) {
    setSummary(r, "http %d", code);
    return false;
  }
  StaticJsonDocument<768> doc;
  if (deserializeJson(doc, s_body, len)) {
    setSummary(r, "bad json");
    return false;
  }
  setSummary(r, "%s p=%.0f%% left=%ds noz=%.1f bed=%.1f", doc["printer"]["state"] | "?",
             doc["job"]["progress"] | 0.0f, doc["job"]["time_remaining"] | -1,
             doc["printer"]["temp_nozzle"] | 0.0f, doc["printer"]["temp_bed"] | 0.0f);
  return true;
}

// Creality K1: после подключения принтер присылает полный кадр состояния.
bool fetchCreality(const Target &t, Result &r) {
  WiFiClient c;
  if (!wsConnect(c, t.host, t.port, "/")) {
    setSummary(r, "ws connect");
    return false;
  }
  const uint32_t deadline = millis() + kTimeoutMs;
  int len = 0;
  int op = -1;
  // Первый текстовый кадр с ключом state — полный снимок.
  for (int i = 0; i < 4; ++i) {
    op = wsReadFrame(c, len, deadline);
    if (op < 0) break;
    r.bytes += len;
    if (op == 1 && strstr(s_body, "\"state\"")) break;
    op = -1;
  }
  wsClose(c);
  if (op != 1) {
    setSummary(r, "no state frame");
    return false;
  }
  StaticJsonDocument<192> filter;
  filter["state"] = true;
  filter["printProgress"] = true;
  filter["printLeftTime"] = true;
  filter["nozzleTemp"] = true;
  filter["bedTemp0"] = true;
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, s_body, len, DeserializationOption::Filter(filter))) {
    setSummary(r, "bad json");
    return false;
  }
  // Температуры у K1 — строки.
  setSummary(r, "state=%d p=%d%% left=%ds noz=%s bed=%s", doc["state"] | -1,
             doc["printProgress"] | -1, doc["printLeftTime"] | -1,
             doc["nozzleTemp"] | "?", doc["bedTemp0"] | "?");
  return true;
}

// Elegoo Centauri Carbon, SDCP v3: запрос Cmd 0, ответ на sdcp/status/<MB>.
bool fetchSdcp(const Target &t, Result &r) {
  WiFiClient c;
  if (!wsConnect(c, t.host, t.port, "/websocket")) {
    setSummary(r, "ws connect");
    return false;
  }
  char req[320];
  snprintf(req, sizeof(req),
           "{\"Id\":\"%s\",\"Data\":{\"Cmd\":0,\"Data\":{},\"RequestID\":\"0123456789abcdef\","
           "\"MainboardID\":\"%s\",\"TimeStamp\":%lu,\"From\":1},\"Topic\":\"sdcp/request/%s\"}",
           t.user, t.user, (unsigned long)millis(), t.user);
  wsSendText(c, req);
  const uint32_t deadline = millis() + kTimeoutMs;
  int len = 0;
  bool got = false;
  for (int i = 0; i < 6 && !got; ++i) {
    const int op = wsReadFrame(c, len, deadline);
    if (op < 0) break;
    r.bytes += len;
    got = op == 1 && strstr(s_body, "sdcp/status/") != nullptr;
  }
  wsClose(c);
  if (!got) {
    setSummary(r, "no status frame");
    return false;
  }
  StaticJsonDocument<256> filter;
  JsonObject fs = filter.createNestedObject("Status");
  fs["TempOfNozzle"] = true;
  fs["TempOfHotbed"] = true;
  JsonObject fp = fs.createNestedObject("PrintInfo");
  fp["Status"] = true;
  fp["Progress"] = true;
  fp["CurrentTicks"] = true;
  fp["TotalTicks"] = true;
  StaticJsonDocument<384> doc;
  if (deserializeJson(doc, s_body, len, DeserializationOption::Filter(filter))) {
    setSummary(r, "bad json");
    return false;
  }
  JsonObjectConst s = doc["Status"];
  setSummary(r, "st=%d p=%d%% left=%ds noz=%.1f bed=%.1f", s["PrintInfo"]["Status"] | -1,
             s["PrintInfo"]["Progress"] | -1,
             (s["PrintInfo"]["TotalTicks"] | 0) - (s["PrintInfo"]["CurrentTicks"] | 0),
             s["TempOfNozzle"] | 0.0f, s["TempOfHotbed"] | 0.0f);
  return true;
}

// Elegoo Centauri Carbon 2: MQTT, регистрация клиента, запрос 1002.
bool fetchElegooMqtt(const Target &t, Result &r) {
  static const char kCid[] = "1_PC_4821";
  WiFiClient c;
  if (!c.connect(t.host, t.port, kTimeoutMs)) {
    setSummary(r, "tcp connect");
    return false;
  }
  const uint32_t deadline = millis() + kTimeoutMs * 2;
  uint8_t buf[200];
  size_t p = 0;
  mqttPutStr(buf, p, "MQTT");
  buf[p++] = 4;     // MQTT 3.1.1
  buf[p++] = 0xC2;  // имя, пароль, чистая сессия
  buf[p++] = 0;
  buf[p++] = 60;    // keepalive
  mqttPutStr(buf, p, kCid);
  mqttPutStr(buf, p, "elegoo");
  mqttPutStr(buf, p, t.secret);
  mqttSend(c, 0x10, buf, p);

  char topic[96];
  int len = 0;
  if (mqttRead(c, topic, sizeof(topic), len, deadline) != 2 || len < 2 || s_body[1] != 0) {
    c.stop();
    setSummary(r, "connack");
    return false;
  }

  char regTopic[96], respTopic[96];
  snprintf(regTopic, sizeof(regTopic), "elegoo/%s/%s_req/register_response", t.user, kCid);
  snprintf(respTopic, sizeof(respTopic), "elegoo/%s/%s/api_response", t.user, kCid);
  p = 0;
  buf[p++] = 0;
  buf[p++] = 1;  // идентификатор пакета
  mqttPutStr(buf, p, regTopic);
  buf[p++] = 0;
  mqttPutStr(buf, p, respTopic);
  buf[p++] = 0;
  mqttSend(c, 0x82, buf, p);
  if (mqttRead(c, topic, sizeof(topic), len, deadline) != 9) {
    c.stop();
    setSummary(r, "suback");
    return false;
  }

  char pubTopic[96], payload[96];
  snprintf(pubTopic, sizeof(pubTopic), "elegoo/%s/api_register", t.user);
  snprintf(payload, sizeof(payload), "{\"client_id\":\"%s\",\"request_id\":\"%s_req\"}", kCid, kCid);
  mqttPublish(c, pubTopic, payload);

  bool registered = false, got = false;
  while (!got) {
    const int type = mqttRead(c, topic, sizeof(topic), len, deadline);
    if (type < 0) break;
    if (type != 3) continue;
    r.bytes += len;
    if (!registered && strcmp(topic, regTopic) == 0) {
      if (!strstr(s_body, "\"ok\"")) break;
      registered = true;
      snprintf(pubTopic, sizeof(pubTopic), "elegoo/%s/%s/api_request", t.user, kCid);
      mqttPublish(c, pubTopic, "{\"id\":2,\"method\":1002,\"params\":{}}");
    } else if (registered && strcmp(topic, respTopic) == 0 && strstr(s_body, "\"method\":1002")) {
      got = true;
    }
  }
  const uint8_t disc[2] = {0xE0, 0x00};
  c.write(disc, 2);
  c.stop();
  if (!got) {
    setSummary(r, registered ? "no 1002 response" : "register");
    return false;
  }

  StaticJsonDocument<384> filter;
  JsonObject res = filter.createNestedObject("result");
  res["machine_status"]["status"] = true;
  res["print_status"]["progress"] = true;
  res["print_status"]["remaining_time_sec"] = true;
  res["extruder"]["temperature"] = true;
  res["heater_bed"]["temperature"] = true;
  StaticJsonDocument<384> doc;
  if (deserializeJson(doc, s_body, len, DeserializationOption::Filter(filter))) {
    setSummary(r, "bad json");
    return false;
  }
  JsonObjectConst x = doc["result"];
  setSummary(r, "st=%d p=%d%% left=%ds noz=%.1f bed=%.1f", x["machine_status"]["status"] | -1,
             x["print_status"]["progress"] | -1, x["print_status"]["remaining_time_sec"] | -1,
             x["extruder"]["temperature"] | 0.0f, x["heater_bed"]["temperature"] | 0.0f);
  return true;
}

}  // namespace

const char *kindName(Kind k) {
  switch (k) {
    case Kind::Moonraker: return "moonraker";
    case Kind::FlashForge: return "flashforge";
    case Kind::PrusaLink: return "prusalink";
    case Kind::CrealityWs: return "creality";
    case Kind::ElegooSdcp: return "sdcp";
    case Kind::ElegooMqtt: return "elegoo-mqtt";
  }
  return "?";
}

bool fetch(const Target &t, Result &r) {
  switch (t.kind) {
    case Kind::Moonraker: return fetchMoonraker(t, r);
    case Kind::FlashForge: return fetchFlashForge(t, r);
    case Kind::PrusaLink: return fetchPrusaLink(t, r);
    case Kind::CrealityWs: return fetchCreality(t, r);
    case Kind::ElegooSdcp: return fetchSdcp(t, r);
    case Kind::ElegooMqtt: return fetchElegooMqtt(t, r);
  }
  setSummary(r, "unknown adapter");
  return false;
}

}  // namespace printer_probe

#endif  // PIXEL_PRINTER_PROBE
