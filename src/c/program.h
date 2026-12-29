#pragma once
// Programme d'entraînement : décodage du format binaire et parcours des séries.
// Sans dépendance Pebble, testé sur ordinateur (tests/test_core.c).
//
// Format (petit-boutiste) :
//   u8 version=1 | u8 len, nom | u8 nb_blocs
//   bloc : u8 tours | u16 repos_entre_tours_s | u8 nb_étapes
//   étape : u8 exercice | u8 mode | u8 flags (bit0 : nom perso) | u16 repos_s | u8 lest (0,5 kg)
//           u8 nb_cibles | u16 cibles[] | [u8 len, nom]
#include <stdbool.h>
#include <stdint.h>

#define PRG_VERSION 1
#define PRG_MAX_BYTES 1000
#define PRG_MAX_BLOCKS 16
#define PRG_MAX_STEPS 48
#define PRG_MAX_TARGETS 256
#define PRG_NAME 32

typedef enum { MODE_REPS, MODE_TIME, MODE_DIST, MODE_OPEN } StepMode;

typedef struct {
  uint8_t exercise, mode, weight, n_targets;
  uint16_t rest, first_target;
  char name[PRG_NAME];
} Step;

typedef struct {
  uint8_t rounds, first_step, n_steps;
  uint16_t rest;
} Block;

typedef struct {
  char name[PRG_NAME];
  uint8_t n_blocks, n_steps;
  Block blocks[PRG_MAX_BLOCKS];
  Step steps[PRG_MAX_STEPS];
  uint16_t targets[PRG_MAX_TARGETS];
} Program;

typedef struct {
  uint8_t block, step, round;  // step est relatif au bloc
} Cursor;

bool program_parse(Program *p, const uint8_t *data, uint16_t len);
bool program_first(const Program *p, Cursor *c);
bool program_next(const Program *p, Cursor *c);
const Step *program_step(const Program *p, Cursor c);
uint16_t program_target(const Program *p, Cursor c);
uint16_t program_rest_after(const Program *p, Cursor c);  // repos après cette série
uint16_t program_total_sets(const Program *p);
