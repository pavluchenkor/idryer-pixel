// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "alerts.h"

#include <hal/hal_types.h>

#include "sound.h"

namespace alerts {
namespace {

constexpr const char *kSoundError = "error";
constexpr const char *kSoundInfo = "info";

// Озвученные ошибки: хеши курсора и кода. Нет места — вытесняется старейшая.
struct Sounded {
  uint32_t cursor;
  uint32_t code;
};
constexpr int kSlots = 8;
Sounded s_sounded[kSlots] = {};
int s_nextSlot = 0;
uint32_t s_lastGeneration = 0;

// FNV-1a; 0 зарезервирован под «пусто».
uint32_t hashOf(const char *s) {
  uint32_t h = 2166136261u;
  for (; *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u;
  return h ? h : 1;
}

Sounded *find(uint32_t cursor) {
  for (Sounded &s : s_sounded)
    if (s.cursor == cursor) return &s;
  return nullptr;
}

} // namespace

void onItemShown(const feed::Item &item, uint32_t generation) {
  // Тот же пакет снова на экране — после экрана состояния связи.
  if (!item.valid || generation == s_lastGeneration) return;
  s_lastGeneration = generation;

  const uint32_t cursor = hashOf(item.cursor);
  Sounded *known = find(cursor);
  if (item.error[0]) {
    const uint32_t code = hashOf(item.error);
    if (known && known->code == code && !item.outOfTurn) return;
    if (!known) {
      known = &s_sounded[s_nextSlot];
      s_nextSlot = (s_nextSlot + 1) % kSlots;
    }
    *known = {cursor, code};
    HAL_LOG_INFO("ALERT", "%s: error %s", item.name, item.error);
    sound::play(kSoundError);
    return;
  }
  // Ошибка у устройства снята: следующая такая же снова прозвучит.
  if (known) *known = {};
  // У принтера звучит только окончание печати: связь и прочие смены состояния
  // бывают часто и звуком не отмечаются.
  if (item.outOfTurn && (!item.isPrinter || strcmp(item.mode, "DONE") == 0)) {
    HAL_LOG_INFO("ALERT", "%s: mode %s", item.name, item.mode);
    sound::play(kSoundInfo);
  }
}

} // namespace alerts
