// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Системные фоны экрана — математикой, без файлов: волны, переливы, огни,
// шёлк, сияние в шести цветах. Те же формулы, что рисуют превью на портале
// (iDryerPortal/backend/scripts/pixel-system-gifs.mjs): менять вместе.
//
// Круг — 2,8 с; фаза p идёт от 0 до 1 и по кругу, без шва.
// Только <math.h> и <stdint.h>: файл собирается и на компьютере — для сверки
// с превью портала.

#include <math.h>
#include <stdint.h>

// Расчёт фона — каждый кадр на 4096 точек: собирается с оптимизацией по
// скорости, а не по размеру (-Os в сборке Arduino).
#pragma GCC push_options
#pragma GCC optimize("O2")

namespace backdrop {

constexpr int kW = 128, kH = 32;
constexpr uint32_t kLoopMs = 2800;
constexpr float kTau = 6.28318531f;
// Умножение вместо деления: на ESP32-S3 деление float в разы дороже.
constexpr float kInvW = 1.0f / kW, kInvH = 1.0f / kH;

struct Rgbf { float r, g, b; };
struct Palette { Rgbf dark, base, light; };

// Код цвета: r o g b c v. Незнакомый — false.
inline bool paletteOf(char code, Palette &out) {
  switch (code) {
  case 'r': out = {{26, 2, 6}, {150, 18, 30}, {255, 110, 110}}; return true;
  case 'o': out = {{28, 10, 0}, {170, 70, 0}, {255, 190, 90}}; return true;
  case 'g': out = {{0, 20, 10}, {10, 120, 60}, {120, 255, 170}}; return true;
  case 'b': out = {{2, 6, 32}, {20, 50, 170}, {120, 160, 255}}; return true;
  case 'c': out = {{0, 16, 26}, {0, 110, 150}, {120, 230, 255}}; return true;
  case 'v': out = {{14, 4, 30}, {90, 40, 170}, {200, 160, 255}}; return true;
  default: return false;
  }
}

// Код стиля: w волны · f переливы · l огни · s шёлк · a сияние.
inline bool styleKnown(char code) { return code == 'w' || code == 'f' || code == 'l' || code == 's' || code == 'a'; }

inline Rgbf mix(Rgbf a, Rgbf b, float t) {
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

// Синус по таблице: аргумент — в оборотах (1 = полный круг).
struct SinTable {
  static constexpr int kN = 1024;
  float v[kN + 1];
  SinTable() {
    for (int i = 0; i <= kN; ++i) v[i] = sinf(kTau * i / kN);
  }
};
inline float turnSin(float turns) {
  static const SinTable t;
  // Округление вниз без floorf — библиотечный вызов на Xtensa медленный.
  int whole = (int)turns;
  if (turns < whole) --whole;
  const float f = turns - whole;
  const float pos = f * SinTable::kN;
  const int i = (int)pos;
  return t.v[i] + (t.v[i + 1] - t.v[i]) * (pos - i);
}
inline float turnCos(float turns) { return turnSin(turns + 0.25f); }

// e^(−x) для x ≥ 0 по таблице; дальше 12 — ноль.
struct ExpTable {
  static constexpr int kN = 384; // шаг 1/32
  float v[kN + 1];
  ExpTable() {
    for (int i = 0; i <= kN; ++i) v[i] = expf(-i / 32.0f);
  }
};
inline float expNeg(float x) {
  static const ExpTable t;
  if (x <= 0) return 1;
  const float pos = x * 32;
  if (pos >= ExpTable::kN) return 0;
  const int i = (int)pos;
  return t.v[i] + (t.v[i + 1] - t.v[i]) * (pos - i);
}

constexpr Rgbf kWhite = {255, 255, 255};

// Область кадра: [x0, x1) × [y0, y1) в точках экрана. Фон ячейки — окно в
// рисунок всего экрана: те же координаты, без сжатия; считаются только точки
// окна.
struct Area { int x0, y0, x1, y1; };
constexpr Area kFull = {0, 0, kW, kH};

// ── Стили ───────────────────────────────────────────────────────────────────

template <class Set> void waves(const Palette &c, float p, const Area &a, Set set) {
  struct Band { float k, a, off, amp, w; };
  static const Band bands[] = {{1, 7, 14, 0.55f, 3.2f}, {2, 5, 19, 0.4f, 2.4f}, {-1, 6, 10, 0.3f, 4.5f}};
  for (int x = a.x0; x < a.x1; ++x) {
    float yc[3];
    static const float invW[3] = {1 / bands[0].w, 1 / bands[1].w, 1 / bands[2].w};
    for (int b = 0; b < 3; ++b) {
      const Band &bd = bands[b];
      const float k = bd.k < 0 ? -bd.k : bd.k, sign = bd.k < 0 ? -1.0f : 1.0f;
      yc[b] = bd.off + bd.a * turnSin(x * kInvW * k + p * sign);
    }
    const float shade = 0.15f * turnSin(x * kInvW + p);
    for (int y = a.y0; y < a.y1; ++y) {
      Rgbf col = mix(c.dark, c.base, 0.35f + 0.65f * (1 - y * kInvH) * 0.6f + shade);
      for (int b = 0; b < 3; ++b) {
        const float d = fabsf(y - yc[b]) * invW[b];
        if (d < 1.5f) col = mix(col, c.light, bands[b].amp * expNeg(d * d * 1.6f));
      }
      set(x, y, col);
    }
  }
}

// Расстояние от центра для кольцевой волны — одно на все кадры и на все
// варианты flow(): static внутри шаблона дал бы по копии (8 КБ) на каждый.
inline const uint16_t (&flowRing())[kH][kW] {
  static uint16_t ring[kH][kW]; // hypot/70 в 1/4096 оборота
  static bool ready = false;
  if (!ready) {
    for (int y = 0; y < kH; ++y)
      for (int x = 0; x < kW; ++x) ring[y][x] = (uint16_t)(hypotf(x - 64.0f, (y - 16) * 2.5f) / 70 * 4096);
    ready = true;
  }
  return ring;
}

template <class Set> void flow(const Palette &c, float p, const Area &a, Set set) {
  const auto &ring = flowRing();
  float sx[kW], sy[kH], sxy[kW + kH];
  for (int x = a.x0; x < a.x1; ++x) sx[x] = turnSin(x * (1 / 64.0f) + p);
  for (int y = a.y0; y < a.y1; ++y) sy[y] = turnSin(y * (1 / 24.0f) - p);
  for (int s = a.x0 + a.y0; s < a.x1 + a.y1 - 1; ++s) sxy[s] = turnSin(s * (1 / 80.0f) + 2 * p);
  const Rgbf mid = mix(c.dark, c.base, 0.85f);
  for (int y = a.y0; y < a.y1; ++y)
    for (int x = a.x0; x < a.x1; ++x) {
      const float v = sx[x] + sy[y] + sxy[x + y] + turnSin(ring[y][x] * (1 / 4096.0f) - p);
      const float t = (v + 4) * 0.125f;
      set(x, y, t < 0.7f ? mix(c.dark, c.base, t * (0.85f / 0.7f)) : mix(mid, c.light, (t - 0.7f) * (0.45f / 0.3f)));
    }
}

template <class Set> void lights(const Palette &c, float p, const Area &a, Set set) {
  struct Light { float x, y, r, bright; };
  Light ls[9];
  for (int i = 0; i < 9; ++i) {
    const float x0 = ((i * 47) % 128) + 3, speed = 1 + (i % 2);
    ls[i] = {fmodf(x0 + speed * kW * p, (float)kW), (float)(4 + ((i * 13) % 24)), (float)(4 + ((i * 7) % 6)),
             0.35f + ((i * 3) % 5) * 0.08f};
  }
  // По столбцу: какие огни (и с каким переносом через край) его задевают — в
  // порядке огней, как в превью: наложение идёт по очереди.
  struct Hit { const Light *l; float dx, invR2; };
  for (int x = a.x0; x < a.x1; ++x) {
    Hit hits[27];
    int n = 0;
    for (const Light &l : ls)
      for (int k = -1; k <= 1; ++k) {
        const float dx = x - l.x - k * kW;
        if (fabsf(dx) < l.r * 1.4f) hits[n++] = {&l, dx, 1 / (l.r * l.r)};
      }
    for (int y = a.y0; y < a.y1; ++y) {
      Rgbf col = mix(c.dark, c.base, 0.25f + 0.25f * (y * kInvH));
      for (int h = 0; h < n; ++h) {
        const Light &l = *hits[h].l;
        const float dy = y - l.y;
        if (fabsf(dy) >= l.r * 1.4f) continue;
        const float d2 = (hits[h].dx * hits[h].dx + dy * dy) * hits[h].invR2;
        if (d2 < 1.96f) col = mix(col, c.light, l.bright * expNeg(d2 * 2));
      }
      set(x, y, col);
    }
  }
}

template <class Set> void silk(const Palette &c, float p, const Area &a, Set set) {
  struct Ribbon { float y, amp, k, speed; int strands; float width, twist, bright, body; };
  static const Ribbon rs[] = {{16, 10, 0.8f, 1, 12, 4.5f, 1.5f, 0.09f, 0.22f}, {13, 7, 1.6f, -1, 9, 3, 2.2f, 0.08f, 0.14f}};
  float light[kH];
  // Светлое пятно — множители по строке и столбцу: e^-(a+b) = e^-a · e^-b.
  float glowY[kH];
  for (int y = 0; y < kH; ++y) {
    const float gy = (y - 10) * (1 / 18.0f);
    glowY[y] = expNeg(gy * gy);
  }
  for (int x = a.x0; x < a.x1; ++x) {
    const float gx = (x - 100) * (1 / 45.0f), glowX = expNeg(gx * gx);
    for (int y = 0; y < kH; ++y) light[y] = 0;
    for (const Ribbon &r : rs) {
      const float centre = r.y + r.amp * turnSin(r.k * x * kInvW + r.speed * p);
      const float half = r.width * (0.35f + 0.65f * fabsf(turnCos(r.twist * x * kInvW - r.speed * p)));
      const float span = half > 0.8f ? half : 0.8f, invSpan = 1 / span;
      for (int y = (int)ceilf(centre - 1.2f * span); y <= (int)floorf(centre + 1.2f * span); ++y) {
        if (y < a.y0 || y >= a.y1) continue;
        const float dc = (y - centre) * invSpan;
        if (fabsf(dc) < 1.2f) light[y] += r.body * expNeg(dc * dc * 1.5f);
      }
      // Нити: каждая задевает только соседние строки.
      for (int i = 0; i < r.strands; ++i) {
        const float yc = centre + (i * (2.0f / (r.strands - 1)) - 1) * half;
        for (int y = (int)ceilf(yc - 1.6f); y <= (int)floorf(yc + 1.6f); ++y) {
          if (y < a.y0 || y >= a.y1) continue;
          const float d = fabsf(y - yc);
          if (d < 1.6f) light[y] += r.bright * expNeg(d * d * 3);
        }
      }
    }
    for (int y = a.y0; y < a.y1; ++y) {
      Rgbf col = mix(c.dark, c.base, 0.15f + 0.45f * glowX * glowY[y]);
      col = mix(col, c.light, light[y] < 1 ? light[y] : 1);
      if (light[y] > 0.7f) {
        const float w = (light[y] - 0.7f) * 0.9f;
        col = mix(col, kWhite, w < 0.45f ? w : 0.45f);
      }
      set(x, y, col);
    }
  }
}

template <class Set> void aurora(const Palette &c, float p, const Area &a, Set set) {
  for (int x = a.x0; x < a.x1; ++x) {
    const float yc = 26 - x * 0.16f + 6 * turnSin(x * (kInvW / 1.2f) + p);
    const float wobble = 0.4f * turnSin(x * kInvW - p);
    const float pulse = 0.5f + 0.5f * turnSin(x * kInvW - p);
    const float y2 = 6 + 4 * turnSin(x * kInvW * 0.7f - p);
    const Rgbf back = mix(c.dark, c.base, 0.3f + 0.35f * (x * kInvW));
    for (int y = a.y0; y < a.y1; ++y) {
      const float d = (y - yc) * (1 / 9.0f);
      const float strands = 0.7f + 0.3f * turnSin((y - yc) * (1 / 6.0f) + wobble);
      Rgbf col = mix(back, c.light, 0.75f * expNeg(d * d * 1.2f) * strands);
      const float dc = (y - yc + 2) * (1 / 2.5f);
      col = mix(col, kWhite, 0.35f * expNeg(dc * dc) * pulse);
      const float d2 = (y - y2) * (1 / 5.0f);
      col = mix(col, c.light, 0.2f * expNeg(d2 * d2));
      set(x, y, col);
    }
  }
}

// Кадр фона: set(x, y, Rgbf) для каждой точки области (по умолчанию — всего
// экрана). false — код незнаком, ничего не нарисовано.
template <class Set> bool render(char style, const Palette &c, uint32_t nowMs, Set set, Area area = kFull) {
  Area a = area;
  if (a.x0 < 0) a.x0 = 0;
  if (a.y0 < 0) a.y0 = 0;
  if (a.x1 > kW) a.x1 = kW;
  if (a.y1 > kH) a.y1 = kH;
  if (a.x0 >= a.x1 || a.y0 >= a.y1) return true;
  const float p = (nowMs % kLoopMs) / (float)kLoopMs;
  switch (style) {
  case 'w': waves(c, p, a, set); return true;
  case 'f': flow(c, p, a, set); return true;
  case 'l': lights(c, p, a, set); return true;
  case 's': silk(c, p, a, set); return true;
  case 'a': aurora(c, p, a, set); return true;
  default: return false;
  }
}

template <class Set> bool render(char style, char color, uint32_t nowMs, Set set, Area area = kFull) {
  Palette c;
  if (!paletteOf(color, c)) return false;
  return render(style, c, nowMs, set, area);
}

} // namespace backdrop

#pragma GCC pop_options
