# Task: DMA lighting, scrub wave, status colours, screen backlight

## Do
- Replace interrupt-blocking NeoPixel output with DMA. Check which Grand Central pins the chosen library supports before assigning pins.
- Three chains: tubes (8), colons (count not final), screen backlight (18, clockwise, on a spare 74HCT125 channel).
- Fast-scrub wave and status colours exactly as in `notes/display-and-lighting.md`. The backlight can match the wave.
- Flash safety is a requirement: no more than about 1.4 flashes per second per light, capped brightness, no saturated red flashing, and a setting to turn it off. A steady red "lost" status is fine.

## Done when
- Timing tests for the animation pass, the build passes, and a bench check is written confirming no lost edges while animating.
