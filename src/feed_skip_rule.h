// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Когда запрашивать элемент после пропущенного. Пропуски в пределах одного
// круга ленты — сразу; пропущен весь круг — с обычной паузой, пока на панели
// не сменится элемент.

#include <cstdint>

namespace feed {

struct SkipRule {
  uint16_t ring = 1;    // элементов в кольце, из последнего пакета
  uint16_t skipped = 0; // пропущено подряд

  // Элемент пропущен. true — следующий запросить сразу.
  bool skip() {
    if (skipped < ring) ++skipped;
    return skipped < ring;
  }
  void shown() { skipped = 0; }
};

} // namespace feed
