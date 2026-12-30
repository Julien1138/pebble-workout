#include "store.h"
#include "dark.h"
#include "nanopb/pb_decode.h"
#include "nanopb/pb_encode.h"

#define PART 250
#define PARTS 4

Settings g_settings;

void settings_load(void) {
  uint8_t b[workout_Settings_size];
  int n = persist_exists(KEY_SETTINGS) ? persist_read_data(KEY_SETTINGS, b, sizeof b) : 0;
  pb_istream_t in = pb_istream_from_buffer(b, n > 0 ? n : 0);
  if (n > 0 && pb_decode(&in, workout_Settings_fields, &g_settings) && g_settings.hr_max) return;
  g_settings = (Settings){.hr_max = 190, .prep_s = 5, .vibrate = true, .auto_start = true, .record = true,
                          .gps = true, .dark = workout_DarkMode_DARK_ON};
}

void settings_save(const Settings *s) {
  uint8_t b[workout_Settings_size];
  g_settings = *s;
  pb_ostream_t out = pb_ostream_from_buffer(b, sizeof b);
  if (pb_encode(&out, workout_Settings_fields, s)) persist_write_data(KEY_SETTINGS, b, out.bytes_written);
}

// Le SDK 4.44 ne donne pas encore dark_mode_service_peek() : d'ici là, le réglage vient du téléphone
// et la montre applique elle-même les horaires, donc aussi sans téléphone.
bool settings_is_day(void) {
  if (g_settings.theme != workout_Theme_SYSTEM) return g_settings.theme == workout_Theme_DAY;
#if PBL_API_EXISTS(dark_mode_service_peek)
  return !dark_mode_service_peek();
#else
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  return !dark_at(g_settings.dark, g_settings.dark_from, g_settings.dark_to, t->tm_hour * 60 + t->tm_min);
#endif
}

uint8_t store_program_count(void) {
  int32_t n = persist_read_int(KEY_PRG_COUNT);
  return n < 0 ? 0 : n > PRG_MAX ? PRG_MAX : n;
}

void store_program_set_count(uint8_t n) { persist_write_int(KEY_PRG_COUNT, n); }

bool store_program_write(uint8_t index, const uint8_t *data, uint16_t len) {
  if (index >= PRG_MAX || len > PART * PARTS) return false;
  for (int i = 0; i < PARTS; i++) {
    uint32_t key = KEY_PRG_BASE + index * 8 + i;
    int off = i * PART;
    if (off < len) {
      int n = len - off < PART ? len - off : PART;
      if (persist_write_data(key, data + off, n) != n) return false;
    } else if (persist_exists(key)) {
      persist_delete(key);
    }
  }
  return true;
}

bool store_program_load(uint8_t index, Program *out) {
  static uint8_t buf[PART * PARTS];
  int len = 0;
  for (int i = 0; i < PARTS; i++) {
    uint32_t key = KEY_PRG_BASE + index * 8 + i;
    if (!persist_exists(key)) break;
    int n = persist_read_data(key, buf + len, PART);
    if (n <= 0) return false;
    len += n;
  }
  return len > 0 && program_parse(out, buf, len);
}
