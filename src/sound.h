// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

#include <stdint.h>

// Звук: усилитель MAX98357A по I2S. Звуки — /snd/<имя>.wav в LittleFS
// (моно, 16 бит, PCM); файла нет — мотив тонами. Поток звука живёт, пока
// звучит; в паузах выводы I2S прижаты к нулю, иначе усилитель шумит.

namespace sound {

// Прижать выводы I2S к нулю. Вызывать первым делом в setup().
void begin();

// Когда не начинать звук: он просит 8 КБ памяти. Ждёт не дольше 3 с.
void holdWhile(bool (*busy)());

// Начать отложенный звук. Вызывать каждый кадр.
void tick();

// Проиграть /snd/<name>.wav. Из любого потока; новый запрос заменяет ждущий.
// Громкость 0 — не играет.
void play(const char *name);

// Нота мотива в момент nowMs: ступень 1…7, мс от её начала, длительность.
// false — мотив не звучит.
bool tuneNote(uint32_t nowMs, uint8_t &degree, uint32_t &sinceMs, uint16_t &ms);

} // namespace sound
