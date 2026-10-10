// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// PixelKit: график значения за всю сессию.
// Сессия может длиться сколько угодно, а точек хранится не больше kPoints.
// Когда буфер заполняется, соседние точки усредняются попарно и шаг записи
// удваивается: график всегда покрывает сессию целиком, от начала до «сейчас».

#include "pixelkit.h"

namespace pk {

class Series {
public:
  static constexpr int kPoints = 96;

  void reset() {
    count_ = 0;
    stride_ = 1;
    accSum_ = 0;
    accCount_ = 0;
  }

  // Добавить измерение. Вызывать с постоянным периодом.
  void add(float value) {
    accSum_ += value;
    if (++accCount_ < stride_) return;
    if (count_ == kPoints) {
      for (int i = 0; i < kPoints / 2; ++i) values_[i] = (values_[2 * i] + values_[2 * i + 1]) / 2;
      count_ = kPoints / 2;
      stride_ *= 2;
    }
    values_[count_++] = accSum_ / accCount_;
    accSum_ = 0;
    accCount_ = 0;
  }

  int count() const { return count_; }
  float at(int i) const { return values_[i]; }
  float last() const { return count_ ? values_[count_ - 1] : 0; }
  float first() const { return count_ ? values_[0] : 0; }

  void range(float &lo, float &hi) const {
    lo = hi = count_ ? values_[0] : 0;
    for (int i = 1; i < count_; ++i) {
      if (values_[i] < lo) lo = values_[i];
      if (values_[i] > hi) hi = values_[i];
    }
  }

private:
  float values_[kPoints] = {};
  int count_ = 0;
  int stride_ = 1;
  float accSum_ = 0;
  int accCount_ = 0;
};

struct ChartStyle {
  Rgb color = {100, 210, 255}; // один цвет: линия ярче, заливка под ней растворяется книзу
  float minSpan = 4;           // наименьший размах шкалы: шум не растягивается на всю высоту
  bool dot = true;             // точка текущего значения в конце линии
};

// График в прямоугольнике x, y, w, h. Вся сессия растянута на ширину,
// шкала по вертикали подбирается по наименьшему и наибольшему значению.
inline void drawChart(Canvas &c, int x, int y, int w, int h, const Series &s,
                      const ChartStyle &style, uint32_t nowMs) {
  const int n = s.count();
  if (n < 2) return;

  float lo, hi;
  s.range(lo, hi);
  if (hi - lo < style.minSpan) {
    const float midValue = (hi + lo) / 2;
    lo = midValue - style.minSpan / 2;
    hi = midValue + style.minSpan / 2;
  }

  int prevY = -1;
  for (int px = 0; px < w; ++px) {
    // Значение в столбце: линейно между двумя соседними точками.
    const float pos = (float)px * (n - 1) / (w - 1);
    const int i = (int)pos;
    const float frac = pos - i;
    const float value = i + 1 < n ? s.at(i) * (1 - frac) + s.at(i + 1) * frac : s.at(n - 1);
    const int py = y + (h - 1) - (int)lroundf((value - lo) / (hi - lo) * (h - 1));

    // Заливка под линией: ярче у линии, к низу растворяется.
    for (int fy = py + 1; fy < y + h; ++fy) {
      const int depth = fy - py;
      c.blend(x + px, fy, style.color, 80 - 65 * depth / h);
    }
    // Линия: вертикальные скачки между соседними столбцами закрываются отрезком.
    // На ровном участке линия — одна точка; отрезок нужен только при скачке
    // больше чем на пиксель, чтобы кривая не рвалась.
    const int from = (prevY < 0 || prevY == py) ? py : (prevY < py ? prevY + 1 : prevY - 1);
    const int top = from < py ? from : py, bottom = from < py ? py : from;
    for (int ly = top; ly <= bottom; ++ly) c.blend(x + px, ly, lighten(style.color, 60), 255);
    prevY = py;
  }

  if (style.dot) {
    // Точка «сейчас»: мягко пульсирует.
    const int px = x + w - 1;
    const int alpha = pulse(nowMs, 1200, 150);
    for (int dy = -1; dy <= 1; ++dy)
      for (int dx = -1; dx <= 1; ++dx) c.add(px + dx, prevY + dy, kWhite, (dx == 0 && dy == 0) ? 255 : alpha / 3);
  }
}

} // namespace pk
