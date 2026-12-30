#include "log_store.h"
#include "nanopb/pb_encode.h"
#include "store.h"

#define LOG_CAPACITY 3000   // blocs de 251 octets au plus, environ 740 Ko sur le 1 Mo permis
#define LOG_SENSOR_LIMIT 2800  // au-delà, on ne garde plus que l'essentiel
#define DATA 232
#define STORED (3 + workout_Chunk_size)  // étiquette, longueur, message Chunk
#define TAG(n) ((n) << 3 | PB_WT_STRING)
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

static void put_len(uint8_t **p, uint8_t tag, uint32_t len) {  // étiquette et longueur, 3 octets au plus
  *(*p)++ = tag;
  if (len > 127) *(*p)++ = (len & 127) | 128;
  *(*p)++ = len > 127 ? len >> 7 : len;
}

static void write_block(bool last) {
  static workout_Chunk c;
  static uint8_t msg[workout_Chunk_size], b[STORED];
  uint8_t n = s_len < DATA ? s_len : DATA;
  if (s_meta.head - s_meta.tail < LOG_CAPACITY) {
    c.session = s_meta.session;
    c.rank = s_meta.rank;
    c.last = last;
    c.data.size = n;
    memcpy(c.data.bytes, s_fifo, n);
    pb_ostream_t o = pb_ostream_from_buffer(msg, sizeof msg);
    pb_encode(&o, workout_Chunk_fields, &c);
    uint8_t *p = b;
    put_len(&p, TAG(workout_ToPhone_chunks_tag), o.bytes_written);
    memcpy(p, msg, o.bytes_written);
    int total = p - b + o.bytes_written;
    if (persist_write_data(key_of(s_meta.head), b, total) == total) {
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

void log_event(const workout_Event *e) {
  static uint8_t msg[workout_Event_size], head[3];
  if (!s_meta.session) return;
  pb_ostream_t o = pb_ostream_from_buffer(msg, sizeof msg);
  if (!pb_encode(&o, workout_Event_fields, e)) return;
  uint8_t *p = head;
  put_len(&p, TAG(1), o.bytes_written);  // champ « events » de Journal
  uint16_t h = p - head, len = h + o.bytes_written;
  while (s_len + len > FIFO) write_block(false);
  memcpy(s_fifo + s_len, head, h);
  memcpy(s_fifo + s_len + h, msg, o.bytes_written);
  s_len += len;
}

bool log_has_room_for_sensors(void) { return s_meta.head - s_meta.tail < LOG_SENSOR_LIMIT; }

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

bool log_is_open(void) { return s_meta.session != 0; }
uint32_t log_session(void) { return s_meta.session; }
uint16_t log_pending(void) { return s_meta.head - s_meta.tail; }

uint16_t log_peek(uint8_t *out, uint16_t max, uint32_t *last_seq) {
  uint16_t n = 0;
  for (uint32_t s = s_meta.tail; s != s_meta.head; s++) {
    if (n + STORED > max) break;
    int r = persist_read_data(key_of(s), out + n, STORED);
    if (r > 0) n += r;
    *last_seq = s;
  }
  return n;
}

void log_ack(uint32_t seq) {
  if (seq - s_meta.tail >= s_meta.head - s_meta.tail) return;  // hors fenêtre
  while (s_meta.tail != seq + 1) persist_delete(key_of(s_meta.tail++));
  save_meta();
}
