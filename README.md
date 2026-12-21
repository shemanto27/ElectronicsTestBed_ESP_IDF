# ESP32 component test

This small ESP-IDF app checks an SSD1306 I2C OLED, a digital-output touch
sensor, three push buttons, a buzzer, and the ESP32's built-in LED.
<img width="1600" height="1200" alt="image" src="https://github.com/user-attachments/assets/a1e3af91-b9b1-4673-a7fa-02a717bf64ba" />

## Project structure

Each device has its own ESP-IDF component. Its GPIO and device settings are in
the component's public header; its driver code is in the matching `.c` file.

| Component | GPIO/configuration | Functionality |
|---|---|---|
| `components/oled_display/` | `include/oled_display.h` | SSD1306 I2C setup and status screen |
| `components/touch_sensor/` | `include/touch_sensor.h` | Touch input and active level |
| `components/buttons/` | `include/buttons.h` | Button pins and debounce |
| `components/buzzer/` | `include/buzzer.h` | Buzzer pin and PWM frequency |
| `components/led_indicator/` | `include/led_indicator.h` | LED pin and active level |
| `main/main.c` | — | Starts components and coordinates the test |

Change a component's `*_GPIO` setting in its header to use another pin. The
board wiring below must match those settings.

## Wiring

Use the GPIO numbers below, not board silkscreen aliases such as `D22`.
Connect all component grounds to ESP32 GND.

| Component | Connection |
|---|---|
| OLED VCC | 3V3 |
| OLED GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| Touch sensor signal / OUT | GPIO5 |
| Touch sensor VCC / GND | Match the sensor module's specification / GND |
| Buzzer + | GPIO4 |
| Buzzer - | GND |
| Button 1 | GPIO19 to GND when pressed |
| Button 2 | GPIO23 to GND when pressed |
| Button 3 | GPIO18 to GND when pressed |
| Built-in LED | GPIO2 (on many classic ESP32 DevKit boards) |

The button inputs use the ESP32's internal pull-ups, so each button should
connect its GPIO to GND when pressed. Do not connect a button input directly to
3.3V while using this wiring.

GPIO21/22 are valid I2C pins on a classic ESP32; `D22` should mean GPIO22 on
your board. The app scans for the OLED at I2C address `0x3C` and `0x3D`.
The OLED is configured for 128x32 pixels.

In my case oled_display: SSD1306 acknowledged at 0x3C

### OLED Display Details(link)[https://store.roboticsbd.com/display/1634-091-inch-128x32-blue-oled-display-module-with-i2ciic-serial-interface-robotics-bangladesh.html]:
- Size: 0.91 inch
- Resolution: 128 x 32
- Controlling Chip: SSD1306
- Display Area: 22.384 x 5.584mm
- Driving Voltage: 3-5V
- Operating Temperature: -40~70 celsius
- Interface Type: IIC
- Light Color: White

### Push Button Details(link)[https://store.roboticsbd.com/electronic-switches/761-push-button-switch-robotics-bangladesh.html]:
- 2 PIN
- Single-Pole Single-Throw (SPST) through-hole design

### Electrical and boot notes

- Power the OLED from 3.3V. Some breakout boards accept 5V power but pull their
  I2C lines up to their supply voltage; 3.3V avoids exposing ESP32 GPIOs to 5V.
  The display board should have I2C pull-ups to 3.3V; add external pull-ups if
  your board does not include them.
- Check the touch board's signal voltage before connecting it. Its OUT signal
  must not exceed 3.3V. This test assumes the signal is HIGH when touched; set
  `TOUCH_SENSOR_ACTIVE_LEVEL` in
  `components/touch_sensor/include/touch_sensor.h` to `0` if your module is
  active-low.
- GPIO2, GPIO4, and GPIO5 are strapping pins on the original ESP32. Attached
  hardware can affect boot if it forces these pins to the wrong level while
  resetting. If the board fails to boot reliably, move the touch sensor and
  buzzer to non-strapping GPIOs and update the pin definitions. The built-in
  LED's GPIO is board-specific; verify that your board actually uses GPIO2.
- If the built-in LED turns on when the screen says `LED OFF`, change
  `LED_INDICATOR_ACTIVE_LEVEL` in
  `components/led_indicator/include/led_indicator.h` to `0`.
- Connect a small buzzer module only if its input is safe for a 3.3V GPIO. Use
  a transistor driver for a buzzer that draws more current than a GPIO can
  supply. PWM at 2 kHz supports passive buzzers; active buzzers may sound
  differently.

## What the test does

- The OLED shows live touch, button, and LED states. The rest of the test
  continues running if no OLED is found.
- Touch changes and debounced button presses/releases are printed to the serial
  monitor. The touch input is expected to idle LOW.
- The buzzer gives a short tone at startup and on each button press.
- The built-in LED blinks while the touch sensor is touched (500 ms on,
  500 ms off), then turns off when released.
- The OLED scan result and input events appear in the ESP-IDF serial monitor.

This is a functional smoke test, not an electrical self-test: a component must
be observed physically (display, sound, LED) or through its input response.

## Build and run

This code uses ESP-IDF's I2C master driver and split GPIO/LEDC driver
components (ESP-IDF 5.3 or newer; tested APIs are compatible with ESP-IDF
6.1.1).

### Setup

1. Install ESP-IDF 5.3 or newer and its tools by following Espressif's
   [Get Started guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/).
2. Open an ESP-IDF terminal (or source `export.sh` from your ESP-IDF
   installation), then change to this project directory.
3. Connect the ESP32 over USB. Set the target once, then build, flash, and open
   the serial monitor:

```sh
idf.py set-target esp32
idf.py build
idf.py -p PORT flash monitor
```

Replace `PORT` with your board's serial port (for example, `/dev/ttyUSB0`).
Press Ctrl-] to exit the monitor. In the VS Code ESP-IDF extension, the
equivalent workflow is set target, build, flash, and monitor.

If neither OLED address acknowledges or a probe times out, the firmware
automatically scans valid 7-bit addresses (`0x08`-`0x77`) using the already
initialized I2C bus. `ESP_ERR_NOT_FOUND` means that address did not acknowledge;
a timeout is inconclusive and is reported separately. Check OLED power and
shared ground, ensure SDA goes to GPIO21 and SCL to GPIO22, verify that the
module is in I2C mode, and check for pull-ups to 3.3V. External pull-ups are
recommended; the ESP32's internal pull-ups are weak for I2C. If your display
uses another address, update `OLED_DISPLAY_ADDRESS_1` /
`OLED_DISPLAY_ADDRESS_2` in `components/oled_display/include/oled_display.h`.
The rest of the test continues without an OLED after the scan.

The `spi_flash` size warning is separate from the OLED issue: your chip reports
4 MB but the app image had been configured for 2 MB. This project's flash-size
setting is now 4 MB to match the reported chip; leave it that way only if your
board indeed has 4 MB of flash.

Buttons should be wired between their configured GPIO pins and GND.
