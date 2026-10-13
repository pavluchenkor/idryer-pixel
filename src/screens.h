// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Экраны одного элемента ленты. Все рисуются из одного пакета (feed::Item).
// Сетка 4×3 с зазором 1: столбцы 0 / 32 / 64 / 96 шириной 31 (последний 32),
// строки 0 / 11 / 22 высотой 10.
//
// Соглашение: имя устройства есть на каждом экране и всегда в одном месте —
// правый верхний угол, две ячейки первой строки.

#include <pixelkit.h>

#include "feed.h"

namespace screens {

// Порядок показа: текущее состояние → вес → графики за сессию → подробности.
enum class Page : uint8_t { Main, Weight, TempChart, HumChart, WeightChart, Details };
constexpr int kPageCount = 6;

// Есть ли в пакете данные для экрана. Экран без данных в показ не попадает.
bool available(Page page, const feed::Item &item);

void draw(pk::Canvas &canvas, Page page, const feed::Item &item, uint32_t nowMs);

} // namespace screens
