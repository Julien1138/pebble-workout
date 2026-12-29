#include "log_store.h"
#include "store.h"

#define LOG_CAPACITY 3000   // blocs de 248 octets au plus, environ 740 Ko sur le 1 Mo permis
#define LOG_ACC_LIMIT 2800  // au-delà, on ne garde plus que l'essentiel
#define HDR 8
#define DATA 240
#define FIFO 8192

typedef struct {
  uint32_t head, tail;  // prochain à écrire, plus ancien à envoyer
  uint32_t session;     // 0 = aucune séance ouverte
  uint16_t rank;
} Meta;

static Meta s_meta;
static uint8_t s_fifo[FIFO];
static uint16_t s_len;

static void save_meta(void) { persist_write_data(KEY_LOG_META, &s_meta, sizeof s_meta); }
static uint32_t key_of(uint32_t seq) { return KEY_LOG_BASE + seq % LOG_CAPACITY; }

static void write_block(bool last) {
  uint8_t b[HDR + DATA];
  uint8_t n = s_len < DATA ? s_len : DATA;
  if (s_meta.head - s_meta.tail < LOG_CAPACITY) {
    memcpy(b, &s_meta.session, 4);
    memcpy(b + 4, &s_meta.rank, 2);
    b[6] = last ? 1 : 0;
    b[7] = n;
    memcpy(b + HDR, s_fifo, n);
    if (persist_write_data(key_of(s_meta.head), b, HDR + n) == HDR + n) {
      s_meta.head++;
    } else {
      APP_LOG(APP_LOG_LEVEL_ERROR, "journal: ecriture refusee");
    }
  }
  s_meta.rank++;  // un trou dans les rangs signale une perte au téléphone
  s_len -= n;
  memmove(s_fifo, s_fifo + n, s_len);
  save_meta();
}

void log_init(void) {
  if (persist_exists(KEY_LOG_META)) persist_read_data(KEY_LOG_META, &s_meta, sizeof s_meta);
  if (s_meta.session) {  // l'app s'est arrêtée en pleine séance
    s_len = 0;
    log_close();
  }
}

void log_open(uint32_t session) {
  s_meta.session = session;
  s_meta.rank = 0;
  s_len = 0;
  save_meta();
}

void log_write(const void *data, uint16_t len) {
  if (!s_meta.session) return;
  while (s_len + len > FIFO) write_block(false);
  memcpy(s_fifo + s_len, data, len);
  s_len += len;
}

bool log_has_room_for_acc(void) { return s_meta.head - s_meta.tail < LOG_ACC_LIMIT; }

void log_service(void) {
  if (s_meta.session && s_len >= DATA) write_block(false);
}

void log_close(void) {
  if (!s_meta.session) return;
  while (s_len > DATA) write_block(false);
  write_block(true);
  s_meta.session = 0;
  save_meta();
}

uint16_t log_pending(void) { return s_meta.head - s_meta.tail; }

uint16_t log_peek(uint8_t *out, uint16_t max, uint32_t *last_seq) {
  uint16_t n = 0;
  for (uint32_t s = s_meta.tail; s != s_meta.head; s++) {
    if (n + HDR + DATA > max) break;
    int r = persist_read_data(key_of(s), out + n, HDR + DATA);
    if (r >= HDR) n += r;
    *last_seq = s;
  }
  return n;
}

void log_ack(uint32_t seq) {
  if (seq - s_meta.tail >= s_meta.head - s_meta.tail) return;  // hors fenêtre
  while (s_meta.tail != seq + 1) persist_delete(key_of(s_meta.tail++));
  save_meta();
}
