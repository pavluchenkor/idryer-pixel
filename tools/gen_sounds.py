#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Сигналы панели: info, warning, error. Считаются из таблиц ниже, без образцов.

Запуск из корня репозитория: python3 tools/gen_sounds.py
Пишет data/snd/<имя>.wav (в прошивку) и docs/img/sound-<имя>.wav (в документацию).
Формат: 8000 Гц, 16 бит, моно, PCM.
"""
import math
import struct
import wave
from pathlib import Path

RATE = 8000
PEAK = 0.7       # доля полной шкалы
ATTACK = 0.006   # нарастание, с: без щелчка
RELEASE = 0.03   # затухание в конце, с

# (начало, с; длительность, с; частота в начале и в конце, Гц; спад, 1/с; доли гармоник)
SOFT = (1.0, 0.18, 0.05)
HARD = (1.0, 0.0, 0.35, 0.0, 0.18)
SOUNDS = {
    # два мягких тона вверх
    "info": [(0.00, 0.22, 740, 740, 9, SOFT), (0.13, 0.42, 1110, 1110, 8, SOFT)],
    # две пары коротких ровных тонов
    "warning": [(t, 0.13, 930, 930, 1.5, HARD) for t in (0.0, 0.19, 0.62, 0.81)],
    # три скользящих вниз тона, последний длиннее
    "error": [(0.00, 0.32, 1240, 620, 1, HARD), (0.42, 0.32, 1240, 620, 1, HARD),
              (0.84, 0.70, 1240, 410, 1.5, HARD)],
}


def render(tones):
    total = max(t[0] + t[1] for t in tones) + 0.02
    out = [0.0] * int(total * RATE)
    for start, length, f0, f1, decay, partials in tones:
        n, first, phase = int(length * RATE), int(start * RATE), 0.0
        for i in range(n):
            t = i / RATE
            hz = f0 * (f1 / f0) ** (i / n)
            phase += 2 * math.pi * hz / RATE
            env = min(1.0, t / ATTACK, (length - t) / RELEASE) * math.exp(-decay * t)
            out[first + i] += env * sum(a * math.sin(k * phase) for k, a in enumerate(partials, 1)
                                        if k * hz < RATE * 0.45)
    top = max(map(abs, out))
    return [round(v / top * PEAK * 32767) for v in out]


def main():
    root = Path(__file__).resolve().parent.parent
    for name, tones in SOUNDS.items():
        samples = render(tones)
        for path in (root / f"data/snd/{name}.wav", root / f"docs/img/sound-{name}.wav"):
            with wave.open(str(path), "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(RATE)
                w.writeframes(struct.pack(f"<{len(samples)}h", *samples))
        print(f"{name}: {len(samples) / RATE:.2f} с")


if __name__ == "__main__":
    main()
