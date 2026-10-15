// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "assets.h"

#include <LittleFS.h>
#include <pipe_receiver.h>
#include <utility>


namespace assets {
namespace {
constexpr char kDir[] = "/gif";
constexpr char kPartPath[] = "/gif/.part";
// Свободное место, которое остаётся после приёма файла: LittleFS нужны блоки
// на служебные записи.
constexpr uint32_t kReserveBytes = 64 * 1024;

char s_names[kMaxFiles][32];
int s_count = 0;
char s_hash[9] = "811c9dc5";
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
  // Сумма списка — для портала: FNV-1a по именам по алфавиту через \n.
  int order[kMaxFiles];
  for (int i = 0; i < s_count; ++i) order[i] = i;
  for (int i = 1; i < s_count; ++i)
    for (int j = i; j > 0 && strcmp(s_names[order[j - 1]], s_names[order[j]]) > 0; --j) std::swap(order[j - 1], order[j]);
  uint32_t hash = 0x811c9dc5;
  for (int i = 0; i < s_count; ++i) {
    if (i) hash = (hash ^ '\n') * 0x01000193;
    for (const char *c = s_names[order[i]]; *c; ++c) hash = (hash ^ (uint8_t)*c) * 0x01000193;
  }
  snprintf(s_hash, sizeof(s_hash), "%08lx", (unsigned long)hash);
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
} // namespace

void begin(iDryer::Link &link) {
  // Раздел в таблице называется littlefs; без имени LittleFS ищет «spiffs».
  s_mounted = LittleFS.begin(true, "/littlefs", 4, "littlefs");
  if (s_mounted) {
    LittleFS.mkdir(kDir);
    LittleFS.remove(kPartPath); // недописанный файл от прерванной передачи
    rescan();
    // Экраны из конструктора раньше хранились файлом; теперь приходят с лентой.
    LittleFS.remove("/layout.json");
  } else {
    Serial.println("[ASSETS] LittleFS mount failed");
  }

  idryer::PipeReceiver &pipe = idryer::PipeReceiver::instance();
  pipe.begin(&link);
  pipe.addSink("gif", {sinkBegin, sinkWrite, sinkEnd, nullptr});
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

const char *hash() { return s_hash; }

const char *pathOf(const char *name) {
  if (!name || !*name) return "";
  for (int i = 0; i < s_count; ++i) {
    if (strcmp(s_names[i], name) != 0) continue;
    snprintf(s_path, sizeof(s_path), "%s/%s", kDir, name);
    // Файл как раз перезаписывается — пока не трогаем.
    if (s_receiving && strcmp(s_target, s_path) == 0) return "";
    return s_path;
  }
  return "";
}

} // namespace assets
