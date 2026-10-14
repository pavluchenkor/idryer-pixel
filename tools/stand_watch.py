#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Наблюдение за панелью на стенде: журнал платы по USB со временем.

    python3 tools/stand_watch.py /dev/cu.usbserial-210 <файл журнала>

Каждая строка журнала платы пишется с местным временем. Раз в минуту —
строка-сводка: сколько строк пришло, были ли перезагрузки. Если плата молчит
дольше 60 секунд, пишется строка «SILENT» — по ней видно, что она зависла, а
не просто ничего не печатала.
"""
import sys
import time

import serial

port, path = sys.argv[1], sys.argv[2]
link = serial.Serial()
link.port, link.baudrate, link.timeout = port, 115200, 1
link.dtr = link.rts = False
link.open()

out = open(path, "a", buffering=1, encoding="utf-8")
stamp = lambda: time.strftime("%H:%M:%S")
out.write(f"{stamp()} === наблюдение начато ({port})\n")
buf, last_line, minute_lines, boots, next_summary = b"", time.time(), 0, 0, time.time() + 60
silent_reported = False
while True:
    buf += link.read(4096)
    while b"\n" in buf:
        line, buf = buf.split(b"\n", 1)
        text = line.decode("utf-8", "replace").rstrip()
        out.write(f"{stamp()} {text}\n")
        last_line, silent_reported = time.time(), False
        minute_lines += 1
        if "reset reason" in text:
            boots += 1
    now = time.time()
    if now - last_line > 60 and not silent_reported:
        out.write(f"{stamp()} === SILENT: плата молчит {int(now - last_line)} с\n")
        silent_reported = True
    if now >= next_summary:
        out.write(f"{stamp()} === за минуту строк: {minute_lines}, перезагрузок всего: {boots}\n")
        minute_lines, next_summary = 0, now + 60
