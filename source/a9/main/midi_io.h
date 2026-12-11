#pragma once
#include "performance.h"
#include "esp_err.h"
esp_err_t exs_midi_start(void);
void exs_midi_send(void *ctx,uint8_t b,uint8_t dest);
void exs_midi_apply(perf_engine *p);
