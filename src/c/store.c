#include "store.h"

#define PART 250
#define PARTS 4

Settings g_settings;

void settings_load(void) {
  g_settings = (Settings){1, 190, 0, 5, 1, 1, 1, 0};
  if (persist_exists(KEY_SETTINGS)) persist_read_data(KEY_SETTINGS, &g_settings, sizeof g_settings);
}

void settings_save(const uint8_t *data, uint16_t len) {
  if (len < sizeof g_settings || data[0] != 1) return;
  memcpy(&g_settings, data, sizeof g_settings);
  persist_write_data(KEY_SETTINGS, &g_settings, sizeof g_settings);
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
