// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Подтверждение прошивки после обновления по воздуху. До подтверждения любая
// перезагрузка возвращает прежнюю прошивку, поэтому подтверждает её не запуск,
// а работа: связь с порталом. Недоступная сеть или портал — не вина прошивки,
// из-за них отката нет.

#include <iDryer.h>
#include <stdint.h>

namespace boot_confirm {

// Вызывать из setup(): ждёт ли прошивка подтверждения.
void begin();
// Из loop(). Подтверждает прошивку или перезагружает панель для отката.
void loop(uint32_t nowMs, iDryer::Link &link);
// Из потока отрисовки: кадр показан.
void frameShown();
// Прошивка ещё не подтверждена.
bool pending();

} // namespace boot_confirm
