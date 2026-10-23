// Auto-generated. Do not edit.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "menu_ids.h"

#ifndef NUM_UNITS
#define NUM_UNITS 1
#endif

class MenuState {
public:
  bool display_on = true;
  uint8_t brightness = (uint8_t)40;
  uint16_t psu_w = (uint16_t)20;
  uint16_t page_sec = (uint16_t)15;
  uint8_t volume = (uint8_t)50;
  uint8_t volume_limit = (uint8_t)80;
  bool ign_ext_cmd = false;
  uint8_t units_count = (uint8_t)1;
  uint8_t language = (uint8_t)1;

  void initDefaults();   // выставить дефолты из YAML
  void loadFromNVS();    // подхватить значения из NVS
  void saveToNVS();      // записать все поля в NVS (создать namespace)
};

extern MenuState menu;