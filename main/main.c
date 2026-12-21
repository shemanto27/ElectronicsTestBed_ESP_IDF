#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "buzzer.h"
#include "buttons.h"
#include "esp_err.h"
#include "esp_log.h"
#include "led_indicator.h"
#include "oled_display.h"
#include "touch_sensor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define POLL_INTERVAL_MS 20

static const char *TAG = "component_test";
static const char *s_button_names[BUTTON_COUNT] = {
    "Button 1",
    "Button 2",
    "Button 3",
};

void app_main(void)
{
    ESP_ERROR_CHECK(touch_sensor_init());
    ESP_ERROR_CHECK(led_indicator_init());
    ESP_ERROR_CHECK(buttons_init());
    ESP_ERROR_CHECK(buzzer_init());
    buzzer_beep(100);

    const esp_err_t oled_result = oled_display_init();
    const bool oled_available = oled_result == ESP_OK;
    if (oled_result == ESP_ERR_NOT_FOUND || oled_result == ESP_ERR_TIMEOUT) {
        const esp_err_t scan_result = oled_display_scan_i2c();
        if (scan_result != ESP_OK) {
            ESP_LOGE(TAG, "I2C scan failed: %s", esp_err_to_name(scan_result));
        }
    } else if (!oled_available) {
        ESP_ERROR_CHECK(oled_result);
    }

    bool touch_on = touch_sensor_is_touched();
    bool led_on = touch_on;
    ESP_ERROR_CHECK(led_indicator_set(led_on));
    int elapsed_ms = 0;
    button_event_t button_events[BUTTON_COUNT];
    bool button_pressed[BUTTON_COUNT] = {false};
    buttons_poll(button_events);
    for (size_t i = 0; i < BUTTON_COUNT; ++i) {
        button_pressed[i] = button_events[i].pressed;
    }

    if (oled_available) {
        oled_display_show_status(touch_on, button_pressed, led_on);
    }
    ESP_LOGI(TAG, "Component test running; touch sensor to blink LED");

    for (;;) {
        bool display_changed = false;
        const bool current_touch = touch_sensor_is_touched();
        if (current_touch != touch_on) {
            touch_on = current_touch;
            ESP_LOGI(TAG, "Touch sensor: %s", touch_on ? "TOUCHED" : "released");
            elapsed_ms = 0;
            led_on = touch_on;
            ESP_ERROR_CHECK(led_indicator_set(led_on));
            display_changed = true;
        }

        buttons_poll(button_events);
        for (size_t i = 0; i < BUTTON_COUNT; ++i) {
            button_pressed[i] = button_events[i].pressed;
            if (button_events[i].changed) {
                ESP_LOGI(TAG, "%s %s", s_button_names[i],
                         button_pressed[i] ? "pressed" : "released");
                if (button_pressed[i]) {
                    buzzer_beep(60);
                }
                display_changed = true;
            }
        }

        if (touch_on) {
            elapsed_ms += POLL_INTERVAL_MS;
            if (elapsed_ms >= 500) {
                elapsed_ms = 0;
                led_on = !led_on;
                ESP_ERROR_CHECK(led_indicator_set(led_on));
                display_changed = true;
            }
        }

        if (oled_available && display_changed) {
            oled_display_show_status(touch_on, button_pressed, led_on);
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_INTERVAL_MS));
    }
}
