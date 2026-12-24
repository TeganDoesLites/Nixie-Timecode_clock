# Task: make the HV5530 driver safe and correct

**Done 2026-12-23**, not run on hardware. POL, level shifting and the supply's on level are assumptions in `include/hardware.h`. The bench procedure is in `notes/net-sheet.md`.

**Ask the owner first:** how is POL wired, are CLK/DATA/LE/BL level-shifted to 12 V, do the shifters invert, and which GPIO drives BL? Which level turns the 170 V supply on, and does it accept 3.3 V?

## Do
- Set SPI mode from the datasheet: the chip shifts on the falling clock edge (`SPI_MODE1` with non-inverting shifters).
- Make output polarity match the POL wiring, as a constant in `hardware.h`. "Blank" must turn every cathode off.
- Drive BL: keep outputs blanked from reset until the first valid data is latched. Offer a brightness function using PWM.
- Make anti-poisoning non-blocking (start / tick / stop). The current one uses `delay()` and runs 250 ms instead of the intended time because it divides by the tube count.
- Take layout constants from `hardware.h` instead of duplicating them.
- Control the 170 V supply on `PSU_ENABLE_PIN`, with the active level as a constant in `hardware.h`. Off from reset. Turn it on only after the drivers hold a blank frame, and blank them before turning it off. Offer on and off calls for sleep mode (task 05), and do not block while the supply comes up.

## Done when
- The build passes and there is no `delay()` in the driver or its callers.
- A short bench procedure is written for checking blanking and each cathode **before** high voltage is applied, using a meter or scope.
