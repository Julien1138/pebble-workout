#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/c/program.h"
#include "../src/c/dark.h"
#include "../src/c/nanopb/pb_decode.h"
#include "../src/c/nanopb/pb_encode.h"
#include "../src/c/proto/workout.pb.h"
// test_core programme.bin : déroulé vu par la montre
// test_core -settings f   : réglages vus par la montre
// test_core -acc          : échantillons "x y z" -> message Event encodé par nanopb
static uint8_t d[4096];
int main(int argc, char **argv) {
  if (!strcmp(argv[1], "-acc")) {
    workout_Event e = {.which_kind = workout_Event_accel_tag};
    int n = 0, v[3], p[3] = {0};
    while (n < 25 && scanf("%d %d %d", v, v + 1, v + 2) == 3) {
      for (int k = 0; k < 3; k++) { e.kind.accel.deltas[e.kind.accel.deltas_count++] = v[k] - p[k]; p[k] = v[k]; }
      n++;
    }
    e.kind.accel.end_ms = 6000; e.kind.accel.rate = 25;
    pb_ostream_t o = pb_ostream_from_buffer(d, sizeof d);
    if (!pb_encode(&o, workout_Event_fields, &e)) return 1;
    fwrite(d, 1, o.bytes_written, stdout);
    return 0;
  }
  bool set = !strcmp(argv[1], "-settings");
  static Program p; Cursor c;
  FILE *f = fopen(argv[set ? 2 : 1], "rb"); int n = fread(d, 1, sizeof d, f);
  if (set) {
    static workout_ToWatch m;
    pb_istream_t in = pb_istream_from_buffer(d, n);
    if (!pb_decode(&in, workout_ToWatch_fields, &m) || !m.has_settings) return 1;
    printf("%d %d %d %d%d%d%d%d\n", (int)m.settings.hr_max, (int)m.settings.hr_alert, (int)m.settings.prep_s, m.settings.vibrate, m.settings.auto_start, m.settings.record, (int)m.settings.theme, m.settings.gps);
    if (m.settings.figure) printf("figure %d\n", (int)m.settings.figure);
    if (m.settings.dark) {  // minutes sombres dans la journée, puis état à 0 h et à midi
      int n = 0; for (int i = 0; i < 1440; i++) n += dark_at(m.settings.dark, m.settings.dark_from, m.settings.dark_to, i);
      printf("%d %d %d\n", n, dark_at(m.settings.dark, m.settings.dark_from, m.settings.dark_to, 0), dark_at(m.settings.dark, m.settings.dark_from, m.settings.dark_to, 720));
    }
    return 0;
  }
  if (!program_parse(&p, d, n)) { puts("REFUSE"); return 1; }
  for (int i = 0; i < n; i++) {  // tronqué ou abîmé : jamais d'accès hors limites (compilé avec -fsanitize)
    static Program q; uint8_t *cut = malloc(n); memcpy(cut, d, n);
    program_parse(&q, cut, i);
    cut[i] ^= 0x55; if (program_parse(&q, cut, n) && program_first(&q, &c)) do { program_step(&q, c); program_target(&q, c); } while (program_next(&q, &c));
    free(cut);
  }
  printf("%s|%d\n", p.name, program_total_sets(&p));
  program_first(&p, &c);
  do { const Step *s = program_step(&p, c);
    printf("%d %d %d/%d ex%d m%d t%d r%d w%d %s\n", c.block, c.step, c.round + 1, p.blocks[c.block].rounds, s->exercise, s->mode, program_target(&p, c), program_rest_after(&p, c), s->weight, s->name);
  } while (program_next(&p, &c));
  return 0;
}
