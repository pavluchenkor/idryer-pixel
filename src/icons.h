// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Иконки из файлов (/ic/<номер>.ic): каталог портала и нарисованные
// пользователем. Файл — набор размеров одной иконки, одноцветные точки:
//
//   'I' 1 флаги r g b n  затем n раз: S  S × ceil(S/8) байт
//
// флаги: бит 0 — у иконки свой цвет (r g b, например фирменный цвет логотипа);
// S — сторона квадрата в точках (8, 16, 24, 32); строки сверху вниз, старший
// бит байта — левая точка. Файл читается один раз и держится в памяти, пока
// иконка нужна экранам (последние 12 — по числу ячеек экрана).

#include <Arduino.h>

namespace icons {

constexpr int kMaxSizes = 4;

struct Bitmap {
  const uint8_t *bits; // строки по stride байт
  uint8_t size;        // сторона квадрата
  uint8_t stride;
};

struct Set {
  bool hasColor;
  uint8_t r, g, b;
  uint8_t count;
  Bitmap sizes[kMaxSizes]; // по возрастанию
};

// Иконка по номеру файла; nullptr — файла нет (ещё не доставлен) или он негоден.
const Set *get(const char *id);

} // namespace icons
