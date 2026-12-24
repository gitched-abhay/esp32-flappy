# ESP32 Flappy

A small Flappy-style game for an ESP32 dev board, an SSD1306 128x64 OLED, an HW-504 joystick and breadboard buttons.

## Circuit diagram

![ESP32 Flappy circuit diagram](docs/circuit-diagram.svg)

A full-size version is in [`docs/circuit-diagram.svg`](docs/circuit-diagram.svg).

## Hardware

| Part | Connection |
| --- | --- |
| SSD1306 OLED (I2C, address 0x3C) | VCC → 3V3, GND → GND, SDA → GPIO21, SCL → GPIO22 |
| HW-504 joystick | VCC → 3V3, GND → GND, VRy (up/down) → GPIO34, VRx (left/right) → GPIO35 (not used), SW → not used |
| Buttons (optional, for start/retry) | one side → a GPIO pin, other side → GND |
| Buzzer | + → GPIO33, − → GND |

### Button pins

The game checks these pins at start: GPIO0, 2, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 23, 25, 26, 27.

A pin rests HIGH and reads LOW when its button is pressed. Pins that rest LOW are ignored.
Every button works the same way: start and restart.

GPIO21 and GPIO22 are used by the OLED. GPIO33 is used by the buzzer. GPIO34 and GPIO35 are used by the joystick.

## Controls

- Push the joystick up: the bird goes up.
- Push the joystick down: the bird goes down.
- Release the joystick: gravity pulls the bird down, faster and faster (top speed 2.0 px per frame).
- Pushing the joystick or pressing a button starts and restarts the game.

The joystick center value is read at boot (normally about 1860). Up reads near 0 and down reads near 4095.
If up and down feel swapped, change `JOY_UP_HIGH` in the sketch.

## Pipes

Each pipe has a random gap position (from 6 to 24 pixels from the top), so pipe heights change as you play.

## Sound

- Button press: 2200 Hz beep, 70 ms.
- Game over: falling tones at 1500, 1100 and 700 Hz.

Buzzer GPIO is set with `#define BUZZER_PIN 33` in the sketch.

## Build and upload

Use Arduino IDE or Arduino CLI with the ESP32 board package (Espressif) installed.

```sh
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306"
arduino-cli compile --fqbn esp32:esp32:esp32 flappy_esp32
arduino-cli upload -p COM8 --fqbn esp32:esp32:esp32 flappy_esp32
```

Change `COM8` to your port. Board: ESP32 Dev Module.

## Folders

- `flappy_esp32/` — the game.
- `tools/probe/` — finds the OLED I2C address and button pins.
- `tools/buzzer_find/` — plays a tone on one GPIO at a time and shows the pin on the OLED, to find the buzzer pin.
