// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "assets.h"

#include <LittleFS.h>
#include <pipe_receiver.h>

#include "feed.h"
#include "layout.h"

namespace assets {
namespace {
constexpr char kDir[] = "/gif";
constexpr char kPartPath[] = "/gif/.part";
// Свободное место, которое остаётся после приёма файла: LittleFS нужны блоки
// на служебные записи.
constexpr uint32_t kReserveBytes = 64 * 1024;

char s_names[kMaxFiles][32];
int s_count = 0;
int s_next = 0;
File s_part;
char s_target[48] = "";
char s_path[48] = "";
volatile bool s_receiving = false;
bool s_mounted = false;

void rescan() {
  s_count = 0;
  File dir = LittleFS.open(kDir);
  if (!dir) return;
  for (File f = dir.openNextFile(); f && s_count < kMaxFiles; f = dir.openNextFile()) {
    const char *name = f.name();
    const size_t len = strlen(name);
    if (!f.isDirectory() && len > 4 && strcmp(name + len - 4, ".gif") == 0)
      strlcpy(s_names[s_count++], name, sizeof(s_names[0]));
  }
  if (s_next >= s_count) s_next = 0;
}

// Имя файла от портала: только буквы, цифры, «-» и «_», расширение .gif.
bool safeName(const char *name) {
  const size_t len = strlen(name);
  if (len < 5 || len >= sizeof(s_names[0]) || strcmp(name + len - 4, ".gif") != 0) return false;
  for (size_t i = 0; i < len - 4; ++i)
    if (!isalnum((unsigned char)name[i]) && name[i] != '-' && name[i] != '_') return false;
  return true;
}

bool sinkBegin(const char *name, uint32_t size, void *) {
  if (!s_mounted || !safeName(name)) return false;
  if (LittleFS.totalBytes() - LittleFS.usedBytes() < size + kReserveBytes) return false;
  snprintf(s_target, sizeof(s_target), "%s/%s", kDir, name);
  // Файл с таким именем заменяется; если анимаций уже предел — отказ.
  if (!LittleFS.exists(s_target) && s_count >= kMaxFiles) return false;
  LittleFS.remove(kPartPath);
  s_part = LittleFS.open(kPartPath, "w");
  s_receiving = (bool)s_part;
  return s_receiving;
}

bool sinkWrite(const uint8_t *data, size_t len, void *) {
  return s_part && s_part.write(data, len) == len;
}

// Файл появляется под своим именем только целым и проверенным: до этого он
// пишется во временный, который при любой неудаче удаляется.
void sinkEnd(bool ok, void *) {
  if (s_part) s_part.close();
  if (ok) {
    LittleFS.remove(s_target);
    ok = LittleFS.rename(kPartPath, s_target);
  }
  if (!ok) LittleFS.remove(kPartPath);
  rescan();
  s_receiving = false;
}
// ── Описание экранов из конструктора (вид груза «layout») ────────────────────
constexpr char kLayoutPath[] = "/layout.json";
constexpr char kLayoutPart[] = "/layout.part";
constexpr uint32_t kLayoutMaxBytes = 16384;
File s_layoutPart;

bool layoutBegin(const char *, uint32_t size, void *) {
  if (!s_mounted || size > kLayoutMaxBytes) return false;
  LittleFS.remove(kLayoutPart);
  s_layoutPart = LittleFS.open(kLayoutPart, "w");
  return (bool)s_layoutPart;
}

bool layoutWrite(const uint8_t *data, size_t len, void *) {
  return s_layoutPart && s_layoutPart.write(data, len) == len;
}

void layoutEnd(bool ok, void *) {
  if (s_layoutPart) s_layoutPart.close();
  if (ok) {
    LittleFS.remove(kLayoutPath);
    ok = LittleFS.rename(kLayoutPart, kLayoutPath);
  }
  if (!ok) {
    LittleFS.remove(kLayoutPart);
    return;
  }
  // Экраны читает поток отрисовки — подменяем описание под замком ленты.
  feed::lock();
  layout::load();
  feed::unlock();
}
} // namespace

void begin(iDryer::Link &link) {
  // Раздел в таблице называется littlefs; без имени LittleFS ищет «spiffs».
  s_mounted = LittleFS.begin(true, "/littlefs", 4, "littlefs");
  if (s_mounted) {
    LittleFS.mkdir(kDir);
    LittleFS.remove(kPartPath); // недописанный файл от прерванной передачи
    rescan();
    LittleFS.remove(kLayoutPart);
    layout::load();
  } else {
    Serial.println("[ASSETS] LittleFS mount failed");
  }

  idryer::PipeReceiver &pipe = idryer::PipeReceiver::instance();
  pipe.begin(&link);
  pipe.addSink("gif", {sinkBegin, sinkWrite, sinkEnd, nullptr});
  pipe.addSink("layout", {layoutBegin, layoutWrite, layoutEnd, nullptr});
}

void loop(uint32_t now) { idryer::PipeReceiver::instance().loop(now); }

void onDelete(JsonObjectConst args) {
  if (!s_mounted) return;
  const char *name = args["name"] | "";
  if (*name) {
    if (!safeName(name)) return;
    char path[48];
    snprintf(path, sizeof(path), "%s/%s", kDir, name);
    LittleFS.remove(path);
  } else {
    for (int i = 0; i < s_count; ++i) {
      char path[48];
      snprintf(path, sizeof(path), "%s/%s", kDir, s_names[i]);
      LittleFS.remove(path);
    }
  }
  rescan();
}

int count() { return s_count; }

const char *nextPath() {
  if (s_receiving || s_count == 0) return "";
  snprintf(s_path, sizeof(s_path), "%s/%s", kDir, s_names[s_next]);
  s_next = (s_next + 1) % s_count;
  return s_path;
}

} // namespace assets
