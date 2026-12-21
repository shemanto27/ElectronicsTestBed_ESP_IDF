#include "led_indicator.h"

#include "driver/gpio.h"

esp_err_t led_indicator_init(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << LED_INDICATOR_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t result = gpio_config(&config);
    if (result != ESP_OK) {
        return result;
    }
    return led_indicator_set(false);
}

esp_err_t led_indicator_set(bool on)
{
    const int level = on ? LED_INDICATOR_ACTIVE_LEVEL : !LED_INDICATOR_ACTIVE_LEVEL;
    return gpio_set_level(LED_INDICATOR_GPIO, level);
}
