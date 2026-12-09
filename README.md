# 菜地墒情仪 · Pico Soil Monitor

An original Raspberry Pi Pico project: a soil-moisture monitor for a vegetable plot, with an OLED and a buzzer.

## What it does

- Reads a capacitive soil-moisture sensor every 5 seconds, smooths it with a 10-sample moving average.
- Shows moisture % and a dry / ok / wet verdict on a 128×64 SSD1306 OLED.
- Buzzer beeps twice when the soil drops below the dry threshold, then stays quiet for 10 minutes so it does not nag.
- A button toggles between % view and raw ADC view.
- Calibration: hold the button at boot to record the wet value, release to record the dry value, saved to flash.

## Hardware

Raspberry Pi Pico, capacitive soil sensor (analog out to GP26), SSD1306 OLED I2C (GP0 SDA, GP1 SCL), passive buzzer to GP15, button to GP14.

## Build

Arduino IDE 2.x, `Raspberry Pi Pico` board package (Arduino-Pico). Libraries: Adafruit SSD1306, Adafruit GFX. Open `src/soil-monitor.ino`, upload.

## Files

- `src/soil-monitor.ino` — whole firmware, commented in Chinese.
- `docs/wiring.md` — wiring and calibration steps.

## License

MIT.
