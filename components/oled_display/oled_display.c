#include "oled_display.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "oled_display";
static i2c_master_bus_handle_t s_i2c_bus;
static i2c_master_dev_handle_t s_oled_device;
static uint8_t s_framebuffer[OLED_DISPLAY_WIDTH * OLED_DISPLAY_HEIGHT / 8];

#define I2C_TIMEOUT_MS 100
#define I2C_SCAN_FIRST_ADDRESS 0x08
#define I2C_SCAN_LAST_ADDRESS 0x77

static const uint8_t s_font_letters[26][5] = {
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36},
    {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F},
    {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01},
    {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F},
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06},
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F},
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43},
};

static const uint8_t s_font_digits[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
};

static const uint8_t *glyph_for(char character)
{
    if (character >= 'A' && character <= 'Z') {
        return s_font_letters[character - 'A'];
    }
    if (character >= '0' && character <= '9') {
        return s_font_digits[character - '0'];
    }
    return NULL;
}

static void set_pixel(int x, int y)
{
    if (x >= 0 && x < OLED_DISPLAY_WIDTH &&
        y >= 0 && y < OLED_DISPLAY_HEIGHT) {
        s_framebuffer[(y / 8) * OLED_DISPLAY_WIDTH + x] |=
            (uint8_t)(1U << (y % 8));
    }
}

static void draw_text(int x, int y, const char *text)
{
    for (; *text != '\0'; ++text, x += 6) {
        const uint8_t *glyph = glyph_for(*text);
        if (glyph == NULL) {
            continue;
        }
        for (int column = 0; column < 5; ++column) {
            for (int row = 0; row < 7; ++row) {
                if ((glyph[column] & (1U << row)) != 0) {
                    set_pixel(x + column, y + row);
                }
            }
        }
    }
}

static void oled_command(uint8_t command)
{
    const uint8_t packet[] = {0x00, command};
    ESP_ERROR_CHECK(i2c_master_transmit(s_oled_device, packet, sizeof(packet), 100));
}

static esp_err_t oled_controller_init(void)
{
    const uint8_t init_commands[] = {
        0xAE,       0xD5, 0x80, 0xA8, 0x1F, 0xD3, 0x00, 0x40, 0x8D, 0x14,
        0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x02, 0x81, 0x8F, 0xD9, 0xF1,
        0xDB, 0x40, 0xA4, 0xA6, 0xAF,
    };
    uint8_t packet[sizeof(init_commands) + 1];
    packet[0] = 0x00;
    memcpy(&packet[1], init_commands, sizeof(init_commands));
    return i2c_master_transmit(s_oled_device, packet, sizeof(packet),
                               I2C_TIMEOUT_MS);
}

esp_err_t oled_display_init(void)
{
    if (s_i2c_bus != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = OLED_DISPLAY_SDA_GPIO,
        .scl_io_num = OLED_DISPLAY_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t result = i2c_new_master_bus(&bus_config, &s_i2c_bus);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "I2C master bus initialization failed: %s",
                 esp_err_to_name(result));
        return result;
    }

    const uint8_t addresses[] = {
        OLED_DISPLAY_ADDRESS_1,
        OLED_DISPLAY_ADDRESS_2,
    };
    uint8_t found_address = 0;
    bool probe_timed_out = false;
    for (size_t i = 0; i < sizeof(addresses) / sizeof(addresses[0]); ++i) {
        result = i2c_master_probe(s_i2c_bus, addresses[i],
                                  I2C_TIMEOUT_MS);
        if (result == ESP_OK) {
            found_address = addresses[i];
            break;
        }
        if (result == ESP_ERR_TIMEOUT) {
            probe_timed_out = true;
            ESP_LOGW(TAG, "I2C probe at 0x%02X timed out", addresses[i]);
        } else if (result != ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "I2C probe at 0x%02X failed: %s",
                     addresses[i], esp_err_to_name(result));
            return result;
        }
    }
    if (found_address == 0) {
        if (probe_timed_out) {
            ESP_LOGE(TAG, "Could not determine whether an SSD1306 is present; "
                          "I2C probe timed out");
            return ESP_ERR_TIMEOUT;
        }
        ESP_LOGE(TAG, "No SSD1306 found at I2C address 0x3C or 0x3D");
        return ESP_ERR_NOT_FOUND;
    }

    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = found_address,
        .scl_speed_hz = 100000,
    };
    result = i2c_master_bus_add_device(s_i2c_bus, &device_config, &s_oled_device);
    if (result != ESP_OK) {
        return result;
    }
    ESP_LOGI(TAG, "SSD1306 acknowledged at 0x%02X", found_address);
    return oled_controller_init();
}

esp_err_t oled_display_scan_i2c(void)
{
    if (s_i2c_bus == NULL) {
        ESP_LOGE(TAG, "I2C_SCAN: Cannot scan; I2C master bus is not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "I2C_SCAN: Starting I2C scan...");
    size_t devices_found = 0;
    size_t timeouts = 0;
    bool found_oled_address_1 = false;
    bool found_oled_address_2 = false;
    bool oled_address_1_timed_out = false;
    bool oled_address_2_timed_out = false;
    esp_err_t scan_error = ESP_OK;

    for (uint16_t address = I2C_SCAN_FIRST_ADDRESS;
         address <= I2C_SCAN_LAST_ADDRESS; ++address) {
        const bool is_oled_address =
            address == OLED_DISPLAY_ADDRESS_1 ||
            address == OLED_DISPLAY_ADDRESS_2;
        if (is_oled_address) {
            ESP_LOGI(TAG, "I2C_SCAN: Checking address 0x%02X...", address);
        }

        const esp_err_t result = i2c_master_probe(
            s_i2c_bus, (uint8_t)address, I2C_TIMEOUT_MS);
        if (result == ESP_OK) {
            ++devices_found;
            found_oled_address_1 |= address == OLED_DISPLAY_ADDRESS_1;
            found_oled_address_2 |= address == OLED_DISPLAY_ADDRESS_2;
            ESP_LOGI(TAG, "I2C_SCAN: Device found at 0x%02X", address);
        } else if (result == ESP_ERR_NOT_FOUND) {
            if (is_oled_address) {
                ESP_LOGI(TAG, "I2C_SCAN: No response at 0x%02X", address);
            }
        } else if (result == ESP_ERR_TIMEOUT) {
            ++timeouts;
            oled_address_1_timed_out |= address == OLED_DISPLAY_ADDRESS_1;
            oled_address_2_timed_out |= address == OLED_DISPLAY_ADDRESS_2;
            ESP_LOGW(TAG, "I2C_SCAN: Timeout at 0x%02X; device presence "
                          "could not be determined", address);
        } else {
            ESP_LOGE(TAG, "I2C_SCAN: Probe at 0x%02X failed: %s",
                     address, esp_err_to_name(result));
            if (scan_error == ESP_OK) {
                scan_error = result;
            }
        }
    }

    ESP_LOGI(TAG, "I2C_SCAN: OLED address 0x%02X: %s",
             OLED_DISPLAY_ADDRESS_1,
             found_oled_address_1 ? "detected" :
             (oled_address_1_timed_out ? "inconclusive (timeout)" :
                                         "not acknowledged"));
    ESP_LOGI(TAG, "I2C_SCAN: OLED address 0x%02X: %s",
             OLED_DISPLAY_ADDRESS_2,
             found_oled_address_2 ? "detected" :
             (oled_address_2_timed_out ? "inconclusive (timeout)" :
                                         "not acknowledged"));
    ESP_LOGI(TAG, "I2C_SCAN: Scan completed. %u device%s found; %u timeout%s "
                   "(timeouts are inconclusive).",
             (unsigned)devices_found, devices_found == 1 ? "" : "s",
             (unsigned)timeouts, timeouts == 1 ? "" : "s");
    return scan_error;
}

void oled_display_show_status(bool touch_on,
                              const bool buttons_pressed[3],
                              bool led_on)
{
    memset(s_framebuffer, 0, sizeof(s_framebuffer));
    draw_text(0, 0, "ESP32 TEST");
    draw_text(0, 8, touch_on ? "TOUCH ON" : "TOUCH OFF");

    char line[22];
    snprintf(line, sizeof(line), "B1 %s B2 %s",
             buttons_pressed[0] ? "ON" : "OFF",
             buttons_pressed[1] ? "ON" : "OFF");
    draw_text(0, 16, line);
    snprintf(line, sizeof(line), "B3 %s LED %s",
             buttons_pressed[2] ? "ON" : "OFF",
             led_on ? "ON" : "OFF");
    draw_text(0, 24, line);

    uint8_t packet[OLED_DISPLAY_WIDTH + 1];
    packet[0] = 0x40;
    for (int page = 0; page < OLED_DISPLAY_HEIGHT / 8; ++page) {
        oled_command((uint8_t)(0xB0 + page));
        oled_command(0x00);
        oled_command(0x10);
        memcpy(&packet[1], &s_framebuffer[page * OLED_DISPLAY_WIDTH],
               OLED_DISPLAY_WIDTH);
        ESP_ERROR_CHECK(i2c_master_transmit(s_oled_device, packet, sizeof(packet), 100));
    }
}
