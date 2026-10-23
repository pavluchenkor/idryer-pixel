// Auto-generated. Do not edit.
#include <string.h>
#include <stdio.h>
#include "menu_state.h"
#include "menu_types.h"
#include "menu_nvs.h"
#include "menu_nvs_io.h"

MenuState menu;

void MenuState::initDefaults(){
  this->display_on = true;
  this->brightness = (uint8_t)40;
  this->psu_w = (uint16_t)20;
  this->page_sec = (uint16_t)15;
  this->volume = (uint8_t)50;
  this->volume_limit = (uint8_t)80;
  this->ign_ext_cmd = false;
  this->units_count = (uint8_t)1;
  this->language = (uint8_t)1;
}

void MenuState::loadFromNVS(){
  menu_nvs_begin();
  uint32_t magic = 0, ver = 0;
  ee_read(NVS_KEY_MAGIC, magic);
  ee_read(NVS_KEY_VERSION, ver);
  if (magic != NVS_MENU_MAGIC || ver != (uint32_t)NVS_MENU_VERSION) {
    menu_nvs_end();
    saveToNVS();  // first boot: persist defaults + magic
    return;
  }
  char key[16];
  (void)key;
  ee_read("display_on", this->display_on);
  ee_read("brightness", this->brightness);
  ee_read("psu_w", this->psu_w);
  ee_read("page_sec", this->page_sec);
  ee_read("volume", this->volume);
  ee_read("volume_limit", this->volume_limit);
  ee_read("ign_ext_cmd", this->ign_ext_cmd);
  ee_read("units_count", this->units_count);
  ee_read("language", this->language);
  menu_nvs_end();
}

void MenuState::saveToNVS(){
  menu_nvs_begin();
  ee_write(NVS_KEY_MAGIC,   (uint32_t)NVS_MENU_MAGIC);
  ee_write(NVS_KEY_VERSION, (uint32_t)NVS_MENU_VERSION);
  char key[16];
  (void)key;
  ee_store_field("display_on", this->display_on);
  ee_store_field("brightness", this->brightness);
  ee_store_field("psu_w", this->psu_w);
  ee_store_field("page_sec", this->page_sec);
  ee_store_field("volume", this->volume);
  ee_store_field("volume_limit", this->volume_limit);
  ee_store_field("ign_ext_cmd", this->ign_ext_cmd);
  ee_store_field("units_count", this->units_count);
  ee_store_field("language", this->language);
  menu_nvs_end();
}