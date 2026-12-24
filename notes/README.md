# Nixie Timecode Clock: design notes

Notes from a review and design session on 2026-12-23. Implemented so far: the decoder fixes, flywheel, scrubbing in both directions, HV5530 driver, supply control, cathode poisoning prevention, saving tube usage (with hold-up capacitor support) and a watchdog. None has been run on hardware.

| File | What's in it |
|---|---|
| [design-sheet.md](design-sheet.md) | **Start here when designing:** measurements, parts, checks before powering, open decisions |
| [net-sheet.md](net-sheet.md) | Wiring: pins, nets, cathode map |
| [code-review.md](code-review.md) | Problems found in the current code and hardware assumptions, and the Mega vs. Grand Central question |
| [ltc-design.md](ltc-design.md) | Pass-through, generator, reference lock, frame rates, flywheel, scrubbing |
| [display-and-lighting.md](display-and-lighting.md) | Waveform screen, DIY backlight, fast-scrub light wave |
| [prompts/](prompts/README.md) | Ready-to-use task prompts for later agents |

## Suggested order of work

1. ~~Fix the build and the three decoder bugs.~~ Done 2026-12-23, not yet tested on hardware.
2. Check the HV5530 hardware items before powering the tube board.
3. ~~Add the flywheel states~~ (done, not yet tested on hardware; `pio test -e host` runs the PC tests), then forward/reverse reading and raw capture over USB serial (done; `python tools/replay.py capture.log` replays a capture).
4. Add the analog reshaped output.
5. Add the screen, then the generator and reference lock.

## Open items

- Wire the HV5530 POL pin to VDD, and confirm the board level-shifts the logic signals.
- Record the audio of a real source while scrubbing, to see what it actually sends.
- Test one light guide with a short LED strip before laying out the PCB.
- Check stock and price of the display.
