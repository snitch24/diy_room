# Room OS V0 Prototype Plan

## Scope

Room OS V0 has only three features:

- Idle table clock with selectable visual designs.
- Spotify/YouTube-style music CD visual.
- Remote control for AC and projector.

V0 now uses a TFT display in simulation because the clock faces, music visual, and remote UI need more space than the original OLED.

Everything else is intentionally postponed. Lighting, room nodes, sensors, scenes, and the iPhone app will build on top of these foundations later.

## Why This Scope

This gives the product a clear center:

- The device must first be a beautiful bedside/table clock.
- It should feel alive when music is playing.
- It should remove the daily friction of AC/projector remotes.

If these three things feel good, the room-control system has a strong base. If they feel bad, adding more devices will only make the product more confusing.

## Feature 1: Idle Table Clock

The idle screen is the default product experience.

Initial designs:

- Analog.
- Digital.
- Minimal.

The phone app can later choose the clock design. In the simulator, serial commands `1`, `2`, and `3` stand in for the app.

The simulator uses a DS1307 RTC for time. Real hardware should use a DS3231 RTC module.

## Feature 2: Music CD Visual

When music is playing on Spotify or YouTube Music, the clock can show a calm CD/loading visual.

For now this is manually opened through the menu or serial command `m`. Later, the iPhone app can trigger this when it detects or receives music state.

## Feature 3: AC And Projector Remote

The clock should replace the most common physical remote actions:

- AC power.
- AC target temperature.
- Projector power.

The simulator uses a purple LED as the IR transmitter. Real hardware will use an IR LED driven through a transistor.

## Interaction Model

The encoder rules are:

- Rotate: move selection or adjust an active value.
- Short press: select, apply, play/pause, or send.
- Long press: back one level.

Remote temperature flow:

1. Open `Remote`.
2. Rotate to `AC temp`.
3. Press to edit.
4. Rotate to change temperature.
5. Press again to send the IR command.
6. Long press backs out.

## Later Expansion

Only after V0 feels coherent:

- Build the SwiftUI app.
- Add real IR learn/send support.
- Test a better display.
- Add lights as a fourth feature.
- Add separate ESP32 Mini room nodes.
- Add temperature/presence sensors.
