#include "program.h"
#include <string.h>
#include "nanopb/pb_decode.h"
#include "proto/workout.pb.h"

// Les listes imbriquées sont lues au fil de l'eau, directement dans les tableaux de Program.
typedef struct { Program *p; uint16_t n_targets; } Parse;

static bool read_target(pb_istream_t *s, const pb_field_t *f, void **arg) {
  Parse *c = *arg;
  uint32_t v;
  if (!pb_decode_varint32(s, &v) || c->n_targets >= PRG_MAX_TARGETS || v > 65535) return false;
  c->p->targets[c->n_targets++] = v;
  return true;
}

static bool read_step(pb_istream_t *s, const pb_field_t *f, void **arg) {
  Parse *c = *arg;
  if (c->p->n_steps >= PRG_MAX_STEPS) return false;
  uint16_t first = c->n_targets;
  workout_Step m = workout_Step_init_zero;
  m.targets.funcs.decode = read_target;
  m.targets.arg = c;
  if (!pb_decode(s, workout_Step_fields, &m)) return false;
  if ((unsigned)m.mode > MODE_OPEN || m.exercise > 255 || m.weight > 255 || m.rest_s > 65535 || c->n_targets - first > 255) return false;
  Step *st = &c->p->steps[c->p->n_steps++];
  *st = (Step){.exercise = m.exercise, .mode = m.mode, .weight = m.weight, .rest = m.rest_s,
               .first_target = first, .n_targets = c->n_targets - first};
  strcpy(st->name, m.name);
  return true;
}

static bool read_block(pb_istream_t *s, const pb_field_t *f, void **arg) {
  Parse *c = *arg;
  if (c->p->n_blocks >= PRG_MAX_BLOCKS) return false;
  uint8_t first = c->p->n_steps;
  workout_Block m = workout_Block_init_zero;
  m.steps.funcs.decode = read_step;
  m.steps.arg = c;
  if (!pb_decode(s, workout_Block_fields, &m)) return false;
  if (!m.rounds || m.rounds > 99 || m.rest_s > 65535 || c->p->n_steps == first) return false;
  c->p->blocks[c->p->n_blocks++] = (Block){.rounds = m.rounds, .rest = m.rest_s, .first_step = first,
                                           .n_steps = c->p->n_steps - first};
  return true;
}

bool program_parse(Program *p, const uint8_t *data, uint16_t len) {
  memset(p, 0, sizeof *p);
  Parse c = {p, 0};
  workout_Program m = workout_Program_init_zero;
  m.blocks.funcs.decode = read_block;
  m.blocks.arg = &c;
  pb_istream_t s = pb_istream_from_buffer(data, len);
  if (!pb_decode(&s, workout_Program_fields, &m)) return false;
  strcpy(p->name, m.name);
  return p->n_blocks > 0;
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
