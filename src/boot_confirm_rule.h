// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Правило подтверждения без обращений к плате: проверяется на компьютере
// (tools/test_boot_confirm.cpp).

#include <stdint.h>

namespace boot_confirm {

constexpr uint32_t kUnboundMs = 60UL * 1000;         // не привязана: столько работы достаточно
constexpr uint32_t kProbeAfterMs = 4UL * 60 * 1000;  // Wi-Fi есть, портала нет: пора проверять порт
constexpr uint32_t kRollbackMs = 15UL * 60 * 1000;   // порт открыт, связи нет; или нет картинки
constexpr uint8_t kClosedNeeded = 3;                 // столько отказов порта подряд

enum class Probe : uint8_t { None, Open, Closed };
enum class Verdict : uint8_t { Wait, Confirm, Rollback };

struct Input {
  uint32_t nowMs = 0;
  bool online = false, bound = false, wifi = false, drawing = false;
  bool refused = false; // брокер ответил отказом входа
  Probe probe = Probe::None;
};

struct State {
  uint32_t wifiMs = 0; // сколько Wi-Fi есть, а портала нет; без Wi-Fi счёт стоит
  uint32_t lastMs = 0;
  uint8_t closed = 0;
  bool open = false;   // последняя проверка: порт открыт
};

inline bool needsProbe(const State &s, const Input &in) {
  return in.bound && in.wifi && !in.online && !in.refused && s.wifiMs >= kProbeAfterMs;
}

inline Verdict decide(State &s, const Input &in) {
  const uint32_t passed = in.nowMs - s.lastMs;
  s.lastMs = in.nowMs;
  // Нет картинки — прошивка неисправна, даже если связь есть.
  if (!in.drawing) return in.nowMs >= kRollbackMs ? Verdict::Rollback : Verdict::Wait;
  if (in.online) return Verdict::Confirm;
  if (!in.bound) return in.nowMs >= kUnboundMs ? Verdict::Confirm : Verdict::Wait;
  // Wi-Fi пропадает и сам, и от переподключения в watchLink: счёт сохраняется.
  if (!in.wifi) return Verdict::Wait;
  // Брокер ответил, хоть и отказом: сеть, TLS и MQTT в прошивке работают.
  if (in.refused) return Verdict::Confirm;
  s.wifiMs += passed;
  if (in.probe == Probe::Closed) {
    s.open = false;
    if (++s.closed >= kClosedNeeded) return Verdict::Confirm;
  } else if (in.probe == Probe::Open) {
    s.closed = 0;
    s.open = true;
  }
  return s.open && s.wifiMs >= kRollbackMs ? Verdict::Rollback : Verdict::Wait;
}

} // namespace boot_confirm
