// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "assets.h"

#include <LittleFS.h>
#include <hal/hal_types.h>
#include <pipe_receiver.h>


namespace assets {
namespace {
constexpr char kPartPath[] = "/.part";
// Свободное место, которое остаётся после приёма файла: LittleFS нужны блоки
// на служебные записи.
constexpr uint32_t kReserveBytes = 64 * 1024;
constexpr size_t kNameLen = 16;

// Список файлов меняет основной цикл, читает поток отрисовки. Замок держится
// коротко: папка читается без него.
SemaphoreHandle_t s_mutex = nullptr;

struct Lock {
  Lock() { xSemaphoreTake(s_mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mutex); }
};

// Папка файлов одного вида: анимации (/an, *.pxa) или иконки (/ic, *.ic).
// Имена файлов — номера от портала; список номеров уходит порталу в запросе ленты.
struct Store {
  const char *dir;
  const char *ext;
  int max;
  char (*names)[kNameLen];
  char *list;
  size_t listSize;
  int count;

  bool owns(const char *name) const {
    const size_t len = strlen(name), el = strlen(ext);
    return len > el && strcmp(name + len - el, ext) == 0;
  }

  // Сверить имена с папкой на месте, без второго списка: файлы, которые есть,
  // не пропадают из имён ни на миг. Замок — на одно имя, папка читается без него.
  void rescan() {
    static_assert(kMaxIcons <= 64 && kMaxFiles <= 64, "seen");
    uint64_t seen = 0;
    if (File d = LittleFS.open(dir))
      for (File f = d.openNextFile(); f; f = d.openNextFile()) {
        const char *name = f.name();
        if (f.isDirectory() || !owns(name) || strlen(name) >= kNameLen) continue;
        Lock lock;
        int i = 0;
        while (i < count && strcmp(names[i], name) != 0) ++i;
        if (i == max) continue;
        if (i == count) {
          strlcpy(names[i], name, kNameLen);
          ++count;
        }
        seen |= 1ULL << i;
      }
    {
      Lock lock;
      int n = 0;
      for (int i = 0; i < count; ++i) {
        if (!(seen >> i & 1)) continue;
        if (n != i) memcpy(names[n], names[i], kNameLen);
        ++n;
      }
      count = n;
    }
    buildList();
  }

  // Список читает только основной цикл (запрос ленты).
  void buildList() {
    list[0] = 0;
    // Список для портала: имена без расширения через запятую.
    size_t n = 0;
    for (int i = 0; i < count; ++i) {
      const size_t len = strlen(names[i]) - strlen(ext);
      if (n + len + 2 >= listSize) break;
      if (n) list[n++] = ',';
      memcpy(list + n, names[i], len);
      n += len;
      list[n] = 0;
    }
  }
};

char s_animNames[kMaxFiles][kNameLen];
char s_animList[200] = "";
char s_iconNames[kMaxIcons][kNameLen];
char s_iconList[400] = "";
Store s_anims{"/an", ".pxa", kMaxFiles, s_animNames, s_animList, sizeof(s_animList), 0};
Store s_icons{"/ic", ".ic", kMaxIcons, s_iconNames, s_iconList, sizeof(s_iconList), 0};

File s_part;
Store *s_into = nullptr; // куда идёт принимаемый файл
char s_target[kPathLen] = "";
bool s_receiving = false;
bool s_mounted = false;

// Имя файла от портала: только буквы, цифры, «-» и «_», расширение своего вида.
bool safeName(const Store &store, const char *name) {
  const size_t len = strlen(name), el = strlen(store.ext);
  if (len <= el || len >= kNameLen || !store.owns(name)) return false;
  for (size_t i = 0; i < len - el; ++i)
    if (!isalnum((unsigned char)name[i]) && name[i] != '-' && name[i] != '_') return false;
  return true;
}

bool sinkBegin(const char *name, uint32_t size, void *ctx) {
  Store &store = *static_cast<Store *>(ctx);
  uint32_t freeBytes = 0;
  // Порталу уходит одно слово refused, причина — в журнале.
  auto refuse = [&](const char *why) {
    HAL_LOG_WARN("ASSETS", "%s refused: %s, size=%u free=%u files=%d/%d", name, why, (unsigned)size, (unsigned)freeBytes,
                 store.count, store.max);
    return false;
  };
  if (!s_mounted) return refuse("not mounted");
  if (!safeName(store, name)) return refuse("bad name");
  freeBytes = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (freeBytes < size + kReserveBytes) return refuse("no space");
  char target[kPathLen];
  snprintf(target, sizeof(target), "%s/%s", store.dir, name);
  // Файл с таким именем заменяется; если файлов уже предел — отказ.
  if (!LittleFS.exists(target) && store.count >= store.max) return refuse("too many files");
  LittleFS.remove(kPartPath);
  s_part = LittleFS.open(kPartPath, "w");
  if (!s_part) return refuse("cannot open");
  s_into = &store;
  Lock lock;
  strlcpy(s_target, target, sizeof(s_target));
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
  if (s_into) s_into->rescan();
  Lock lock;
  s_receiving = false;
}

void removeIn(Store &store, const char *name) {
  char path[48];
  if (*name) {
    if (!safeName(store, name)) return;
    snprintf(path, sizeof(path), "%s/%s", store.dir, name);
    LittleFS.remove(path);
  } else {
    for (int i = 0; i < store.count; ++i) {
      snprintf(path, sizeof(path), "%s/%s", store.dir, store.names[i]);
      LittleFS.remove(path);
    }
  }
  store.rescan();
}

bool pathIn(const Store &store, const char *id, char (&out)[kPathLen]) {
  out[0] = 0;
  if (!id || !*id || !s_mutex) return false;
  const size_t len = strlen(id);
  Lock lock;
  for (int i = 0; i < store.count; ++i) {
    if (strncmp(store.names[i], id, len) != 0 || strcmp(store.names[i] + len, store.ext) != 0) continue;
    snprintf(out, sizeof(out), "%s/%s", store.dir, store.names[i]);
    // Файл как раз перезаписывается — пока не трогаем.
    if (!s_receiving || strcmp(s_target, out) != 0) return true;
    out[0] = 0;
    return false;
  }
  return false;
}
} // namespace

void begin(iDryer::Link &link) {
  if (!s_mutex) s_mutex = xSemaphoreCreateMutex();
  // Раздел в таблице называется littlefs; без имени LittleFS ищет «spiffs».
  s_mounted = LittleFS.begin(true, "/littlefs", 4, "littlefs");
  if (s_mounted) {
    LittleFS.mkdir(s_anims.dir);
    LittleFS.mkdir(s_icons.dir);
    // Недописанный файл от прерванной передачи (и прежнее место временного файла).
    LittleFS.remove(kPartPath);
    LittleFS.remove("/gif/.part");
    // Анимации GIF прежних прошивок: теперь .pxa, портал пришлёт заново.
    // Имена собираются до удаления: обход папки, из которой удаляют, ненадёжен.
    for (bool more = LittleFS.exists("/gif"); more;) {
      char old[kMaxFiles][48];
      int n = 0;
      File d = LittleFS.open("/gif");
      for (File f = d.openNextFile(); f && n < kMaxFiles; f = d.openNextFile())
        snprintf(old[n++], sizeof(old[0]), "/gif/%s", f.name());
      d.close();
      for (int i = 0; i < n; ++i) LittleFS.remove(old[i]);
      more = n == kMaxFiles;
    }
    LittleFS.rmdir("/gif");
    s_anims.rescan();
    s_icons.rescan();
    // Экраны из конструктора раньше хранились файлом; теперь приходят с лентой.
    LittleFS.remove("/layout.json");
  } else {
    Serial.println("[ASSETS] LittleFS mount failed");
  }

  idryer::PipeReceiver &pipe = idryer::PipeReceiver::instance();
  pipe.begin(&link);
  pipe.addSink("anim", {sinkBegin, sinkWrite, sinkEnd, &s_anims});
  pipe.addSink("icon", {sinkBegin, sinkWrite, sinkEnd, &s_icons});
}

void loop(uint32_t now) { idryer::PipeReceiver::instance().loop(now); }

void onDelete(JsonObjectConst args) {
  if (!s_mounted) return;
  const char *name = args["name"] | "";
  // Без имени — все файлы обоих видов; с именем — по расширению.
  if (!*name || s_anims.owns(name)) removeIn(s_anims, name);
  if (!*name || s_icons.owns(name)) removeIn(s_icons, name);
}

int count() { return s_anims.count; }

const char *list() { return s_anims.list; }

bool pathOf(const char *id, char (&out)[kPathLen]) { return pathIn(s_anims, id, out); }

const char *iconList() { return s_icons.list; }

bool iconPath(const char *id, char (&out)[kPathLen]) { return pathIn(s_icons, id, out); }

} // namespace assets
