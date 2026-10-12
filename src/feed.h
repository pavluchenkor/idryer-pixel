// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Лента: состояние устройств аккаунта, которое портал присылает панели
// командой invoke с действием display.device. Одна камера — одна строка.
//
// Строки пишет основной цикл (обработчик команды), читает поток отрисовки,
// поэтому доступ к ним — только под замком: lock() … unlock().

#include <Arduino.h>
#include <ArduinoJson.h>

#include <pixelkit_chart.h>

namespace feed {

constexpr int kMaxRows = 8;
// Строка без обновлений дольше этого считается устаревшей и не показывается.
constexpr uint32_t kStaleMs = 5 * 60 * 1000;

struct Row {
  bool used = false;
  char id[40] = "";   // устройство на портале
  char unit[6] = "";  // камера
  char name[21] = "";
  char mode[18] = "";
  bool online = false;
  bool hasTemp = false, hasTarget = false, hasHum = false;
  float temp = 0, target = 0, hum = 0;
  int32_t elapsedS = -1;    // прошло с начала сессии на момент обновления
  int32_t durationMin = -1; // заданная длительность
  uint32_t updatedMs = 0;
  uint32_t modeSinceMs = 0; // когда на панели сменился режим
  // Графики за сессию: начинаются заново с каждым новым запуском.
  pk::Series tempSeries, humSeries;
};

// Режимы, в которых устройство работает, а не ждёт.
bool isActive(const char *mode);

void begin();
void lock();
void unlock();

// Обработчик действия display.device. args — снимок одной камеры.
void onDevice(JsonObjectConst args);

// Доступ к строкам — только между lock() и unlock().
const Row &row(int index);
// Строку стоит показывать: устройство в сети и данные свежие.
bool visible(int index, uint32_t nowMs);
// Строка, у которой только что сменился режим; -1, если таких нет.
// Возвращается один раз на каждую смену.
int takeChanged();

} // namespace feed
