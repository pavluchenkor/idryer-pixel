// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "feed.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace feed {
namespace {
Row s_rows[kMaxRows];
SemaphoreHandle_t s_mutex = nullptr;
int s_changed = -1;

// Строка для камеры: существующая, иначе свободная, иначе самая давняя.
int slotFor(const char *id, const char *unit) {
  int freeSlot = -1, oldest = 0;
  for (int i = 0; i < kMaxRows; ++i) {
    const Row &r = s_rows[i];
    if (r.used && strcmp(r.id, id) == 0 && strcmp(r.unit, unit) == 0) return i;
    if (!r.used && freeSlot < 0) freeSlot = i;
    if (r.used && (int32_t)(s_rows[oldest].updatedMs - r.updatedMs) > 0) oldest = i;
  }
  return freeSlot >= 0 ? freeSlot : oldest;
}
} // namespace

bool isActive(const char *mode) {
  return strcmp(mode, "DRYING") == 0 || strcmp(mode, "PROFILE") == 0 ||
         strcmp(mode, "HEATING") == 0 || strcmp(mode, "STORAGE") == 0;
}

void begin() { s_mutex = xSemaphoreCreateMutex(); }
void lock() { xSemaphoreTake(s_mutex, portMAX_DELAY); }
void unlock() { xSemaphoreGive(s_mutex); }

void onDevice(JsonObjectConst args) {
  const char *id = args["id"] | "";
  const char *unit = args["u"] | "";
  if (!*id) return;
  const uint32_t now = millis();

  lock();
  const int index = slotFor(id, unit);
  Row &r = s_rows[index];
  const bool isNew = !r.used || strcmp(r.id, id) != 0 || strcmp(r.unit, unit) != 0;
  if (isNew) {
    r = Row();
    r.used = true;
    strlcpy(r.id, id, sizeof(r.id));
    strlcpy(r.unit, unit, sizeof(r.unit));
  }

  const char *mode = args["mode"] | "UNKNOWN";
  const bool wasActive = isActive(r.mode);
  if (strcmp(r.mode, mode) != 0) {
    strlcpy(r.mode, mode, sizeof(r.mode));
    r.modeSinceMs = now;
    if (!isNew) s_changed = index;
  }
  const bool active = isActive(r.mode);
  if (active && (!wasActive || isNew)) {
    r.tempSeries.reset();
    r.humSeries.reset();
  }

  strlcpy(r.name, args["name"] | "?", sizeof(r.name));
  r.online = args["on"] | false;
  r.hasTemp = !args["t"].isNull();
  r.hasTarget = !args["tt"].isNull();
  r.hasHum = !args["h"].isNull();
  r.temp = args["t"] | 0.0f;
  r.target = args["tt"] | 0.0f;
  r.hum = args["h"] | 0.0f;
  r.elapsedS = args["el"] | -1;
  r.durationMin = args["dur"] | -1;
  r.updatedMs = now;

  if (active && r.online) {
    if (r.hasTemp) r.tempSeries.add(r.temp);
    if (r.hasHum) r.humSeries.add(r.hum);
  }
  unlock();
}

const Row &row(int index) { return s_rows[index]; }

bool visible(int index, uint32_t nowMs) {
  const Row &r = s_rows[index];
  return r.used && r.online && nowMs - r.updatedMs < kStaleMs;
}

int takeChanged() {
  const int index = s_changed;
  s_changed = -1;
  return index;
}

} // namespace feed
