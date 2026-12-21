#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "driver/gpio.h"

#define TOUCH_SENSOR_GPIO GPIO_NUM_5
#define TOUCH_SENSOR_ACTIVE_LEVEL 1

esp_err_t touch_sensor_init(void);
bool touch_sensor_is_touched(void);
