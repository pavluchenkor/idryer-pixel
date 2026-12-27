// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

// Проверка правила подтверждения прошивки на компьютере:
//   c++ -std=c++17 -I src tools/test_boot_confirm.cpp -o /tmp/t && /tmp/t

#include <cstdio>
#include <functional>

#include "boot_confirm_rule.h"

using namespace boot_confirm;

struct End {
  Verdict verdict;
  uint32_t sec;
};

// Час работы шагом 1 с; проверка порта — не чаще раза в 30 с, как в прошивке.
static End run(const std::function<void(uint32_t sec, Input &, bool &open)> &world) {
  State s;
  uint32_t probeAt = 0;
  for (uint32_t sec = 1; sec <= 3600; ++sec) {
    Input in;
    in.nowMs = sec * 1000;
    in.drawing = true;
    bool open = false;
    world(sec, in, open);
    if (needsProbe(s, in) && sec >= probeAt) {
      in.probe = open ? Probe::Open : Probe::Closed;
      probeAt = sec + 30;
    }
    const Verdict v = decide(s, in);
    if (v != Verdict::Wait) return {v, sec};
  }
  return {Verdict::Wait, 3600};
}

static int failed = 0;
static void check(const char *name, End e, Verdict want, uint32_t from, uint32_t to) {
  const bool ok = e.verdict == want && e.sec >= from && e.sec <= to;
  static const char *names[] = {"ждать", "подтвердить", "откат"};
  printf("%s %s: %s на %u с\n", ok ? "ok  " : "FAIL", name, names[(int)e.verdict], (unsigned)e.sec);
  failed += !ok;
}

int main() {
  check("портал на 12-й секунде",
        run([](uint32_t t, Input &i, bool &) { i.bound = i.wifi = true; i.online = t >= 12; }), Verdict::Confirm, 12, 12);
  check("не привязана", run([](uint32_t, Input &, bool &) {}), Verdict::Confirm, 60, 60);
  check("нет интернета", run([](uint32_t, Input &i, bool &) { i.bound = i.wifi = true; }), Verdict::Confirm, 240, 330);
  check("нет интернета, Wi-Fi рвётся каждые 90 с",
        run([](uint32_t t, Input &i, bool &) { i.bound = true; i.wifi = t % 90 >= 8; }), Verdict::Confirm, 240, 420);
  check("порт открыт, связи нет", run([](uint32_t, Input &i, bool &o) { i.bound = i.wifi = o = true; }),
        Verdict::Rollback, 900, 930);
  check("портал вернулся на 10-й минуте",
        run([](uint32_t t, Input &i, bool &o) { i.bound = i.wifi = o = true; i.online = t >= 600; }), Verdict::Confirm, 600, 600);
  check("нет Wi-Fi", run([](uint32_t, Input &i, bool &) { i.bound = true; }), Verdict::Wait, 3600, 3600);
  check("Wi-Fi появился через 50 минут",
        run([](uint32_t t, Input &i, bool &) { i.bound = true; i.wifi = t >= 3000; i.online = t >= 3010; }), Verdict::Confirm, 3010, 3010);
  check("связь есть, картинки нет",
        run([](uint32_t, Input &i, bool &) { i.bound = i.wifi = i.online = true; i.drawing = false; }), Verdict::Rollback, 900, 900);
  check("связи и картинки нет", run([](uint32_t, Input &i, bool &) { i.bound = i.wifi = true; i.drawing = false; }),
        Verdict::Rollback, 900, 900);
  check("брокер отказал во входе на 20-й секунде",
        run([](uint32_t t, Input &i, bool &o) { i.bound = i.wifi = o = true; i.refused = t >= 20; }), Verdict::Confirm, 20, 20);
  check("отказ во входе, картинки нет",
        run([](uint32_t, Input &i, bool &) { i.bound = i.wifi = i.refused = true; i.drawing = false; }), Verdict::Rollback, 900, 900);
  check("не привязана, нет Wi-Fi и порта",
        run([](uint32_t, Input &i, bool &) { i.bound = i.wifi = false; }), Verdict::Confirm, 60, 60);
  printf("ошибок: %d\n", failed);
  return failed;
}
