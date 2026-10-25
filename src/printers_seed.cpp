// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// Стенд: список HTTP-принтеров без портала — те же команды printers.set, что
// шлёт портал. Цели — как у пробы опроса (printer_probe_adapters.cpp).
// Собирается только с -DPIXEL_PRINTERS_SEED=1.

#ifdef PIXEL_PRINTERS_SEED

#include "printers_seed.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <hal/hal_types.h>
#include <http_printers.h>

namespace printers_seed {

namespace {
const char *s_source = "-";  // откуда список: nvs или seed; до Wi-Fi журнал молчит
}

void apply(iDryer::Link &link) {
  idryer::printers::HttpPrinters *p = link.httpPrinters();
  if (!p) return;
  // Список уже в NVS — не трогать: перезагрузка проверяет чтение из NVS.
  if (p->count() > 0) {
    s_source = "nvs";
    return;
  }
  s_source = "seed";
  static const char *const kCommands[] = {
      R"({"id":"mr6","kind":"moonraker","name":"Snapmaker","host":"192.168.1.6"})",
      R"({"id":"mr37","kind":"moonraker","name":"Voron","host":"192.168.1.37"})",
      R"({"id":"ff1","kind":"flashforge","name":"AD5M 1","host":"192.168.1.107","port":8898,"user":"SNMOMC9900728","secret":"0e35a229"})",
      R"({"id":"ff2","kind":"flashforge","name":"AD5M 2","host":"192.168.1.107","port":8902,"user":"SNMOMC9900728","secret":"0e35a229"})",
      R"({"id":"ff3","kind":"flashforge","name":"AD5M 3","host":"192.168.1.107","port":8904,"user":"SNMOMC9900728","secret":"0e35a229"})",
      R"({"id":"ff4","kind":"flashforge","name":"AD5M 4","host":"192.168.1.107","port":8906,"user":"SNMOMC9900728","secret":"0e35a229"})",
      R"({"id":"pl1","kind":"prusalink","name":"MK4 1","host":"192.168.1.107","port":8180,"user":"maker","secret":"pass1234"})",
      R"({"id":"pl2","kind":"prusalink","name":"MK4 2","host":"192.168.1.107","port":8181,"user":"maker","secret":"pass1234"})",
      R"({"id":"pl3","kind":"prusalink","name":"MK4 3","host":"192.168.1.107","port":8182,"user":"maker","secret":"pass1234"})",
      R"({"id":"pl4","kind":"prusalink","name":"MK4 4","host":"192.168.1.107","port":8183,"user":"maker","secret":"pass1234"})",
  };
  for (const char *json : kCommands) {
    StaticJsonDocument<384> doc;
    if (deserializeJson(doc, json)) continue;
    p->handleInvoke("printers.set", doc.as<JsonObjectConst>());
  }
}

void loop(iDryer::Link &link) {
  static uint32_t last = 0;
  if (millis() - last < 30000) return;
  last = millis();
  idryer::printers::HttpPrinters *p = link.httpPrinters();
  if (!p) return;
  static const char *const kJob[] = {"standby", "printing", "paused", "complete", "cancelled", "error", "unknown"};
  HAL_LOG_INFO("PRSEED", "list from %s: %u printers", s_source, p->count());
  idryer::printers::PrinterInfo in;
  for (uint8_t i = 0; p->get(i, in); ++i) {
    HAL_LOG_INFO("PRSEED", "%s %s online=%d job=%s klippy=%s p=%d left=%ld noz=%.1f/%.1f bed=%.1f/%.1f ch=%.1f file=%s msg=%s seen=%lus",
                 in.id, in.name, in.online, kJob[(uint8_t)in.job], in.klippy, in.progress, (long)in.remainingS,
                 in.nozzle, in.nozzleTarget, in.bed, in.bedTarget, in.chamber, in.file, in.message,
                 in.seenMs ? (unsigned long)((millis() - in.seenMs) / 1000) : 0UL);
  }
}

}  // namespace printers_seed

#endif  // PIXEL_PRINTERS_SEED
