// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// Стендовая проба: опрос принтеров разных типов без постоянного соединения,
// с замером памяти на каждом запросе. Собирается только с -DPIXEL_PRINTER_PROBE=1.
//
// Пик запроса меряется локальным минимумом кучи
// (heap_caps_monitor_local_minimum_free_size_start/stop): free до запроса
// минус минимум за время запроса. В окно попадают и выделения других потоков,
// поэтому в сводке — среднее и максимум по многим запросам.

#ifdef PIXEL_PRINTER_PROBE

#include "printer_probe.h"
#include "printer_probe_adapters.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <hal/hal_types.h>

#ifndef PROBE_BAMBU_COUNT
#define PROBE_BAMBU_COUNT 0
#endif
// Опрос Bambu по очереди: подключиться, pushall, дождаться отчёта, отключиться.
#ifndef PROBE_BAMBU_ROUND
#define PROBE_BAMBU_ROUND 0
#endif
#ifndef PROBE_BAMBU_BUF
#define PROBE_BAMBU_BUF 4096
#endif
#if PROBE_BAMBU_COUNT > 0 || PROBE_BAMBU_ROUND > 0
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#endif

namespace printer_probe {
namespace {

#if PROBE_BAMBU_COUNT > 0 || PROBE_BAMBU_ROUND > 0
constexpr char kBambuHost[] = "192.168.1.107";
constexpr char kBambuCode[] = "12345678";
#endif

#if PROBE_BAMBU_ROUND > 0
struct RoundStats {
  uint32_t polls = 0, fails = 0, noReport = 0;
  uint32_t peakMax = 0, connMsMax = 0, connMsSum = 0, reportMsMax = 0, reportMsSum = 0, bytesMax = 0;
};
RoundStats s_round;
volatile bool s_gotReport = false;
volatile uint32_t s_reportBytes = 0;
#endif

#if PROBE_BAMBU_COUNT > 0
// Bambu: постоянные TLS-соединения MQTT, как BambuClient ядра — PubSubClient
// с буфером 4 КБ, отчёт разбирается в DynamicJsonDocument 4 КБ. Эмулятор —
// fake_bambu (iHeater-link/tools), серийные номера FAKE_BAMBU_001…; хост и код
// доступа у всех одни. Обслуживается из loop(): рукопожатию TLS нужен стек loopTask.
struct Bambu {
  WiFiClientSecure tls;
  PubSubClient mqtt{tls};
  char serial[20] = "";
  uint32_t reports = 0, bytes = 0, connects = 0, parseFail = 0;
  uint32_t nextTryMs = 0;
};
Bambu *s_bambu[PROBE_BAMBU_COUNT] = {};
#endif

constexpr uint32_t kCycleMs = 1000;     // круг опроса
constexpr uint32_t kSummaryMs = 60000;  // сводка по типам

struct Stats {
  uint32_t n = 0, fail = 0;
  uint32_t peakSum = 0, peakMax = 0;
  uint32_t msSum = 0, msMax = 0;
  uint32_t bytesMax = 0;
};

constexpr int kMaxTargets = 12;
Stats s_stats[kMaxTargets];

unsigned heapFree() { return (unsigned)heap_caps_get_free_size(MALLOC_CAP_DEFAULT); }
unsigned heapLargest() { return (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT); }

void pollOne(int i) {
  const Target &t = kTargets[i];
  Stats &st = s_stats[i];

  const unsigned before = heapFree();
  const bool monitoring = heap_caps_monitor_local_minimum_free_size_start() == ESP_OK;
  const uint32_t t0 = millis();
  Result r;
  const bool ok = fetch(t, r);
  const uint32_t ms = millis() - t0;
  const unsigned localMin = (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT);
  if (monitoring) heap_caps_monitor_local_minimum_free_size_stop();
  const unsigned peak = (monitoring && before > localMin) ? before - localMin : 0;

  st.n++;
  if (!ok) st.fail++;
  st.peakSum += peak;
  if (peak > st.peakMax) st.peakMax = peak;
  st.msSum += ms;
  if (ms > st.msMax) st.msMax = ms;
  if ((uint32_t)r.bytes > st.bytesMax) st.bytesMax = r.bytes;

  if (ok) {
    HAL_LOG_INFO("PRN", "%s %s %lums %dB %s | before=%u peak=%u after=%u largest=%u",
                 kindName(t.kind), t.host, (unsigned long)ms, r.bytes, r.summary,
                 before, peak, heapFree(), heapLargest());
  } else {
    HAL_LOG_WARN("PRN", "%s %s FAIL %lums %s | before=%u peak=%u after=%u largest=%u",
                 kindName(t.kind), t.host, (unsigned long)ms, r.summary,
                 before, peak, heapFree(), heapLargest());
  }
}

void summary() {
  for (int i = 0; i < kTargetCount && i < kMaxTargets; ++i) {
    const Stats &st = s_stats[i];
    if (!st.n) continue;
    HAL_LOG_INFO("PRNSUM", "%s %s n=%lu fail=%lu peak avg=%lu max=%lu ms avg=%lu max=%lu bytes max=%lu",
                 kindName(kTargets[i].kind), kTargets[i].host,
                 (unsigned long)st.n, (unsigned long)st.fail,
                 (unsigned long)(st.peakSum / st.n), (unsigned long)st.peakMax,
                 (unsigned long)(st.msSum / st.n), (unsigned long)st.msMax,
                 (unsigned long)st.bytesMax);
  }
#if PROBE_BAMBU_COUNT > 0
  for (int i = 0; i < PROBE_BAMBU_COUNT; ++i) {
    Bambu *b = s_bambu[i];
    if (!b) continue;
    HAL_LOG_INFO("PRNSUM", "bambu %s %s connects=%lu reports=%lu bytes=%lu parseFail=%lu", b->serial,
                 b->mqtt.connected() ? "up" : "down", (unsigned long)b->connects, (unsigned long)b->reports,
                 (unsigned long)b->bytes, (unsigned long)b->parseFail);
  }
#endif
#if PROBE_BAMBU_ROUND > 0
  if (s_round.polls) {
    const uint32_t okPolls = s_round.polls - s_round.fails - s_round.noReport;
    HAL_LOG_INFO("PRNSUM", "bambu round: polls=%lu fail=%lu noreport=%lu peak max=%lu conn avg=%lu max=%lu report avg=%lu max=%lu bytes max=%lu",
                 (unsigned long)s_round.polls, (unsigned long)s_round.fails, (unsigned long)s_round.noReport,
                 (unsigned long)s_round.peakMax, (unsigned long)(s_round.connMsSum / s_round.polls),
                 (unsigned long)s_round.connMsMax, (unsigned long)(okPolls ? s_round.reportMsSum / okPolls : 0),
                 (unsigned long)s_round.reportMsMax, (unsigned long)s_round.bytesMax);
  }
#endif
  HAL_LOG_INFO("PRNSUM", "heap free=%u largest=%u min=%u", heapFree(), heapLargest(),
               (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT));
}

#if PROBE_BAMBU_COUNT > 0
void bambuStep(int i) {
  Bambu &b = *s_bambu[i];
  if (b.mqtt.connected()) {
    b.mqtt.loop();
    return;
  }
  if ((int32_t)(millis() - b.nextTryMs) < 0) return;
  b.nextTryMs = millis() + 10000;
  const unsigned before = heapFree();
  const bool monitoring = heap_caps_monitor_local_minimum_free_size_start() == ESP_OK;
  const uint32_t t0 = millis();
  char cid[24];
  snprintf(cid, sizeof(cid), "probe-bambu-%d", i);
  const bool ok = b.mqtt.connect(cid, "bblp", kBambuCode);
  const unsigned localMin = (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT);
  if (monitoring) heap_caps_monitor_local_minimum_free_size_stop();
  if (ok) {
    b.connects++;
    char topic[48];
    snprintf(topic, sizeof(topic), "device/%s/report", b.serial);
    b.mqtt.subscribe(topic);
    snprintf(topic, sizeof(topic), "device/%s/request", b.serial);
    b.mqtt.publish(topic, "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}");
  }
  HAL_LOG_INFO("PRNB", "bambu %s connect %s %lums | before=%u peak=%u after=%u largest=%u", b.serial,
               ok ? "ok" : "FAIL", (unsigned long)(millis() - t0), before,
               monitoring && before > localMin ? before - localMin : 0, heapFree(), heapLargest());
}
#endif

#if PROBE_BAMBU_ROUND > 0
// Один принтер за раз. Буфер MQTT — PROBE_BAMBU_BUF: отчёт больше буфера
// PubSubClient отбрасывает.

void bambuRoundTask(void *) {
  // Как в рабочей прошивке: сначала соединение с порталом, потом принтеры.
  while (millis() < 20000 || WiFi.status() != WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(500));
  for (uint32_t cycle = 1;; ++cycle) {
    const uint32_t cycleStart = millis();
    uint32_t ok = 0;
    unsigned cycleMinFree = heapFree();
    for (int i = 0; i < PROBE_BAMBU_ROUND; ++i) {
      if (WiFi.status() != WL_CONNECTED) break;
      char serial[20], topic[48], cid[24];
      snprintf(serial, sizeof(serial), "FAKE_BAMBU_%03d", i + 1);
      snprintf(cid, sizeof(cid), "probe-round-%d", i);
      const unsigned before = heapFree();
      const bool monitoring = heap_caps_monitor_local_minimum_free_size_start() == ESP_OK;
      const uint32_t t0 = millis();
      uint32_t connMs = 0, reportMs = 0;
      bool connected = false;
      s_gotReport = false;
      s_reportBytes = 0;
      {
        WiFiClientSecure tls;
        tls.setInsecure();
        PubSubClient mqtt(tls);
        mqtt.setServer(kBambuHost, 8883);
        mqtt.setBufferSize(PROBE_BAMBU_BUF);
        mqtt.setCallback([](char *, uint8_t *payload, unsigned int length) {
          if (s_gotReport) return;
          // Фильтр: только поля, которые нужны мосту — документ не растёт с отчётом.
          StaticJsonDocument<256> filter;
          JsonObject f = filter.createNestedObject("print");
          for (const char *k : {"gcode_state", "mc_percent", "mc_remaining_time", "nozzle_temper",
                                "nozzle_target_temper", "bed_temper", "bed_target_temper", "chamber_temper",
                                "subtask_name", "print_error"}) {
            f[k] = true;
          }
          DynamicJsonDocument doc(1024);
          if (!deserializeJson(doc, payload, length, DeserializationOption::Filter(filter)) &&
              doc["print"]["gcode_state"].is<const char *>()) {
            s_reportBytes = length;
            s_gotReport = true;
          }
        });
        connected = mqtt.connect(cid, "bblp", kBambuCode);
        connMs = millis() - t0;
        if (!connected) {
          char err[96] = "";
          const int code = tls.lastError(err, sizeof(err));
          HAL_LOG_WARN("PRNR", "%s: tls %d %s, mqtt state %d", serial, code, err, mqtt.state());
        }
        if (connected) {
          snprintf(topic, sizeof(topic), "device/%s/report", serial);
          mqtt.subscribe(topic);
          snprintf(topic, sizeof(topic), "device/%s/request", serial);
          mqtt.publish(topic, "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}");
          const uint32_t t1 = millis();
          while (!s_gotReport && millis() - t1 < 5000 && mqtt.connected()) {
            mqtt.loop();
            vTaskDelay(pdMS_TO_TICKS(5));
          }
          reportMs = millis() - t1;
          mqtt.disconnect();
        }
        tls.stop();
      }
      const unsigned localMin = (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT);
      if (monitoring) heap_caps_monitor_local_minimum_free_size_stop();
      const unsigned peak = monitoring && before > localMin ? before - localMin : 0;
      if (localMin < cycleMinFree) cycleMinFree = localMin;
      s_round.polls++;
      if (!connected) s_round.fails++;
      else if (!s_gotReport) s_round.noReport++;
      else ok++;
      if (peak > s_round.peakMax) s_round.peakMax = peak;
      s_round.connMsSum += connMs;
      if (connMs > s_round.connMsMax) s_round.connMsMax = connMs;
      if (s_gotReport) {
        s_round.reportMsSum += reportMs;
        if (reportMs > s_round.reportMsMax) s_round.reportMsMax = reportMs;
        if (s_reportBytes > s_round.bytesMax) s_round.bytesMax = s_reportBytes;
      }
      HAL_LOG_DEBUG("PRNR", "%s %s conn=%lums report=%lums %luB | before=%u peak=%u after=%u largest=%u",
                    serial, !connected ? "FAIL" : s_gotReport ? "ok" : "NOREPORT", (unsigned long)connMs,
                    (unsigned long)reportMs, (unsigned long)s_reportBytes, before, peak, heapFree(), heapLargest());
    }
    HAL_LOG_INFO("PRNR", "cycle %lu: %lu/%d ok, %lums | min free in cycle=%u largest=%u",
                 (unsigned long)cycle, (unsigned long)ok, PROBE_BAMBU_ROUND, (unsigned long)(millis() - cycleStart),
                 cycleMinFree, heapLargest());
  }
}
#endif

void task(void *) {
  uint32_t cycle = 0;
  for (;;) {
    const uint32_t cycleStart = millis();
    if (WiFi.status() == WL_CONNECTED) {
      for (int i = 0; i < kTargetCount && i < kMaxTargets; ++i) {
        const uint8_t every = kTargets[i].everyCycles ? kTargets[i].everyCycles : 1;
        if (cycle % every == 0) pollOne(i);
      }
      cycle++;
    }
    const uint32_t spent = millis() - cycleStart;
    vTaskDelay(pdMS_TO_TICKS(spent < kCycleMs ? kCycleMs - spent : 10));
  }
}

}  // namespace

void begin() {
#if PROBE_BAMBU_COUNT > 0
  for (int i = 0; i < PROBE_BAMBU_COUNT; ++i) {
    Bambu *b = new Bambu();
    snprintf(b->serial, sizeof(b->serial), "FAKE_BAMBU_%03d", i + 1);
    b->tls.setInsecure();
    b->mqtt.setServer(kBambuHost, 8883);
    b->mqtt.setBufferSize(4096);
    b->mqtt.setKeepAlive(30);
    b->mqtt.setCallback([i](char *, uint8_t *payload, unsigned int length) {
      Bambu &self = *s_bambu[i];
      self.reports++;
      self.bytes += length;
      DynamicJsonDocument doc(4096);
      if (deserializeJson(doc, payload, length)) self.parseFail++;
    });
    s_bambu[i] = b;
  }
#endif
  if (kTargetCount > 0) xTaskCreatePinnedToCore(task, "prnprobe", 6144, nullptr, 1, nullptr, 0);
#if PROBE_BAMBU_ROUND > 0
  xTaskCreatePinnedToCore(bambuRoundTask, "bamburound", 8192, nullptr, 1, nullptr, 0);
#endif
}

void loop() {
  static uint32_t lastSummary = millis();
  if (millis() - lastSummary >= kSummaryMs) {
    lastSummary = millis();
    summary();
  }
#if PROBE_BAMBU_COUNT > 0
  // Как в рабочей прошивке: сначала соединение с порталом, потом принтеры.
  if (WiFi.status() != WL_CONNECTED || millis() < 20000) return;
  for (int i = 0; i < PROBE_BAMBU_COUNT; ++i) bambuStep(i);
#endif
}

}  // namespace printer_probe

#endif  // PIXEL_PRINTER_PROBE
