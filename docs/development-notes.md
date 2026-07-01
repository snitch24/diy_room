# Room OS Development Notes

## Embedded Mental Model

An ESP32 program has two important functions:

- `setup()`: runs once when the board starts.
- `loop()`: runs forever after `setup()`.

In this project, `setup()` prepares the TFT, RTC, pins, serial monitor, and starting state. `loop()` repeatedly checks inputs, updates the clock/music animation, and redraws the display only when needed.

## How To Read The Firmware

Start with these parts of `src/main.cpp`:

- Pin constants near the top define the electrical connections.
- `View` defines the screens the device can show.
- `kMainMenuItems` defines the three top-level features.
- `render...()` functions draw the TFT screens.
- `poll...()` functions read inputs.
- `handle...()` functions decide what the interaction means.

This is a basic state machine. The current screen is stored in `view`, and interactions move from one view to another.

## How To Debug

Open the PlatformIO serial monitor after starting the simulator. You should see messages like:

- `[boot] Room OS TFT V0`
- `[view] IdleClock -> MainMenu`
- `[menu] Remote`
- `[remote] AC target 25`
- `[ir] tx pulses: 5`

These messages are not product UI. They are developer visibility so we can understand the firmware while building.

The serial monitor also accepts single-character commands. This simulates the future phone app before we build SwiftUI:

- `1`, `2`, `3`: choose Analog, Digital, or Minimal clock face.
- `c`: open Clock design.
- `m`: open Music.
- `r`: open Remote.
- `a`: toggle AC power.
- `p`: toggle Projector power.
- `h`: return home.
- `+` or `-`: adjust AC target temperature.

## Development Rule For This Project

Change one thing at a time:

1. Build.
2. Run in Wokwi.
3. Test with the encoder.
4. Check the serial monitor.
5. Then make the next change.

That habit matters more in embedded software because hardware bugs, wiring bugs, and code bugs can look similar.
