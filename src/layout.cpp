// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "layout.h"
#include "backdrop.h"

namespace layout {
namespace {
// Строки сетки: начало и высота, в пикселях. Зазоров нет — отступ делает плашка.
constexpr uint8_t kRowY[5][4] = {{}, {}, {0, 16}, {0, 11, 22}, {0, 8, 16, 24}};
constexpr uint8_t kRowH[5][4] = {{}, {}, {16, 16}, {11, 11, 10}, {8, 8, 8, 8}};

bool kindOf(char c, Kind &kind) {
  switch (c) {
  case 'N': kind = Kind::Name; return true;
  case 'M': kind = Kind::Mode; return true;
  case 'T': kind = Kind::Temp; return true;
  case 'V': kind = Kind::Value; return true;
  case 'P': kind = Kind::Progress; return true;
  case 'C': kind = Kind::Chart; return true;
  case 'Y': kind = Kind::Icon; return true;
  case 'W': kind = Kind::Wifi; return true;
  case 'A': kind = Kind::Anim; return true;
  case 'X': kind = Kind::Text; return true;
  case 'B': kind = Kind::Plate; return true;
  default: return false;
  }
}

Field fieldOf(char c) {
  switch (c) {
  case 't': return Field::Temp;
  case 'T': return Field::Target;
  case 'h': return Field::Hum;
  case 'H': return Field::HeaterTemp;
  case 'p': return Field::Power;
  case 'f': return Field::Fan;
  case 'v': return Field::Vent;
  case 's': return Field::Signal;
  case 'r': return Field::Remain;
  case 'e': return Field::Elapsed;
  case '1': return Field::Weight1;
  case '2': return Field::Weight2;
  case '3': return Field::Weight3;
  case '4': return Field::Weight4;
  case 'w': return Field::WeightSum;
  case 'x': return Field::Source;
  case 'g': return Field::Progress;
  case 'n': return Field::Name;
  default: return Field::None;
  }
}

// Ссылка на поле: .N — значение v<N> из пакета, иначе буква поля. Сдвигает указатель.
bool refOf(const char *&p, Field &field, uint8_t &slot) {
  if (*p == '.') {
    int n = 0;
    for (++p; *p >= '0' && *p <= '9' && n < 100; ++p) n = n * 10 + (*p - '0');
    if (n < 1 || n > kMaxSlots) return false;
    field = Field::Slot;
    slot = (uint8_t)n;
    return true;
  }
  field = fieldOf(*p);
  if (field == Field::None) return false;
  ++p;
  return true;
}

int hexOf(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Шесть шестнадцатеричных цифр → цвет. Сдвигает указатель за цифры.
bool colorOf(const char *&p, Color &out) {
  int v[6];
  for (int i = 0; i < 6; ++i)
    if ((v[i] = hexOf(p[i])) < 0) return false;
  out = {(uint8_t)(v[0] * 16 + v[1]), (uint8_t)(v[2] * 16 + v[3]), (uint8_t)(v[4] * 16 + v[5])};
  p += 6;
  return true;
}
} // namespace

bool parse(const char *text, Screen &out) {
  out = Screen();
  out.gifCell = -1;
  const int rows = text[0] - '0';
  if (rows < 2 || rows > 4) return false;
  out.rows = rows;
  const char *p = text + 1;
  // Фон — анимация: «@имя.gif» до двоеточия.
  if (*p == '@') {
    size_t n = 0;
    for (++p; *p && *p != ':' && *p != '~' && *p != '?' && *p != '*'; ++p) {
      const bool ok = isalnum((unsigned char)*p) || *p == '_' || *p == '-' || *p == '.';
      if (!ok || n + 1 >= sizeof(out.bg)) return false;
      out.bg[n++] = *p;
    }
    out.bg[n] = 0;
  } else if (*p == '%') {
    // Системный фон — математикой (backdrop.h): «%s» и три цвета по шесть цифр.
    if (!backdrop::styleKnown(p[1])) return false;
    out.backdrop = p[1];
    p += 2;
    for (Color &c : out.bdc)
      if (!colorOf(p, c)) return false;
    out.backdropColors = true;
  }
  // Эффект поверх экрана: «~d». Незнакомый — не рисуется.
  if (*p == '~') {
    ++p;
    if (*p == 'd' || *p == 'h' || *p == 'v' || *p == 'r') out.fx = *p;
    if (*p && *p != ':' && *p != '?' && *p != '*') ++p;
  }
  // Условие показа: «?1=DRYING&2>40».
  if (*p == '?') {
    ++p;
    char join = 0;
    for (;;) {
      if (out.when.count >= kMaxTerms) return false;
      CondTerm &t = out.when.terms[out.when.count];
      const int slot = p[0] >= '1' && p[0] <= '9' ? p[0] - '0' : p[0] >= 'a' && p[0] <= 'g' ? p[0] - 'a' + 10 : -1;
      if (slot < 1 || slot > kMaxSlots) return false;
      t.slot = (uint8_t)slot;
      switch (p[1]) {
      case '=': t.op = CondOp::Eq; break;
      case '!': t.op = CondOp::Ne; break;
      case '>': t.op = CondOp::Gt; break;
      case '<': t.op = CondOp::Lt; break;
      case '}': t.op = CondOp::Ge; break;
      case '{': t.op = CondOp::Le; break;
      case 'e': t.op = CondOp::Empty; break;
      case 'n': t.op = CondOp::Filled; break;
      case '%': t.op = CondOp::Mod; break;
      default: return false;
      }
      p += 2;
      size_t n = 0;
      for (; *p && *p != '&' && *p != '|' && *p != '*' && *p != ':'; ++p) {
        if (n + 1 >= sizeof(t.text)) return false;
        t.text[n++] = *p;
      }
      t.text[n] = 0;
      char *end = nullptr;
      t.num = strtof(t.text, &end);
      t.numeric = n > 0 && end && !*end;
      if (t.op == CondOp::Mod && (!t.numeric || t.num < 1)) return false;
      ++out.when.count;
      if (*p != '&' && *p != '|') break;
      if (join && join != *p) return false; // связка одна на всё условие
      join = *p;
      ++p;
    }
    out.when.any = join == '|';
  }
  // Звук при появлении экрана: «*info».
  if (*p == '*') {
    size_t n = 0;
    for (++p; *p && *p != ':'; ++p) {
      if (!(isalnum((unsigned char)*p) || *p == '_') || n + 1 >= sizeof(out.sound)) return false;
      out.sound[n++] = *p;
    }
    out.sound[n] = 0;
  }
  if (*p != ':') return false;
  ++p;
  while (*p && out.cellCount < kMaxCells) {
    Cell cell{};
    cell.label = -1;
    cell.align = 1;
    cell.depth = 5;
    cell.textAt = 255;
    cell.unit2At = 255;
    cell.capAt = 255;
    for (int i = 0; i < 4; ++i)
      if (p[i] < '0' || p[i] > '9') return false;
    cell.x = p[0] - '0';
    cell.y = p[1] - '0';
    cell.w = p[2] - '0';
    cell.h = p[3] - '0';
    if (cell.w < 1 || cell.h < 1 || cell.x + cell.w > 4 || cell.y + cell.h > rows) return false;
    // I и E — старая запись «осталось» и «прошло»: теперь это поля значения.
    const bool oldTime = p[4] == 'I' || p[4] == 'E';
    if (oldTime) {
      cell.kind = Kind::Value;
      cell.field = p[4] == 'I' ? Field::Remain : Field::Elapsed;
    } else if (!kindOf(p[4], cell.kind)) {
      return false;
    }
    p += 5;
    if (oldTime) {
    } else if ((cell.kind == Kind::Value || cell.kind == Kind::Plate) && *p == '.') {
      // Поле-путь: номер значения в пакете элемента.
      int n = 0;
      for (++p; *p >= '0' && *p <= '9' && n < 100; ++p) n = n * 10 + (*p - '0');
      if (n < 1 || n > kMaxSlots) return false;
      cell.field = Field::Slot;
      cell.slot = (uint8_t)n;
    } else if (cell.kind == Kind::Progress && *p == '.') {
      int n = 0;
      for (++p; *p >= '0' && *p <= '9' && n < 100; ++p) n = n * 10 + (*p - '0');
      if (n < 1 || n > kMaxSlots) return false;
      cell.field = Field::Slot;
      cell.slot = (uint8_t)n;
    } else if (cell.kind == Kind::Value || cell.kind == Kind::Chart || cell.kind == Kind::Plate) {
      cell.field = fieldOf(*p);
      if (cell.field == Field::None) return false;
      ++p;
    } else if (cell.kind == Kind::Anim) {
      // Имя файла — до конца ячейки. Анимация на экране одна.
      if (out.bg[0]) return false;
      size_t n = 0;
      for (; *p && *p != ';'; ++p) {
        const bool ok = isalnum((unsigned char)*p) || *p == '_' || *p == '-' || *p == '.';
        if (!ok || n + 1 >= sizeof(out.bg)) return false;
        out.bg[n++] = *p;
      }
      out.bg[n] = 0;
      out.gifCell = out.cellCount;
    } else if (cell.kind == Kind::Icon) {
      // Код иконки — две строчные буквы; какой именно набор знает прошивка.
      for (int i = 0; i < 2; ++i, ++p) {
        if (*p < 'a' || *p > 'z') return false;
        cell.icon[i] = *p;
      }
    }
    // Свойства — до конца ячейки. Незнакомое свойство пропускается: описание
    // от более нового портала остаётся рабочим.
    while (*p && *p != ';') {
      const char key = *p++;
      if (key == '\'' && (cell.kind == Kind::Text || cell.kind == Kind::Value || cell.kind == Kind::Progress ||
                          cell.kind == Kind::Plate)) {
        // Текст — до конца ячейки, в общий запас экрана.
        size_t at = 0;
        while (at < sizeof(out.text) && out.text[at]) at += strlen(out.text + at) + 1;
        size_t n = 0;
        for (; *p && *p != ';'; ++p)
          if (at + n + 1 < sizeof(out.text) && n < 24) out.text[at + n++] = *p;
        if (at + n >= sizeof(out.text)) return false;
        out.text[at + n] = 0;
        cell.textAt = (uint8_t)at;
        // Плашка: «основное|второе» — вторая единица отдельной строкой.
        if (cell.kind == Kind::Plate) {
          uint8_t *slots[2] = {&cell.unit2At, &cell.capAt};
          int found = 0;
          for (size_t i = 0; i < n && found < 2; ++i)
            if (out.text[at + i] == '|') {
              out.text[at + i] = 0;
              *slots[found++] = (uint8_t)(at + i + 1);
            }
        }
        break;
      }
      if (key == '#') {
        if (!(cell.hasColor = colorOf(p, cell.color))) return false;
      } else if (key == 't' && *p == '#') {
        ++p;
        if (!(cell.hasTextColor = colorOf(p, cell.textColor))) return false;
      } else if (key == '%') {
        if (!p[0] || p[0] == ';' || !p[1] || p[1] == ';') return false;
        cell.backdrop[0] = p[0];
        cell.backdrop[1] = p[1];
        p += 2;
      } else if (key == 'j') {
        size_t n = 0;
        for (; (isdigit((unsigned char)*p) || (*p >= 'a' && *p <= 'z')); ++p) {
          if (n + 1 >= sizeof(cell.iconFile)) return false;
          cell.iconFile[n++] = *p;
        }
        if (!n) return false;
        cell.iconFile[n] = 0;
      } else if (key == 'y') {
        for (int i = 0; i < 2; ++i, ++p) {
          if (*p < 'a' || *p > 'z') return false;
          cell.icon[i] = *p;
        }
      } else if (key == 'e' && cell.kind == Kind::Plate) {
        if (!refOf(p, cell.field2, cell.slot2)) return false;
      } else if (key == 'q' && cell.kind == Kind::Plate) {
        if (!refOf(p, cell.barField, cell.barSlot)) return false;
      } else if (key == 'g' && (*p == 'd' || *p == 'h' || *p == 'v' || *p == 'r')) {
        cell.shine = *p++;
      } else if (*p >= '0' && *p <= '9') {
        const uint8_t value = *p++ - '0';
        if (key == 's' && value <= 8) cell.size = value;
        else if (key == 'l') cell.label = value ? 1 : 0;
        else if (key == 'm' && value <= 7) cell.member = value;
        else if (key == 'a' && value <= 2) cell.align = value;
        else if (key == 'd') cell.depth = value;
        else if (key == 'b' && value <= 2) cell.back = value;
        else if (key == 'r') cell.modeColor = value != 0;
        else if (key == 'k' && value <= 2) cell.format = value;
        else if (key == 'z' && value <= 4) cell.variant = value;
      }
    }
    out.cells[out.cellCount++] = cell;
    if (*p == ';') ++p;
  }
  // Экран из одной анимации — без ячеек.
  return out.cellCount > 0 || out.bg[0] || out.backdropColors;
}

Box boxOf(const Cell &cell, uint8_t rows) {
  const uint8_t last = cell.y + cell.h - 1;
  const int y = kRowY[rows][cell.y];
  return {cell.x * 32, y, cell.w * 32, kRowY[rows][last] + kRowH[rows][last] - y};
}

} // namespace layout
