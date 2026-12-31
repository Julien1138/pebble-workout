#pragma once
#include <pebble.h>
#include "program.h"
#include "proto/workout.pb.h"

// Clés de stockage persistant
#define KEY_SETTINGS 1
#define KEY_PRG_COUNT 2
#define KEY_LOG_META 3
#define KEY_PRG_BASE 100   // + index * 8 + partie
#define KEY_LOG_BASE 1000  // + numéro % LOG_CAPACITY

#define PRG_MAX 16

typedef workout_Settings Settings;

extern Settings g_settings;

void settings_load(void);
#define TR(en, fr) (g_settings.language == workout_Language_FR ? (fr) : (en))  // texte dans la langue choisie
bool settings_is_day(void);  // thème à afficher maintenant
void settings_save(const Settings *s);

uint8_t store_program_count(void);
void store_program_set_count(uint8_t n);
bool store_program_write(uint8_t index, const uint8_t *data, uint16_t len);
bool store_program_load(uint8_t index, Program *out);
