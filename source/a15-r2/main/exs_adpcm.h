#ifndef EXS_ADPCM_H
#define EXS_ADPCM_H
#include <stddef.h>
#include <stdint.h>
#define EXS_BLOCK_BYTES 256
#define EXS_BLOCK_FRAMES 505
size_t exs_decode_block(const uint8_t *in,size_t bytes,int16_t *out,size_t frames);
#endif
