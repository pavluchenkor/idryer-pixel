// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "icons.h"

#include <LittleFS.h>

#include "assets.h"

namespace icons {
namespace {
// Самый большой файл: заголовок 7 байт и все четыре размера с байтом стороны.
constexpr size_t kMaxFile = 7 + (1 + 8) + (1 + 32) + (1 + 72) + (1 + 128);
constexpr int kSlots = 12; // ячеек на экране не больше 12

struct Slot {
  char id[8];
  uint32_t used; // для вытеснения: давно не нужная уходит первой
  Set set;
  uint8_t data[kMaxFile];
};
Slot s_slots[kSlots];
uint32_t s_tick = 0;

// Разобрать файл в слоте. false — негоден.
bool parse(Slot &slot, size_t len) {
  const uint8_t *d = slot.data;
  if (len < 7 || d[0] != 'I' || d[1] != 1) return false;
  Set &s = slot.set;
  s.hasColor = d[2] & 1;
  s.r = d[3];
  s.g = d[4];
  s.b = d[5];
  s.count = 0;
  size_t pos = 7;
  for (int i = 0; i < d[6] && s.count < kMaxSizes; ++i) {
    if (pos >= len) return false;
    const uint8_t size = d[pos++];
    const uint8_t stride = (size + 7) / 8;
    if (!size || size > 32 || pos + size * stride > len) return false;
    s.sizes[s.count++] = {d + pos, size, stride};
    pos += size * stride;
  }
  // По возрастанию стороны: выбор размера идёт снизу вверх.
  for (int i = 1; i < s.count; ++i)
    for (int j = i; j > 0 && s.sizes[j - 1].size > s.sizes[j].size; --j) std::swap(s.sizes[j - 1], s.sizes[j]);
  return s.count > 0;
}
} // namespace

const Set *get(const char *id) {
  if (!id || !*id) return nullptr;
  ++s_tick;
  for (Slot &slot : s_slots)
    if (slot.id[0] && strcmp(slot.id, id) == 0) {
      slot.used = s_tick;
      return &slot.set;
    }
  // Номер файла не меняет содержимого: портал выдаёт новый номер правленой
  // иконке. Поэтому прочитанное не перечитывается.
  char path[assets::kPathLen];
  if (!assets::iconPath(id, path)) return nullptr;
  Slot *slot = &s_slots[0];
  for (Slot &s : s_slots)
    if (!s.id[0] || s.used < slot->used) slot = &s;
  slot->id[0] = 0;
  File f = LittleFS.open(path, "r");
  if (!f) return nullptr;
  const size_t len = f.read(slot->data, sizeof(slot->data));
  f.close();
  if (!parse(*slot, len)) return nullptr;
  strlcpy(slot->id, id, sizeof(slot->id));
  slot->used = s_tick;
  return &slot->set;
}

} // namespace icons
