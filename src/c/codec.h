#pragma once
// Compression sans perte de l'accéléromètre : écart avec l'échantillon précédent, zigzag + varint.
// Sans dépendance Pebble.
#include <stdint.h>

typedef struct { int16_t x, y, z; } Acc3;

// Au pire 9 octets par échantillon. Le premier échantillon est codé par rapport à (0, 0, 0).
#define CODEC_MAX_BYTES(n) ((n) * 9)
uint16_t codec_encode(const Acc3 *in, uint8_t n, uint8_t *out);
