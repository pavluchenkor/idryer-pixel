// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Файлы панели в разделе LittleFS: анимации (/gif, *.gif) — фоны и ячейки
// экранов, и иконки (/ic, *.ic) — из каталога портала и нарисованные
// пользователем. Файлы присылает портал по трубе (idryer::PipeReceiver, вид
// груза «gif» или «icon»), только те, что нужны ленте; лишние удаляет
// действием display.asset.delete. Имена файлов — номера от портала.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <iDryer.h>

namespace assets {

constexpr int kMaxFiles = 16; // анимаций
constexpr int kMaxIcons = 64;

// Смонтировать раздел и подключить приём файлов. Вызывать после link.begin().
void begin(iDryer::Link &link);
// Сторож зависшей передачи. Вызывать из loop().
void loop(uint32_t nowMs);

// Действие display.asset.delete: {name} — один файл (вид — по расширению),
// без имени — все.
void onDelete(JsonObjectConst args);

// Сколько анимаций на панели.
int count();
// Анимации на панели — номера (имя без «.gif») через запятую: «3,7,1z». Панель
// шлёт список в запросе ленты; портал досылает недостающее и убирает лишнее.
const char *list();
// Путь к анимации по номеру файла; пустая строка — файла нет или он сейчас
// принимается.
const char *pathOf(const char *id);

// То же для иконок (имя без «.ic»).
const char *iconList();
const char *iconPath(const char *id);

} // namespace assets
