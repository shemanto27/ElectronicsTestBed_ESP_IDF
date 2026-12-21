#include "touch_sensor.h"

#include "driver/gpio.h"

esp_err_t touch_sensor_init(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << TOUCH_SENSOR_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&config);
}

bool touch_sensor_is_touched(void)
{
    return gpio_get_level(TOUCH_SENSOR_GPIO) == TOUCH_SENSOR_ACTIVE_LEVEL;
}
