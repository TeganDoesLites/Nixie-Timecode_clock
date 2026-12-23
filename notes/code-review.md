# Code review (2026-12-23)

## HV5530: check before powering the tube board

Checked against the [HV5530 datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/20005851A.pdf). The schematic was not reviewed, so some may already be covered.

- **Logic voltage:** VDD is 10.8-13.2 V and a logic high needs VDD - 2 V (about 10 V at 12 V). 3.3 V will not drive it. Level-shift CLK, DATA, LE and BL (for example two TC4427 drivers).
- **POL pin:** `hv5530.cpp` assumes 0 = lit. That is only true with POL tied to ground. With POL high, "blank" lights every cathode.
- **SPI mode:** the chip shifts on the falling clock edge. Use `SPI_MODE1`, not `SPI_MODE0` (assuming non-inverting level shifters).
- **Power-up:** outputs can start in a random state. Wire BL to a GPIO with a pull-down. This also allows PWM dimming.

## Firmware blockers (fixed 2026-12-23)

The build now succeeds and the decoder logic passes a Python port test (24, 25, 30 and 30 drop-frame, 200 random mid-stream starts each, no wrong values). **Not yet tested on hardware.** The original findings:

- **Build failed** in TinyUSB. Fixed with `lib_ignore = Adafruit TinyUSB Library` in `platformio.ini`.
- **The decoder never read a frame.** Three bugs in `smpte_ltc.cpp`. A Python port fed generated LTC decoded 0 of 100 frames as written and 99 of 100 with all three fixed:
  1. Sync bytes should be `0xFC, 0xBF`, not `0xFD, 0x3F`.
  2. Sync is only checked every 80 bits from an arbitrary start. Use a sliding window checked after every bit.
  3. A short pulse followed by a long one resets the decoder. It should realign and continue.

## Other problems

- Anti-poisoning runs 250 ms instead of 2 s: the step time is also divided by the 8 tubes.
- The poison cycle blocks with `delay()`, so incoming LTC is ignored meanwhile.
- The edge buffer holds 15 entries, only about 3-6 ms of signal. Use 256.
- NeoPixel `show()` disables interrupts for about 320 us on the tube chain, longer than an LTC half-bit. Animation needs DMA-driven output.
- 24 and 25 fps are easy to confuse from pulse timing, especially with pitch changes. See the frame rate section in [ltc-design.md](ltc-design.md).
- The display will likely lag one frame, since a frame is decoded only after it ends. Add one, with rollover.

## Resources

The scratch build used 1.3% of RAM and 2.3% of flash.

- LTC input: hardware timer capture with DMA would timestamp edges even with interrupts off.
- Drop the unused BusIO dependency.
- Have the HV5530 driver take its constants from `hardware.h`.

## Grand Central M4 vs. Mega

The code is already ported to the Grand Central, and it is the better choice: 120 MHz against 16 MHz, far more RAM, DMA and capture timers. Its pins are 3.3 V and not 5 V tolerant. It has more pins than needed, so a Feather M4 Express (same chip family, smaller) is worth considering for a final PCB.
