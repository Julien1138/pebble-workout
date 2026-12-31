#pragma once
#include <stdint.h>

// tête, cou, hanches, puis (coude, main, genou, cheville, orteils) x 2, en (x, y)
#define FIG_COORDS 26

typedef struct {
  uint8_t id;
  const char *name, *name_fr;
  uint8_t cardio;       // course / marche
  uint8_t front;        // vu de face : les deux côtés ont la même couleur
  uint8_t head_r;
  uint8_t n_frames, n_props;
  uint16_t period_ms;   // 0 = position tenue
  const int8_t (*frames)[FIG_COORDS];
  const int8_t (*props)[4];
  const int8_t *turn;   // rotation du buste en degrés, une par image (> 0 : vers nous), ou NULL
} Exercise;

const Exercise *exercise_get(uint8_t id);
