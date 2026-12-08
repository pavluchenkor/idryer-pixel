// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Плата и панель iDryer Pixel: выводы HUB75, запуск матрицы, яркость и гамма.
// Плата выбирается флагом сборки: PIXEL_BOARD_HD_WF2 или PIXEL_BOARD_DEVKITC.

#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <math.h>

// ── Геометрия ────────────────────────────────────────────────────────────────

// Панели 64×32 соединены цепочкой по горизонтали.
#ifndef PIXEL_PANEL_CHAIN
#define PIXEL_PANEL_CHAIN 2
#endif

constexpr int kPanelWidth = 64;
constexpr int kPanelHeight = 32;
constexpr int kPanelCount = PIXEL_PANEL_CHAIN;

// ── Выводы ───────────────────────────────────────────────────────────────────

#if defined(PIXEL_BOARD_HD_WF2)

// Huidu HD-WF2, разъём 75EX1. Сигналы идут через буфер уровней платы.
// Разъём 75EX2 не используется: работать может только один из двух.
#define PIXEL_BOARD_NAME "HD-WF2"
#define PIXEL_R1_PIN 2
#define PIXEL_G1_PIN 6
#define PIXEL_B1_PIN 10
#define PIXEL_R2_PIN 3
#define PIXEL_G2_PIN 7
#define PIXEL_B2_PIN 11
#define PIXEL_A_PIN 39
#define PIXEL_B_PIN 38
#define PIXEL_C_PIN 37
#define PIXEL_D_PIN 36
#define PIXEL_E_PIN 21
#define PIXEL_LAT_PIN 33
#define PIXEL_OE_PIN 35
#define PIXEL_CLK_PIN 34
#define PIXEL_BUTTON_PIN 17 // кнопка S1 на плате; прошивка пока не использует
#define PIXEL_RUN_LED_PIN 40
// Усилитель MAX98357A на разъёме 75EX2 (контакты 1–3). На оборудовании не
// проверено: включён ли буфер 75EX2 постоянно, не подтверждено.
#define PIXEL_I2S_BCLK_PIN 4
#define PIXEL_I2S_LRC_PIN 8
#define PIXEL_I2S_DIN_PIN 12
#ifndef PIXEL_PANEL_CLOCK
#define PIXEL_PANEL_CLOCK HZ_20M
#endif

#elif defined(PIXEL_BOARD_DEVKITC)

// ESP32-S3-DevKitC-1, панель подключена проводами напрямую, без буфера
// уровней. Все выводы — подряд на гребёнке J1.
#define PIXEL_BOARD_NAME "S3-DevKitC"
#define PIXEL_R1_PIN 4
#define PIXEL_G1_PIN 5
#define PIXEL_B1_PIN 6
#define PIXEL_R2_PIN 7
#define PIXEL_G2_PIN 15
#define PIXEL_B2_PIN 16
#define PIXEL_A_PIN 17
#define PIXEL_B_PIN 18
#define PIXEL_C_PIN 8
#define PIXEL_D_PIN 9
#define PIXEL_E_PIN -1
#define PIXEL_LAT_PIN 10
#define PIXEL_OE_PIN 11
#define PIXEL_CLK_PIN 12
// Усилитель MAX98357A, проводами.
#define PIXEL_I2S_BCLK_PIN 13
#define PIXEL_I2S_LRC_PIN 14
#define PIXEL_I2S_DIN_PIN 21
// Рабочая частота — 20 МГц, при аккуратной короткой проводке. На плохих проводах
// 20 МГц срывает картинку: тогда HZ_16M, но библиотека матрицы огрубляет на ней
// один младший бит цвета. Значение задаёт platformio.ini.
#ifndef PIXEL_PANEL_CLOCK
#define PIXEL_PANEL_CLOCK HZ_20M
#endif

#else
#error "Не выбрана плата: задайте -DPIXEL_BOARD_HD_WF2=1 или -DPIXEL_BOARD_DEVKITC=1"
#endif

// ── Матрица ──────────────────────────────────────────────────────────────────

inline MatrixPanel_I2S_DMA *panelCreate() {
  HUB75_I2S_CFG::i2s_pins pins = {
      PIXEL_R1_PIN, PIXEL_G1_PIN,  PIXEL_B1_PIN, PIXEL_R2_PIN, PIXEL_G2_PIN,
      PIXEL_B2_PIN, PIXEL_A_PIN,   PIXEL_B_PIN,  PIXEL_C_PIN,  PIXEL_D_PIN,
      PIXEL_E_PIN,  PIXEL_LAT_PIN, PIXEL_OE_PIN, PIXEL_CLK_PIN};

  HUB75_I2S_CFG config(kPanelWidth, kPanelHeight, kPanelCount, pins);
  config.i2sspeed = HUB75_I2S_CFG::PIXEL_PANEL_CLOCK;
  config.latch_blanking = 4;
  config.clkphase = false;

  MatrixPanel_I2S_DMA *display = new MatrixPanel_I2S_DMA(config);
  display->begin();
#ifdef PIXEL_PANEL_DRIVE
  // ОПЫТ Сила выходного каскада выводов ESP32 (0…3, слабее →
  // сильнее; без флага — ступень SDK по умолчанию). Идея: слабее каскад — мягче
  // фронты — меньше помех Wi-Fi от шины панели. Результат не подтвержден.
  for (int pin : {PIXEL_R1_PIN, PIXEL_G1_PIN, PIXEL_B1_PIN, PIXEL_R2_PIN, PIXEL_G2_PIN, PIXEL_B2_PIN, PIXEL_A_PIN,
                  PIXEL_B_PIN, PIXEL_C_PIN, PIXEL_D_PIN, PIXEL_LAT_PIN, PIXEL_OE_PIN, PIXEL_CLK_PIN})
    if (pin >= 0) gpio_set_drive_capability((gpio_num_t)pin, (gpio_drive_cap_t)PIXEL_PANEL_DRIVE);
#endif
  display->clearScreen();
  return display;
}

// ── Яркость ──────────────────────────────────────────────────────────────────

// Рабочий диапазон яркости панели в процентах от физического максимума.
// Шкала 0…100 % растягивается на этот диапазон.
#ifndef PIXEL_BRIGHTNESS_MIN_PCT
#define PIXEL_BRIGHTNESS_MIN_PCT 0
#endif
#ifndef PIXEL_BRIGHTNESS_MAX_PCT
#define PIXEL_BRIGHTNESS_MAX_PCT 100
#endif

// Значение для setBrightness8() по проценту шкалы.
inline uint8_t panelBrightnessRaw(uint8_t scalePercent) {
  if (scalePercent > 100) scalePercent = 100;
  const uint32_t panelPercentX100 =
      PIXEL_BRIGHTNESS_MIN_PCT * 100UL +
      (uint32_t)(PIXEL_BRIGHTNESS_MAX_PCT - PIXEL_BRIGHTNESS_MIN_PCT) * scalePercent;
  return (uint8_t)(panelPercentX100 * 255UL / 10000UL);
}

inline void panelSetBrightnessPercent(MatrixPanel_I2S_DMA *display, uint8_t scalePercent) {
  display->setBrightness8(panelBrightnessRaw(scalePercent));
}

// ── Гамма, зависящая от яркости ──────────────────────────────────────────────

// На низкой яркости кривая положе, и тёмные оттенки не проваливаются в чёрное.
// Требует сборки с -DNO_CIE1931: встроенная таблица библиотеки матрицы
// отключается, значения из этой таблицы уходят в панель без повторного
// преобразования.
#ifndef PIXEL_GAMMA_LOW
#define PIXEL_GAMMA_LOW 2.5f // показатель при 0 % шкалы яркости
#endif
#ifndef PIXEL_GAMMA_HIGH
#define PIXEL_GAMMA_HIGH 2.8f // показатель при 100 % шкалы яркости
#endif
#ifndef PIXEL_COLOR_DEPTH_BITS
#define PIXEL_COLOR_DEPTH_BITS 8
#endif

struct PanelGamma {
  uint8_t lut[256];
  float gamma;

  // Таблица: вход 0…255 → уровень панели, приведённый обратно к 0…255.
  // Округление вверх: любой ненулевой вход даёт хотя бы первый уровень,
  // иначе сглаженные края и тёмные тона пропадают.
  void generate(float gammaValue) {
    gamma = gammaValue;
    const int maxLevel = (1 << PIXEL_COLOR_DEPTH_BITS) - 1;
    lut[0] = 0;
    for (int i = 1; i < 256; ++i) {
      int level = (int)ceilf(powf(i / 255.0f, gammaValue) * maxLevel);
      if (level > maxLevel) level = maxLevel;
      lut[i] = (uint8_t)((level * 255 + maxLevel / 2) / maxLevel);
    }
  }

  void generateForBrightness(uint8_t scalePercent) {
    if (scalePercent > 100) scalePercent = 100;
    generate(PIXEL_GAMMA_LOW + (PIXEL_GAMMA_HIGH - PIXEL_GAMMA_LOW) * scalePercent / 100.0f);
  }
};
