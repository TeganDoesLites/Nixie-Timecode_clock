# Task: bring the documents up to date

**Done 2026-12-23.**

Found on 2026-12-23. Documents only. Do not remove any of the owner's decisions.

**Ask the owner first:** should `FIRMWARE_PLAN.md` be cut down to future features (chunks 10 to 14), or corrected in full?

## Do
- `FIRMWARE_PLAN.md`: chunks 1 to 9 name files that do not exist (`include/ltc.h`, `src/nixie.cpp`, `src/lighting.cpp`), say TCC0 captures edges (the code uses `micros()`), list LTC timing constants in `hardware.h` that are not there, and describe a signal-loss behaviour the flywheel replaced. Keep chunk 12, which task 05 refers to.
- `notes/README.md`: it says nothing beyond the build and decoder fixes is implemented. The flywheel is. Update the open item about `FIRMWARE_PLAN.md` too.
- `notes/code-review.md`: the 256-entry edge buffer and the one-frame display correction are done. Mark them, as the decoder fixes are marked.
- `notes/display-and-lighting.md`: the "DIY backlight" section still says Inolux LEDs on their own data line, and "Single LED chain" gives an order without the halo rings. Later sections replace both. Edit the old text so only the current plan reads as current.
- `notes/prompts/02-decoder-hardening.md` and `03-flywheel.md`: mark them done at the top.

## Done when
- No document describes a file, behaviour or part choice that the code or a later decision has replaced, without saying so.
