# Room OS Expected Design

## Product Direction

Room OS is a modular room controller, not a smart clock. V0 starts with the smallest useful product: a table clock, music visual, and AC/projector remote. The initial simulator and breadboard should prove this core interaction model before adding lights, sensors, nodes, or a PCB.

## MVP Simulation Scope

The first Wokwi version should answer these questions:

- Does the idle table clock feel good enough to live on a desk or bedside table?
- Is the rotary encoder good enough as the primary interaction?
- Does the music visual feel pleasant rather than gimmicky?
- Can AC/projector remote actions fit the product flow without exposing technical clutter?
- Is the device still usable when the iPhone app is not open?

## Simulated Components

| Function | Wokwi Part | ESP32 Pin |
| --- | --- | --- |
| TFT CS | ILI9341 | GPIO 5 |
| TFT D/C | ILI9341 | GPIO 16 |
| TFT MOSI | ILI9341 | GPIO 23 |
| TFT SCK | ILI9341 | GPIO 18 |
| RTC SDA | DS1307 | GPIO 21 |
| RTC SCL | DS1307 | GPIO 22 |
| Encoder CLK | KY-040 | GPIO 32 |
| Encoder DT | KY-040 | GPIO 33 |
| Encoder press | KY-040 SW | GPIO 25 |
| IR transmit placeholder | Purple LED | GPIO 26 |

## Expected Interaction States

### Idle Clock

The device should show a clock by default. V0 supports Analog, Digital, and Minimal designs.

### Menu

Rotating or pressing the encoder opens a compact menu with only Clock, Music, and Remote.

### Clock Design

The Clock screen chooses the idle clock face. Rotate changes design. Press applies and returns to idle.

### Music

The Music screen is a calm animated CD/loading visual for Spotify or YouTube Music state.

### Remote

The Remote screen handles AC power, AC target temperature, and projector power. In simulation, the IR TX LED stands in for real IR pulses.

Real AC/projector commands will later map to learned IR codes.

## Hardware Design Direction

Start with a breadboard:

- ESP32 DevKit V1.
- ILI9341 TFT for simulation and UI exploration.
- EC11 rotary encoder.
- IR receiver.
- IR LEDs driven through a transistor.
- Resistors and jumper wires.

Do not design a PCB until the interaction model is stable. The perfboard and PCB should follow the proven interaction layout, not drive it.

## Future System Direction

The room should eventually become distributed:

- Room Console.
- Projector Node.
- AC Node.
- LED Node.
- Sensor Node.

These are not part of V0.
