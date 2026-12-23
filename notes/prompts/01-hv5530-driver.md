# Task: make the HV5530 driver safe and correct

**Ask the owner first:** how is POL wired, are CLK/DATA/LE/BL level-shifted to 12 V, do the shifters invert, and which GPIO drives BL?

## Do
- Set SPI mode from the datasheet: the chip shifts on the falling clock edge (`SPI_MODE1` with non-inverting shifters).
- Make output polarity match the POL wiring, as a constant in `hardware.h`. "Blank" must turn every cathode off.
- Drive BL: keep outputs blanked from reset until the first valid data is latched. Offer a brightness function using PWM.
- Make anti-poisoning non-blocking (start / tick / stop). The current one uses `delay()` and runs 250 ms instead of the intended time because it divides by the tube count.
- Take layout constants from `hardware.h` instead of duplicating them.

## Done when
- The build passes and there is no `delay()` in the driver or its callers.
- A short bench procedure is written for checking blanking and each cathode **before** high voltage is applied, using a meter or scope.
