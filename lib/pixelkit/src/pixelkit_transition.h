// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// PixelKit: смена экранов.
// Новый экран уже нарисован на холсте, уходящий лежит в снимке. Переход
// смешивает их по маске «какая доля нового в этом пикселе» и, где нужно,
// добавляет полосу света на границе.

#include "pixelkit.h"

namespace pk {

// Названия — как у одноимённых переходов в Premiere Pro и Final Cut.
// У шторок (Wipe, Iris) по границе идёт полоса света.
enum class Transition : uint8_t {
  CrossDissolve,    // плавное перетекание одного экрана в другой
  DiagonalWipe,     // шторка по диагонали
  WipeRight,        // шторка слева направо
  WipeDown,         // шторка сверху вниз
  GradientWipeUp,   // широкая размытая граница поднимается снизу
  GradientWipeDown, // то же сверху вниз
  IrisRound,        // круг расходится из центра
};

inline const char *transitionName(Transition t) {
  switch (t) {
  case Transition::CrossDissolve: return "Cross Dissolve";
  case Transition::DiagonalWipe: return "Diagonal Wipe";
  case Transition::WipeRight: return "Wipe Right";
  case Transition::WipeDown: return "Wipe Down";
  case Transition::GradientWipeUp: return "Gradient Wipe Up";
  case Transition::GradientWipeDown: return "Gradient Wipe Down";
  default: return "Iris Round";
  }
}

// Длительность по умолчанию, мс.
inline uint16_t transitionMs(Transition t) {
  switch (t) {
  case Transition::CrossDissolve: return 450;
  case Transition::GradientWipeUp:
  case Transition::GradientWipeDown: return 650;
  case Transition::IrisRound: return 850;
  default: return 750;
  }
}

// Уходящий экран на время перехода. Цвет RGB565: 8 КБ вместо 12 у холста.
class Snapshot {
public:
  void take(const Canvas &c) {
    const uint8_t *p = c.data();
    for (int i = 0; i < kWidth * kHeight; ++i, p += 3)
      px_[i] = (p[0] >> 3) << 11 | (p[1] >> 2) << 5 | p[2] >> 3;
  }
  Rgb at(int i) const {
    const uint8_t r = px_[i] >> 11, g = px_[i] >> 5 & 63, b = px_[i] & 31;
    return {(uint8_t)(r << 3 | r >> 2), (uint8_t)(g << 2 | g >> 4), (uint8_t)(b << 3 | b >> 2)};
  }

private:
  uint16_t px_[kWidth * kHeight] = {};
};

// progress — 0…1. dst на входе содержит новый экран, на выходе — кадр перехода.
inline void applyTransition(Canvas &dst, const Snapshot &from, Transition type, float progress) {
  if (progress >= 1) return;
  if (progress < 0) progress = 0;
  // Плавный разгон и торможение.
  const float p = progress * progress * (3 - 2 * progress);

  uint8_t *out = dst.data();

  const bool wipe = type == Transition::DiagonalWipe || type == Transition::WipeRight ||
                    type == Transition::WipeDown || type == Transition::IrisRound;
  // Полуширина полосы света и мягкость границы — в долях пути.
  const float band = type == Transition::IrisRound ? 0.16f : type == Transition::WipeDown ? 0.22f : 0.13f;
  const float feather = (type == Transition::GradientWipeUp || type == Transition::GradientWipeDown) ? 0.55f : 0.05f;
  const float reach = wipe ? band : feather / 2;
  const float front = -reach + p * (1 + 2 * reach); // граница едет от −reach до 1 + reach

  const float cx = (kWidth - 1) / 2.0f, cy = (kHeight - 1) / 2.0f;
  const float maxR = sqrtf(cx * cx + cy * cy);

  for (int y = 0; y < kHeight; ++y)
    for (int x = 0; x < kWidth; ++x) {
      float u; // положение пикселя вдоль пути перехода, 0…1
      switch (type) {
      case Transition::DiagonalWipe: u = (x + y * 1.5f) / (kWidth - 1 + (kHeight - 1) * 1.5f); break;
      case Transition::WipeRight: u = (float)x / (kWidth - 1); break;
      case Transition::WipeDown:
      case Transition::GradientWipeDown: u = (float)y / (kHeight - 1); break;
      case Transition::GradientWipeUp: u = 1 - (float)y / (kHeight - 1); break;
      case Transition::IrisRound: {
        const float dx = x - cx, dy = y - cy;
        u = sqrtf(dx * dx + dy * dy) / maxR;
        break;
      }
      default: u = 0; break;
      }

      float mix; // доля нового экрана
      if (type == Transition::CrossDissolve) mix = p;
      else mix = constrain((front - u) / feather + 0.5f, 0.0f, 1.0f);

      uint8_t *o = &out[(y * kWidth + x) * 3];
      const Rgb f = from.at(y * kWidth + x);
      const int k = mix * 255;
      o[0] = f.r + (o[0] - f.r) * k / 255;
      o[1] = f.g + (o[1] - f.g) * k / 255;
      o[2] = f.b + (o[2] - f.b) * k / 255;

      if (wipe) {
        const float d = fabsf(u - front);
        if (d < band) {
          // Свет на границе: тот же профиль, что у перелива, осветлением.
          const int glow = 200 * (0.5f + 0.5f * cosf(d / band * 3.1415927f));
          o[0] += (255 - o[0]) * glow / 255;
          o[1] += (255 - o[1]) * glow / 255;
          o[2] += (255 - o[2]) * glow / 255;
        }
      }
    }
}

} // namespace pk
