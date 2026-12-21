#pragma once

#include <stdint.h>

#include "esp_err.h"
#include "driver/gpio.h"

#define BUZZER_GPIO GPIO_NUM_4
#define BUZZER_FREQUENCY_HZ 2000

esp_err_t buzzer_init(void);
void buzzer_beep(uint32_t duration_ms);
