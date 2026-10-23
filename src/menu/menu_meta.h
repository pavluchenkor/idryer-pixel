// Auto-generated for ESP32 LINK. Do not edit.
// Contains menu metadata only (no pointers to data or callbacks).
#pragma once

#include <stdint.h>
#include <stdbool.h>

#define MENU_META_COUNT 12
#define MENU_LANG_COUNT 2
#define MENU_SERIALIZED_MAX_SIZE 1856

typedef enum {
    META_SUBMENU = 0,
    META_ACTION = 1,
    META_VALUE = 2,
    META_TOGGLE = 3
} MenuMetaType;

typedef enum {
    META_VT_F32 = 0,
    META_VT_U16 = 1,
    META_VT_U8 = 2,
    META_VT_I32 = 3,
    META_VT_BOOL = 4,
    META_VT_U32 = 5
} MenuMetaValueType;

typedef enum {
    META_SCOPE_GLOBAL = 0,
    META_SCOPE_PER_UNIT = 1
} MenuMetaScope;

typedef struct {
    uint16_t id;
    const char* title[MENU_LANG_COUNT];
    const char* unit[MENU_LANG_COUNT];
    MenuMetaType type;
    int16_t parent;
    int16_t first_child;
    uint16_t child_count;
    MenuMetaValueType vtype;
    float min_val;
    float max_val;
    float step;
    MenuMetaScope scope;
    // menu_protocol_v1: канонические роли и хардкод-виджеты для портала.
    // role — стабильное имя из canonical_roles в mqtt_contract.yaml.
    // widget — override дефолтного UI-компонента (ProfileEditor / RfidWriter / LedPulse).
    // Оба nullptr для приватных пунктов меню (не публикуются на портал).
    const char* role;
    const char* widget;
} MenuMeta;

static const MenuMeta g_menu_meta[MENU_META_COUNT] = {
    // [0] root
    { 0, { "IDRYER PIXEL", "IDRYER PIXEL" }, { nullptr, nullptr },
      META_SUBMENU, -1, 1, 5,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT,
      nullptr, nullptr },
    // [1] display
    { 1, { "ЭКРАН", "DISPLAY" }, { nullptr, nullptr },
      META_SUBMENU, 0, 2, 4,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT,
      nullptr, nullptr },
    // [2] display_on
    { 2, { "ИНДИКАЦИЯ", "DISPLAY ON" }, { nullptr, nullptr },
      META_TOGGLE, 1, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [3] brightness
    { 3, { "ЯРКОСТЬ", "BRIGHTNESS" }, { "%", "%" },
      META_VALUE, 1, -1, 0,
      META_VT_U8, 0.0f, 100.0f, 1.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [4] psu_w
    { 4, { "МОЩНОСТЬ БП", "PSU POWER" }, { "Вт", "W" },
      META_VALUE, 1, -1, 0,
      META_VT_U16, 5.0f, 100.0f, 5.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [5] page_sec
    { 5, { "СМЕНА ЭКРАНА", "SCREEN TIME" }, { "сек", "sec" },
      META_VALUE, 1, -1, 0,
      META_VT_U16, 15.0f, 120.0f, 5.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [6] sound
    { 6, { "ЗВУК", "SOUND" }, { nullptr, nullptr },
      META_SUBMENU, 0, 7, 2,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT,
      nullptr, nullptr },
    // [7] volume
    { 7, { "ГРОМКОСТЬ", "VOLUME" }, { "%", "%" },
      META_VALUE, 6, -1, 0,
      META_VT_U8, 0.0f, 100.0f, 1.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [8] volume_limit
    { 8, { "ПРЕДЕЛ ГРОМКОСТИ", "VOLUME LIMIT" }, { "%", "%" },
      META_VALUE, 6, -1, 0,
      META_VT_U8, 10.0f, 100.0f, 5.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [9] ignore_external_cmd
    { 9, { "ИГНОР. ВНЕШ. КОМАНД", "IGNOR EXT CMD" }, { nullptr, nullptr },
      META_TOGGLE, 0, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL,
      "system.ignore_external_cmd", nullptr },
    // [10] units_count
    { 10, { "КОЛ-ВО ЮНИТОВ", "UNITS" }, { nullptr, nullptr },
      META_VALUE, 0, -1, 0,
      META_VT_U8, 1.0f, 1.0f, 1.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
    // [11] language
    { 11, { "ЯЗЫК", "LANGUAGE" }, { nullptr, nullptr },
      META_VALUE, 0, -1, 0,
      META_VT_U8, 0.0f, 1.0f, 1.0f, META_SCOPE_GLOBAL,
      nullptr, nullptr },
};

static inline const MenuMeta* menu_meta_get(uint16_t id) {
    if (id < MENU_META_COUNT) return &g_menu_meta[id];
    return nullptr;
}
