// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "screens.h"

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyRegular7.h>
#include <BusySuperscript7.h>
#include <BusyTiny.h>

namespace screens {
namespace {
using pk::Rgb;

constexpr Rgb kWhite = {255, 255, 255};
constexpr Rgb kDim = {190, 190, 190};
constexpr Rgb kGrey = {120, 120, 126};
constexpr Rgb kOff = {70, 70, 74};
constexpr Rgb kBlue = {100, 210, 255};
constexpr Rgb kOrange = {255, 159, 10};
constexpr Rgb kRed = {255, 69, 58};
constexpr Rgb kGreen = {48, 209, 88};
constexpr Rgb kHotTop = {255, 159, 10}, kHotBottom = {163, 38, 0};
constexpr Rgb kIdleTop = {58, 74, 102}, kIdleBottom = {20, 26, 38};
constexpr Rgb kFaultTop = {255, 69, 58}, kFaultBottom = {130, 16, 10};

constexpr int kColX[4] = {0, 32, 64, 96};
constexpr int kRowY[3] = {0, 11, 22};

// То, что экранам нужно знать о камере, в готовом для показа виде.
struct View {
  const feed::Item &item;
  bool active, fault;
  float progress;              // 0…1; меньше нуля — длительность не задана
  int32_t elapsedS, remainMin; // меньше нуля — неизвестно
};

View makeView(const feed::Item &item, uint32_t now) {
  View v{item};
  v.active = feed::isActive(item.mode);
  v.fault = strcmp(item.mode, "FAULT") == 0;
  // Между пакетами время сессии досчитывается на панели.
  v.elapsedS = item.elapsedS < 0 ? -1
             : item.elapsedS + (v.active ? (int32_t)((now - item.receivedMs) / 1000) : 0);
  v.progress = -1;
  v.remainMin = -1;
  if (v.active && v.elapsedS >= 0 && item.durationMin > 0) {
    const int32_t totalS = item.durationMin * 60;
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
  pk::drawTextBox(c, &BusyRegular7, 66, 1, 61, v.item.name, kDim, pk::Align::Right, now);
}

pk::Paint modePaint(const View &v, Rgb idleTop, Rgb idleBottom) {
  if (v.fault) return pk::Paint::gradient(kFaultTop, kFaultBottom, pk::Dir::Vertical);
  return v.active ? pk::Paint::gradient(kHotTop, kHotBottom, pk::Dir::Vertical)
                  : pk::Paint::gradient(idleTop, idleBottom, pk::Dir::Vertical);
}

// Плашка температуры: крупное число, единица, цель; в работе — перелив и
// полоса прогресса по нижней кромке.
void tempPlate(pk::Canvas &c, const View &v, int x, int y, int w, int h, uint32_t now) {
  pk::PlateStyle plate;
  plate.radius = 5;
  plate.fill = modePaint(v, kIdleTop, kIdleBottom);
  plate.bevel = 40;
  pk::drawPlate(c, x, y, w, h, plate);
  if (v.active) {
    pk::Shine shine;
    shine.pauseMs = 2600;
    pk::drawShine(c, x, y, w, h, plate.radius, shine, now);
  }

  const bool strip = v.progress >= 0;
  char num[8];
  if (v.item.hasTemp) snprintf(num, sizeof(num), "%d", (int)lroundf(v.item.temp));
  else strlcpy(num, "--", sizeof(num));
  const pk::TextBounds b = pk::measureText(&BusyBold10, num, 2);
  const int side = 13; // место под единицу и цель справа от числа
  const int left = x + (w - (b.width + side)) / 2;
  const int top = y + (h - (strip ? 4 : 0) - b.height) / 2;
  pk::drawText(c, &BusyBold10, left, top, num, kWhite, 255, 90, 2);
  pk::drawText(c, &BusySuperscript7, left + b.width + 1, top, "C", kWhite, 170);
  if (v.active && v.item.hasTarget) {
    char target[8];
    snprintf(target, sizeof(target), "%d", (int)lroundf(v.item.target));
    pk::drawText(c, &BusyRegular7, left + b.width + 1, top + b.height - 7, target, kWhite, 170);
  }

  if (strip) {
    const int sw = w - 6;
    for (int px = 0; px < sw; ++px)
      for (int py = 0; py < 2; ++py) {
        const bool filled = px < sw * v.progress;
        c.blend(x + 3 + px, y + h - 4 + py, filled ? kWhite : pk::kBlack, filled ? 230 : 90);
      }
  }
}

void statusPlate(pk::Canvas &c, const View &v, int x, int y, int w) {
  pk::PlateStyle plate;
  plate.radius = 3;
  plate.fill = modePaint(v, {72, 72, 74}, {44, 44, 46});
  pk::drawPlate(c, x, y, w, 10, plate);
  textIn(c, &BusyBold7, x, y, w, 10, modeLabel(v.item.mode), v.active || v.fault ? kWhite : kDim);
}

void timeText(pk::Canvas &c, const View &v, int x, int y, int w) {
  char str[8];
  if (v.remainMin >= 0) snprintf(str, sizeof(str), "%d:%02d", (int)(v.remainMin / 60), (int)(v.remainMin % 60));
  else strlcpy(str, "--:--", sizeof(str));
  textIn(c, &BusyBold7, x, y, w, 10, str, v.remainMin >= 0 ? kWhite : kOff);
}

void humText(pk::Canvas &c, const View &v, int x, int y, int w) {
  char str[8];
  if (v.item.hasHum) snprintf(str, sizeof(str), "%d%%", (int)lroundf(v.item.hum));
  else strlcpy(str, "--", sizeof(str));
  textIn(c, &BusyBold7, x, y, w, 10, str, v.item.hasHum ? kBlue : kOff);
}

// Значение с мелкой подписью сверху (ячейка высотой в две строки).
void labelled(pk::Canvas &c, int col, const char *label, const char *value, Rgb color) {
  const int x = kColX[col], w = col == 3 ? 32 : 31, y = kRowY[1];
  textIn(c, &BusyTiny, x, y, w, 7, label, kGrey);
  textIn(c, &BusyBold10, x, y + 8, w, 13, value, color);
}

// Главное: температура во всю высоту, справа имя, влажность, время, режим.
void screenMain(pk::Canvas &c, const View &v, uint32_t now) {
  tempPlate(c, v, 0, 0, 63, 32, now);
  nameCell(c, v, now);
  humText(c, v, kColX[2], kRowY[1], 31);
  timeText(c, v, kColX[3], kRowY[1], 32);
  statusPlate(c, v, 64, kRowY[2], 64);
}

// Вес: по плашке на модуль весов.
void screenWeight(pk::Canvas &c, const View &v, uint32_t now) {
  textIn(c, &BusyRegular7, 2, kRowY[0], 60, 10, "WEIGHT", kWhite, pk::Align::Left);
  nameCell(c, v, now);
  const int count = v.item.weightCount;
  const uint8_t scale = count <= 2 ? 2 : 1;
  for (int i = 0; i < count; ++i) {
    const int x = i * 128 / count;
    const int w = (i + 1) * 128 / count - x - (i + 1 < count ? 1 : 0);
    pk::PlateStyle plate;
    plate.radius = 4;
    plate.fill = pk::Paint::fromBase({0, 150, 70});
    plate.bevel = 40;
    pk::drawPlate(c, x, 11, w, 21, plate);
    char num[8];
    snprintf(num, sizeof(num), "%d", (int)lroundf(v.item.weight[i]));
    const pk::TextBounds b = pk::measureText(&BusyRegular7, num, scale);
    const int side = 7; // место под единицу справа от числа
    const int left = x + (w - (b.width + side)) / 2 + 1;
    const int top = 11 + (21 - b.height) / 2;
    pk::drawText(c, &BusyRegular7, left, top, num, kWhite, 255, 90, scale);
    pk::drawText(c, &BusySuperscript7, left + b.width + 1, top, "G", kWhite, 170);
  }
}

// Кривая графика в общей шкале lo…hi. fill — заливка под линией.
void drawCurve(pk::Canvas &c, int x, int y, int w, int h, const feed::Graph &g, float lo, float hi,
               Rgb color, bool fill, uint32_t now) {
  const int n = g.count;
  if (n < 2) return;
  int prevY = -1;
  for (int px = 0; px < w; ++px) {
    // Значение в столбце: линейно между двумя соседними точками.
    const float pos = (float)px * (n - 1) / (w - 1);
    const int i = (int)pos;
    const float frac = pos - i;
    const float value = i + 1 < n ? g.at(i) * (1 - frac) + g.at(i + 1) * frac : g.at(n - 1);
    const int py = y + (h - 1) - (int)lroundf((value - lo) / (hi - lo) * (h - 1));

    if (fill) {
      for (int fy = py + 1; fy < y + h; ++fy) c.blend(x + px, fy, color, 80 - 65 * (fy - py) / h);
    }
    // На ровном участке линия — одна точка; отрезок нужен только при скачке
    // больше чем на пиксель, чтобы кривая не рвалась.
    const int from = (prevY < 0 || prevY == py) ? py : (prevY < py ? prevY + 1 : prevY - 1);
    const int top = from < py ? from : py, bottom = from < py ? py : from;
    for (int ly = top; ly <= bottom; ++ly) c.blend(x + px, ly, pk::lighten(color, 60), 255);
    prevY = py;
  }
  // Точка «сейчас»: мягко пульсирует.
  const int alpha = pk::pulse(now, 1200, 150);
  for (int dy = -1; dy <= 1; ++dy)
    for (int dx = -1; dx <= 1; ++dx)
      c.add(x + w - 1 + dx, prevY + dy, kWhite, (dx == 0 && dy == 0) ? 255 : alpha / 3);
}

// График за сессию. Первая строка: что показано и имя устройства. Ниже слева
// текущее значение и длительность сессии, справа кривая. second — вторая
// линия в той же шкале, без заливки.
void chartScreen(pk::Canvas &c, const View &v, const char *label, const char *value, Rgb color,
                 const feed::Graph &graph, float minSpan, uint32_t now,
                 const feed::Graph *second = nullptr, Rgb secondColor = {}) {
  textIn(c, &BusyRegular7, 2, kRowY[0], 60, 10, label, color, pk::Align::Left);
  nameCell(c, v, now);
  textIn(c, &BusyBold10, 0, 11, 31, 13, value, kWhite);
  char str[12];
  if (v.elapsedS >= 0)
    snprintf(str, sizeof(str), "%ld:%02ld", (long)(v.elapsedS / 3600), (long)(v.elapsedS / 60 % 60));
  else strlcpy(str, "--:--", sizeof(str));
  textIn(c, &BusyTiny, 0, 25, 31, 7, str, kGrey);

  float lo = graph.lo, hi = graph.hi;
  if (second) {
    lo = min(lo, second->lo);
    hi = max(hi, second->hi);
  }
  // Наименьший размах шкалы: шум не растягивается на всю высоту.
  if (hi - lo < minSpan) {
    const float mid = (hi + lo) / 2;
    lo = mid - minSpan / 2;
    hi = mid + minSpan / 2;
  }
  if (second) drawCurve(c, 33, 11, 95, 21, *second, lo, hi, secondColor, false, now);
  drawCurve(c, 33, 11, 95, 21, graph, lo, hi, color, true, now);
}

// Подробности: четыре значения с подписями.
void screenDetails(pk::Canvas &c, const View &v, uint32_t now) {
  const feed::Item &it = v.item;
  char str[8];
  statusPlate(c, v, 0, kRowY[0], 63);
  nameCell(c, v, now);
  if (it.hasPower) snprintf(str, sizeof(str), "%d%%", (int)lroundf(it.power));
  else strlcpy(str, "--", sizeof(str));
  labelled(c, 0, "HEAT", str, it.hasPower && it.power > 0 ? kOrange : kOff);
  labelled(c, 1, "FAN", !it.hasFan ? "--" : it.fan ? "ON" : "OFF", it.hasFan && it.fan ? kGreen : kOff);
  labelled(c, 2, "VENT", !it.hasVent ? "--" : it.vent ? "OPEN" : "SHUT", it.hasVent && it.vent ? kGreen : kOff);
  if (it.hasHeaterTemp) snprintf(str, sizeof(str), "%dC", (int)lroundf(it.heaterTemp));
  else strlcpy(str, "--", sizeof(str));
  labelled(c, 3, "HEATER", str, it.hasHeaterTemp ? kRed : kOff);
}
} // namespace

bool available(Page page, const feed::Item &item) {
  switch (page) {
  case Page::Weight: return item.weightCount > 0;
  case Page::TempChart: return item.graph[feed::GraphTemp].has;
  case Page::HumChart: return item.graph[feed::GraphHum].has;
  case Page::WeightChart: return item.graph[feed::GraphWeight].has;
  case Page::Details: return item.hasPower || item.hasFan || item.hasVent || item.hasHeaterTemp;
  default: return true;
  }
}

void draw(pk::Canvas &canvas, Page page, const feed::Item &item, uint32_t nowMs) {
  const View v = makeView(item, nowMs);
  char value[10];
  switch (page) {
  case Page::Weight:
    screenWeight(canvas, v, nowMs);
    break;
  case Page::TempChart: {
    snprintf(value, sizeof(value), "%dC", (int)lroundf(item.temp));
    // Температура нагревателя — второй линией в той же шкале.
    const feed::Graph &heater = item.graph[feed::GraphHeaterTemp];
    chartScreen(canvas, v, "TEMP", value, kOrange, item.graph[feed::GraphTemp], 5, nowMs,
                heater.has ? &heater : nullptr, kRed);
    break;
  }
  case Page::HumChart:
    snprintf(value, sizeof(value), "%d%%", (int)lroundf(item.hum));
    chartScreen(canvas, v, "HUMIDITY", value, kBlue, item.graph[feed::GraphHum], 4, nowMs);
    break;
  case Page::WeightChart: {
    float total = 0;
    for (int i = 0; i < item.weightCount; ++i) total += item.weight[i];
    snprintf(value, sizeof(value), "%d", (int)lroundf(total));
    chartScreen(canvas, v, "WEIGHT", value, kGreen, item.graph[feed::GraphWeight], 6, nowMs);
    break;
  }
  case Page::Details:
    screenDetails(canvas, v, nowMs);
    break;
  default:
    screenMain(canvas, v, nowMs);
  }
}

} // namespace screens
