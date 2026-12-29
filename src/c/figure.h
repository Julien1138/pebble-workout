#pragma once
#include <pebble.h>
#include "exercises.h"
void figure_draw(GContext *ctx, GRect box, const Exercise *e, uint32_t elapsed_ms);
