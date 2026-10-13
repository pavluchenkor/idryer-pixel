// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Экраны из конструктора. Описание приходит с портала файлом layout.json
// (по трубе, вид груза «layout») и хранится в LittleFS. Панель в сборке экрана
// не участвует: она получает готовое описание и рисует по нему.
//
// Экран — сетка 4×3, в ячейках элементы. Элемент берёт значение из пакета
// ленты по имени поля. Формат:
//   {"v":1,"screens":[{"for":"DRYER","cells":[
//     {"x":0,"y":0,"w":2,"h":3,"k":"temp"},
//     {"x":2,"y":0,"w":2,"h":1,"k":"name"},
//     {"x":2,"y":1,"w":1,"h":1,"k":"value","f":"h","s":2,"l":false}, … ]}]}
// s — размер текста (value, time, elapsed), l — подпись над значением (value);
// без них размер и подпись подбираются по ячейке.
//
// Поле "for" говорит, кому экран: конкретному устройству (его id на портале),
// типу устройства ("DRYER") или любому ("*"). Для элемента ленты берутся
// экраны самого точного уровня, на котором они есть: устройство → тип → любое.
// Нет нигде — работают встроенные экраны.

#include <Arduino.h>

namespace layout {

constexpr int kMaxScreens = 16;
constexpr int kMaxCells = 12;

// Элемент ячейки.
enum class Kind : uint8_t {
  Name,     // имя устройства
  Mode,     // плашка режима
  Temp,     // плашка температуры: число, цель, полоса прогресса
  Value,    // значение поля; в ячейке высотой 2–3 строки — с подписью сверху
  Time,     // оставшееся время
  Elapsed,  // время с начала сессии
  Progress, // полоса прогресса
  Chart,    // график поля за сессию
};

// Поле пакета ленты.
enum class Field : uint8_t {
  None, Temp, Target, Hum, HeaterTemp, Power, Fan, Vent,
  Weight1, Weight2, Weight3, Weight4, WeightSum,
};

struct Cell {
  uint8_t x, y, w, h; // в ячейках сетки: x 0…3, y 0…2
  Kind kind;
  Field field;
  uint8_t size;  // размер текста: 1 — мелкий, 2 — средний, 3 — крупный; 0 — по ячейке
  int8_t label;  // подпись над значением: 1 — показывать, 0 — скрыть, -1 — по ячейке
};

struct Screen {
  char target[40]; // id устройства, тип устройства или "*" — любое
  uint8_t cellCount;
  Cell cells[kMaxCells];
};

// Прочитать описание из файла. Вызывать после монтирования LittleFS и после
// приёма нового файла. Нет файла или он негоден — экранов из конструктора нет.
void load();

// Экраны для элемента ленты: сколько и какой по счёту.
int count(const char *deviceId, const char *deviceType);
const Screen *screen(const char *deviceId, const char *deviceType, int index);

} // namespace layout
