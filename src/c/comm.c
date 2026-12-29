#include "comm.h"
#include "log_store.h"
#include "store.h"

#define OUT_MAX 2000
#define RETRY_MS 4000

static void (*s_changed)(void);
static bool s_ready;      // le JavaScript du téléphone répond
static bool s_waiting;    // un paquet attend sa confirmation
static uint32_t s_last;
static AppTimer *s_retry;
static uint8_t s_buf[OUT_MAX];

static void retry_cb(void *ctx) {
  s_retry = NULL;
  s_waiting = false;
  comm_kick();
}

static void arm_retry(void) {
  if (s_retry) app_timer_cancel(s_retry);
  s_retry = app_timer_register(RETRY_MS, retry_cb, NULL);
}

void comm_kick(void) {
  if (!s_ready || s_waiting || !log_pending()) return;
  if (!connection_service_peek_pebble_app_connection()) return;
  DictionaryIterator *it;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) return;
  uint16_t n = log_peek(s_buf, OUT_MAX, &s_last);
  dict_write_data(it, MESSAGE_KEY_LOG_DATA, s_buf, n);
  dict_write_uint32(it, MESSAGE_KEY_LOG_ACK, s_last);
  s_waiting = app_message_outbox_send() == APP_MSG_OK;
  arm_retry();  // sans confirmation du téléphone, on renvoie le même paquet
}

static void inbox(DictionaryIterator *it, void *ctx) {
  Tuple *t;
  if ((t = dict_find(it, MESSAGE_KEY_READY))) s_ready = true;
  if ((t = dict_find(it, MESSAGE_KEY_SETTINGS))) settings_save(t->value->data, t->length);
  if ((t = dict_find(it, MESSAGE_KEY_LOG_ACK))) {
    log_ack(t->value->uint32);
    s_waiting = false;
    if (s_retry) { app_timer_cancel(s_retry); s_retry = NULL; }
  }
  Tuple *idx = dict_find(it, MESSAGE_KEY_PRG_INDEX), *data = dict_find(it, MESSAGE_KEY_PRG_DATA);
  if (idx && data) store_program_write(idx->value->uint8, data->value->data, data->length);
  if ((t = dict_find(it, MESSAGE_KEY_PRG_COUNT))) {  // envoyé après le dernier programme
    store_program_set_count(t->value->uint8);
    if (s_changed) s_changed();
  }
  comm_kick();
}

static void dropped(AppMessageResult r, void *ctx) {
  APP_LOG(APP_LOG_LEVEL_WARNING, "message perdu: %d", r);
}

void comm_init(void (*programs_changed)(void)) {
  s_changed = programs_changed;
  app_message_register_inbox_received(inbox);
  app_message_register_inbox_dropped(dropped);
  app_message_open(1200, OUT_MAX + 64);
}
