#pragma once

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"

#define OLED_DISPLAY_SDA_GPIO GPIO_NUM_21
#define OLED_DISPLAY_SCL_GPIO GPIO_NUM_22
#define OLED_DISPLAY_WIDTH 128
#define OLED_DISPLAY_HEIGHT 32
#define OLED_DISPLAY_ADDRESS_1 0x3C
#define OLED_DISPLAY_ADDRESS_2 0x3D

esp_err_t oled_display_init(void);
esp_err_t oled_display_scan_i2c(void);
void oled_display_show_status(bool touch_on,
                              const bool buttons_pressed[3],
                              bool led_on);
