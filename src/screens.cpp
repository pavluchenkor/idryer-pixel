// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "screens.h"

#include <pixelkit_chart.h>

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyRegular7.h>
#include <BusySuperscript7.h>
#include <BusyTiny.h>

namespace screens {
namespace {
using pk::Rgb;

constexpr uint32_t kModeFadeMs = 800;

constexpr Rgb kWhite = {255, 255, 255};
constexpr Rgb kDim = {190, 190, 190};
constexpr Rgb kGrey = {120, 120, 126};
constexpr Rgb kOff = {70, 70, 74};
constexpr Rgb kBlue = {100, 210, 255};
constexpr Rgb kOrange = {255, 159, 10};
constexpr Rgb kHotTop = {255, 159, 10}, kHotBottom = {163, 38, 0};
constexpr Rgb kIdleTop = {58, 74, 102}, kIdleBottom = {20, 26, 38};
constexpr Rgb kFaultTop = {255, 69, 58}, kFaultBottom = {130, 16, 10};

constexpr int kColX[4] = {0, 32, 64, 96};
constexpr int kRowY[3] = {0, 11, 22};

// То, что экранам нужно знать о камере, в готовом для показа виде.
struct View {
  const feed::Row &row;
  bool active, fault;
  float modeK;    // 1 — работает, 0 — ждёт; плавный переход при смене режима
  float progress; // 0…1; меньше нуля — длительность не задана
  int32_t elapsedS, remainMin; // меньше нуля — неизвестно
};

View makeView(const feed::Row &row, uint32_t now) {
  View v{row};
  v.active = feed::isActive(row.mode);
  v.fault = strcmp(row.mode, "FAULT") == 0;
  const float fade = min(1.0f, (float)(now - row.modeSinceMs) / kModeFadeMs);
  v.modeK = v.active ? fade : 1 - fade;
  // Между обновлениями ленты время сессии досчитывается на панели.
  v.elapsedS = row.elapsedS < 0 ? -1
             : row.elapsedS + (v.active ? (int32_t)((now - row.updatedMs) / 1000) : 0);
  v.progress = -1;
  v.remainMin = -1;
  if (v.active && v.elapsedS >= 0 && row.durationMin > 0) {
    const int32_t totalS = row.durationMin * 60;
    v.progress = min(1.0f, (float)v.elapsedS / totalS);
    v.remainMin = max((int32_t)0, (totalS - v.elapsedS + 59) / 60);
  }
  return v;
}

void textIn(pk::Canvas &c, const GFXfont *font, int x, int y, int w, int h, const char *str,
            Rgb color, pk::Align align = pk::Align::Center) {
  const pk::TextBounds b = pk::measureText(font, str);
  const int top = y + (h - b.height) / 2;
  const int left = align == pk::Align::Center ? x + (w - b.width) / 2
                 : align == pk::Align::Right ? x + w - b.width : x;
  pk::drawText(c, font, left, top, str, color);
}

// Короткое название режима: в ячейку должно входить целиком.
const char *modeLabel(const char *mode) {
  if (strcmp(mode, "LIGHT_ANIMATION") == 0) return "LIGHT";
  if (strcmp(mode, "UNKNOWN") == 0 || !*mode) return "--";
  return mode;
}

void nameCell(pk::Canvas &c, const View &v, uint32_t now) {
  pk::drawTextBox(c, &BusyRegular7, 66, 1, 61, v.row.name, kDim, pk::Align::Right, now);
}

// Плашка температуры: крупное число, единица, цель; в работе — перелив и
// полоса прогресса по нижней кромке.
void tempPlate(pk::Canvas &c, const View &v, int x, int y, int w, int h, uint32_t now) {
  pk::PlateStyle plate;
  plate.radius = 5;
  plate.fill = v.fault ? pk::Paint::gradient(kFaultTop, kFaultBottom, pk::Dir::Vertical)
                       : pk::Paint::gradient(pk::mix(kIdleTop, kHotTop, v.modeK * 255),
                                             pk::mix(kIdleBottom, kHotBottom, v.modeK * 255),
                                             pk::Dir::Vertical);
  plate.bevel = 40;
  pk::drawPlate(c, x, y, w, h, plate);
  if (v.modeK > 0.5f) {
    pk::Shine shine;
    shine.pauseMs = 2600;
    pk::drawShine(c, x, y, w, h, plate.radius, shine, now);
  }

  const bool strip = v.progress >= 0;
  char num[8];
  if (v.row.hasTemp) snprintf(num, sizeof(num), "%d", (int)lroundf(v.row.temp));
  else strlcpy(num, "--", sizeof(num));
  const pk::TextBounds b = pk::measureText(&BusyBold10, num, 2);
  const int side = 13; // место под единицу и цель справа от числа
  const int left = x + (w - (b.width + side)) / 2;
  const int top = y + (h - (strip ? 4 : 0) - b.height) / 2;
  pk::drawText(c, &BusyBold10, left, top, num, kWhite, 255, 90, 2);
  pk::drawText(c, &BusySuperscript7, left + b.width + 1, top, "C", kWhite, 170);
  if (v.active && v.row.hasTarget) {
    char target[8];
    snprintf(target, sizeof(target), "%d", (int)lroundf(v.row.target));
    pk::drawText(c, &BusyRegular7, left + b.width + 1, top + b.height - 7, target, kWhite, 170);
  }

  if (strip) {
    const int alpha = v.modeK * 255;
    const int sw = w - 6;
    for (int px = 0; px < sw; ++px)
      for (int py = 0; py < 2; ++py) {
        const bool filled = px < sw * v.progress;
        c.blend(x + 3 + px, y + h - 4 + py, filled ? kWhite : pk::kBlack,
                (filled ? 230 : 90) * alpha / 255);
      }
  }
}

void statusPlate(pk::Canvas &c, const View &v, int x, int y, int w) {
  pk::PlateStyle plate;
  plate.radius = 3;
  plate.fill = v.fault ? pk::Paint::gradient(kFaultTop, kFaultBottom, pk::Dir::Vertical)
                       : pk::Paint::gradient(pk::mix({72, 72, 74}, kHotTop, v.modeK * 255),
                                             pk::mix({44, 44, 46}, kHotBottom, v.modeK * 255),
                                             pk::Dir::Vertical);
  pk::drawPlate(c, x, y, w, 10, plate);
  textIn(c, &BusyBold7, x, y, w, 10, modeLabel(v.row.mode), v.active || v.fault ? kWhite : kDim);
}

void timeText(pk::Canvas &c, const View &v, int x, int y, int w) {
  char str[8];
  if (v.remainMin >= 0) snprintf(str, sizeof(str), "%d:%02d", (int)(v.remainMin / 60), (int)(v.remainMin % 60));
  else strlcpy(str, "--:--", sizeof(str));
  textIn(c, &BusyBold7, x, y, w, 10, str, v.remainMin >= 0 ? kWhite : kOff);
}

void humText(pk::Canvas &c, const View &v, int x, int y, int w) {
  char str[8];
  if (v.row.hasHum) snprintf(str, sizeof(str), "%d%%", (int)lroundf(v.row.hum));
  else strlcpy(str, "--", sizeof(str));
  textIn(c, &BusyBold7, x, y, w, 10, str, v.row.hasHum ? kBlue : kOff);
}

// Главное: температура во всю высоту, справа имя, влажность, время, режим.
void screenMain(pk::Canvas &c, const View &v, uint32_t now) {
  tempPlate(c, v, 0, 0, 63, 32, now);
  nameCell(c, v, now);
  humText(c, v, kColX[2], kRowY[1], 31);
  timeText(c, v, kColX[3], kRowY[1], 32);
  statusPlate(c, v, 64, kRowY[2], 64);
}

// График за сессию. Первая строка: что показано и имя устройства. Ниже слева
// текущее значение и длительность сессии, справа кривая.
void chartScreen(pk::Canvas &c, const View &v, const char *label, const char *value, Rgb color,
                 const pk::Series &series, float minSpan, uint32_t now) {
  textIn(c, &BusyRegular7, 2, kRowY[0], 60, 10, label, color, pk::Align::Left);
  nameCell(c, v, now);
  textIn(c, &BusyBold10, 0, 11, 31, 13, value, kWhite);
  char str[12];
  if (v.elapsedS >= 0)
    snprintf(str, sizeof(str), "%ld:%02ld", (long)(v.elapsedS / 3600), (long)(v.elapsedS / 60 % 60));
  else strlcpy(str, "--:--", sizeof(str));
  textIn(c, &BusyTiny, 0, 25, 31, 7, str, kGrey);

  pk::ChartStyle style;
  style.color = color;
  style.minSpan = minSpan;
  pk::drawChart(c, 33, 11, 95, 21, series, style, now);
}
} // namespace

bool available(Page page, const feed::Row &row) {
  switch (page) {
  case Page::TempChart: return row.tempSeries.count() >= 2;
  case Page::HumChart: return row.humSeries.count() >= 2;
  default: return true;
  }
}

void draw(pk::Canvas &canvas, Page page, const feed::Row &row, uint32_t nowMs) {
  const View v = makeView(row, nowMs);
  char value[8];
  switch (page) {
  case Page::TempChart:
    snprintf(value, sizeof(value), "%dC", (int)lroundf(row.temp));
    chartScreen(canvas, v, "TEMP", value, kOrange, row.tempSeries, 5, nowMs);
    break;
  case Page::HumChart:
    snprintf(value, sizeof(value), "%d%%", (int)lroundf(row.hum));
    chartScreen(canvas, v, "HUMIDITY", value, kBlue, row.humSeries, 4, nowMs);
    break;
  default:
    screenMain(canvas, v, nowMs);
  }
}

} // namespace screens
