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

namespace printer_probe {
namespace {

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
  HAL_LOG_INFO("PRNSUM", "heap free=%u largest=%u min=%u", heapFree(), heapLargest(),
               (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT));
}

void task(void *) {
  uint32_t lastSummary = millis();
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
    if (millis() - lastSummary >= kSummaryMs) {
      lastSummary = millis();
      summary();
    }
    const uint32_t spent = millis() - cycleStart;
    vTaskDelay(pdMS_TO_TICKS(spent < kCycleMs ? kCycleMs - spent : 10));
  }
}

}  // namespace

void begin() {
  xTaskCreatePinnedToCore(task, "prnprobe", 6144, nullptr, 1, nullptr, 0);
}

}  // namespace printer_probe

#endif  // PIXEL_PRINTER_PROBE
