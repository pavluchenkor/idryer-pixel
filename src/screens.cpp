// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#include "screens.h"
#include "backdrop.h"
#include "icons.h"

#include <BusyBold10.h>
#include <BusyBold7.h>
#include <BusyCondensed7.h>
#include <BusyRegular9.h>
#include <BusyRegular5.h>
#include <BusyRegular7.h>
#include <BusySuperscript7.h>
#include <BusyTiny.h>
#include "_generated/pixel_icons.h"

namespace screens {
namespace {
using pk::Rgb;

constexpr Rgb kWhite = {255, 255, 255};
constexpr Rgb kDim = {190, 190, 190};
constexpr Rgb kGrey = {120, 120, 126};
constexpr Rgb kOff = {70, 70, 74};
constexpr Rgb kBlue = {100, 210, 255};
constexpr Rgb kOrange = {255, 159, 10};
constexpr Rgb kRed = {255, 69, 58};
constexpr Rgb kGreen = {48, 209, 88};
constexpr Rgb kHotTop = {255, 159, 10}, kHotBottom = {163, 38, 0};
constexpr Rgb kIdleTop = {58, 74, 102}, kIdleBottom = {20, 26, 38};
constexpr Rgb kFaultTop = {255, 69, 58}, kFaultBottom = {130, 16, 10};

constexpr int kColX[4] = {0, 32, 64, 96};
constexpr int kRowY[3] = {0, 11, 22};

// То, что экранам нужно знать о камере, в готовом для показа виде.
struct View {
  const feed::Member &item;
  bool active, fault;
  float progress;              // 0…1; меньше нуля — длительность не задана
  int32_t elapsedS, remainMin; // меньше нуля — неизвестно
};

View makeView(const feed::Member &item, uint32_t receivedMs, uint32_t now) {
  View v{item};
  v.active = feed::isActive(item.mode);
  v.fault = strcmp(item.mode, "FAULT") == 0;
  // Между пакетами время сессии досчитывается на панели.
  v.elapsedS = item.elapsedS < 0 ? -1
             : item.elapsedS + (v.active ? (int32_t)((now - receivedMs) / 1000) : 0);
  v.progress = -1;
  v.remainMin = -1;
  if (v.active && v.elapsedS >= 0 && item.durationMin > 0) {
    const int32_t totalS = item.durationMin * 60;
    v.progress = min(1.0f, (float)v.elapsedS / totalS);
    v.remainMin = max((int32_t)0, (totalS - v.elapsedS + 59) / 60);
  }
  return v;
}

// Тень под всеми текстами: тёмная подложка со сдвигом на пиксель вправо-вниз.
// Отрывает текст от плашки и заливки; на чёрном не видна. То же в предпросмотре.
constexpr uint8_t kTextShadow = 90;

void textIn(pk::Canvas &c, const GFXfont *font, int x, int y, int w, int h, const char *str,
            Rgb color, pk::Align align = pk::Align::Center) {
  const pk::TextBounds b = pk::measureText(font, str);
  const int top = y + (h - b.height) / 2;
  const int left = align == pk::Align::Center ? x + (w - b.width) / 2
                 : align == pk::Align::Right ? x + w - b.width : x;
  pk::drawText(c, font, left, top, str, color, 255, kTextShadow);
}

// Короткое название режима: в ячейку должно входить целиком.
const char *modeLabel(const char *mode) {
  if (strcmp(mode, "LIGHT_ANIMATION") == 0) return "LIGHT";
  if (strcmp(mode, "UNKNOWN") == 0 || !*mode) return "--";
  return mode;
}

pk::Paint modePaint(const View &v, Rgb idleTop, Rgb idleBottom) {
  if (v.fault) return pk::Paint::gradient(kFaultTop, kFaultBottom, pk::Dir::Vertical);
  return v.active ? pk::Paint::gradient(kHotTop, kHotBottom, pk::Dir::Vertical)
                  : pk::Paint::gradient(idleTop, idleBottom, pk::Dir::Vertical);
}

// Кривая графика в общей шкале lo…hi. fill — заливка под линией.
void drawCurve(pk::Canvas &c, int x, int y, int w, int h, const feed::Graph &g, float lo, float hi,
               Rgb color, bool fill, uint32_t now) {
  const int n = g.count;
  if (n < 2) return;
  int prevY = -1;
  for (int px = 0; px < w; ++px) {
    // Значение в столбце: линейно между двумя соседними точками.
    const float pos = (float)px * (n - 1) / (w - 1);
    const int i = (int)pos;
    const float frac = pos - i;
    const float value = i + 1 < n ? g.at(i) * (1 - frac) + g.at(i + 1) * frac : g.at(n - 1);
    const int py = y + (h - 1) - (int)lroundf((value - lo) / (hi - lo) * (h - 1));

    if (fill) {
      for (int fy = py + 1; fy < y + h; ++fy) c.blend(x + px, fy, color, 80 - 65 * (fy - py) / h);
    }
    // На ровном участке линия — одна точка; отрезок нужен только при скачке
    // больше чем на пиксель, чтобы кривая не рвалась.
    const int from = (prevY < 0 || prevY == py) ? py : (prevY < py ? prevY + 1 : prevY - 1);
    const int top = from < py ? from : py, bottom = from < py ? py : from;
    for (int ly = top; ly <= bottom; ++ly) c.blend(x + px, ly, pk::lighten(color, 60), 255);
    prevY = py;
  }
  // Точка «сейчас»: мягко пульсирует.
  const int alpha = pk::pulse(now, 1200, 150);
  for (int dy = -1; dy <= 1; ++dy)
    for (int dx = -1; dx <= 1; ++dx)
      c.add(x + w - 1 + dx, prevY + dy, kWhite, (dx == 0 && dy == 0) ? 255 : alpha / 3);
}

} // namespace

// ── Экраны из конструктора ───────────────────────────────────────────────────

namespace {
using layout::Box;
using layout::Field;
using layout::Kind;

const feed::Graph *graphOf(const feed::Item &item, Field field) {
  switch (field) {
  case Field::Temp: return &item.graph[feed::GraphTemp];
  case Field::HeaterTemp: return &item.graph[feed::GraphHeaterTemp];
  case Field::Hum: return &item.graph[feed::GraphHum];
  case Field::Weight1: case Field::Weight2: case Field::Weight3: case Field::Weight4:
  case Field::WeightSum: return &item.graph[feed::GraphWeight];
  default: return nullptr;
  }
}

// Значение поля как текст: подпись, само значение и цвет. has == false —
// значения в пакете нет, рисуется прочерк.
struct FieldText {
  const char *label;
  char text[25]; // до 24 символов: значение внешнего источника
  Rgb color;
  bool has;
};

FieldText fieldText(const feed::Member &it, Field field, const View &v) {
  FieldText r{"", "--", kOff, false};
  auto number = [&](const char *label, bool has, float value, const char *unit, Rgb color) {
    r.label = label;
    r.has = has;
    if (has) {
      snprintf(r.text, sizeof(r.text), "%d%s", (int)lroundf(value), unit);
      r.color = color;
    }
  };
  auto flag = [&](const char *label, bool has, bool on, const char *yes, const char *no) {
    r.label = label;
    r.has = has;
    if (has) {
      strlcpy(r.text, on ? yes : no, sizeof(r.text));
      r.color = on ? kGreen : kOff;
    }
  };
  const int w = (int)field - (int)Field::Weight1;
  switch (field) {
  case Field::Temp: number("TEMP", it.hasTemp, it.temp, "C", kOrange); break;
  case Field::Target: number("TARGET", it.hasTarget, it.target, "C", kDim); break;
  case Field::Hum: number("RH", it.hasHum, it.hum, "%", kBlue); break;
  case Field::HeaterTemp: number("HEATER", it.hasHeaterTemp, it.heaterTemp, "C", kRed); break;
  case Field::Power: number("HEAT", it.hasPower, it.power, "%", it.power > 0 ? kOrange : kOff); break;
  case Field::Fan: flag("FAN", it.hasFan, it.fan, "ON", "OFF"); break;
  case Field::Vent: flag("VENT", it.hasVent, it.vent, "OPEN", "SHUT"); break;
  case Field::Signal: number("WIFI", it.hasRssi, it.rssi, "", kDim); break;
  case Field::Remain:
    r.label = "LEFT";
    r.has = v.remainMin >= 0;
    if (r.has) {
      snprintf(r.text, sizeof(r.text), "%d:%02d", (int)(v.remainMin / 60), (int)(v.remainMin % 60));
      r.color = kWhite;
    } else {
      strlcpy(r.text, "--:--", sizeof(r.text));
    }
    break;
  case Field::Elapsed:
    r.label = "ELAPSED";
    r.has = v.elapsedS >= 0;
    if (r.has) {
      snprintf(r.text, sizeof(r.text), "%ld:%02ld", (long)(v.elapsedS / 3600), (long)(v.elapsedS / 60 % 60));
      r.color = kWhite;
    } else {
      strlcpy(r.text, "--:--", sizeof(r.text));
    }
    break;
  case Field::Weight1: case Field::Weight2: case Field::Weight3: case Field::Weight4: {
    static const char *const labels[] = {"W1", "W2", "W3", "W4"};
    number(labels[w], w < it.weightCount, w < it.weightCount ? it.weight[w] : 0, "", kGreen);
    break;
  }
  case Field::WeightSum: {
    float total = 0;
    for (int i = 0; i < it.weightCount; ++i) total += it.weight[i];
    number("WEIGHT", it.weightCount > 0, total, "", kGreen);
    break;
  }
  case Field::Progress: number("PROGRESS", v.progress >= 0, v.progress * 100, "%", kOrange); break;
  case Field::Name:
    r.label = "NAME";
    r.has = it.name[0] != 0;
    if (r.has) {
      strlcpy(r.text, it.name, sizeof(r.text));
      r.color = kWhite;
    }
    break;
  case Field::Source:
    r.label = "VALUE";
    r.has = it.source[0] != 0;
    if (r.has) {
      strlcpy(r.text, it.source, sizeof(r.text));
      r.color = kWhite;
    }
    break;
  default: break;
  }
  return r;
}

Rgb rgbOf(const layout::Color &c) { return {c.r, c.g, c.b}; }

// Значение ссылки виджета (поле устройства или поле-путь): число отдельно от
// единицы («55C» → «55» и «C»). has == false — значения нет.
struct RefText {
  char num[25];
  char unit[4];
  bool has;
};

RefText refText(const feed::Item &item, const feed::Member &it, const View &v, Field field, uint8_t slot, uint8_t format) {
  RefText r{"--", "", false};
  if (field == Field::None) return r;
  if (field == Field::Slot) {
    const feed::SlotValue &s = item.slots[slot - 1];
    if (!s.has) return r;
    r.has = true;
    if (s.isText) {
      strlcpy(r.num, s.text, sizeof(r.num));
    } else if (format) {
      const long sec = max(0L, lroundf(s.num));
      if (format == 1) snprintf(r.num, sizeof(r.num), "%ld:%02ld", (sec + 59) / 60 / 60, (sec + 59) / 60 % 60);
      else snprintf(r.num, sizeof(r.num), "%ld:%02ld", sec / 60, sec % 60);
    } else {
      snprintf(r.num, sizeof(r.num), "%d", (int)lroundf(s.num));
    }
    return r;
  }
  const FieldText f = fieldText(it, field, v);
  if (!f.has) return r;
  r.has = true;
  strlcpy(r.num, f.text, sizeof(r.num));
  const size_t n = strlen(r.num);
  size_t k = n;
  while (k > 0 && !isdigit((unsigned char)r.num[k - 1])) --k;
  // Единица — только то, что дописывает fieldText: «C» или «%».
  if (k > 0 && k < n && n - k == 1 && (r.num[k] == 'C' || r.num[k] == '%') &&
      (isdigit((unsigned char)r.num[0]) || r.num[0] == '-')) {
    strlcpy(r.unit, r.num + k, sizeof(r.unit));
    r.num[k] = 0;
  }
  return r;
}

// Доля полосы виджета, 0…1; меньше нуля — полосы нет или значения нет.
float refShare(const feed::Item &item, const feed::Member &it, const View &v, Field field, uint8_t slot) {
  if (field == Field::None) return -1;
  if (field == Field::Slot) {
    const feed::SlotValue &s = item.slots[slot - 1];
    return s.has && !s.isText ? constrain(s.num, 0.0f, 100.0f) / 100.0f : -1;
  }
  if (field == Field::Progress) return v.progress;
  if (field == Field::Hum) return it.hasHum ? constrain(it.hum, 0.0f, 100.0f) / 100.0f : -1;
  if (field == Field::Power) return it.hasPower ? constrain(it.power, 0.0f, 100.0f) / 100.0f : -1;
  return -1;
}

// Заливка плашки: на цвет накладывается маска яркости — сверху светлее, книзу
// темнее. depth 0…9 — глубина маски; 5 — как у встроенных экранов.
pk::Paint maskPaint(Rgb base, uint8_t depth) {
  return pk::Paint::gradient(pk::lighten(base, min(255, 4 * depth)), pk::darken(base, min(255, 23 * depth)),
                             pk::Dir::Vertical);
}

// Плашка не доходит на пиксель до соседа справа и снизу: сетка без зазоров,
// отступ делает сама плашка. У края экрана — до края.
Box plateBox(const Box &b, const layout::Cell &cell, uint8_t rows) {
  return {b.x, b.y, b.w - (cell.x + cell.w < 4 ? 1 : 0), b.h - (cell.y + cell.h < rows ? 1 : 0)};
}

// Цвет по режиму: в работе оранжевый, в простое серый, при ошибке красный.
Rgb modeFlat(const View &v) { return v.fault ? Rgb{192, 42, 34} : v.active ? Rgb{209, 98, 5} : Rgb{58, 58, 60}; }
Rgb modeText(const View &v) { return v.fault ? kRed : v.active ? kOrange : kGrey; }

// Утверждённые шрифты панели по возрастанию: номер — то, что задаёт
// конструктор (s1…s8). Тот же набор у предпросмотра на портале.
struct FontStep {
  const GFXfont *font;
  uint8_t scale;
};
constexpr FontStep kFonts[] = {
    {nullptr, 1},       {&BusyTiny, 1},   {&BusyRegular5, 1}, {&BusyCondensed7, 1}, {&BusyRegular7, 1},
    {&BusyBold7, 1},    {&BusyRegular9, 1}, {&BusyBold10, 1},  {&BusyBold10, 2},
};

// Шрифт по ячейке, когда в конструкторе он не выбран.
uint8_t autoFont(const Box &b) { return b.h >= 21 ? 7 : b.h >= 10 ? 5 : 2; }

// Выбранный шрифт, а если он не помещается в ячейку — следующий меньший.
uint8_t fitFont(uint8_t wanted, const Box &b, int height, const char *text) {
  uint8_t s = wanted;
  while (s > 1) {
    const pk::TextBounds m = pk::measureText(kFonts[s].font, text, kFonts[s].scale);
    if (m.width <= b.w - 2 && m.height <= height) break;
    --s;
  }
  return s;
}

// Для текста (слова, а не числа): шрифт уменьшается только по высоте, по ширине —
// бегущая строка, как у имени.
uint8_t fitFontHeight(uint8_t wanted, int height, const char *text) {
  uint8_t s = wanted;
  while (s > 1 && pk::measureText(kFonts[s].font, text, kFonts[s].scale).height > height) --s;
  return s;
}

// Текст элемента. Подпись занимает верхнюю строку. То же правило у
// предпросмотра на портале (frontend-v2/src/components/device/pixel/render.ts).
// Иконка из набора контракта в натуральную величину.
// scale — увеличение 1…4; clip — рамка, за которую не выходит тень (нет — без рамки).
void drawIcon(pk::Canvas &c, const idryer::PixelIcon &icon, int left, int top, Rgb color, int scale = 1,
              const layout::Box *clip = nullptr) {
  // Сначала тень, как у текста: тёмная подложка со сдвигом на пиксель.
  for (int pass = 0; pass < 2; ++pass)
    for (int iy = 0; iy < icon.height; ++iy)
      for (int ix = 0; ix < icon.width; ++ix) {
        if (!(icon.rows[iy] & (0x8000 >> ix))) continue;
        for (int sy = 0; sy < scale; ++sy)
          for (int sx = 0; sx < scale; ++sx) {
            const int x = left + ix * scale + sx, y = top + iy * scale + sy;
            if (pass == 1) {
              c.blend(x, y, color, 255);
            } else if (!clip || (x + 1 < clip->x + clip->w && y + 1 < clip->y + clip->h)) {
              c.shade(x + 1, y + 1, kTextShadow);
            }
          }
      }
}

// Иконка ячейки, готовая к рисованию: встроенная (yXX) или из файла (jNNN).
struct CellIcon {
  const uint8_t *bits = nullptr; // строки по stride байт, старший бит — левая точка
  int w = 0, h = 0, stride = 0, scale = 1;
  bool hasColor = false;
  Rgb color{};
  uint8_t own[32]; // встроенная иконка, переведённая в байты
  int width() const { return w * scale; }
  int height() const { return h * scale; }
};

// Иконка ячейки не больше limit точек по высоте и ширине. Встроенная
// увеличивается в 1…4 раза; из файла берётся наибольший размер набора, что
// помещается, а если не помещается ни один — наименьший. false — иконки нет
// (или файл ещё не доставлен).
bool pickIcon(const layout::Cell &cell, int limit, CellIcon &out) {
  if (cell.iconFile[0]) {
    const icons::Set *set = icons::get(cell.iconFile);
    if (!set) return false;
    const icons::Bitmap *best = &set->sizes[0];
    for (int i = 1; i < set->count; ++i)
      if (set->sizes[i].size <= limit) best = &set->sizes[i];
    out.bits = best->bits;
    out.w = out.h = best->size;
    out.stride = best->stride;
    out.scale = 1;
    out.hasColor = set->hasColor;
    out.color = {set->r, set->g, set->b};
    return true;
  }
  const idryer::PixelIcon *icon = cell.icon[0] ? idryer::pixelIconOf(cell.icon) : nullptr;
  if (!icon) return false;
  for (int y = 0; y < icon->height && y < 16; ++y) {
    out.own[y * 2] = icon->rows[y] >> 8;
    out.own[y * 2 + 1] = icon->rows[y] & 0xff;
  }
  out.bits = out.own;
  out.w = icon->width;
  out.h = icon->height;
  out.stride = 2;
  out.scale = max(1, min(4, limit / max(out.w, out.h)));
  out.hasColor = false;
  return true;
}

// clip — рамка, за которую не выходит тень (нет — без рамки).
void drawCellIcon(pk::Canvas &c, const CellIcon &icon, int left, int top, Rgb color, const Box *clip = nullptr) {
  const int k = icon.scale;
  for (int pass = 0; pass < 2; ++pass)
    for (int iy = 0; iy < icon.h; ++iy)
      for (int ix = 0; ix < icon.w; ++ix) {
        if (!(icon.bits[iy * icon.stride + (ix >> 3)] & (0x80 >> (ix & 7)))) continue;
        for (int sy = 0; sy < k; ++sy)
          for (int sx = 0; sx < k; ++sx) {
            const int x = left + ix * k + sx, y = top + iy * k + sy;
            if (pass == 1) {
              c.blend(x, y, color, 255);
            } else if (!clip || (x + 1 < clip->x + clip->w && y + 1 < clip->y + clip->h)) {
              c.shade(x + 1, y + 1, kTextShadow);
            }
          }
      }
}

// Цвет иконки: свой цвет текста ячейки, иначе свой цвет иконки (логотип), иначе как текст.
Rgb iconColor(const CellIcon &icon, const layout::Cell &cell, Rgb color) {
  return icon.hasColor && !cell.hasTextColor ? icon.color : color;
}

// Иконка без текста — по центру рамки, наибольшая, что помещается.
void iconIn(pk::Canvas &c, const layout::Cell &cell, const Box &b, Rgb color) {
  CellIcon icon;
  if (!pickIcon(cell, min(b.w, b.h), icon)) return;
  drawCellIcon(c, icon, b.x + (b.w - icon.width()) / 2, b.y + (b.h - icon.height()) / 2, iconColor(icon, cell, color), &b);
}

void sizedText(pk::Canvas &c, const Box &cellBox, const char *text, Rgb color, const layout::Cell &cell,
               const char *label = nullptr, const char *unit = nullptr, bool scroll = false, uint32_t now = 0,
               bool unitFirst = false) {
  // На плашке текст дышит: пиксель сверху и снизу. 7-пиксельные шрифты на
  // 8-пиксельной плашке не помещаются — берётся следующий меньший.
  const Box box = cell.back == 1 ? Box{cellBox.x, cellBox.y + 1, cellBox.w, cellBox.h - 2} : cellBox;
  // Иконка слева от числа заменяет текстовую подпись: текст занимает остаток
  // ширины (место — по наименьшему размеру иконки).
  CellIcon icon;
  const bool hasIcon = pickIcon(cell, 0, icon);
  // Только иконка, без слов — во всю ячейку.
  if (hasIcon && !*text) {
    iconIn(c, cell, cellBox, color);
    return;
  }
  const Box b = hasIcon ? Box{box.x + icon.width() + 3, box.y, box.w - icon.width() - 3, box.h} : box;
  const uint8_t wanted = cell.size ? cell.size : autoFont(box);
  const bool withLabel = !hasIcon && label && *label && (cell.label < 0 ? (b.h >= 21 && wanted <= 7) : cell.label > 0) && b.h >= 15;
  const int top = withLabel ? b.y + 8 : b.y;
  const int height = withLabel ? b.h - 8 : b.h;
  // Единица — мелким шрифтом справа от значения, вместе с ним выравнивается.
  bool hasUnit = unit && *unit && !hasIcon;
  char both[48];
  snprintf(both, sizeof(both), "%s%s", text, hasUnit ? unit : "");
  // unitFirst: с единицей шрифт пришлось бы уменьшить, а без неё нет — единица не рисуется.
  if (hasUnit && unitFirst && fitFont(wanted, b, height, both) != fitFont(wanted, b, height, text)) {
    hasUnit = false;
    strlcpy(both, text, sizeof(both));
  }
  const FontStep f = kFonts[scroll ? fitFontHeight(wanted, height, text) : fitFont(wanted, b, height, hasUnit ? both : text)];
  const pk::Align align = cell.align == 0 ? pk::Align::Left : cell.align == 2 ? pk::Align::Right : pk::Align::Center;
  if (withLabel) textIn(c, &BusyTiny, b.x + 1, b.y, b.w - 2, 7, label, kGrey, align);
  const pk::TextBounds m = pk::measureText(f.font, text, f.scale);
  const int unitW = hasUnit ? pk::measureText(&BusySuperscript7, unit).width + 1 : 0;
  if (scroll && m.width + unitW > b.w - 2) {
    // Текст не помещается: бегущая строка, единица остаётся справа.
    if (hasIcon) {
      pickIcon(cell, m.height, icon);
      drawCellIcon(c, icon, box.x + 1, box.y + (box.h - icon.height()) / 2, iconColor(icon, cell, color), &box);
    }
    const int textW = b.w - 2 - unitW;
    const int textTop = top + (height - m.height) / 2;
    pk::drawTextBox(c, f.font, b.x + 1, textTop, textW, text, color, align, now, 255, kTextShadow, f.scale);
    if (hasUnit) pk::drawText(c, &BusySuperscript7, b.x + 1 + textW + 1, textTop, unit, color, 170, kTextShadow);
    return;
  }
  if (hasIcon) {
    // Иконка ростом с текст: наибольшая не выше букв, пока группа помещается
    // по ширине.
    pickIcon(cell, m.height, icon);
    while (icon.width() + 2 + m.width > box.w - 2) {
      CellIcon smaller;
      if (!pickIcon(cell, icon.height() - 1, smaller) || smaller.height() >= icon.height()) break;
      pickIcon(cell, icon.height() - 1, icon); // не копией: у встроенной точки — в самой структуре
    }
    const int iw = icon.width(), ih = icon.height();
    // Иконка и число — одно целое: выравниваются вместе. Близкие по высоте
    // (разница до 2 px) стоят на одной нижней линии, иначе ступенька в пиксель
    // бросается в глаза; к крупному числу иконка встаёт по его середине.
    const int groupW = iw + 2 + m.width;
    const int groupLeft = cell.align == 0 ? box.x + 1 : cell.align == 2 ? box.x + box.w - 1 - groupW : box.x + (box.w - groupW) / 2;
    const int groupH = max(ih, m.height);
    const int groupTop = box.y + (box.h - groupH) / 2;
    const bool close = abs(ih - m.height) <= 2;
    const int iconTop = close ? groupTop + groupH - ih : groupTop + (groupH - ih) / 2;
    const int textTop = close ? groupTop + groupH - m.height : groupTop + (groupH - m.height) / 2;
    drawCellIcon(c, icon, groupLeft, iconTop, iconColor(icon, cell, color));
    pk::drawText(c, f.font, groupLeft + iw + 2, textTop, text, color, 255, kTextShadow, f.scale);
    return;
  }
  const int uw = hasUnit ? pk::measureText(&BusySuperscript7, unit).width + 1 : 0;
  const int total = m.width + uw;
  const int left = cell.align == 0 ? b.x + 1 : cell.align == 2 ? b.x + b.w - 1 - total : b.x + (b.w - total) / 2;
  const int textTop = top + (height - m.height) / 2;
  pk::drawText(c, f.font, left, textTop, text, color, 255, kTextShadow, f.scale);
  if (hasUnit) pk::drawText(c, &BusySuperscript7, left + m.width + 1, textTop, unit, color, 170, kTextShadow);
}

// Фон ячейки математикой: окно в рисунок всего экрана, со скруглением плашки.
// false — код незнаком, фон рисуется цветом.
bool cellBackdrop(pk::Canvas &c, const layout::Cell &cell, const Box &box, int radius, uint32_t now) {
  if (!cell.backdrop[0]) return false;
  return backdrop::render(
      cell.backdrop[0], cell.backdrop[1], now,
      [&](int x, int y, backdrop::Rgbf f) {
        const int cov = radius ? pk::coverage(x - box.x, y - box.y, box.w, box.h, radius) : 255;
        if (cov) c.blend(x, y, Rgb{(uint8_t)(f.r + 0.5f), (uint8_t)(f.g + 0.5f), (uint8_t)(f.b + 0.5f)}, cov);
      },
      backdrop::Area{box.x, box.y, box.x + box.w, box.y + box.h});
}

// ── Виджеты ──────────────────────────────────────────────────────────────────
// Один набор слотов — основное значение, второе значение, полоса, подпись — и
// несколько компоновок (cell.variant). Данные привязываются полем к каждому слоту.

pk::Align alignOf(uint8_t align) { return align == 0 ? pk::Align::Left : align == 2 ? pk::Align::Right : pk::Align::Center; }

// Полоса в 2 px у нижней кромки области: залитая часть — цветом, остальное — тёмным.
void thinBar(pk::Canvas &c, int x, int y, int w, float share, Rgb ink) {
  for (int px = 0; px < w; ++px)
    for (int py = 0; py < 2; ++py) {
      const bool filled = px < w * share;
      c.blend(x + px, y + py, filled ? ink : pk::kBlack, filled ? 230 : 90);
    }
}

void drawWidget(pk::Canvas &c, const layout::Cell &cell, const char *text, const feed::Item &item,
                const feed::Member &it, const View &v, const Box &b, const Box &pb, bool back, bool hasFore, Rgb fore,
                Rgb custom, uint32_t now) {
  const RefText main = refText(item, it, v, cell.field, cell.slot, cell.format);
  const RefText second = refText(item, it, v, cell.field2, cell.slot2, 0);
  const float share = refShare(item, it, v, cell.barField, cell.barSlot);
  const char *own1 = cell.textAt < 64 ? text + cell.textAt : "";
  const char *own2 = cell.unit2At < 64 ? text + cell.unit2At : "";
  const char *cap = cell.capAt < 64 ? text + cell.capAt : "";
  char unit1[25], sub[28] = "";
  strlcpy(unit1, *own1 ? own1 : main.unit, sizeof(unit1));
  if (second.has) snprintf(sub, sizeof(sub), "%s%s", second.num, own2);
  const Rgb ink = cell.hasTextColor ? fore : hasFore ? fore : kWhite;

  switch (cell.variant) {
  default:
  case 0: {
    // Крупное основное значение, справа единица и второе значение, сверху подпись
    // (если помещается), по нижней кромке полоса. Фон — общий, полем «Фон».
    const int capH = *cap && b.h >= 21 ? 8 : 0;
    if (capH) textIn(c, &BusyTiny, b.x + 1, b.y + 1, b.w - 2, 7, cap, ink, alignOf(cell.align));
    const int stripH = share >= 0 ? 4 : 0;
    const int h = b.h - capH;
    const bool room = h >= 24; // справа от числа место и под единицу, и под второе значение
    // Единица уходит первой, затем уменьшается шрифт.
    uint8_t sel = cell.size ? cell.size : (h >= 32 ? 8 : h >= 15 ? 7 : 5);
    bool withUnit = true;
    pk::TextBounds nb;
    int side = 0;
    const GFXfont *uf = &BusySuperscript7;
    for (;;) {
      nb = pk::measureText(kFonts[sel].font, main.num, kFonts[sel].scale);
      uf = nb.height < 7 ? &BusyTiny : &BusySuperscript7; // единица не крупнее числа
      const int uw = withUnit && *unit1 ? pk::measureText(uf, unit1).width : 0;
      const int sw = room && *sub ? pk::measureText(&BusyRegular7, sub).width : 0;
      side = max(uw, sw);
      const bool fitsH = nb.height <= h - stripH - 2;
      if ((fitsH && nb.width + (side ? side + 1 : 0) <= b.w - 4) || sel <= 1) break;
      // Не помещается по высоте — меньший шрифт; по ширине — единица уходит первой.
      if (!fitsH) --sel;
      else if (withUnit && *unit1) withUnit = false;
      else --sel;
    }
    const int left = b.x + (b.w - (nb.width + (side ? side + 1 : 0))) / 2;
    const int top = b.y + capH + (h - stripH - nb.height) / 2;
    pk::drawText(c, kFonts[sel].font, left, top, main.num, ink, 255, kTextShadow, kFonts[sel].scale);
    if (withUnit && *unit1) pk::drawText(c, uf, left + nb.width + 1, top, unit1, ink, 170, kTextShadow);
    if (room && *sub) pk::drawText(c, &BusyRegular7, left + nb.width + 1, top + nb.height - 7, sub, ink, 170, kTextShadow);
    if (stripH) thinBar(c, pb.x + 3, pb.y + pb.h - 4, pb.w - 6, share, ink);
    break;
  }
  case 1: {
    // Строка: подпись, число, единица и второе значение в одну линию; полоса тонкая внизу.
    const int barH = share >= 0 && b.h >= 10 ? 3 : 0;
    const int h = b.h - barH;
    uint8_t sel = cell.size ? cell.size : (h >= 14 ? 7 : h >= 9 ? 5 : 2);
    const int capW = *cap ? pk::measureText(&BusyTiny, cap).width + 2 : 0;
    bool withUnit = true, withSub = true;
    pk::TextBounds nb;
    int uw = 0, sw = 0;
    // Единица и второе значение — не крупнее числа: у мелкого числа мелкий шрифт.
    const GFXfont *uf = &BusySuperscript7, *sf = &BusyRegular7;
    for (;;) {
      nb = pk::measureText(kFonts[sel].font, main.num, kFonts[sel].scale);
      uf = nb.height < 7 ? &BusyTiny : &BusySuperscript7;
      sf = nb.height < 7 ? &BusyTiny : &BusyRegular7;
      uw = withUnit && *unit1 ? pk::measureText(uf, unit1).width + 1 : 0;
      sw = withSub && *sub ? pk::measureText(sf, sub).width + 3 : 0;
      const bool fitsH = nb.height <= h;
      if (fitsH && capW + nb.width + uw + sw <= b.w - 3) break;
      // Не помещается по высоте — меньший шрифт; по ширине — первой уходит единица, затем второе значение.
      if (!fitsH && sel > 1) --sel;
      else if (withUnit && *unit1) withUnit = false;
      else if (withSub && *sub) withSub = false;
      else if (sel > 1) --sel;
      else break;
    }
    const int total = capW + nb.width + uw + sw;
    const int left = cell.align == 0 ? b.x + 1 : cell.align == 2 ? b.x + b.w - 1 - total : b.x + (b.w - total) / 2;
    const int top = b.y + (h - nb.height) / 2;
    if (capW) pk::drawText(c, &BusyTiny, left, b.y + (h - pk::measureText(&BusyTiny, cap).height) / 2, cap, ink, 170, kTextShadow);
    pk::drawText(c, kFonts[sel].font, left + capW, top, main.num, ink, 255, kTextShadow, kFonts[sel].scale);
    if (uw) pk::drawText(c, uf, left + capW + nb.width + 1, top, unit1, ink, 170, kTextShadow);
    if (sw) pk::drawText(c, sf, left + capW + nb.width + uw + 3, top + nb.height - (sf == &BusyTiny ? 5 : 7), sub, ink, 170, kTextShadow);
    if (barH) thinBar(c, b.x + 2, b.y + b.h - 2, b.w - 4, share, ink);
    break;
  }
  case 2: {
    // Пара: «основное / второе» одной строкой, второе мельче.
    const int barH = share >= 0 && b.h >= 10 ? 3 : 0;
    const int h = b.h - barH;
    uint8_t sel = cell.size ? cell.size : (h >= 14 ? 7 : h >= 9 ? 5 : 2);
    bool withUnit = true;
    char a[40], d[40];
    pk::TextBounds na, nd, ns;
    uint8_t small = 1;
    for (;;) {
      snprintf(a, sizeof(a), "%s%s", main.num, withUnit ? unit1 : "");
      snprintf(d, sizeof(d), "%s%s", second.has ? second.num : "--", withUnit ? own2 : "");
      small = sel > 1 ? sel - 1 : 1;
      na = pk::measureText(kFonts[sel].font, a, kFonts[sel].scale);
      nd = pk::measureText(kFonts[small].font, d, kFonts[small].scale);
      ns = pk::measureText(kFonts[small].font, "/", kFonts[small].scale);
      const bool fitsH = na.height <= h;
      if (fitsH && na.width + ns.width + nd.width + 2 <= b.w - 3) break;
      // Не помещается по высоте — меньший шрифт; по ширине — первой уходят единицы.
      if (!fitsH && sel > 1) --sel;
      else if (withUnit && (*unit1 || *own2)) withUnit = false;
      else if (sel > 1) --sel;
      else break;
    }
    const int total = na.width + ns.width + nd.width + 2;
    const int left = cell.align == 0 ? b.x + 1 : cell.align == 2 ? b.x + b.w - 1 - total : b.x + (b.w - total) / 2;
    const int top = b.y + (h - na.height) / 2;
    const int base = top + na.height;
    pk::drawText(c, kFonts[sel].font, left, top, a, ink, 255, kTextShadow, kFonts[sel].scale);
    pk::drawText(c, kFonts[small].font, left + na.width + 1, base - ns.height, "/", ink, 170, kTextShadow, kFonts[small].scale);
    pk::drawText(c, kFonts[small].font, left + na.width + ns.width + 2, base - nd.height, d, ink, second.has ? 220 : 90,
                 kTextShadow, kFonts[small].scale);
    if (barH) thinBar(c, b.x + 2, b.y + b.h - 2, b.w - 4, share, ink);
    break;
  }
  case 3: {
    // Шкала: полоса почти во всю ячейку, поверх неё значение. Без поля полосы — по основному.
    const float s = share >= 0 ? share : refShare(item, it, v, cell.field, cell.slot);
    const int bh = min(b.h - 2, 12), by = b.y + (b.h - bh) / 2, bx = b.x + 2, bw = b.w - 4;
    const int fill = s > 0 ? (int)(bw * s) : 0;
    const Rgb color = cell.hasColor ? custom : kOrange;
    for (int px = 0; px < bw; ++px)
      for (int py = 0; py < bh; ++py) c.blend(bx + px, by + py, px < fill ? color : kOff, px < fill ? 255 : 160);
    char str[40];
    snprintf(str, sizeof(str), "%s%s", main.num, unit1);
    const Box area{bx, by, bw, bh};
    const uint8_t sel = fitFont(cell.size ? cell.size : (bh >= 11 ? 5 : 2), area, bh, str);
    const pk::TextBounds m = pk::measureText(kFonts[sel].font, str, kFonts[sel].scale);
    pk::drawText(c, kFonts[sel].font, bx + (bw - m.width) / 2, by + (bh - m.height) / 2, str,
                 cell.hasTextColor ? fore : kWhite, 255, kTextShadow, kFonts[sel].scale);
    break;
  }
  case 4: {
    // Заголовок: основной текст, раз в 4 с его сменяет второй; длинное идёт бегущей строкой.
    const bool alt = second.has && ((now / 4000) & 1);
    const char *t = alt || !main.has ? second.num : main.num;
    uint8_t s = cell.size ? cell.size : (b.h >= 10 ? 4 : 2);
    while (s > 1 && pk::measureText(kFonts[s].font, t, kFonts[s].scale).height > b.h) --s;
    const int textH = pk::measureText(kFonts[s].font, t, kFonts[s].scale).height;
    pk::drawTextBox(c, kFonts[s].font, b.x + 2, b.y + max(0, (b.h - textH) / 2), b.w - 3, t, ink,
                    cell.align == 0 ? pk::Align::Left : cell.align == 2 || cell.x + cell.w == 4 ? pk::Align::Right : pk::Align::Center,
                    now, 255, kTextShadow, kFonts[s].scale);
    break;
  }
  }
}

// text — тексты ячеек X этого экрана (layout::Screen::text).
void drawCell(pk::Canvas &c, const layout::Cell &cell, uint8_t rows, const char *text, const feed::Item &item, uint32_t now) {
  // Значения берутся у участника, которому назначена ячейка; графики есть
  // только у первого.
  const feed::Member &it = item.member(cell.member);
  const View v = makeView(it, item.receivedMs, now);
  const Box b = layout::boxOf(cell, rows);
  const Rgb custom = rgbOf(cell.color);
  // Фон из конструктора: плашка или заливка. С фоном цвет элемента уходит на
  // фон, а текст, полоса и кривая — белые. Заливка на пиксель шире и ниже
  // ячейки — закрывает зазор, соседние залитые ячейки сливаются.
  const bool back = cell.back != 0;
  const Box pb = plateBox(b, cell, rows);
  const bool computed = back && (cell.back == 1 ? cellBackdrop(c, cell, pb, pk::fitRadius(pb.w, pb.h, 3), now)
                                                : cellBackdrop(c, cell, b, 0, now));
  if (back && !computed) {
    if (cell.back == 1) {
      pk::PlateStyle plate;
      plate.radius = pk::fitRadius(pb.w, pb.h, 3);
      plate.fill = cell.modeColor ? modePaint(v, {72, 72, 74}, {44, 44, 46})
                                  : maskPaint(cell.hasColor ? custom : Rgb{58, 58, 60}, cell.depth);
      pk::drawPlate(c, pb.x, pb.y, pb.w, pb.h, plate);
    } else {
      const Rgb base = cell.modeColor ? modeFlat(v) : cell.hasColor ? custom : Rgb{58, 58, 60};
      for (int py = 0; py < b.h; ++py)
        for (int px = 0; px < b.w; ++px) c.blend(b.x + px, b.y + py, base, 255);
    }
  }
  // Текст на фоне: белый, а на светлом фоне (жёлтый, белый) — чёрный, по
  // яркости цвета. Плашки по режиму тёмные — на них всегда белый.
  // Свой цвет текста — всегда; без него на фоне белый или чёрный по яркости
  // фона, без фона — цвет элемента (старая запись) или цвет поля.
  const Rgb backBase = cell.modeColor ? Rgb{0, 0, 0} : cell.hasColor ? custom : Rgb{58, 58, 60};
  const bool lightBack = back && !computed && (299 * backBase.r + 587 * backBase.g + 114 * backBase.b) / 1000 > 150;
  const bool hasFore = cell.hasTextColor || back || cell.hasColor || cell.modeColor;
  const Rgb fore = cell.hasTextColor ? rgbOf(cell.textColor)
                 : back             ? (lightBack ? pk::kBlack : kWhite)
                 : cell.modeColor   ? modeText(v)
                                    : custom;
  char str[12];
  switch (cell.kind) {
  case Kind::Name: {
    // Шрифт — выбранный в конструкторе, иначе по высоте ячейки; не помещается по
    // высоте — следующий меньший. Длинное имя идёт бегущей строкой, по ширине
    // шрифт не уменьшается. У правого края прижато вправо.
    const uint8_t wanted = cell.size ? cell.size : (b.h >= 10 ? 4 : 2);
    uint8_t s = wanted;
    while (s > 1 && pk::measureText(kFonts[s].font, it.name, kFonts[s].scale).height > b.h) --s;
    const FontStep f = kFonts[s];
    const int textH = pk::measureText(f.font, it.name, f.scale).height;
    pk::drawTextBox(c, f.font, b.x + 2, b.y + max(0, (b.h - textH) / 2), b.w - 3,
                    it.name, hasFore ? fore : kDim,
                    cell.align == 0 ? pk::Align::Left : cell.align == 2 || cell.x + cell.w == 4 ? pk::Align::Right
                                                                                             : pk::Align::Center,
                    now, 255, kTextShadow, f.scale);
    break;
  }
  case Kind::Mode: {
    if (!back) {
      pk::PlateStyle plate;
      plate.radius = pk::fitRadius(b.w, b.h, 3);
      // Свой цвет — у работающего устройства; простой и ошибка остаются узнаваемыми.
      plate.fill = cell.hasColor && v.active && !v.fault ? maskPaint(custom, cell.depth)
                                                        : modePaint(v, {72, 72, 74}, {44, 44, 46});
      pk::drawPlate(c, pb.x, pb.y, pb.w, pb.h, plate);
    }
    layout::Cell text = cell;
    if (!text.size) text.size = b.h >= 10 ? 5 : 2;
    text.label = 0;
    sizedText(c, b, modeLabel(it.mode), cell.hasTextColor ? fore : v.active || v.fault ? kWhite : kDim, text);
    break;
  }
  case Kind::Temp:
    // Плашка с числом (старая запись; новые экраны — виджет «Плашка»).
    {
      if (!back) {
        pk::PlateStyle plate;
        plate.radius = pk::fitRadius(b.w, b.h, 4);
        plate.fill = cell.hasColor && !v.fault ? maskPaint(custom, cell.depth) : modePaint(v, kIdleTop, kIdleBottom);
        plate.bevel = 40;
        pk::drawPlate(c, pb.x, pb.y, pb.w, pb.h, plate);
      }
      if (it.hasTemp) snprintf(str, sizeof(str), "%dC", (int)lroundf(it.temp));
      else strlcpy(str, "--", sizeof(str));
      layout::Cell text = cell;
      if (!text.size) text.size = b.h >= 32 ? 8 : b.h >= 15 ? 7 : 5;
      text.label = 0;
      sizedText(c, b, str, cell.hasTextColor ? fore : kWhite, text);
    }
    break;
  case Kind::Plate:
    drawWidget(c, cell, text, item, it, v, b, pb, back, hasFore, fore, custom, now);
    break;
  case Kind::Value: {
    if (cell.field == Field::Slot) {
      // Поле-путь: значение по номеру из пакета элемента, без подписи.
      const feed::SlotValue &s = item.slots[cell.slot - 1];
      char str[25] = "--";
      if (s.has && s.isText) {
        strlcpy(str, s.text, sizeof(str));
      } else if (s.has && cell.format) {
        // Секунды как ч:мм (минуты округляются вверх) или мм:сс.
        const long sec = max(0L, lroundf(s.num));
        if (cell.format == 1) snprintf(str, sizeof(str), "%ld:%02ld", (sec + 59) / 60 / 60, (sec + 59) / 60 % 60);
        else snprintf(str, sizeof(str), "%ld:%02ld", sec / 60, sec % 60);
      } else if (s.has) {
        snprintf(str, sizeof(str), "%d", (int)lroundf(s.num));
      }
      sizedText(c, b, str, hasFore && s.has ? fore : s.has ? kWhite : kOff, cell, nullptr,
                s.has && cell.textAt < 64 ? text + cell.textAt : nullptr, s.has && s.isText, now);
      break;
    }
    const FieldText f = fieldText(it, cell.field, v);
    sizedText(c, b, f.text, hasFore && f.has ? fore : f.color, cell, f.label, nullptr,
              cell.field == layout::Field::Source, now);
    break;
  }
  case Kind::Progress: {
    // Одна строка сетки — только полоса по центру. Две и больше — значение над
    // полосой, шрифт и единица как у значения; подпись «l0» значение скрывает. Без
    // заданной длительности полоса пустая.
    const bool withValue = cell.h >= 2 && cell.label != 0;
    // Со значением полоса тонкая, как в плашке температуры: 2 px на 4 px выше низа.
    const int bh = withValue ? 2 : min(b.h, 6), by = withValue ? b.y + b.h - 4 : b.y + (b.h - bh) / 2;
    const int bw = withValue ? b.w - 6 : b.w - 4, bx = withValue ? b.x + 3 : b.x + 2;
    float share = v.progress;
    if (cell.field == layout::Field::Slot) {
      const feed::SlotValue &s = item.slots[cell.slot - 1];
      share = s.has && !s.isText ? constrain(s.num, 0.0f, 100.0f) / 100.0f : -1;
    }
    const int fill = share > 0 ? (int)(bw * share) : 0;
    const Rgb color = hasFore ? fore : kOrange;
    for (int px = 0; px < bw; ++px)
      for (int py = 0; py < bh; ++py)
        c.blend(bx + px, by + py, px < fill ? color : kOff, px < fill ? 255 : 160);
    if (withValue) {
      if (share >= 0) snprintf(str, sizeof(str), "%d", (int)lroundf(share * 100));
      else strlcpy(str, "--", sizeof(str));
      layout::Cell valueCell = cell;
      valueCell.label = 0;
      sizedText(c, Box{b.x, b.y, b.w, b.h - 6}, str, share >= 0 ? (hasFore ? fore : kWhite) : kOff, valueCell, nullptr,
                cell.textAt < 64 ? text + cell.textAt : nullptr, false, 0, true);
    }
    break;
  }
  case Kind::Wifi: {
    // Уровень Wi-Fi устройства четырьмя столбиками, как на экране запуска
    // панели; столбики растут с ячейкой. Нет данных — все погашены.
    const int level = !it.hasRssi ? 0 : it.rssi >= -55 ? 4 : it.rssi >= -67 ? 3 : it.rssi >= -78 ? 2 : 1;
    const int maxH = b.h >= 10 ? b.h - 2 : b.h;
    const int barW = max(2, min((b.w - 4 - 3) / 4, maxH / 2));
    const int left = b.x + (b.w - (4 * barW + 3)) / 2;
    pk::drawLevel(c, left, b.y + (b.h - maxH) / 2, 4, level, barW, maxH, hasFore ? fore : Rgb{48, 209, 88}, Rgb{58, 58, 60});
    break;
  }
  case Kind::Anim:
    // Анимацию рисует проигрыватель до ячеек (main.cpp), здесь ничего.
    break;
  case Kind::Text:
    // Свои слова из конструктора: шрифт, выравнивание и цвета — как у значения.
    if (cell.textAt < 64) sizedText(c, b, text + cell.textAt, hasFore ? fore : kWhite, cell, nullptr, nullptr, true, now);
    break;
  case Kind::Icon: {
    // Старая запись: портал теперь шлёт иконку как текст без слов. Рисуется так же.
    iconIn(c, cell, b, hasFore ? fore : kWhite);
    break;
  }
  case Kind::Chart: {
    const feed::Graph *g = graphOf(item, cell.field);
    if (!g || !g->has) break;
    const bool isTemp = cell.field == Field::Temp;
    const feed::Graph *second = isTemp && item.graph[feed::GraphHeaterTemp].has ? &item.graph[feed::GraphHeaterTemp] : nullptr;
    const Rgb color = hasFore ? fore : cell.field == Field::Hum ? kBlue : isTemp ? kOrange
                    : cell.field == Field::HeaterTemp ? kRed : kGreen;
    float lo = g->lo, hi = g->hi;
    if (second) {
      lo = min(lo, second->lo);
      hi = max(hi, second->hi);
    }
    if (hi - lo < 4) {
      const float mid = (hi + lo) / 2;
      lo = mid - 2;
      hi = mid + 2;
    }
    if (second) drawCurve(c, b.x, b.y, b.w, b.h, *second, lo, hi, kRed, false, now);
    drawCurve(c, b.x, b.y, b.w, b.h, *g, lo, hi, color, true, now);
    break;
  }
  }
  if (cell.shine) {
    // Блик только на ячейке; у плашки — по её скруглению.
    if (cell.shine == 'r') {
      pk::drawRing(c, pb.x, pb.y, pb.w, pb.h, pk::Ring{}, now);
    } else {
      pk::Shine shine;
      shine.pauseMs = 2600;
      shine.dir = cell.shine == 'h' ? pk::Dir::Horizontal : cell.shine == 'v' ? pk::Dir::Vertical : pk::Dir::Diagonal;
      pk::drawShine(c, pb.x, pb.y, pb.w, pb.h, cell.back == 1 ? pk::fitRadius(pb.w, pb.h, 3) : 0, shine, now);
    }
  }
}

// Одно сравнение условия экрана. Нет значения — ложь, кроме «пусто».
bool termHolds(const layout::CondTerm &t, const feed::Item &item) {
  const feed::SlotValue &v = item.slots[t.slot - 1];
  if (t.op == layout::CondOp::Empty) return !v.has;
  if (!v.has) return false;
  if (t.op == layout::CondOp::Filled) return true;
  if (t.op == layout::CondOp::Mod) return !v.isText && t.numeric && (long)v.num % (long)t.num == 0;
  // Числа сравниваются как числа; слово — строкой, и только на равенство.
  if (t.numeric && !v.isText) {
    switch (t.op) {
    case layout::CondOp::Eq: return v.num == t.num;
    case layout::CondOp::Ne: return v.num != t.num;
    case layout::CondOp::Gt: return v.num > t.num;
    case layout::CondOp::Lt: return v.num < t.num;
    case layout::CondOp::Ge: return v.num >= t.num;
    case layout::CondOp::Le: return v.num <= t.num;
    default: return false;
    }
  }
  if (!v.isText) return t.op == layout::CondOp::Ne; // число и слово не равны
  const bool same = strcmp(v.text, t.text) == 0;
  if (t.op == layout::CondOp::Eq) return same;
  if (t.op == layout::CondOp::Ne) return !same;
  return false;
}

bool conditionHolds(const layout::Condition &when, const feed::Item &item) {
  if (when.count == 0) return true;
  for (int i = 0; i < when.count; ++i) {
    const bool holds = termHolds(when.terms[i], item);
    if (holds == when.any) return holds; // «или» — первое истинное, «и» — первое ложное
  }
  return !when.any;
}

// Экран без данных в показ не попадает: график, для которого точек нет, и
// условие, которое не выполнено.
bool layoutAvailable(const layout::Screen &screen, const feed::Item &item) {
  if (!conditionHolds(screen.when, item)) return false;
  for (int i = 0; i < screen.cellCount; ++i) {
    const layout::Cell &cell = screen.cells[i];
    if (cell.kind != Kind::Chart) continue;
    const feed::Graph *g = graphOf(item, cell.field);
    if (!g || !g->has) return false;
  }
  return true;
}

} // namespace

// Служебный экран: набор экранов с портала ещё не получен. Имя элемента по центру.
void screenWaiting(pk::Canvas &c, const feed::Item &item, uint32_t now) {
  pk::drawTextBox(c, &BusyRegular7, 2, 11, 124, item.name, kDim, pk::Align::Center, now, 255, kTextShadow);
}

// Служебный экран ошибки: не настраивается и заменяет все экраны устройства.
// Красная заливка, предупреждение и имя сверху, код ошибки — как его прислало
// устройство; длинный идёт бегущей строкой.
void screenFault(pk::Canvas &c, const feed::Item &item, uint32_t now) {
  pk::PlateStyle fill;
  fill.radius = 0;
  fill.fill = pk::Paint::gradient(kFaultTop, kFaultBottom, pk::Dir::Vertical);
  pk::drawPlate(c, 0, 0, 128, 32, fill);
  // Кольцо расходится из центра — экран заметен издалека. Под текстом, чтобы
  // не мешать читать.
  pk::drawRing(c, 0, 0, 128, 32, pk::Ring{}, now);
  if (const idryer::PixelIcon *icon = idryer::pixelIconOf("wn")) drawIcon(c, *icon, 3, 4, kWhite);
  pk::drawTextBox(c, &BusyRegular7, 14, 3, 112, item.name, kWhite, pk::Align::Left, now, 255, kTextShadow);
  // У принтера текст ошибки Klipper — целиком.
  pk::drawTextBox(c, &BusyBold7, 3, 19, 122, item.isPrinter ? item.printer.error : item.error, kWhite,
                  pk::Align::Left, now, 255, kTextShadow);
}

int nextPage(const feed::Item &item, int from) {
  if (item.error[0]) return from < 0 ? 0 : -1;
  // Набора ещё нет — один служебный экран ожидания.
  if (item.screenCount == 0) return from < 0 ? 0 : -1;
  for (int p = from + 1; p < item.screenCount; ++p)
    if (layoutAvailable(item.screens[p], item)) return p;
  return -1;
}

bool drawBackdrop(pk::Canvas &canvas, const feed::Item &item, int page, uint32_t nowMs) {
  if (item.error[0] || item.screenCount == 0 || page < 0 || page >= item.screenCount) return false;
  const layout::Screen &screen = item.screens[page];
  if (!screen.backdrop || !screen.backdropColors) return false;
  const backdrop::Palette palette{{(float)screen.bdc[0].r, (float)screen.bdc[0].g, (float)screen.bdc[0].b},
                                  {(float)screen.bdc[1].r, (float)screen.bdc[1].g, (float)screen.bdc[1].b},
                                  {(float)screen.bdc[2].r, (float)screen.bdc[2].g, (float)screen.bdc[2].b}};
  return backdrop::render(screen.backdrop, palette, nowMs, [&](int x, int y, backdrop::Rgbf c) {
    canvas.put(x, y, Rgb{(uint8_t)(c.r + 0.5f), (uint8_t)(c.g + 0.5f), (uint8_t)(c.b + 0.5f)});
  });
}

void drawEffect(pk::Canvas &canvas, const feed::Item &item, int page, uint32_t nowMs) {
  if (item.error[0] || item.screenCount == 0 || page < 0 || page >= item.screenCount) return;
  const char fx = item.screens[page].fx;
  if (fx == 'r') {
    pk::drawRing(canvas, 0, 0, 128, 32, pk::Ring{}, nowMs);
    return;
  }
  if (fx != 'd' && fx != 'h' && fx != 'v') return;
  // Как перелив на плашке температуры: проход и пауза.
  pk::Shine shine;
  shine.dir = fx == 'h' ? pk::Dir::Horizontal : fx == 'v' ? pk::Dir::Vertical : pk::Dir::Diagonal;
  shine.strength = 60;
  shine.pauseMs = 2600;
  pk::drawShine(canvas, 0, 0, 128, 32, 0, shine, nowMs);
}

const char *animationOf(const feed::Item &item, int page, layout::Box &box) {
  box = {0, 0, 128, 32};
  if (item.error[0] || item.screenCount == 0 || page < 0 || page >= item.screenCount) return "";
  const layout::Screen &screen = item.screens[page];
  if (screen.gifCell >= 0 && screen.gifCell < screen.cellCount) box = layout::boxOf(screen.cells[screen.gifCell], screen.rows);
  return screen.bg;
}

const char *soundOf(const feed::Item &item, int page) {
  if (item.error[0] || item.screenCount == 0 || page < 0 || page >= item.screenCount) return "";
  return item.screens[page].sound;
}

void draw(pk::Canvas &canvas, int page, const feed::Item &item, uint32_t nowMs) {
  if (item.error[0]) {
    screenFault(canvas, item, nowMs);
    return;
  }
  if (item.screenCount == 0) {
    screenWaiting(canvas, item, nowMs);
    return;
  }
  if (page < 0 || page >= item.screenCount) return;
  const layout::Screen &screen = item.screens[page];
  for (int i = 0; i < screen.cellCount; ++i) drawCell(canvas, screen.cells[i], screen.rows, screen.text, item, nowMs);
}

} // namespace screens
