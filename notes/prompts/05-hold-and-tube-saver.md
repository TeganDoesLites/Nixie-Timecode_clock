# Task: sleep mode and cathode poisoning prevention

**Partly done 2026-12-23** (`lib/TubeCare`). Left: saving the usage counts and settings across power off (do it with task 14), and the animations.

See `FIRMWARE_PLAN.md` chunk 12 for animation ideas and the cathode usage table. Where they differ, this file wins.

## Sequence when no timecode arrives
1. Hold the last time.
2. After the user-set idle time, run cathode poisoning prevention until the under-used cathodes have caught up.
3. Then do what the user chose: keep cycling, or sleep (tubes blanked, 170 V supply off).

Returning timecode ends steps 2 or 3 at once. Waking turns the supply on with the tubes blanked, and the flywheel decides what to show next.

## Usage tracking
- The firmware knows everything it displays, so count rather than estimate: lit time for every cathode on every tube, including both commas, in normal use and during prevention.
- Prevention gives time to the cathodes furthest below target.
- The target is a minimum share of each tube's lit time, not equal time. Equal time is impractical: the tens-of-frames tube only shows 0, 1 and 2, so bringing its other seven digits level would take more than twice as long as the clock had been running. Make the target a setting, and check the IN-14 datasheet or a published source before choosing its default.
- Save the counts to non-volatile memory so they survive power off. Save rarely (for example on entering sleep, and hourly) to limit flash wear. Check what the SAMD51 and its core offer.

## User settings
Defaults go in `include/settings.h`, which the owner edits by hand; add the new ones there. Serial commands may change them, saved across power off, until there is a UI. A newly uploaded `settings.h` value must not be silently hidden by an older saved one.

- Idle time before prevention starts. Proposed range 30 s to 60 min; confirm with the owner. Replaces the fixed `hold_ms` default.
- When prevention has caught up: keep cycling, or sleep.
- Sleep mode on or off.
- Reset the usage counts (for new tubes).

## Rules
- Non-blocking, driven by `millis()`.
- Call it cathode poisoning prevention in code and docs.

## Done when
- Tests show the counting is right, every cathode below target gets exercised until it reaches it, decoding continues during prevention, timecode wakes the clock from sleep, and the build passes.
