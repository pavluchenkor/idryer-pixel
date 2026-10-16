// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// QR-код на страницу настройки: https://idryer.org/s (v2, 25x25 модулей,
// коррекция M). Тот же код, что у iDryer Touch (idryer-touch/src/qr_setup.c).
// Адрес в QR не меняется: /s — короткая ссылка с редиректом.
#pragma once

#include <stdint.h>

namespace qr {

constexpr int kSize = 25;

// Строка модулей: бит 24 — левый столбец, 1 — тёмный модуль.
constexpr uint32_t kSetupRows[kSize] = {
    0x1FDFC7F,
    0x1046C41,
    0x175895D,
    0x174695D,
    0x174E45D,
    0x1059D41,
    0x1FD557F,
    0x0004700,
    0x146E125,
    0x0B2D76B,
    0x07E475D,
    0x0EB2718,
    0x1AFCD61,
    0x071CAE3,
    0x1C463CD,
    0x0524A78,
    0x1AC3BF2,
    0x0011311,
    0x1FDDD51,
    0x1043710,
    0x1744FF1,
    0x174CE96,
    0x175A13B,
    0x104C970,
    0x1FDB949,
};

} // namespace qr
