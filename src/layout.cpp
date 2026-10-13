// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "layout.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

namespace layout {
namespace {
Screen s_screens[kMaxScreens];
int s_count = 0;

struct KindName { const char *name; Kind kind; };
constexpr KindName kKinds[] = {
    {"name", Kind::Name},       {"mode", Kind::Mode},         {"temp", Kind::Temp},
    {"value", Kind::Value},     {"time", Kind::Time},         {"elapsed", Kind::Elapsed},
    {"progress", Kind::Progress}, {"chart", Kind::Chart},
};
struct FieldName { const char *name; Field field; };
constexpr FieldName kFields[] = {
    {"t", Field::Temp},     {"tt", Field::Target},  {"h", Field::Hum},
    {"ht", Field::HeaterTemp}, {"p", Field::Power}, {"fan", Field::Fan},
    {"vent", Field::Vent},  {"w1", Field::Weight1}, {"w2", Field::Weight2},
    {"w3", Field::Weight3}, {"w4", Field::Weight4}, {"w", Field::WeightSum},
};

bool matches(const Screen &s, const char *type) {
  return strcmp(s.type, "*") == 0 || strcmp(s.type, type) == 0;
}
} // namespace

void load() {
  s_count = 0;
  File file = LittleFS.open("/layout.json", "r");
  if (!file) return;
  DynamicJsonDocument doc(8192);
  const DeserializationError err = deserializeJson(doc, file);
  file.close();
  if (err || (doc["v"] | 0) != 1) return;

  for (JsonObjectConst js : doc["screens"].as<JsonArrayConst>()) {
    if (s_count >= kMaxScreens) break;
    Screen &screen = s_screens[s_count];
    strlcpy(screen.type, js["for"] | "*", sizeof(screen.type));
    screen.cellCount = 0;
    for (JsonObjectConst jc : js["cells"].as<JsonArrayConst>()) {
      if (screen.cellCount >= kMaxCells) break;
      Cell cell{};
      cell.x = jc["x"] | 0;
      cell.y = jc["y"] | 0;
      cell.w = jc["w"] | 1;
      cell.h = jc["h"] | 1;
      // Ячейка, выходящая за сетку 4×3, отбрасывается.
      if (cell.w < 1 || cell.h < 1 || cell.x + cell.w > 4 || cell.y + cell.h > 3) continue;
      const char *kind = jc["k"] | "";
      const char *field = jc["f"] | "";
      bool known = false;
      for (const KindName &k : kKinds)
        if (strcmp(k.name, kind) == 0) { cell.kind = k.kind; known = true; }
      if (!known) continue;
      cell.field = Field::None;
      for (const FieldName &f : kFields)
        if (strcmp(f.name, field) == 0) cell.field = f.field;
      screen.cells[screen.cellCount++] = cell;
    }
    if (screen.cellCount > 0) ++s_count;
  }
}

int count(const char *type) {
  int n = 0;
  for (int i = 0; i < s_count; ++i)
    if (matches(s_screens[i], type)) ++n;
  return n;
}

const Screen *screen(const char *type, int index) {
  for (int i = 0; i < s_count; ++i)
    if (matches(s_screens[i], type) && index-- == 0) return &s_screens[i];
  return nullptr;
}

} // namespace layout
