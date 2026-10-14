// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Экраны из конструктора. Экран собирается на портале; панель получает
// готовое описание вместе с пакетом ленты и рисует по нему. На панели экраны
// не хранятся: у каждого элемента ленты они свои и приходят с ним.
//
// Описание экрана — короткая строка «строки:ячейка;ячейка;…»:
//   3:0023T;2021N;2111Vh;3111I;2221M#ff3b30
// Ячейка: четыре цифры x y w h (в клетках сетки), буква элемента, затем по
// необходимости поле и свойства:
//   элемент  N имя · M режим · T плашка температуры · V значение · I осталось
//            времени · E прошло времени · P полоса прогресса · C график
//   поле     (у V и C) t воздух · T цель · h влажность · H нагреватель ·
//            p мощность · f вентилятор · v заслонка · 1…4 вес модуля · w вес
//   s1…s8    шрифт (нет — по ячейке): 1 Tiny · 2 Regular 5 · 3 Condensed 7 ·
//            4 Regular 7 · 5 Bold 7 · 6 Regular 9 · 7 Bold 10 · 8 Bold 10 ×2.
//            Не помещается в ячейку — берётся следующий меньший
//   l0 / l1  подпись над значением скрыть / показать (нет — по ячейке)
//   m1…m3    участник группы, чьё значение показывать (нет — первый)
//   a0…a2    выравнивание текста: влево, по центру, вправо (нет — по центру)
//   #rrggbb  цвет элемента. Градиент плашки строит библиотека: на цвет
//            накладывается маска яркости — сверху светлее, книзу темнее
//   d0…d9    глубина этой маски: 0 — ровная заливка (нет — как у встроенных)
//
// Сетка: 4 столбца (31 + 1 + 31 + 1 + 31 + 1 + 32); строк 2, 3 или 4.

#include <Arduino.h>

namespace layout {

constexpr int kMaxScreens = 5; // на один элемент ленты
constexpr int kMaxCells = 12;

enum class Kind : uint8_t { Name, Mode, Temp, Value, Time, Elapsed, Progress, Chart };

enum class Field : uint8_t {
  None, Temp, Target, Hum, HeaterTemp, Power, Fan, Vent,
  Weight1, Weight2, Weight3, Weight4, WeightSum,
};

struct Color { uint8_t r, g, b; };

struct Cell {
  uint8_t x, y, w, h; // в клетках сетки
  Kind kind;
  Field field;
  uint8_t size;   // шрифт из утверждённого набора, 1…8; 0 — по ячейке
  int8_t label;   // подпись: 1 — показывать, 0 — скрыть, -1 — по ячейке
  uint8_t member; // участник группы, с 0
  uint8_t align;  // выравнивание текста: 0 — влево, 1 — по центру, 2 — вправо
  uint8_t depth;  // глубина маски яркости 0…9
  bool hasColor;
  Color color;
};

struct Screen {
  uint8_t rows; // 2, 3 или 4
  uint8_t cellCount;
  Cell cells[kMaxCells];
};

// Разобрать строку описания. false — описание негодно, экран не показывается.
bool parse(const char *text, Screen &out);

// Клетки → пиксели панели.
struct Box { int x, y, w, h; };
Box boxOf(const Cell &cell, uint8_t rows);

} // namespace layout
