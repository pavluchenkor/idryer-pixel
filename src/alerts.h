// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Звуки событий устройств по пакетам ленты: error — новая ошибка устройства
// (повтор той же ошибки на следующих кругах ленты не звучит), info — пакет вне
// очереди без ошибки (у устройства сменился режим; у принтера — только
// окончание печати).

#include "feed.h"

namespace alerts {

// Новый элемент на экране. Из потока отрисовки, под замком ленты.
void onItemShown(const feed::Item &item, uint32_t generation);

} // namespace alerts
