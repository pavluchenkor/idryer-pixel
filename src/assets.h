// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Анимации панели: GIF-файлы в разделе LittleFS — фоны экранов.
// Файлы присылает портал по трубе (idryer::PipeReceiver, вид груза «gif»),
// только те, что нужны ленте; лишние удаляет действием display.asset.delete.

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
// Файлы на панели — номера (имя без «.gif») через запятую: «3,7,1z». Панель
// шлёт список в запросе ленты; портал досылает недостающее и убирает лишнее.
const char *list();
// Путь к анимации по номеру файла; пустая строка — файла нет или он сейчас
// принимается.
const char *pathOf(const char *id);

} // namespace assets
