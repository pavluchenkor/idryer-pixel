#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Проверка макроса iDryerDataSource под нагрузкой.

Шлёт принтеру через Moonraker команды, не связанные с печатью, и каждую
секунду читает счётчик updated макроса. Счётчик должен расти на 1 раз в 5 с.
Если он стоит дольше порога (а принтер не занят долгой командой) — это
остановка цикла: строка STALL в журнале.

    python3 tools/macro_stress.py <адрес принтера> [--minutes 60] [--plan all]

Планы: heat (нагрев и ожидание), restart (перезапуски Klipper),
estop (аварийная остановка), random (случайные команды раз в 5 с), all;
hammer — несколько потоков шлют команды без пауз, раз в 3 мин FIRMWARE_RESTART.
Журнал — в stdout и в macro_stress_<адрес>_<время>.log в текущей папке.
Только стандартная библиотека Python.
"""
import argparse
import json
import random
import threading
import time
import urllib.parse
import urllib.request
from pathlib import Path

STALL_S = 15          # счётчик стоит дольше — тревога
BLOCKING_GRACE_S = 600  # долгие команды (M109/M190/TEMPERATURE_WAIT): цикл ждёт их, это не остановка

# Команды без движения и без печати. Цели нагрева — безопасные для PLA.
SAFE_COMMANDS = [
    "M104 S180", "M104 S0", "M140 S50", "M140 S0",
    "M106 S128", "M106 S255", "M107",
    "M117 iDryer test", "M117",
    "GET_POSITION", "QUERY_ENDSTOPS", "STATUS",
    "SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=v VALUE=1",
    "UNKNOWN_COMMAND_FOR_TEST",  # ошибка команды: таймер макроса это не должно задеть
]


class Printer:
    def __init__(self, host: str, port: int):
        self.base = f"http://{host}:{port}"

    def get(self, path: str, timeout: float = 5):
        with urllib.request.urlopen(self.base + path, timeout=timeout) as r:
            return json.loads(r.read())

    def post(self, path: str, timeout: float = 600):
        req = urllib.request.Request(self.base + path, data=b"", method="POST")
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return json.loads(r.read() or b"{}")

    def gcode(self, script: str, timeout: float = 600):
        return self.post("/printer/gcode/script?script=" + urllib.parse.quote(script), timeout)

    def state(self):
        s = self.get("/printer/objects/query?gcode_macro%20iDryerDataSource=updated&webhooks=state")["result"]["status"]
        return s.get("gcode_macro iDryerDataSource", {}).get("updated"), s["webhooks"]["state"]


class Watch(threading.Thread):
    """Читает счётчик раз в секунду и пишет тревогу, если он стоит."""

    def __init__(self, printer: Printer, log):
        super().__init__(daemon=True)
        self.p, self.log = printer, log
        self.blocking_until = 0.0
        self.stop = False
        self.stalls = 0

    def run(self):
        last, since, warned = None, time.time(), False
        while not self.stop:
            try:
                updated, klippy = self.p.state()
            except Exception as e:  # Klipper или Moonraker перезапускаются — ждём
                self.log(f"watch: нет ответа ({type(e).__name__})")
                time.sleep(2)
                continue
            now = time.time()
            if updated != last:
                if warned:
                    self.log(f"watch: счётчик снова идёт: {last} -> {updated} (стоял {now - since:.0f} с)")
                last, since, warned = updated, now, False
            elif klippy == "ready" and not warned and now - since > STALL_S and now > self.blocking_until:
                self.stalls += 1
                warned = True
                self.log(f"STALL: updated={updated} стоит {now - since:.0f} с, klippy={klippy}")
            time.sleep(1)


def step(p: Printer, w: Watch, log, title: str, action, blocking: bool = False, wait_s: float = 10):
    log(f"--- {title}")
    if blocking:
        w.blocking_until = time.time() + BLOCKING_GRACE_S
    try:
        action()
    except Exception as e:
        log(f"    ошибка команды: {e}")
    w.blocking_until = 0
    time.sleep(wait_s)


def plan_heat(p, w, log):
    step(p, w, log, "нагрев сопла с ожиданием (M109)", lambda: p.gcode("M109 S180"), blocking=True)
    step(p, w, log, "нагрев стола с ожиданием (M190)", lambda: p.gcode("M190 S50"), blocking=True)
    step(p, w, log, "TEMPERATURE_WAIT по столу",
         lambda: p.gcode("TEMPERATURE_WAIT SENSOR=heater_bed MINIMUM=45"), blocking=True)
    step(p, w, log, "выключить нагрев", lambda: p.gcode("TURN_OFF_HEATERS"), wait_s=30)


def plan_restart(p, w, log):
    for name, path in [("RESTART (перезапуск Klipper)", "/printer/restart"),
                       ("FIRMWARE_RESTART", "/printer/firmware_restart")]:
        step(p, w, log, name, lambda path=path: p.post(path), wait_s=40)
        log(f"    после перезапуска счётчик должен начаться с 0: {p.state()}")
    step(p, w, log, "перезапуск Moonraker",
         lambda: p.post("/machine/services/restart?service=moonraker"), wait_s=40)


def plan_estop(p, w, log):
    step(p, w, log, "аварийная остановка (M112)", lambda: p.post("/printer/emergency_stop"), wait_s=20)
    log(f"    ожидается: klippy=shutdown, в klippy.log — Script running error: {p.state()}")
    step(p, w, log, "FIRMWARE_RESTART после аварии", lambda: p.post("/printer/firmware_restart"), wait_s=40)
    log(f"    цикл должен ожить: {p.state()}")


def plan_random(p, w, log, until: float):
    while time.time() < until:
        cmd = random.choice(SAFE_COMMANDS)
        step(p, w, log, f"случайная команда: {cmd}", lambda cmd=cmd: p.gcode(cmd, timeout=30), wait_s=5)
    step(p, w, log, "выключить нагрев и обдув", lambda: p.gcode("TURN_OFF_HEATERS\nM107"), wait_s=10)


# Для hammer: мгновенные ожидания и запись в переменные самого макроса. Долгих
# ожиданий нагрева нет: цикл макроса их пережидает, это давало бы ложные STALL.
HAMMER_EXTRA = [
    "TEMPERATURE_WAIT SENSOR=extruder MINIMUM=0",
    "SET_GCODE_VARIABLE MACRO=iDryerDataSource VARIABLE=progress VALUE=0",
    "UPDATE_DELAYED_GCODE ID=iDryerDataSourceUpdate DURATION=5",
    "M105", "M114", "G4 P500",
]


def plan_hammer(p, w, log, until: float, threads: int = 3):
    stop = threading.Event()
    sent = [0, 0]  # отправлено, ошибок

    def worker():
        while not stop.is_set():
            cmd = random.choice(SAFE_COMMANDS + HAMMER_EXTRA)
            try:
                p.gcode(cmd, timeout=120)
            except Exception:
                sent[1] += 1
            sent[0] += 1
            time.sleep(random.uniform(0.2, 1.0))

    pool = [threading.Thread(target=worker, daemon=True) for _ in range(threads)]
    for t in pool:
        t.start()
    next_restart = time.time() + 180
    while time.time() < until:
        time.sleep(10)
        try:
            state = p.state()
        except Exception as e:
            state = type(e).__name__
        log(f"hammer: команд {sent[0]}, ошибок {sent[1]}, состояние {state}")
        if time.time() >= next_restart:
            step(p, w, log, "FIRMWARE_RESTART посреди нагрузки", lambda: p.post("/printer/firmware_restart"), wait_s=30)
            next_restart = time.time() + 180
    stop.set()
    time.sleep(2)
    step(p, w, log, "выключить нагрев и обдув", lambda: p.gcode("TURN_OFF_HEATERS\nM107"), wait_s=5)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("host")
    ap.add_argument("--port", type=int, default=7125)
    ap.add_argument("--minutes", type=float, default=60, help="длительность плана random")
    ap.add_argument("--plan", default="all", choices=["heat", "restart", "estop", "random", "hammer", "all"])
    a = ap.parse_args()

    log_path = Path.cwd() / f"macro_stress_{a.host}_{time.strftime('%Y%m%d_%H%M%S')}.log"
    log_file = log_path.open("w")

    def log(msg: str):
        line = f"{time.strftime('%H:%M:%S')} {msg}"
        print(line, flush=True)
        log_file.write(line + "\n")
        log_file.flush()

    p = Printer(a.host, a.port)
    log(f"старт: {a.host}, план {a.plan}, состояние {p.state()}")
    w = Watch(p, log)
    w.start()
    time.sleep(12)  # проверить, что счётчик идёт до начала команд
    plans = ["heat", "restart", "estop", "random"] if a.plan == "all" else [a.plan]
    for name in plans:
        log(f"=== план {name}")
        if name == "random":
            plan_random(p, w, log, time.time() + a.minutes * 60)
        elif name == "hammer":
            plan_hammer(p, w, log, time.time() + a.minutes * 60)
        else:
            globals()[f"plan_{name}"](p, w, log)
    w.stop = True
    log(f"итог: остановок счётчика (STALL) — {w.stalls}; журнал {log_path}")


if __name__ == "__main__":
    main()
