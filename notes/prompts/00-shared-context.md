# Shared context (read before any task)

## Project
A Nixie clock that reads SMPTE LTC audio and shows HH MM SS FF on 8 IN-14 tubes, driven by 4 daisy-chained HV5530s. MCU: Adafruit Grand Central M4 (ATSAMD51P20A), PlatformIO with the Arduino framework. NeoPixel RGBW tube uplights and colons go through a 74HCT125.

## Read first
- `notes/code-review.md`, `notes/ltc-design.md`, `notes/display-and-lighting.md`. These record the owner's decisions and are newer than `FIRMWARE_PLAN.md`, which has wrong file names and claims.
- `include/hardware.h`, `src/main.cpp`, and the libraries under `lib/`.

## Rules
- No dynamic allocation in our code, no `String`.
- Pins and hardware constants go in `include/hardware.h` only.
- ISRs stay short. Nothing in `loop()` blocks: no `delay()`.
- LTC decoding comes first. No feature may cost edges.
- Do not guess pinouts, register behaviour or library support. Check the datasheet or library source.

## Build and test
- Build: `~/.platformio/penv/Scripts/pio.exe run`
- At the time of writing there was no desktop C++ compiler on this machine. Ask before installing one. Without it, a Python port can test logic, but say that this is what you did.
- Separate what you tested from what still needs hardware.

## Finishing
- Update the matching file in `notes/`.
- Commit or push only if the owner asks.
- Report what changed, what was verified, and open questions.
