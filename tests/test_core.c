#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/c/codec.h"
#include "../src/c/program.h"
// usage : test_core programme.bin -> déroulé ; test_core -acc -> échantillons "x y z" vers binaire
int main(int argc, char **argv) {
  if (!strcmp(argv[1], "-acc")) {
    Acc3 a[25]; uint8_t o[CODEC_MAX_BYTES(25)]; int n = 0, x, y, z;
    while (n < 25 && scanf("%d %d %d", &x, &y, &z) == 3) a[n++] = (Acc3){x, y, z};
    fwrite(o, 1, codec_encode(a, n, o), stdout);
    return 0;
  }
  static uint8_t d[4096]; static Program p; Cursor c;
  FILE *f = fopen(argv[1], "rb"); int n = fread(d, 1, sizeof d, f);
  if (!program_parse(&p, d, n)) { puts("REFUSE"); return 1; }
  for (int i = 0; i < n; i++) {  // un programme tronqué est toujours refusé
    static Program q; uint8_t *cut = malloc(i ? i : 1); memcpy(cut, d, i);
    assert(!program_parse(&q, cut, i)); free(cut);
  }
  printf("%s|%d\n", p.name, program_total_sets(&p));
  program_first(&p, &c);
  do { const Step *s = program_step(&p, c);
    printf("%d %d %d/%d ex%d m%d t%d r%d w%d %s\n", c.block, c.step, c.round + 1, p.blocks[c.block].rounds, s->exercise, s->mode, program_target(&p, c), program_rest_after(&p, c), s->weight, s->name);
  } while (program_next(&p, &c));
  return 0;
}
