// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Лента: кольцо показа устройств владельца.
//
// Панель о других устройствах сама ничего не знает. Она просит у портала
// следующий элемент кольца (топик display/request) и получает пакет: значения
// (invoke display.item) и графики за сессию (invoke display.graph). Из одного
// пакета рисуются все экраны элемента. В памяти — два пакета: тот, что на
// экране, и следующий.
//
// Пакеты пишет основной цикл (обработчик команды), читает поток отрисовки,
// поэтому доступ к ним — только под замком: lock() … unlock().

#include <Arduino.h>
#include <ArduinoJson.h>
#include <iDryer.h>

namespace feed {

// Ширина графика на экране, в точках. Портал сжимает сессию до этого числа.
constexpr int kGraphPoints = 95;
constexpr int kMaxWeights = 4;
// Пакет без обновлений дольше этого считается устаревшим и не показывается.
constexpr uint32_t kStaleMs = 5 * 60 * 1000;

enum GraphKind : uint8_t { GraphTemp, GraphHeaterTemp, GraphHum, GraphWeight, kGraphCount };

// График за сессию: точка — байт, 0 соответствует lo, 255 — hi.
struct Graph {
  bool has = false;
  float lo = 0, hi = 0;
  uint8_t count = 0;
  uint8_t points[kGraphPoints] = {};
  float at(int i) const { return lo + (hi - lo) * points[i] / 255.0f; }
};

struct Item {
  bool valid = false;
  char cursor[48] = ""; // имя элемента в кольце; возвращается порталу в запросе
  char id[40] = "";     // устройство на портале
  uint8_t index = 0;    // номер элемента в кольце; 0 — начало нового круга
  char name[21] = "";
  char type[14] = "";
  char mode[18] = "";
  bool hasTemp = false, hasTarget = false, hasHum = false, hasHeaterTemp = false;
  bool hasPower = false, hasFan = false, hasVent = false;
  float temp = 0, target = 0, hum = 0, heaterTemp = 0, power = 0;
  bool fan = false, vent = false;
  uint8_t weightCount = 0;
  float weight[kMaxWeights] = {};
  int32_t elapsedS = -1;    // прошло с начала сессии на момент получения
  int32_t durationMin = -1; // заданная длительность
  uint32_t receivedMs = 0;
  uint8_t graphsExpected = 0, graphsReceived = 0;
  Graph graph[kGraphCount];
};

// Режимы, в которых устройство работает, а не ждёт.
bool isActive(const char *mode);

void begin(iDryer::Link &link);
// Запросы к порталу. Вызывать из loop().
void loop(uint32_t nowMs);
void lock();
void unlock();

// Обработчики действий display.item и display.graph.
void onItem(JsonObjectConst args);
void onGraph(JsonObjectConst args);

// Дальше — только между lock() и unlock().

// Пакет, который сейчас показывается. valid == false — показывать нечего.
const Item &current();
// Номер показываемого пакета: меняется при каждой смене элемента.
uint32_t generation();
// Портал прислал пакет без запроса (у устройства сменился режим): его нужно
// показать вне очереди, как только он будет готов.
bool urgent();
// Попросить следующий пакет заранее (на последнем экране текущего).
void wantNext();
// Перейти к следующему пакету, если он уже пришёл. false — следующего нет,
// экраны текущего показываются по второму кругу.
bool advance(uint32_t nowMs);

} // namespace feed
