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
#include "layout.h"

namespace screens {

// Экраны элемента нумеруются с нуля. Если для типа устройства есть экраны из
// конструктора (layout.h), показываются они; иначе встроенные, в порядке:
// текущее состояние → вес → графики за сессию → подробности.

// Следующий экран после from, для которого в пакете есть данные; -1 — экраны
// кончились. Чтобы получить первый, передать from = -1.
int nextPage(const feed::Item &item, int from);

void draw(pk::Canvas &canvas, int page, const feed::Item &item, uint32_t nowMs);

// Системный фон экрана математикой (backdrop.h). Рисовать первым. false — фона нет.
bool drawBackdrop(pk::Canvas &canvas, const feed::Item &item, int page, uint32_t nowMs);

// Эффект поверх экрана из конструктора (блик или кольцо). Рисовать после draw().
void drawEffect(pk::Canvas &canvas, const feed::Item &item, int page, uint32_t nowMs);

// Анимация экрана: имя файла и где её рисовать (весь экран или ячейка);
// пустая строка — анимации нет.
const char *animationOf(const feed::Item &item, int page, layout::Box &box);

// Звук экрана при его появлении: имя файла в /snd; пустая строка — без звука.
const char *soundOf(const feed::Item &item, int page);

} // namespace screens
