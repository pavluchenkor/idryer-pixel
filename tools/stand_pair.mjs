// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko
//
// Привязка платы к локальному стенду портала без приложения.
// Берёт токен привязки у локального портала и передаёт его плате по
// локальной сети — тем же путём, каким это делает приложение.
//
//   node tools/stand_pair.mjs <адрес платы>
//
// Плата должна быть не привязана. Учётные данные стенда — в tools/.stand.env
// (не в Git): PORTAL_URL, PORTAL_EMAIL, PORTAL_PASSWORD, WS_MODULE — путь к
// пакету ws (например, из node_modules портала).

import { readFileSync } from "node:fs";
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
const WebSocket = createRequire(import.meta.url)(env.WS_MODULE);
const host = process.argv[2];
if (!host) throw new Error("нужен адрес платы");

const api = async (path, options = {}) => {
  const res = await fetch(`${env.PORTAL_URL}${path}`, {
    ...options,
    headers: { "Content-Type": "application/json", ...(options.headers ?? {}) },
  });
  if (!res.ok) throw new Error(`${path}: HTTP ${res.status} ${await res.text()}`);
  return res.json();
};

const login = await api("/auth/login", {
  method: "POST",
  body: JSON.stringify({ email: env.PORTAL_EMAIL, password: env.PORTAL_PASSWORD }),
});
const auth = { Authorization: `Bearer ${login.accessToken ?? login.access_token ?? login.token}` };
const issued = await api("/devices/pairing-token", { method: "POST", headers: auth, body: "{}" });
const token = issued.token ?? issued.pairingToken;
if (!token) throw new Error(`портал не выдал токен: ${JSON.stringify(issued)}`);

const reply = await new Promise((resolve, reject) => {
  const ws = new WebSocket(`ws://${host}:81/`);
  const timer = setTimeout(() => reject(new Error("плата не ответила")), 10000);
  ws.on("open", () => ws.send(JSON.stringify({ type: "pair", token })));
  ws.on("message", (data) => {
    const msg = JSON.parse(data.toString());
    if (msg.type === "pair_ok" || msg.type === "pair_fail") {
      clearTimeout(timer);
      ws.close();
      resolve(msg);
    }
  });
  ws.on("error", reject);
});
console.log("плата:", JSON.stringify(reply));
if (reply.type !== "pair_ok") process.exit(1);

for (let i = 0; i < 20; i++) {
  await new Promise((r) => setTimeout(r, 2000));
  const state = await api(`/devices/pairing-token/${token}`);
  if (state.state !== "pending") {
    console.log("портал:", JSON.stringify(state));
    process.exit(state.state === "consumed" ? 0 : 1);
  }
}
console.log("портал: токен так и не использован");
process.exit(1);
