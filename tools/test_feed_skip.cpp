// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// Проверка паузы между пропусками элементов ленты на компьютере:
//   c++ -std=c++17 -I src tools/test_feed_skip.cpp -o /tmp/t && /tmp/t

#include <cstdio>

#include "feed_skip_rule.h"

static int failed = 0;
static void check(const char *name, int got, int want) {
  printf("%s %s: %d, ожидалось %d\n", got == want ? "ok  " : "FAIL", name, got, want);
  failed += got != want;
}

// Сколько из count пропусков подряд разрешают запрос сразу.
static int immediate(feed::SkipRule &rule, int count) {
  int n = 0;
  for (int i = 0; i < count; ++i) n += rule.skip();
  return n;
}

int main() {
  feed::SkipRule one;
  check("один элемент, показать нечего", immediate(one, 1000), 0);

  feed::SkipRule five;
  five.ring = 5;
  check("пять элементов, показать нечего", immediate(five, 1000), 4);
  five.shown();
  check("после показа — снова сразу", immediate(five, 4), 4);

  feed::SkipRule grown;
  grown.ring = 2;
  immediate(grown, 10);
  grown.ring = 4;
  check("кольцо выросло с 2 до 4", immediate(grown, 100), 1);

  feed::SkipRule large;
  large.ring = 65535;
  check("счётчик не переполняется", immediate(large, 200000), 65534);
  return failed != 0;
}
