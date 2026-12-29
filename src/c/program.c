#include "program.h"
#include <string.h>

typedef struct {
  const uint8_t *p, *end;
  bool err;
} Rd;

static uint8_t rd8(Rd *r) {
  if (r->p >= r->end) { r->err = true; return 0; }
  return *r->p++;
}
static uint16_t rd16(Rd *r) {
  uint16_t lo = rd8(r);
  return lo | (uint16_t)(rd8(r) << 8);
}
static void rdstr(Rd *r, char *out) {
  uint8_t len = rd8(r);
  if (r->end - r->p < len) { r->err = true; return; }
  uint8_t n = len < PRG_NAME ? len : PRG_NAME - 1;
  memcpy(out, r->p, n);
  out[n] = 0;
  r->p += len;
}

bool program_parse(Program *p, const uint8_t *data, uint16_t len) {
  memset(p, 0, sizeof *p);
  Rd r = {data, data + len, false};
  if (rd8(&r) != PRG_VERSION) return false;
  rdstr(&r, p->name);
  uint8_t nb = rd8(&r);
  uint16_t nt = 0;
  if (nb > PRG_MAX_BLOCKS) return false;
  for (uint8_t i = 0; i < nb && !r.err; i++) {
    Block *b = &p->blocks[i];
    b->rounds = rd8(&r);
    b->rest = rd16(&r);
    b->n_steps = rd8(&r);
    b->first_step = p->n_steps;
    if (!b->rounds || !b->n_steps || p->n_steps + b->n_steps > PRG_MAX_STEPS) return false;
    for (uint8_t j = 0; j < b->n_steps && !r.err; j++) {
      Step *s = &p->steps[p->n_steps++];
      s->exercise = rd8(&r);
      s->mode = rd8(&r);
      uint8_t flags = rd8(&r);
      s->rest = rd16(&r);
      s->weight = rd8(&r);
      s->n_targets = rd8(&r);
      s->first_target = nt;
      if (s->mode > MODE_OPEN || nt + s->n_targets > PRG_MAX_TARGETS) return false;
      for (uint8_t k = 0; k < s->n_targets; k++) p->targets[nt++] = rd16(&r);
      if (flags & 1) rdstr(&r, s->name);
    }
    p->n_blocks++;
  }
  return !r.err && p->n_blocks > 0;
}

bool program_first(const Program *p, Cursor *c) {
  *c = (Cursor){0, 0, 0};
  return p->n_blocks > 0;
}

bool program_next(const Program *p, Cursor *c) {
  const Block *b = &p->blocks[c->block];
  if (c->step + 1 < b->n_steps) { c->step++; return true; }
  if (c->round + 1 < b->rounds) { c->step = 0; c->round++; return true; }
  if (c->block + 1 < p->n_blocks) { *c = (Cursor){c->block + 1, 0, 0}; return true; }
  return false;
}

const Step *program_step(const Program *p, Cursor c) {
  return &p->steps[p->blocks[c.block].first_step + c.step];
}

uint16_t program_target(const Program *p, Cursor c) {
  const Step *s = program_step(p, c);
  if (!s->n_targets) return 0;
  uint8_t i = c.round < s->n_targets ? c.round : s->n_targets - 1;
  return p->targets[s->first_target + i];
}

uint16_t program_rest_after(const Program *p, Cursor c) {
  const Block *b = &p->blocks[c.block];
  const Step *s = program_step(p, c);
  Cursor n = c;
  if (!program_next(p, &n)) return 0;
  return (c.step + 1 == b->n_steps && b->rest) ? b->rest : s->rest;
}

uint16_t program_total_sets(const Program *p) {
  uint16_t n = 0;
  for (uint8_t i = 0; i < p->n_blocks; i++) n += p->blocks[i].rounds * p->blocks[i].n_steps;
  return n;
}
