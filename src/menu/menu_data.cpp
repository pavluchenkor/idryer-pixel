// Auto-generated. Do not edit.
#include <stddef.h>
#include "menu_ids.h"
#include "menu_types.h"
#include "menu_state.h"

extern MenuState menu;

const MenuItem g_menu[MENU__COUNT] = {
  [0] = {
    MENU_ROOT, { "IDRYER PIXEL", "IDRYER PIXEL" }, { nullptr, nullptr },
    MN_SUBMENU, -1, 1, 5,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [1] = {
    MENU_DISPLAY, { "ЭКРАН", "DISPLAY" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 2, 4,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [2] = {
    MENU_DISPLAY_ON, { "ИНДИКАЦИЯ", "DISPLAY ON" }, { nullptr, nullptr },
    MN_TOGGLE, 1, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.display_on, 0, 0, 1, nullptr, false } },
    -1, 0
  },
  [3] = {
    MENU_BRIGHTNESS, { "ЯРКОСТЬ", "BRIGHTNESS" }, { "%", "%" },
    MN_VALUE, 1, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.brightness, 0, 100, 1, nullptr, false } },
    -1, 0
  },
  [4] = {
    MENU_PSU_W, { "МОЩНОСТЬ БП", "PSU POWER" }, { "Вт", "W" },
    MN_VALUE, 1, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.psu_w, 5, 100, 5, nullptr, false } },
    -1, 0
  },
  [5] = {
    MENU_PAGE_SEC, { "СМЕНА ЭКРАНА", "SCREEN TIME" }, { "сек", "sec" },
    MN_VALUE, 1, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.page_sec, 15, 120, 5, nullptr, false } },
    -1, 0
  },
  [6] = {
    MENU_SOUND, { "ЗВУК", "SOUND" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 7, 2,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [7] = {
    MENU_VOLUME, { "ГРОМКОСТЬ", "VOLUME" }, { "%", "%" },
    MN_VALUE, 6, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.volume, 0, 100, 1, nullptr, false } },
    -1, 0
  },
  [8] = {
    MENU_VOLUME_LIMIT, { "ПРЕДЕЛ ГРОМКОСТИ", "VOLUME LIMIT" }, { "%", "%" },
    MN_VALUE, 6, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.volume_limit, 10, 100, 5, nullptr, false } },
    -1, 0
  },
  [9] = {
    MENU_IGNORE_EXTERNAL_CMD, { "ИГНОР. ВНЕШ. КОМАНД", "IGNOR EXT CMD" }, { nullptr, nullptr },
    MN_TOGGLE, 0, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.ign_ext_cmd, 0, 0, 1, nullptr, false } },
    -1, 0
  },
  [10] = {
    MENU_UNITS_COUNT, { "КОЛ-ВО ЮНИТОВ", "UNITS" }, { nullptr, nullptr },
    MN_VALUE, 0, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.units_count, 1, 1, 1, nullptr, false } },
    -1, 0
  },
  [11] = {
    MENU_LANGUAGE, { "ЯЗЫК", "LANGUAGE" }, { nullptr, nullptr },
    MN_VALUE, 0, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.language, 0, 1, 1, nullptr, false } },
    -1, 0
  },
};
