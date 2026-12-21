#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "driver/gpio.h"

#define BUTTON_COUNT 3
#define BUTTON_DEBOUNCE_SAMPLES 3

#define BUTTON_1_GPIO GPIO_NUM_19
#define BUTTON_2_GPIO GPIO_NUM_23
#define BUTTON_3_GPIO GPIO_NUM_18

typedef struct {
    bool pressed;
    bool changed;
} button_event_t;

esp_err_t buttons_init(void);
void buttons_poll(button_event_t events[BUTTON_COUNT]);
