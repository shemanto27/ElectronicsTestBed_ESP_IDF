idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES buzzer buttons led_indicator oled_display touch_sensor log freertos
)
