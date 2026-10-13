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

int countFor(const char *target) {
  int n = 0;
  for (int i = 0; i < s_count; ++i)
    if (strcmp(s_screens[i].target, target) == 0) ++n;
  return n;
}

// Самый точный уровень, на котором для элемента есть экраны.
const char *targetOf(const char *id, const char *type) {
  if (*id && countFor(id) > 0) return id;
  if (*type && countFor(type) > 0) return type;
  return "*";
}
} // namespace

void load() {
  s_count = 0;
  File file = LittleFS.open("/layout.json", "r");
  if (!file) return;
  // Файл разбирается по одному экрану: целиком описание на 16 экранов заняло
  // бы в памяти десятки килобайт, а экран — около двух.
  if (!file.find("\"v\":1") || !file.find("\"screens\":[")) {
    file.close();
    return;
  }
  DynamicJsonDocument doc(3072);
  do {
    if (s_count >= kMaxScreens || deserializeJson(doc, file)) break;
    JsonObjectConst js = doc.as<JsonObjectConst>();
    Screen &screen = s_screens[s_count];
    strlcpy(screen.target, js["for"] | "*", sizeof(screen.target));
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
      cell.size = jc["s"] | 0;
      if (cell.size > 3) cell.size = 0;
      cell.label = jc["l"].isNull() ? -1 : (jc["l"].as<bool>() ? 1 : 0);
      screen.cells[screen.cellCount++] = cell;
    }
    if (screen.cellCount > 0) ++s_count;
  } while (file.findUntil(",", "]"));
  file.close();
  Serial.printf("[LAYOUT] screens loaded: %d\n", s_count);
}

int count(const char *id, const char *type) { return countFor(targetOf(id, type)); }

const Screen *screen(const char *id, const char *type, int index) {
  const char *target = targetOf(id, type);
  for (int i = 0; i < s_count; ++i)
    if (strcmp(s_screens[i].target, target) == 0 && index-- == 0) return &s_screens[i];
  return nullptr;
}

} // namespace layout
