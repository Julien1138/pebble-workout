#include "codec.h"

static uint8_t *put(uint8_t *o, int32_t d) {
  uint32_t v = d < 0 ? ((uint32_t)(-d) << 1) - 1 : (uint32_t)d << 1;
  while (v >= 0x80) { *o++ = (uint8_t)(v | 0x80); v >>= 7; }
  *o++ = (uint8_t)v;
  return o;
}

uint16_t codec_encode(const Acc3 *in, uint8_t n, uint8_t *out) {
  uint8_t *o = out;
  Acc3 p = {0, 0, 0};
  for (uint8_t i = 0; i < n; i++) {
    o = put(o, in[i].x - p.x);
    o = put(o, in[i].y - p.y);
    o = put(o, in[i].z - p.z);
    p = in[i];
  }
  return (uint16_t)(o - out);
}
