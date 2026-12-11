#pragma once
#include "performance.h"
#include "esp_err.h"
esp_err_t exs_led_start(void);
void exs_led_publish(const perf_engine *c);
