// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Стендовая проба опроса принтеров Klipper по HTTP.
// Собирается только с -DPIXEL_PRINTER_PROBE=1.
namespace printer_probe {
void begin();
// Постоянные соединения пробы (Bambu). Вызывать из loop().
void loop();
}
