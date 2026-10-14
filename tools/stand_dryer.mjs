// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko
//
// Имитатор сушилки для локального стенда портала: привязывается к аккаунту
// стенда и ведёт сушку — шлёт статус, телеметрию и веса, как настоящая.
// Нужен, чтобы проверять ленту iDryer Pixel без включённой сушилки.
//
//   node tools/stand_dryer.mjs [имя] [период телеметрии, с]
//
// Настройки — tools/.stand.env: PORTAL_URL, PORTAL_EMAIL, PORTAL_PASSWORD,
// MQTT_URL (например mqtt://localhost:1884), MQTT_MODULE — путь к пакету mqtt.

import { readFileSync, writeFileSync, existsSync } from "node:fs";
import { createRequire } from "node:module";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const here = dirname(fileURLToPath(import.meta.url));
const env = Object.fromEntries(
  readFileSync(join(here, ".stand.env"), "utf8")
    .split("\n")
    .filter((line) => line.includes("="))
    .map((line) => [line.slice(0, line.indexOf("=")), line.slice(line.indexOf("=") + 1)]),
);
const mqtt = createRequire(import.meta.url)(env.MQTT_MODULE);
const name = process.argv[2] ?? "Sim Dryer";
const periodMs = Number(process.argv[3] ?? 3) * 1000;

const api = async (path, options = {}) => {
  const res = await fetch(`${env.PORTAL_URL}${path}`, {
    ...options,
    headers: { "Content-Type": "application/json", ...(options.headers ?? {}) },
  });
  if (!res.ok) throw new Error(`${path}: HTTP ${res.status} ${await res.text()}`);
  return res.json();
};

// Привязка — один раз; секрет устройства хранится рядом и в Git не попадает.
const credsPath = join(here, `.stand_dryer_${name.replace(/[^a-z0-9]/gi, "_")}.json`);
let creds;
if (existsSync(credsPath)) {
  creds = JSON.parse(readFileSync(credsPath, "utf8"));
} else {
  const login = await api("/auth/login", {
    method: "POST",
    body: JSON.stringify({ email: env.PORTAL_EMAIL, password: env.PORTAL_PASSWORD }),
  });
  const auth = { Authorization: `Bearer ${login.accessToken}` };
  const issued = await api("/devices/pairing-token", { method: "POST", headers: auth, body: "{}" });
  const serialNumber = `SIM_${Date.now().toString(16).toUpperCase()}`;
  creds = await api("/devices/activate", {
    method: "POST",
    body: JSON.stringify({ pairingToken: issued.token ?? issued.pairingToken, serialNumber }),
  });
  writeFileSync(credsPath, JSON.stringify(creds), { mode: 0o600 });
  console.log("привязано:", creds.deviceId);
}

const topic = (suffix) => `idryer/${creds.deviceId}/${suffix}`;
const client = mqtt.connect(env.MQTT_URL, {
  clientId: creds.deviceId,
  username: creds.deviceId,
  password: creds.deviceToken,
  will: { topic: topic("offline"), payload: "{}", qos: 1 },
});
client.on("error", (e) => console.log("mqtt:", e.message));

let startedAt = Date.now();
// Режим переключается файлом tools/.stand_mode: «idle» — простой, иначе
// сушка. Так проверяется показ вне очереди.
let drying = true;
const modePath = join(here, ".stand_mode");
function readMode() {
  const wanted = !(existsSync(modePath) && readFileSync(modePath, "utf8").trim() === "idle");
  if (wanted === drying) return;
  drying = wanted;
  if (drying) startedAt = Date.now();
  console.log("режим:", drying ? "DRYING" : "IDLE");
}
const durationMin = 240;
const send = (suffix, body, opts = {}) => client.publish(topic(suffix), JSON.stringify(body), { qos: 1, ...opts });

client.on("connect", () => {
  console.log("в сети как", creds.deviceId);
  send("info", {
    hardwareVersion: "SIM", firmwareVersion: "0.0.1", unitsCount: 1, mcuSerial: creds.serialNumber,
    deviceType: "dryer", model: name,
    units: [{ unitId: 0, capabilities: { heater: true, fan: true, servo: true, air_temp: true, air_humidity: true, heater_temp: true, weight: true } }],
  });
  // Манифест карточки: что устройство измеряет. По нему портал решает,
  // какие поля отдавать панели.
  send("card", {
    v: 1,
    entities: [
      { id: "temp", type: "sensor", device_class: "temperature", unit: "°C", source: "telemetry", path: "units[0].temperature" },
      { id: "humidity", type: "sensor", device_class: "humidity", unit: "%", source: "telemetry", path: "units[0].humidity" },
      { id: "heater_temp", type: "sensor", device_class: "heater_temp", unit: "°C", source: "telemetry", path: "units[0].heaterTemp" },
      { id: "power", type: "sensor", device_class: "power", unit: "%", source: "telemetry", path: "units[0].heaterPower" },
      { id: "fan", type: "binary_sensor", device_class: "fan", source: "telemetry", path: "units[0].fanStatus" },
      { id: "servo", type: "binary_sensor", device_class: "servo", source: "telemetry", path: "units[0].servoOpen" },
    ],
  }, { retain: true });
  tick();
  // Таймер заводится один раз: при переподключении новый не нужен, иначе
  // сообщения пойдут вдвое чаще и портал сочтёт их флудом.
  if (!timer) timer = setInterval(tick, periodMs);
});
let timer = null;

function tick() {
  readMode();
  const s = (Date.now() - startedAt) / 1000;
  const ramp = Math.min(1, s / 60); // разогрев за минуту
  const temperature = 26 + 29 * ramp + (ramp >= 1 ? 1.2 * Math.sin(s / 9) : 0);
  const heaterTemp = 28 + 52 * ramp + 4 * Math.sin(s / 5);
  const humidity = 12 + 30 * Math.exp(-s / 240) + 0.4 * Math.sin(s / 4);
  send("status", {
    units: [drying
      ? { unitId: "U1", mode: "DRYING", sessionNum: Math.floor(startedAt / 1000) % 100000,
          target: { temperature: 55, duration: durationMin }, elapsedTime: Math.floor(s / 60) }
      : { unitId: "U1", mode: "IDLE" }],
  }, { retain: true });
  send("telemetry", {
    // Как у настоящих устройств: уровень Wi-Fi в dBm, верхний уровень сообщения.
    rssi: Math.round(-60 + 6 * Math.sin(s / 23)),
    units: [{ unitId: "U1", temperature, humidity, heaterTemp,
              heaterPower: ramp < 1 ? 100 : 60 + 20 * Math.sin(s / 7), fanStatus: true,
              servoOpen: Math.floor(s / 40) % 2 === 1 }],
  }, { qos: 0 });
  send("weights", {
    weights: [
      { sensorId: "W1", unitId: "U1", value: 968 + 32 * Math.exp(-s / 300) },
      { sensorId: "W2", unitId: "U1", value: 742 + 18 * Math.exp(-s / 360) },
    ],
  });
}

process.on("SIGINT", () => {
  send("status", { units: [{ unitId: "U1", mode: "IDLE" }] }, { retain: true });
  setTimeout(() => process.exit(0), 300);
});
