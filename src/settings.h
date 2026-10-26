// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Настройки панели — стандартное меню устройства iDryer.
// Описание меню — src/menu/menu.yaml, файлы src/menu/menu_* генерируются
// из него при сборке. Значения хранятся в NVS; портал и приложение получают
// меню целиком (config) и изменения (config/delta).

#include <iDryer.h>

namespace settings {

// То, что нужно отрисовке. Читается из потока отрисовки.
struct Display {
  bool on;                // индикация включена
  uint8_t brightnessPct;  // яркость по шкале 0…100 %, уже с учётом блока питания
  uint8_t menuPct;        // яркость в меню, до ограничения по блоку питания
  uint16_t psuWatts;      // мощность блока питания из меню
};

// Загрузить меню из NVS и подключить команды get_config / set к ядру.
// Вызывать до link.begin().
void begin(iDryer::Link &link);

// Отложенная публикация меню. Вызывать из loop().
void loop();

// Включить или выключить индикацию: значение сохраняется в меню, портал
// получает изменение. Используется действиями карточки.
void setDisplayOn(bool on);

// Яркость по шкале 0…100 %: так же сохраняется в меню, портал получает
// изменение. Используется настройкой яркости на карточке.
void setBrightness(uint8_t pct);

// Громкость 0…100 %: сохраняется в меню, портал получает изменение.
void setVolume(uint8_t pct);

// Обработка invoke device.getConfig. Возвращает true, если действие принято.
bool handleInvoke(const char *action);

Display display();
// Время показа одного экрана, мс.
uint32_t pageMs();
// Меняется при каждом изменении настроек экрана: по нему отрисовка узнаёт,
// что яркость нужно применить заново.
uint32_t displayRevision();

// Громкость звука, % полной шкалы: громкость меню 0…100 % в пределах
// «предела громкости». Читается из потока звука.
uint8_t soundGainPct();

} // namespace settings
