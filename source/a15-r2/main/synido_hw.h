#pragma once
#include "performance.h"
#include "esp_err.h"
esp_err_t exs_hw_start(void);
/* Called only by the USB audio owner. */
void exs_hw_apply(perf_engine *c);
