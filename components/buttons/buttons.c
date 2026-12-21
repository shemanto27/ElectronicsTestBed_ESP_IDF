#include "buttons.h"

#include <stddef.h>

#include "driver/gpio.h"

#define BUTTON_GPIO_MASK ((1ULL << BUTTON_1_GPIO) | \
                          (1ULL << BUTTON_2_GPIO) | \
                          (1ULL << BUTTON_3_GPIO))

typedef struct {
    gpio_num_t gpio;
    int stable_level;
    int candidate_level;
    unsigned candidate_samples;
} button_state_t;

static button_state_t s_buttons[BUTTON_COUNT] = {
    {.gpio = BUTTON_1_GPIO},
    {.gpio = BUTTON_2_GPIO},
    {.gpio = BUTTON_3_GPIO},
};

esp_err_t buttons_init(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = BUTTON_GPIO_MASK,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t result = gpio_config(&config);
    if (result != ESP_OK) {
        return result;
    }

    for (size_t i = 0; i < BUTTON_COUNT; ++i) {
        s_buttons[i].stable_level = gpio_get_level(s_buttons[i].gpio);
        s_buttons[i].candidate_level = s_buttons[i].stable_level;
        s_buttons[i].candidate_samples = 0;
    }
    return ESP_OK;
}

void buttons_poll(button_event_t events[BUTTON_COUNT])
{
    for (size_t i = 0; i < BUTTON_COUNT; ++i) {
        button_state_t *button = &s_buttons[i];
        const int level = gpio_get_level(button->gpio);
        if (level != button->candidate_level) {
            button->candidate_level = level;
            button->candidate_samples = 0;
        } else if (button->candidate_samples < BUTTON_DEBOUNCE_SAMPLES) {
            ++button->candidate_samples;
        }

        events[i].changed = false;
        if (button->candidate_samples >= BUTTON_DEBOUNCE_SAMPLES &&
            button->stable_level != button->candidate_level) {
            button->stable_level = button->candidate_level;
            events[i].changed = true;
        }
        events[i].pressed = button->stable_level == 0;
    }
}
