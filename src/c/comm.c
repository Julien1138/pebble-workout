#include "comm.h"
#include "log_store.h"
#include "nanopb/pb_decode.h"
#include "nanopb/pb_encode.h"
#include "store.h"

#define OUT_MAX 2000
#define RETRY_S 4
#define PHONE_LOST_S 15   // sans réponse depuis ce délai, le téléphone est jugé absent
#define GPS_FRESH_S 12
#define GPS_RESEND_S 4
#define BATCH 4           // pendant la séance, on attend d'avoir quelques blocs
#define BATCH_S 10        // ou ce délai : moins de réveils du Bluetooth et du téléphone

static void (*s_changed)(void);
static bool s_ready;      // le JavaScript du téléphone s'est annoncé
static bool s_waiting;    // un paquet attend sa confirmation
static time_t s_sent_at, s_wait_since, s_last_send;
static uint32_t s_last;
static uint8_t s_buf[OUT_MAX];

static workout_GpsRequest s_gps;
static bool s_gps_dirty;
static time_t s_gps_sent, s_gps_at;
static workout_GpsProgress s_progress;

static bool linked(void) { return s_ready && connection_service_peek_pebble_app_connection(); }

bool comm_phone_ok(void) { return linked() && !(s_wait_since && time(NULL) - s_wait_since > PHONE_LOST_S); }

static bool gps_due(void) {
  time_t now = time(NULL);
  if (s_gps_dirty) return now - s_gps_sent >= GPS_RESEND_S || s_gps_sent == 0;
  // Le téléphone a redémarré son JavaScript, ou la liaison revient : on redemande.
  return s_gps.mode != workout_GpsMode_OFF && now - s_gps_at > GPS_FRESH_S && now - s_gps_sent >= GPS_RESEND_S;
}

static void flush(bool now_please) {
  if (!linked()) return;
  time_t now = time(NULL);
  if (s_waiting && now - s_sent_at >= RETRY_S) s_waiting = false;  // on renverra le même paquet
  bool gps = gps_due();
  bool data = !s_waiting && log_pending() &&
              (now_please || !log_is_open() || log_pending() >= BATCH || now - s_last_send >= BATCH_S);
  if (!gps && !data) return;

  if (!s_wait_since) s_wait_since = now;  // effacé par n'importe quelle réponse du téléphone
  DictionaryIterator *it;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) return;
  uint32_t last = s_last;
  workout_ToPhone tail = workout_ToPhone_init_zero;
  uint16_t n = data ? log_peek(s_buf, OUT_MAX - 32, &last) : 0;
  tail.has_seq = data;
  tail.seq = last;
  tail.has_gps = gps;
  tail.gps = s_gps;
  // Les blocs gardés en mémoire sont déjà encodés : la suite du message s'ajoute derrière.
  pb_ostream_t o = pb_ostream_from_buffer(s_buf + n, OUT_MAX - n);
  if (!pb_encode(&o, workout_ToPhone_fields, &tail)) return;
  dict_write_data(it, MESSAGE_KEY_PB, s_buf, n + o.bytes_written);
  if (app_message_outbox_send() != APP_MSG_OK) return;
  if (gps) s_gps_sent = now;
  if (data) {
    s_last = last;
    s_sent_at = s_last_send = now;
    s_waiting = true;
  }
}

void comm_kick(void) { flush(true); }
void comm_service(void) { flush(false); }

void comm_gps(uint32_t session, uint32_t run, workout_GpsMode mode) {
  if (s_gps.session == session && s_gps.run == run && s_gps.mode == mode) return;
  uint32_t cancelled = s_gps.session == session ? s_gps.cancelled : 0;
  s_gps = (workout_GpsRequest){.session = session, .run = run, .mode = mode, .cancelled = cancelled};
  s_gps_dirty = true;
  s_gps_sent = 0;
  comm_service();
}

void comm_gps_cancel(uint32_t run) {
  s_gps.cancelled = run;
  s_gps_dirty = true;
  s_gps_sent = 0;
}

bool comm_gps_distance(uint32_t run, uint32_t *meters) {
  if (s_progress.run != run || s_progress.mode != workout_GpsMode_ON || !s_progress.fix) return false;
  if (!linked() || time(NULL) - s_gps_at > GPS_FRESH_S) return false;
  *meters = s_progress.distance_m;
  return true;
}

static void inbox(DictionaryIterator *it, void *ctx) {
  static workout_ToWatch m;
  Tuple *t = dict_find(it, MESSAGE_KEY_PB);
  if (!t) return;
  pb_istream_t in = pb_istream_from_buffer(t->value->data, t->length);
  if (!pb_decode(&in, workout_ToWatch_fields, &m)) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "message illisible: %s", PB_GET_ERROR(&in));
    return;
  }
  s_wait_since = 0;
  if (m.ready) {
    s_ready = true;
    s_waiting = false;
  }
  if (m.has_settings) {
    settings_save(&m.settings);
    if (s_changed) s_changed();
  }
  if (m.has_ack) {
    log_ack(m.ack);
    s_waiting = false;
  }
  if (m.has_gps) {
    s_progress = m.gps;
    s_gps_at = time(NULL);
    if (m.gps.run == s_gps.run && m.gps.mode == s_gps.mode) s_gps_dirty = false;
  }
  if (m.has_program) store_program_write(m.program.index, m.program.program.bytes, m.program.program.size);
  if (m.has_program_count) {  // envoyé après le dernier programme
    store_program_set_count(m.program_count);
    if (s_changed) s_changed();
  }
  comm_service();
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
