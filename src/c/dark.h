#pragma once
#include "proto/workout.pb.h"
// Le mode sombre est-il actif à cette minute de la journée ? L'horaire peut passer minuit.
static inline bool dark_at(workout_DarkMode mode, uint32_t from, uint32_t to, uint32_t minute) {
  if (mode != workout_DarkMode_DARK_SCHEDULED) return mode == workout_DarkMode_DARK_ON;
  const uint32_t day = 24 * 60;
  return (minute + day - from % day) % day < (to % day + day - from % day) % day;
}
