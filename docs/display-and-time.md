# Display And Time Direction

## Time Keeping

The simulator now uses a DS1307 RTC because Wokwi supports it directly. It starts from the current system time and keeps counting.

For real hardware, prefer a DS3231 RTC module instead of DS1307:

- Better accuracy.
- Common breakout boards.
- Works well for a clock product.
- Keeps time when the ESP32 restarts or loses power, as long as the RTC coin cell is installed.

The ESP32 can also get time from WiFi/NTP later, but the RTC is still useful because the clock should feel reliable even when WiFi is unavailable.

## Display Direction

Room OS V0 now uses an ILI9341 TFT in simulation.

For Room OS V0, do not use a dot matrix as the main display.

Dot matrix is charming for a retro clock, but it is too low-resolution for:

- Analog clock faces.
- Music CD visual.
- AC/projector remote UI.
- Future premium product feel.

Current path:

1. Use the Wokwi ILI9341 TFT to explore richer UI.
2. Keep the UI surface focused on Clock, Music, and Remote.
3. Choose the final physical display after the TFT interaction feels right.

The Wokwi-supported ILI9341 is a 2.8 inch 240x320 color TFT over SPI, which is a good simulation candidate for the next UI experiment.

## Product Taste

For the premium Room OS direction:

- OLED: minimal, sharp, hidden-display feel, but too constrained for this UI direction.
- TFT: richer UI, better music visuals, better app-like remote states.
- Dot matrix: warm and expressive, but more like a retro object than a premium room console.

Current recommendation: continue V0 on TFT, then decide whether the final product should be color TFT or a larger premium OLED.
