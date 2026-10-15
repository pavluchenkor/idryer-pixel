// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// PixelKit — библиотека отрисовки интерфейса iDryer Pixel.
// Кадр целиком рисуется на холсте в памяти и одним проходом уходит на панель.
// Элемент = форма (доля пикселя 0…255) × краска (цвет или градиент) × эффект.

#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <math.h>

namespace pk {

constexpr int kWidth = 128;
constexpr int kHeight = 32;

struct Rgb {
  uint8_t r, g, b;
};

constexpr Rgb kBlack = {0, 0, 0};
constexpr Rgb kWhite = {255, 255, 255};

inline Rgb mix(Rgb a, Rgb b, int t255) {
  return {(uint8_t)(a.r + (b.r - a.r) * t255 / 255),
          (uint8_t)(a.g + (b.g - a.g) * t255 / 255),
          (uint8_t)(a.b + (b.b - a.b) * t255 / 255)};
}
inline Rgb lighten(Rgb c, int amount255) { return mix(c, kWhite, amount255); }
inline Rgb darken(Rgb c, int amount255) { return mix(c, kBlack, amount255); }

// Доля площади пикселя (x, y), попадающая в скруглённый прямоугольник w×h.
// Вне угловых зон ответ известен сразу; углы считаются по сетке 4×4.
inline uint8_t coverage(int x, int y, int w, int h, int radius) {
  if (x < 0 || y < 0 || x >= w || y >= h) return 0;
  if (radius <= 0) return 255;
  const bool cornerX = x < radius || x >= w - radius;
  const bool cornerY = y < radius || y >= h - radius;
  if (!cornerX || !cornerY) return 255;
  const float cx = x < radius ? radius : w - radius;
  const float cy = y < radius ? radius : h - radius;
  uint8_t inside = 0;
  for (int sy = 0; sy < 4; ++sy)
    for (int sx = 0; sx < 4; ++sx) {
      const float dx = x + (sx + 0.5f) / 4 - cx;
      const float dy = y + (sy + 0.5f) / 4 - cy;
      if (dx * dx + dy * dy <= (float)radius * radius) ++inside;
    }
  return inside * 255 / 16;
}

// ── Краска ───────────────────────────────────────────────────────────────────

enum class Dir : uint8_t { Solid, Vertical, Horizontal, Diagonal };

struct Paint {
  Rgb from;
  Rgb to;
  Dir dir;

  static Paint solid(Rgb c) { return {c, c, Dir::Solid}; }
  static Paint gradient(Rgb a, Rgb b, Dir d) { return {a, b, d}; }

  // Заливка по одному цвету. Градиент — решение библиотеки, а не того, кто
  // собирает экран: задаётся только основной цвет, переход строится сам —
  // сверху чуть светлее, книзу темнее.
  static Paint fromBase(Rgb base) {
    return {lighten(base, 20), darken(base, 115), Dir::Vertical};
  }

  Rgb at(int x, int y, int w, int h) const {
    switch (dir) {
    case Dir::Vertical: return mix(from, to, h > 1 ? y * 255 / (h - 1) : 0);
    case Dir::Horizontal: return mix(from, to, w > 1 ? x * 255 / (w - 1) : 0);
    case Dir::Diagonal: return mix(from, to, (w + h > 2) ? (x + y) * 255 / (w + h - 2) : 0);
    default: return from;
    }
  }
};

// ── Холст ────────────────────────────────────────────────────────────────────

class Canvas {
public:
  void clear() { memset(buf_, 0, sizeof(buf_)); }

  // Снимок другого холста: нужен переходам, чтобы помнить уходящий экран.
  void copyFrom(const Canvas &other) { memcpy(buf_, other.buf_, sizeof(buf_)); }
  uint8_t *data() { return buf_; }
  const uint8_t *data() const { return buf_; }

  // Обрезка: всё, что рисуется дальше, ограничено скруглённым прямоугольником.
  void setClip(int x, int y, int w, int h, int radius = 0) {
    clipOn_ = true;
    cx_ = x; cy_ = y; cw_ = w; ch_ = h; cr_ = radius;
  }
  void clearClip() { clipOn_ = false; }

  // Обычное наложение: цвет поверх того, что уже есть, с прозрачностью.
  // Записать точку как есть, без прозрачности и рамки — для заливки фона.
  void put(int x, int y, Rgb c) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return;
    uint8_t *p = at(x, y);
    p[0] = c.r;
    p[1] = c.g;
    p[2] = c.b;
  }

  void blend(int x, int y, Rgb c, int alpha) {
    alpha = clipped(x, y, alpha);
    if (alpha <= 0) return;
    uint8_t *p = at(x, y);
    p[0] += (c.r - p[0]) * alpha / 255;
    p[1] += (c.g - p[1]) * alpha / 255;
    p[2] += (c.b - p[2]) * alpha / 255;
  }

  // Сложение: свет прибавляется к свету (перелив, свечение).
  void add(int x, int y, Rgb c, int alpha) {
    alpha = clipped(x, y, alpha);
    if (alpha <= 0) return;
    uint8_t *p = at(x, y);
    p[0] = min(255, p[0] + c.r * alpha / 255);
    p[1] = min(255, p[1] + c.g * alpha / 255);
    p[2] = min(255, p[2] + c.b * alpha / 255);
  }

  // Осветление: пиксель сдвигается к цвету света на долю alpha. На тёмном
  // прибавка больше, на светлом меньше — после гаммы свет выглядит ровным
  // по всей форме, а не только на её светлой части.
  void screen(int x, int y, Rgb c, int alpha) {
    alpha = clipped(x, y, alpha);
    if (alpha <= 0) return;
    uint8_t *p = at(x, y);
    p[0] += (255 - p[0]) * c.r / 255 * alpha / 255;
    p[1] += (255 - p[1]) * c.g / 255 * alpha / 255;
    p[2] += (255 - p[2]) * c.b / 255 * alpha / 255;
  }

  // Затемнение того, что уже нарисовано (тень).
  void shade(int x, int y, int alpha) { blend(x, y, kBlack, alpha); }

  // Отправка кадра на панель. lut — таблица гаммы, fade — общий множитель
  // яркости 0…255 (смена экранов). Пиксели, не изменившиеся с прошлого кадра,
  // не перерисовываются.
  void present(MatrixPanel_I2S_DMA *display, const uint8_t *lut, int fade = 255) {
    // Память под «что сейчас на панели» берётся только у холста, который
    // действительно выводится: вспомогательным холстам она не нужна.
    if (!shown_) {
      shown_ = (uint8_t *)malloc(kWidth * kHeight * 3);
      first_ = true;
    }
    for (int y = 0; y < kHeight; ++y)
      for (int x = 0; x < kWidth; ++x) {
        const uint8_t *p = at(x, y);
        uint8_t *s = &shown_[(y * kWidth + x) * 3];
        const uint8_t r = lut[p[0] * fade / 255];
        const uint8_t g = lut[p[1] * fade / 255];
        const uint8_t b = lut[p[2] * fade / 255];
        if (!first_ && s[0] == r && s[1] == g && s[2] == b) continue;
        s[0] = r; s[1] = g; s[2] = b;
        display->drawPixelRGB888(x, y, r, g, b);
      }
    first_ = false;
  }

private:
  uint8_t *at(int x, int y) { return &buf_[(y * kWidth + x) * 3]; }

  int clipped(int x, int y, int alpha) const {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return 0;
    if (!clipOn_) return alpha;
    return alpha * coverage(x - cx_, y - cy_, cw_, ch_, cr_) / 255;
  }

  uint8_t buf_[kWidth * kHeight * 3] = {};
  uint8_t *shown_ = nullptr;
  bool first_ = true;
  bool clipOn_ = false;
  int cx_ = 0, cy_ = 0, cw_ = 0, ch_ = 0, cr_ = 0;
};

// ── Плашка ───────────────────────────────────────────────────────────────────

enum class Edge : uint8_t { None, Left, Right, Top, Bottom };

// Скругление, которое реально помещается в форму. На пиксельной сетке у полосы
// высотой 2–3 скруглять нечего: она рисуется прямоугольником. Скругление
// появляется с высоты 4 и не превышает половины меньшей стороны.
inline int fitRadius(int w, int h, int wanted) {
  const int side = w < h ? w : h;
  if (side < 4) return 0;
  return wanted < side / 2 ? wanted : side / 2;
}

struct PlateStyle {
  int radius = 3;
  Paint fill = Paint::solid({255, 255, 255});
  uint8_t opacity = 255;

  bool stroke = false;       // обводка в один пиксель
  Rgb strokeColor = kWhite;

  uint8_t bevel = 0;         // фаска: сила 0…255 (светлее сверху-слева, темнее снизу-справа)

  uint8_t shadowOffset = 0;  // тень: сдвиг вправо-вниз в пикселях, 0 — нет
  uint8_t shadowAlpha = 160;

  uint8_t glowRadius = 0;    // свечение: ширина ореола в пикселях, 0 — нет
  Rgb glowColor = kWhite;
  uint8_t glowAlpha = 90;

  Edge fadeEdge = Edge::None; // плавное растворение к краю
  uint8_t fadeLength = 0;     // длина растворения в пикселях
};

inline void drawPlate(Canvas &c, int x, int y, int w, int h, const PlateStyle &style) {
  PlateStyle s = style;
  s.radius = fitRadius(w, h, style.radius);
  // Свечение: ореол вокруг формы, сложением.
  for (int k = s.glowRadius; k >= 1; --k) {
    const int alpha = s.glowAlpha * (s.glowRadius - k + 1) / s.glowRadius * s.opacity / 255;
    for (int py = -k; py < h + k; ++py)
      for (int px = -k; px < w + k; ++px) {
        if (coverage(px, py, w, h, s.radius) == 255) continue;
        const int cov = coverage(px + k, py + k, w + 2 * k, h + 2 * k, s.radius + k);
        if (cov) c.add(x + px, y + py, s.glowColor, alpha * cov / 255 / s.glowRadius);
      }
  }

  // Тень: затемняет то, что лежит под плашкой. На чёрном фоне не видна.
  if (s.shadowOffset)
    for (int py = 0; py < h; ++py)
      for (int px = 0; px < w; ++px) {
        const int cov = coverage(px, py, w, h, s.radius);
        if (cov) c.shade(x + px + s.shadowOffset, y + py + s.shadowOffset,
                         s.shadowAlpha * cov / 255 * s.opacity / 255);
      }

  // Тело.
  for (int py = 0; py < h; ++py)
    for (int px = 0; px < w; ++px) {
      const int cov = coverage(px, py, w, h, s.radius);
      if (!cov) continue;
      Rgb color = s.fill.at(px, py, w, h);

      const bool top = coverage(px, py - 1, w, h, s.radius) < 128;
      const bool left = coverage(px - 1, py, w, h, s.radius) < 128;
      const bool bottom = coverage(px, py + 1, w, h, s.radius) < 128;
      const bool right = coverage(px + 1, py, w, h, s.radius) < 128;

      if (s.bevel) {
        if (top || left) color = lighten(color, s.bevel);
        else if (bottom || right) color = darken(color, s.bevel);
      }
      if (s.stroke && (top || left || bottom || right)) color = s.strokeColor;

      int alpha = cov * s.opacity / 255;
      if (s.fadeEdge != Edge::None && s.fadeLength) {
        int dist = 0;
        switch (s.fadeEdge) {
        case Edge::Left: dist = px; break;
        case Edge::Right: dist = w - 1 - px; break;
        case Edge::Top: dist = py; break;
        default: dist = h - 1 - py; break;
        }
        if (dist < s.fadeLength) alpha = alpha * dist / s.fadeLength;
      }
      c.blend(x + px, y + py, color, alpha);
    }
}

// ── Эффекты ──────────────────────────────────────────────────────────────────

// Перелив: полоса света проезжает по форме.
struct Shine {
  Dir dir = Dir::Diagonal; // Horizontal — полоса едет слева направо,
                           // Vertical — сверху вниз, Diagonal — наискось
  uint8_t width = 24;      // полная ширина полосы в пикселях
  uint8_t strength = 75;   // сила подсветки в центре полосы 0…255
  uint16_t travelMs = 1600; // время прохода
  uint16_t pauseMs = 1800; // пауза между проходами
  Rgb color = kWhite;
};

inline void drawShine(Canvas &c, int x, int y, int w, int h, int radius,
                      const Shine &s, uint32_t nowMs) {
  const uint32_t cycle = (uint32_t)s.travelMs + s.pauseMs;
  const uint32_t t = nowMs % cycle;
  if (t >= s.travelMs) return;

  const int span = s.dir == Dir::Horizontal ? w : s.dir == Dir::Vertical ? h : w + h;
  const float half = s.width / 2.0f;
  const float pos = -half + (span + s.width) * (float)t / s.travelMs;

  for (int py = 0; py < h; ++py)
    for (int px = 0; px < w; ++px) {
      const int proj = s.dir == Dir::Horizontal ? px : s.dir == Dir::Vertical ? py : px + py;
      const float d = fabsf(proj - pos);
      if (d >= half) continue;
      const int cov = coverage(px, py, w, h, radius);
      if (!cov) continue;
      // Плавный профиль: максимум в центре, без резкой границы по краям.
      const float k = 0.5f + 0.5f * cosf(d / half * 3.1415927f);
      c.screen(x + px, y + py, s.color, (int)(s.strength * k) * cov / 255);
    }
}

// Кольцо: расходится из центра области к углам и повторяется. Профиль тот
// же, что у перелива и у шторки Iris Round, — максимум в середине кольца,
// без резких краёв; ложится осветлением поверх нарисованного.
struct Ring {
  uint8_t strength = 38;    // 0…255: яркость кольца (38 ≈ 15 %)
  uint8_t width = 16;       // ширина кольца, px
  uint16_t travelMs = 1400; // от центра до углов
  uint16_t pauseMs = 400;   // пауза между кольцами
  Rgb color = kWhite;
};

inline void drawRing(Canvas &c, int x, int y, int w, int h, const Ring &r, uint32_t nowMs) {
  const uint32_t cycle = (uint32_t)r.travelMs + r.pauseMs;
  const uint32_t t = nowMs % cycle;
  if (t >= r.travelMs) return;

  const float cx = (w - 1) / 2.0f, cy = (h - 1) / 2.0f;
  const float half = r.width / 2.0f;
  const float maxR = sqrtf(cx * cx + cy * cy) + half;
  const float front = -half + (maxR + half) * (float)t / r.travelMs;

  for (int py = 0; py < h; ++py)
    for (int px = 0; px < w; ++px) {
      const float dx = px - cx, dy = py - cy;
      const float d = fabsf(sqrtf(dx * dx + dy * dy) - front);
      if (d >= half) continue;
      const float k = 0.5f + 0.5f * cosf(d / half * 3.1415927f);
      c.screen(x + px, y + py, r.color, (int)(r.strength * k));
    }
}

// Пульсация: множитель прозрачности 0…255, плавно ходит между 255 и 255 − depth.
inline uint8_t pulse(uint32_t nowMs, uint16_t periodMs, uint8_t depth) {
  const float phase = (float)(nowMs % periodMs) / periodMs;
  return 255 - (uint8_t)(depth * (0.5f - 0.5f * cosf(phase * 6.2831853f)));
}

// ── Текст ────────────────────────────────────────────────────────────────────

struct TextBounds {
  int width;  // ширина строки
  int top;    // от базовой линии до верхнего края (отрицательное)
  int height; // высота строки
};

// scale — целочисленное увеличение шрифта: каждый пиксель знака становится
// квадратом scale×scale.
inline TextBounds measureText(const GFXfont *font, const char *str, uint8_t scale = 1) {
  int width = 0, minY = 0, maxY = 0;
  bool any = false;
  for (const char *p = str; *p; ++p) {
    const uint8_t ch = *p;
    if (ch < font->first || ch > font->last) continue;
    const GFXglyph *g = &font->glyph[ch - font->first];
    width += g->xAdvance;
    if (!g->height) continue;
    if (!any || g->yOffset < minY) minY = g->yOffset;
    if (!any || g->yOffset + g->height > maxY) maxY = g->yOffset + g->height;
    any = true;
  }
  return {width * scale, minY * scale, (maxY - minY) * scale};
}

// Текст по левому верхнему углу. shadow — тёмная подложка со сдвигом на пиксель
// вправо-вниз: для читаемости на светлой заливке.
inline void drawText(Canvas &c, const GFXfont *font, int left, int top,
                     const char *str, Rgb color, int opacity = 255,
                     uint8_t shadow = 0, uint8_t scale = 1) {
  const TextBounds bounds = measureText(font, str, scale);
  const int baseline = top - bounds.top;

  for (int pass = shadow ? 0 : 1; pass < 2; ++pass) {
    int penX = left;
    for (const char *p = str; *p; ++p) {
      const uint8_t ch = *p;
      if (ch < font->first || ch > font->last) continue;
      const GFXglyph *g = &font->glyph[ch - font->first];
      const uint8_t *bitmap = font->bitmap + g->bitmapOffset;
      uint8_t bits = 0, bit = 0;
      for (int yy = 0; yy < g->height; ++yy)
        for (int xx = 0; xx < g->width; ++xx) {
          if (!(bit++ & 7)) bits = pgm_read_byte(bitmap++);
          if (bits & 0x80) {
            const int px = penX + (g->xOffset + xx) * scale;
            const int py = baseline + (g->yOffset + yy) * scale;
            for (int sy = 0; sy < scale; ++sy)
              for (int sx = 0; sx < scale; ++sx) {
                if (pass == 0) c.shade(px + sx + 1, py + sy + 1, shadow * opacity / 255);
                else c.blend(px + sx, py + sy, color, opacity);
              }
          }
          bits <<= 1;
        }
      penX += g->xAdvance * scale;
    }
  }
}

enum class Align : uint8_t { Left, Center, Right };

// Текст в рамке шириной boxW. Если не помещается — бегущая строка с паузами
// на краях, обрезанная по рамке.
inline void drawTextBox(Canvas &c, const GFXfont *font, int x, int top, int boxW,
                        const char *str, Rgb color, Align align, uint32_t nowMs,
                        int opacity = 255, uint8_t shadow = 0, uint8_t scale = 1) {
  const TextBounds bounds = measureText(font, str, scale);
  if (bounds.width <= boxW) {
    const int offset = align == Align::Center ? (boxW - bounds.width) / 2
                     : align == Align::Right ? boxW - bounds.width : 0;
    drawText(c, font, x + offset, top, str, color, opacity, shadow, scale);
    return;
  }
  const int overflow = bounds.width - boxW;
  const uint32_t pauseMs = 1500, stepMs = 45;
  const uint32_t cycle = 2 * pauseMs + 2 * overflow * stepMs;
  const uint32_t t = nowMs % cycle;
  int shift;
  if (t < pauseMs) shift = 0;
  else if (t < pauseMs + overflow * stepMs) shift = (t - pauseMs) / stepMs;
  else if (t < 2 * pauseMs + overflow * stepMs) shift = overflow;
  else shift = overflow - (t - 2 * pauseMs - overflow * stepMs) / stepMs;

  c.setClip(x, top - 1, boxW, bounds.height + 3);
  drawText(c, font, x - shift, top, str, color, opacity, shadow, scale);
  c.clearClip();
}

// ── Плашка с содержимым ──────────────────────────────────────────────────────

struct Rect {
  int x, y, w, h;
};

// Поля между краем плашки и содержимым.
struct Padding {
  int x = 3; // слева и справа
  int y = 2; // сверху и снизу
};

// Область содержимого плашки: её прямоугольник минус поля.
inline Rect contentRect(Rect plate, Padding pad) {
  return {plate.x + pad.x, plate.y + pad.y, plate.w - 2 * pad.x, plate.h - 2 * pad.y};
}

// Размер плашки под текст: текст плюс поля. Ширина не больше maxW (0 — без
// ограничения); если текст шире, он пойдёт бегущей строкой.
inline Rect plateForText(int x, int y, const GFXfont *font, const char *str,
                         Padding pad, int maxW = 0) {
  const TextBounds bounds = measureText(font, str);
  int w = bounds.width + 2 * pad.x;
  if (maxW && w > maxW) w = maxW;
  return {x, y, w, bounds.height + 2 * pad.y};
}

enum class VAlign : uint8_t { Top, Middle, Bottom };

// Текст внутри области: по горизонтали — выравнивание или бегущая строка,
// по вертикали — выравнивание по высоте строки.
inline void drawTextIn(Canvas &c, Rect area, const GFXfont *font, const char *str,
                       Rgb color, Align align, VAlign valign, uint32_t nowMs,
                       int opacity = 255, uint8_t shadow = 0) {
  const TextBounds bounds = measureText(font, str);
  const int top = valign == VAlign::Middle ? area.y + (area.h - bounds.height) / 2
                : valign == VAlign::Bottom ? area.y + area.h - bounds.height : area.y;
  drawTextBox(c, font, area.x, top, area.w, str, color, align, nowMs, opacity, shadow);
}

// Плашка с подписью: текст размещается в области содержимого с учётом полей.
inline void drawPlateLabel(Canvas &c, Rect plate, const PlateStyle &style, Padding pad,
                           const GFXfont *font, const char *str, Rgb color,
                           uint32_t nowMs, Align align = Align::Center,
                           VAlign valign = VAlign::Middle, uint8_t shadow = 150) {
  drawPlate(c, plate.x, plate.y, plate.w, plate.h, style);
  drawTextIn(c, contentRect(plate, pad), font, str, color, align, valign, nowMs,
             style.opacity, shadow);
}

// ── Полоса прогресса ─────────────────────────────────────────────────────────

// value — 0…1000 (десятые доли процента). Заполнение обрезается по форме дорожки.
inline void drawProgress(Canvas &c, int x, int y, int w, int h, int radius,
                         const PlateStyle &track, const Paint &fill, int value) {
  drawPlate(c, x, y, w, h, track);
  const int filled = w * constrain(value, 0, 1000) / 1000;
  c.setClip(x, y, w, h, radius);
  for (int py = 0; py < h; ++py)
    for (int px = 0; px < filled; ++px)
      c.blend(x + px, y + py, fill.at(px, py, w, h), 255);
  c.clearClip();
}

// ── Индикатор уровня ─────────────────────────────────────────────────────────

// count столбиков нарастающей высоты, первые level горят (уровень сигнала и т. п.).
inline void drawLevel(Canvas &c, int x, int y, int count, int level, int barW,
                      int maxH, Rgb on, Rgb off) {
  for (int i = 0; i < count; ++i) {
    const int barH = maxH * (i + 1) / count;
    for (int py = 0; py < barH; ++py)
      for (int px = 0; px < barW; ++px)
        c.blend(x + i * (barW + 1) + px, y + maxH - 1 - py, i < level ? on : off, 255);
  }
}

// ── Индикатор активности ─────────────────────────────────────────────────────

// Три точки, по которым пробегает яркость: процесс идёт, конца у него нет.
inline void drawActivity(Canvas &c, int x, int y, Rgb color, uint32_t nowMs) {
  const int active = (nowMs / 250) % 4;
  for (int i = 0; i < 3; ++i)
    for (int py = 0; py < 2; ++py)
      for (int px = 0; px < 2; ++px)
        c.blend(x + i * 4 + px, y + py, color, i == active ? 255 : 70);
}

} // namespace pk
