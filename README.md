# Room OS Simulator

Room OS starts as a simulator-first ESP32 bedside console prototype. This repo is intentionally focused on the first three product pillars before buying or soldering hardware.

## What This Project Is

This is a small embedded software project for an ESP32.

The important files are:

- `src/main.cpp`: the firmware code that would run on the ESP32.
- `platformio.ini`: tells PlatformIO which board, framework, and libraries to use.
- `diagram.json`: tells Wokwi what simulated hardware is connected.
- `wokwi.toml`: tells Wokwi where PlatformIO will place the compiled firmware.
- `docs/development-notes.md`: explains the embedded software structure for this project.
- `docs/prototype-plan.md`: captures the product idea and development direction.
- `docs/display-and-time.md`: explains the RTC and display direction.

## Current Simulation

The Wokwi prototype models:

- ESP32 DevKit V1 as the room controller.
- 2.8 inch ILI9341 TFT over SPI.
- DS1307 RTC over I2C for correct simulated time.
- EC11-style rotary encoder for the primary interaction.
- Simulated IR transmit LED for AC/projector command feedback.

The firmware now focuses on three features:

- Idle table clock with selectable faces: Analog, Digital, Minimal.
- Spotify/YouTube-style music CD visual.
- Remote control for AC and projector.

The idle clock reads time from the RTC. If the RTC is available, the display shows `RTC` in the status bar.

## Run In VS Code

1. Open VS Code.
2. Open this exact folder: `/Users/apple/Desktop/DIY`.
3. Install the `PlatformIO IDE` extension.
4. Install the `Wokwi Simulator` extension.
5. Restart VS Code after both extensions finish installing.
6. Wait for PlatformIO to initialize the project. It may download the ESP32 toolchain and libraries the first time.
7. Run `PlatformIO: Build`.
8. Start the Wokwi simulator. The simulator uses `diagram.json` and `wokwi.toml`.
9. Open the serial monitor to see debug logs from the firmware.

## If You See Red Errors

When you are new to embedded development, this part is confusing: VS Code can show red errors before the embedded toolchain is installed.

Common first-run errors:

- `Arduino.h: No such file or directory`
- `Adafruit_GFX.h: No such file or directory`
- `Adafruit_ILI9341.h: No such file or directory`
- `cannot open source file`

These usually mean PlatformIO has not installed the ESP32 framework and libraries yet. Run `PlatformIO: Build` once and let it finish. After that, reload VS Code.

If `PlatformIO: Build` itself fails, copy the first 20-30 lines of the build error and share them.

## Time

The simulator uses a DS1307 RTC module. In Wokwi, it starts at the current system time with `initTime: "now"`.

For real hardware, we will likely buy a DS3231 RTC module instead because it is more accurate and better suited to a clock product.

## Serial Monitor

The serial monitor is how embedded firmware talks back to us while developing.

You should see logs such as:

- `[boot] Room OS TFT V0`
- `[view] IdleClock -> MainMenu`
- `[menu] Remote`
- `[remote] AC target 25`
- `[ir] tx pulses: 5`

When something does not work, these logs tell us whether the problem is input, display, state logic, or simulated hardware wiring.

## Simulated App Commands

Before we build the iPhone app, the serial monitor can pretend to be the app.

Type one character into the serial monitor:

- `h`: Home/idle clock
- `c`: Clock design picker
- `m`: Music visual
- `r`: Remote control
- `a`: Toggle AC power and simulate IR send
- `p`: Toggle projector power and simulate IR send
- `+`: Raise AC target temperature
- `-`: Lower AC target temperature
- `1`: Analog clock face
- `2`: Digital clock face
- `3`: Minimal clock face

## Interaction Model

- Rotate the encoder to open/navigate the Room OS menu.
- Press the encoder to select.
- Long press backs out one level. From the main menu, long press returns to the idle clock.
- In `Clock`, rotate through clock designs and press to apply.
- In `Music`, the TFT shows an animated CD/loading visual.
- In `Remote`, rotate through AC power, AC temp, and Projector.
- In `Remote > AC temp`, press to edit, rotate to change temperature, press again to send.
- The purple LED represents IR transmission.

## Important Boundary

The simulator validates flow, screen hierarchy, and interaction feel. It does not yet validate final IR protocol timing, transistor drive current, enclosure ergonomics, display choice, or iPhone app integration.
