# Task: fix wrong, stale and missing comments

**Done 2026-12-23.**

Found in a review on 2026-12-23. Comments only: no behaviour changes. Line numbers are from that date.

Keep comments short. Say why, or give the unit, source or assumption. Do not narrate the code.

## Wrong
- `lib/Flywheel/flywheel.cpp:4`: `BAD_LIMIT` is described as "tolerated in Stop mode". It applies in both loss modes.
- `lib/NixieLighting/nixie_lighting.cpp:5-7` and `nixie_lighting.h:15`: they say the pixel buffers are static, with no dynamic allocation, allocated in `begin()`. The Adafruit_NeoPixel constructor calls `malloc`, once per strip, before `setup()`.
- `lib/HV5530/hv5530.h:34`: `duration_ms` is said to set the total cycle time. It does not (the step is also divided by the tube count). Task 01 fixes the code; if it has run, check the comment instead.
- `lib/LTCCore/ltc_decoder.h:27`: `time_us_` "matches micros()". It stops matching once the edge buffer overflows. Only differences between `end_us` values are meaningful.
- `lib/SMPTE_LTC/smpte_ltc.h:15`: "no edge for two bit periods". Before a bit period is known the limit is 2000 us.

## Stale
- `include/hardware.h:30-31` and `lib/NixieLighting/nixie_lighting.h:6-10`: they name the Adafruit 2761 and Inolux LEDs. The 2026-12-23 decision is SK6812 RGBW warm white (see `notes/display-and-lighting.md`). Say what is decided and that the code still drives two chains until task 06.
- `include/hardware.h:20`: describes a comparator front end. `notes/ltc-design.md` now specifies a protected balanced receiver, then a comparator.

## Assumption stated as fact
- `lib/HV5530/hv5530.h:6` and `hv5530.cpp:46`: "active low" holds only with POL tied to ground, and this is unconfirmed.

## Missing
- `lib/Flywheel/flywheel.cpp:145`: setting `last_rx_ = n` before `accept()` looks redundant. It stops `accept()` treating a jump as a rollover and confirming a frame rate from it.
- `lib/Flywheel/flywheel.h:11`: one line per `FlyState` saying what the display does.
- `lib/Flywheel/flywheel.h:40`: what `confirmed_only` changes.
- `lib/LTCCore/ltc_decoder.cpp:40-45`: where 156, 229, 255 and 325 us come from. The outer two repeat `SEED_MIN_US` and `SEED_MAX_US`; use those names.
- `lib/LTCCore/ltc_decoder.cpp:50-54`: the LTC bit layout the masks rely on.
- `lib/LTCCore/ltc_decoder.cpp:93`: why 3/4 and 5/2 of a half-bit.
- `test/host/test_ltc/test_main.cpp:36-37`: these bits build the sync word.
- `src/main.cpp:110-116` (`run_command`): `free` and `hold` take seconds and store milliseconds.

## Poorly laid out
- `lib/Flywheel/flywheel.cpp:66-67`: the sentence "a frame is decoded after it ends" is split across two case lines. Put it above them.

## Done when
- The build and PC tests pass.
