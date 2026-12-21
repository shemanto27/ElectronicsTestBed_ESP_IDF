#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "driver/gpio.h"

#define LED_INDICATOR_GPIO GPIO_NUM_2
#define LED_INDICATOR_ACTIVE_LEVEL 1

esp_err_t led_indicator_init(void);
esp_err_t led_indicator_set(bool on);
