#include "exercises.h"
#include "exercises_data.h"

#define N ((int)(sizeof(EXERCISES) / sizeof(EXERCISES[0])))

const Exercise *exercise_get(uint8_t id) {
  for (int i = 0; i < N; i++) {
    if (EXERCISES[i].id == id) return &EXERCISES[i];
  }
  return &EXERCISES[N - 1];  // "Autre exercice"
}
