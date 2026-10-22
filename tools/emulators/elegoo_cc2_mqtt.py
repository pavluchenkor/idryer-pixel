# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
"""Эмулятор Elegoo Centauri Carbon 2 в режиме LAN Only: программа принтера,
подключённая к брокеру MQTT (брокер запускает elegoo_cc2_broker.sh).

Источники формата:
  - https://github.com/ELEGOO-3D/elegoo-link — официальный SDK
    (src/lan/adapters/elegoo_fdm_cc2/elegoo_fdm_cc2_protocol.cpp: топики,
    регистрация, PING/PONG, пароль по умолчанию 123456;
    elegoo_fdm_cc2_message_adapter.cpp: конверт {id, method, result},
    события 6000/6008, слияние дельт; elegoo_fdm_cc2_discovery_strategy.cpp:
    UDP 52700, {"id":0,"method":7000});
  - https://github.com/bjan/pycentauri (docs/PROTOCOL.md, раздел CC2);
  - https://github.com/danielcherubini/elegoo-homeassistant (docs/CC2_PROTOCOL.md).

Топики (<sn> — серийный номер, <cid> — client_id клиента):
  elegoo/<sn>/api_register              клиент -> принтер {"client_id","request_id"}
  elegoo/<sn>/<request_id>/register_response  принтер -> клиент {"client_id","error":"ok"}
  elegoo/<sn>/<cid>/api_request         клиент -> принтер {"id","method","params"} / {"type":"PING"}
  elegoo/<sn>/<cid>/api_response        принтер -> клиент {"id","method","result"} / {"type":"PONG"}
  elegoo/<sn>/api_status                принтер -> все {"id","method":6000,"result":{дельта}}

Запуск (сначала брокер):
  bash elegoo_cc2_broker.sh 123456
  python elegoo_cc2_mqtt.py --access-code 123456
"""
import argparse
import copy
import json
import math
import random
import socket
import threading
import time
import uuid

import paho.mqtt.client as mqtt

FILE = "Benchy_PLA_0.2_ECC2_42m.gcode"
MAX_CLIENTS = 4          # elegoo-homeassistant CC2_PROTOCOL.md: «~4»
CLIENT_TIMEOUT = 65      # elegoo-link: getHeartbeatTimeoutSeconds() = 65


def dumps(o):
    return json.dumps(o, separators=(",", ":"))


def diff(old, new):
    """Рекурсивная дельта: только изменённые поля."""
    out = {}
    for k, v in new.items():
        if isinstance(v, dict) and isinstance(old.get(k), dict):
            d = diff(old[k], v)
            if d:
                out[k] = d
        elif old.get(k) != v:
            out[k] = v
    return out


class Printer:
    def __init__(self, a):
        self.a = a
        self.t0 = time.monotonic()
        self.nozzle = 27.0
        self.bed = 24.0
        self.box = 22.0
        self.paused = False
        self.led = 1
        self.uuid = ""
        self.last_cycle = -1
        self.lock = threading.Lock()
        self.status = {}
        self.tick()

    def tick(self, dt=0.5):
        a = self.a
        period = a.idle + a.heat + a.print + a.done
        el = time.monotonic() - self.t0
        t = el % period
        cycle = int(el // period)
        if t < a.idle:
            ph = "idle"
        elif t < a.idle + a.heat:
            ph, t = "heat", t - a.idle
        elif t < a.idle + a.heat + a.print:
            ph, t = "print", t - a.idle - a.heat
        else:
            ph, t = "done", t - a.idle - a.heat - a.print
        if ph in ("heat", "print") and cycle != self.last_cycle:
            self.last_cycle = cycle
            self.uuid = str(uuid.uuid4())
        tn, tb = (220, 60) if ph in ("heat", "print") else (0, 0)
        amb = 22.0
        self.nozzle += ((tn or amb) - self.nozzle) * (1 - math.exp(-dt / (7.0 if tn else 45.0)))
        self.bed += ((tb or amb) - self.bed) * (1 - math.exp(-dt / (18.0 if tb else 90.0)))
        self.box += ((33.0 if tn else amb) - self.box) * (1 - math.exp(-dt / 120.0))

        total_layer, total = 210, int(a.heat + a.print)
        printing = ph == "print"
        if ph == "idle":
            ms, sub, state, name, layer, dur, left, prog = 1, 0, "", "", 0, 0, 0, 0
        elif ph == "heat":
            ms, name, state = 2, FILE, "printing"
            sub = 1405 if t < a.heat * 0.5 else 1045
            layer, dur, left, prog = 0, int(t), total - int(t), 0
        elif printing:
            ms, name, state = 2, FILE, ("paused" if self.paused else "printing")
            sub = 2502 if self.paused else 2075
            frac = t / a.print
            layer = max(1, int(frac * total_layer))
            dur = int(a.heat + t)
            left = max(0, total - dur)
            prog = min(99, int(frac * 100))
        else:
            # elegoo-homeassistant: 2077 PRINTING_COMPLETED — подстатус status=2
            ms, sub, state, name = 2, 2077, "complete", FILE
            layer, dur, left, prog = total_layer, total, 0, 100
        if not printing:
            self.paused = False
        z = round(layer * 0.2, 2) if printing else 80.0
        st = {
            "error_code": 0,
            "machine_status": {"status": ms, "sub_status": sub, "sub_status_reason_code": 0,
                               "exception_status": [], "progress": prog},
            "print_status": {"state": state, "filename": name, "current_layer": layer,
                             "total_layer": total_layer if name else 0,
                             "print_duration": dur, "total_duration": total if name else 0,
                             "remaining_time_sec": left, "progress": prog,
                             "uuid": self.uuid if name else "",
                             "bed_mesh_detect": True, "filament_detect": False, "enable": True},
            "extruder": {"temperature": round(self.nozzle, 1), "target": tn,
                         "filament_detect_enable": 1, "filament_detected": 1},
            "heater_bed": {"temperature": round(self.bed, 1), "target": tb},
            "ztemperature_sensor": {"temperature": round(self.box, 1),
                                    "measured_max_temperature": 0, "measured_min_temperature": 0},
            "fans": {"fan": {"speed": 255 if printing and layer > 2 else 0},
                     "aux_fan": {"speed": 0},
                     "box_fan": {"speed": 76 if printing else 0},
                     "controller_fan": {"speed": 255 if ph != "idle" else 0},
                     "heater_fan": {"speed": 255 if self.nozzle > 50 else 0}},
            "led": {"status": self.led},
            "gcode_move": {"speed": random.choice([3000, 9000, 12000]) if printing else 3000,
                           "speed_mode": 1,
                           "x": round(random.uniform(40, 220), 3) if printing else 52.5,
                           "y": round(random.uniform(40, 220), 3) if printing else 264.0,
                           "z": z, "extruder": round(dur * 0.9, 2) if printing else 0.0},
            "tool_head": {"homed_axes": "xyz" if ph != "idle" else ""},
            "external_device": {"camera": True, "u_disk": False, "type": "0303"},
        }
        with self.lock:
            self.status = st

    def snap(self):
        with self.lock:
            return copy.deepcopy(self.status)

    def attributes(self):
        a = self.a
        return {"error_code": 0, "hostname": a.hostname, "machine_model": "Centauri Carbon 2",
                "sn": a.sn, "ip": a.ip, "mac": "AA:BB:CC:DD:EE:FF", "protocol_version": "1.0.0",
                "hardware_version": "1.0",
                "software_version": {"ota_version": "02.01.00.00", "mcu_version": "00.00.00.00",
                                     "soc_version": ""},
                "resolution": "1920x1080", "xyz_size": "256x256x256", "network_type": "wifi",
                "usb_connected": False, "camera_connected": True, "remaining_memory": 30997561344,
                "max_video_connections": 1, "video_connections": 0}


def start_discovery(a):
    """UDP 52700: на {"id":0,"method":7000} — описание принтера (elegoo-link)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("0.0.0.0", a.udp_port))

    def loop():
        while True:
            data, addr = s.recvfrom(2048)
            try:
                req = json.loads(data)
            except ValueError:
                continue
            if isinstance(req, dict) and req.get("method") == 7000:
                reply = {"id": req.get("id", 0), "result": {
                    "host_name": a.hostname, "machine_model": "Centauri Carbon 2", "sn": a.sn,
                    "token_status": 1, "lan_status": 1}}
                s.sendto(dumps(reply).encode(), addr)

    threading.Thread(target=loop, daemon=True).start()
    print(f"Обнаружение: UDP 0.0.0.0:{a.udp_port} (method 7000)")


def main():
    p = argparse.ArgumentParser(description="Эмулятор Elegoo Centauri Carbon 2 (MQTT)")
    p.add_argument("--broker", default="127.0.0.1")
    p.add_argument("--broker-port", type=int, default=1885)
    p.add_argument("--access-code", default="123456")
    p.add_argument("--sn", default="CC2ABCD1234567890")
    p.add_argument("--ip", default="192.168.1.107")
    p.add_argument("--hostname", default="Centauri Carbon 2")
    p.add_argument("--udp-port", type=int, default=52700, help="0 — без обнаружения")
    p.add_argument("--push", type=float, default=2.0, help="период событий 6000, с")
    p.add_argument("--idle", type=float, default=20)
    p.add_argument("--heat", type=float, default=30)
    p.add_argument("--print", type=float, default=180)
    p.add_argument("--done", type=float, default=20)
    p.add_argument("-v", "--verbose", action="store_true")
    a = p.parse_args()

    pr = Printer(a)
    sn = a.sn
    clients = {}           # client_id -> время последнего запроса/PING
    lock = threading.Lock()
    push_id = [0]

    cl = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"printer_{sn}", protocol=mqtt.MQTTv311)
    cl.username_pw_set("elegoo", a.access_code)

    def pub(topic, obj):
        text = dumps(obj)
        cl.publish(topic, text, qos=0)
        if a.verbose:
            print(f"[cc2] -> {topic} {len(text)} байт: {text[:110]}")

    def on_connect(c, userdata, flags, rc, props=None):
        print(f"MQTT подключено rc={rc}")
        c.subscribe(f"elegoo/{sn}/api_register")
        c.subscribe(f"elegoo/{sn}/+/api_request")

    def on_message(c, userdata, m):
        try:
            msg = json.loads(m.payload)
        except ValueError:
            return
        parts = m.topic.split("/")
        if a.verbose:
            print(f"[cc2] <- {m.topic} {m.payload[:120]!r}")
        if parts[-1] == "api_register":
            cid, rid = msg.get("client_id", ""), msg.get("request_id", "")
            with lock:
                if cid not in clients and len(clients) >= MAX_CLIENTS:
                    err = "too many clients"
                else:
                    clients[cid] = time.monotonic()
                    err = "ok"
            pub(f"elegoo/{sn}/{rid}/register_response", {"client_id": cid, "error": err})
            return
        if parts[-1] != "api_request" or len(parts) != 4:
            return
        cid = parts[2]
        with lock:
            if cid not in clients:
                return  # незарегистрированный клиент не получает ответов
            clients[cid] = time.monotonic()
        resp_topic = f"elegoo/{sn}/{cid}/api_response"
        if msg.get("type") == "PING":
            pub(resp_topic, {"type": "PONG"})
            return
        mid, method = msg.get("id"), msg.get("method")
        params = msg.get("params") or {}
        if method == 1001:
            pub(resp_topic, {"id": mid, "method": method, "result": pr.attributes()})
        elif method == 1002:
            pub(resp_topic, {"id": mid, "method": method, "result": pr.snap()})
        elif method == 1021:
            ok = pr.status["machine_status"]["status"] == 2
            pr.paused = pr.paused or ok
            pub(resp_topic, {"id": mid, "method": method, "result": {"error_code": 0 if ok else 1010}})
        elif method == 1023:
            ok = pr.paused
            pr.paused = False
            pub(resp_topic, {"id": mid, "method": method, "result": {"error_code": 0 if ok else 1010}})
        elif method == 1022:
            pr.t0 = time.monotonic()
            pub(resp_topic, {"id": mid, "method": method, "result": {"error_code": 0}})
        elif method == 1029:
            pr.led = 1 if params.get("power") else 0
            pub(resp_topic, {"id": mid, "method": method, "result": {"error_code": 0}})
        # остальные методы не эмулируются: ответа нет

    cl.on_connect = on_connect
    cl.on_message = on_message
    cl.connect(a.broker, a.broker_port, keepalive=60)
    cl.loop_start()
    if a.udp_port:
        start_discovery(a)
    print(f"CC2: брокер {a.broker}:{a.broker_port}, SN={sn}, логин elegoo / {a.access_code}")

    last = pr.snap()
    t_push = time.monotonic()
    t_log = time.monotonic()
    try:
        while True:
            time.sleep(0.5)
            pr.tick()
            now = time.monotonic()
            with lock:
                for cid in [k for k, v in clients.items() if now - v > CLIENT_TIMEOUT]:
                    del clients[cid]
                    print(f"  клиент {cid} снят с регистрации (нет PING {CLIENT_TIMEOUT} с)")
                targets = list(clients)
            if now - t_push >= a.push:
                t_push = now
                cur = pr.snap()
                delta = diff(last, cur)
                if delta:
                    last = cur
                    push_id[0] += 1
                    ev = {"id": push_id[0], "method": 6000, "result": delta}
                    pub(f"elegoo/{sn}/api_status", ev)
                    for cid in targets:
                        pub(f"elegoo/{sn}/{cid}/api_response", ev)
            if now - t_log >= 5:
                t_log = now
                s = pr.snap()
                print(f"  status={s['machine_status']['status']} sub={s['machine_status']['sub_status']} "
                      f"{s['print_status']['progress']}% сопло {s['extruder']['temperature']}/"
                      f"{s['extruder']['target']} клиентов {len(targets)}")
    except KeyboardInterrupt:
        pass
    finally:
        cl.loop_stop()
        cl.disconnect()


if __name__ == "__main__":
    main()
