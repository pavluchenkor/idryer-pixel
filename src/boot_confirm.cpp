// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "boot_confirm.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <hal/hal_types.h>
#include <mqtt/mqtt_client.h>
#include <ota_receiver.h>

#include "boot_confirm_rule.h"

// Arduino подтверждает прошивку до setup(), если этой функции нет.
extern "C" bool verifyRollbackLater() { return true; }

namespace boot_confirm {
namespace {
constexpr uint32_t kProbeEveryMs = 30 * 1000;
constexpr int32_t kProbeTimeoutMs = 2000;

bool s_pending = false;
volatile uint32_t s_frames = 0;
State s_state;

// Открывается ли порт брокера. Занимает основной цикл до 2 с (и время DNS).
bool brokerReachable() {
  WiFiClient c;
  const bool ok = c.connect(MQTT_BROKER, MQTT_PORT, kProbeTimeoutMs);
  c.stop();
  return ok;
}
} // namespace

void begin() {
  esp_ota_img_states_t st;
  const esp_partition_t *running = esp_ota_get_running_partition();
  s_pending = running && esp_ota_get_state_partition(running, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
  if (s_pending) HAL_LOG_INFO("BOOT", "new firmware: waiting for confirmation");
}

void frameShown() { s_frames = s_frames + 1; }

bool pending() { return s_pending; }

void loop(uint32_t now, iDryer::Link &link) {
  if (!s_pending) return;
  static uint32_t probeAt = 0;
  Input in;
  in.nowMs = now;
  in.online = link.isOnline();
  in.bound = link.isBound();
  in.wifi = WiFi.status() == WL_CONNECTED;
  in.drawing = s_frames >= 30;
  if (const idryer::MqttClient *mqtt = link.mqttClient()) {
    using Reason = espMqttClientTypes::DisconnectReason;
    const Reason r = static_cast<Reason>(mqtt->lastDisconnectReason());
    in.refused = r == Reason::MQTT_MALFORMED_CREDENTIALS || r == Reason::MQTT_NOT_AUTHORIZED;
  }
  if (needsProbe(s_state, in) && (int32_t)(now - probeAt) >= 0) {
    in.probe = brokerReachable() ? Probe::Open : Probe::Closed;
    probeAt = millis() + kProbeEveryMs;
  }
  switch (decide(s_state, in)) {
  case Verdict::Wait:
    return;
  case Verdict::Confirm:
    HAL_LOG_INFO("BOOT", "firmware confirmed: online=%d bound=%d refused=%d uptime %lus", in.online, in.bound, in.refused,
                 (unsigned long)(now / 1000));
    idryer::OtaReceiver::markCurrentBootValid();
    s_pending = false;
    return;
  case Verdict::Rollback:
    HAL_LOG_WARN("BOOT", "no link or no picture for 15 min: back to previous firmware (drawing=%d)", in.drawing);
    delay(200);
    // Не вышло (прежней прошивки нет) — остаёмся на этой.
    esp_ota_mark_app_invalid_rollback_and_reboot();
    HAL_LOG_ERROR("BOOT", "rollback is not possible");
    idryer::OtaReceiver::markCurrentBootValid();
    s_pending = false;
  }
}

} // namespace boot_confirm
