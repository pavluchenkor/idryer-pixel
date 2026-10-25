// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

#include <iDryer.h>

// Стенд: заполнить список HTTP-принтеров без портала.
// Собирается только с -DPIXEL_PRINTERS_SEED=1.
namespace printers_seed {
void apply(iDryer::Link &link);
// Сводка состояния принтеров в журнал раз в 30 с.
void loop(iDryer::Link &link);
}
