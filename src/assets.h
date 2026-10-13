// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Анимации панели: GIF-файлы в разделе LittleFS.
// Файлы присылает портал по трубе (idryer::PipeReceiver, вид груза «gif»),
// удаляет — действием display.asset.delete.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <iDryer.h>

namespace assets {

constexpr int kMaxFiles = 16;

// Смонтировать раздел и подключить приём файлов. Вызывать после link.begin().
void begin(iDryer::Link &link);
// Сторож зависшей передачи. Вызывать из loop().
void loop(uint32_t nowMs);

// Действие display.asset.delete: {name} — один файл, без имени — все.
void onDelete(JsonObjectConst args);

// Сколько анимаций на панели.
int count();
// Путь к следующей анимации по кругу; пустая строка — анимаций нет или
// сейчас идёт приём файла.
const char *nextPath();

} // namespace assets
