#pragma once
#include <pebble.h>
#include "program.h"

// Clés de stockage persistant
#define KEY_SETTINGS 1
#define KEY_PRG_COUNT 2
#define KEY_LOG_META 3
#define KEY_PRG_BASE 100   // + index * 8 + partie
#define KEY_LOG_BASE 1000  // + numéro % LOG_CAPACITY

#define PRG_MAX 16

typedef struct __attribute__((packed)) {
  uint8_t version;
  uint8_t hr_max;      // FC max, pour les zones
  uint8_t hr_alert;    // 0 = pas d'alerte
  uint8_t prep_s;      // mise en position
  uint8_t vibrate;
  uint8_t auto_start;  // enchaîne à la fin du repos
  uint8_t record;      // enregistre l'accéléromètre
  uint8_t day;         // affichage clair
} Settings;

extern Settings g_settings;

void settings_load(void);
void settings_save(const uint8_t *data, uint16_t len);

uint8_t store_program_count(void);
void store_program_set_count(uint8_t n);
bool store_program_write(uint8_t index, const uint8_t *data, uint16_t len);
bool store_program_load(uint8_t index, Program *out);
