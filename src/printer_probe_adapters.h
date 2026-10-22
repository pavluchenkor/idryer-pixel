// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Адаптеры стендовой пробы опроса принтеров. Только с -DPIXEL_PRINTER_PROBE=1.

#include <stdint.h>

namespace printer_probe {

enum class Kind : uint8_t {
  Moonraker,     // HTTP, /printer/objects/query
  FlashForge,    // HTTP 8898, POST /detail
  PrusaLink,     // HTTP, Digest
  CrealityWs,    // WebSocket 9999
  ElegooSdcp,    // WebSocket 3030, SDCP
  ElegooMqtt,    // MQTT 1883
};

struct Target {
  Kind kind;
  const char *host;
  uint16_t port;
  const char *user;    // логин или серийный номер; может быть nullptr
  const char *secret;  // пароль, код доступа, checkCode; может быть nullptr
  uint8_t everyCycles; // опрашивать раз в N кругов (круг — 1 с)
};

struct Result {
  int bytes = 0;          // размер полезного ответа
  char summary[96] = {};  // краткие значения для журнала или причина ошибки
};

extern const Target kTargets[];
extern const int kTargetCount;

const char *kindName(Kind k);
bool fetch(const Target &t, Result &r);

}  // namespace printer_probe
