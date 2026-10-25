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
#if PROBE_BAMBU_COUNT > 0
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#endif

namespace printer_probe {
namespace {

#if PROBE_BAMBU_COUNT > 0
// Bambu: постоянные TLS-соединения MQTT, как BambuClient ядра — PubSubClient
// с буфером 4 КБ, отчёт разбирается в DynamicJsonDocument 4 КБ. Эмулятор —
// fake_bambu (iHeater-link/tools), серийные номера FAKE_BAMBU_001…; хост и код
// доступа у всех одни. Обслуживается из loop(): рукопожатию TLS нужен стек loopTask.
constexpr char kBambuHost[] = "192.168.1.107";
constexpr char kBambuCode[] = "12345678";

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
