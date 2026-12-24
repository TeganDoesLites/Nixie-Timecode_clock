# Code review (2026-12-23)

## HV5530: check before powering the tube board

Checked against the [HV5530 datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/20005851A.pdf). The schematic was not reviewed, so some may already be covered.

- **Logic voltage:** VDD is 10.8-13.2 V and a logic high needs VDD - 2 V (about 10 V at 12 V). 3.3 V will not drive it. Level-shift CLK, DATA, LE and BL (for example two TC4427 drivers).
- **POL pin:** tie it to VDD. The datasheet's function table gives BL low + POL high = all off, and BL low + POL low = all **on**. The advice here earlier (POL on ground) was wrong.
- **SPI mode:** the chip shifts on the falling clock edge, so the firmware now uses `SPI_MODE1` (assumes non-inverting level shifters).
- **Power-up:** outputs can start in a random state. BL is now on pin 8; it needs a pull-down.

## Firmware blockers (fixed 2026-12-23)

The build now succeeds and the decoder logic passes a Python port test (24, 25, 30 and 30 drop-frame, 200 random mid-stream starts each, no wrong values). **Not yet tested on hardware.** The original findings:

- **Build failed** in TinyUSB. Fixed with `lib_ignore = Adafruit TinyUSB Library` in `platformio.ini`.
- **The decoder never read a frame.** Three bugs in `smpte_ltc.cpp`. A Python port fed generated LTC decoded 0 of 100 frames as written and 99 of 100 with all three fixed:
  1. Sync bytes should be `0xFC, 0xBF`, not `0xFD, 0x3F`.
  2. Sync is only checked every 80 bits from an arbitrary start. Use a sliding window checked after every bit.
  3. A short pulse followed by a long one resets the decoder. It should realign and continue.

## Other problems

- Fixed: anti-poisoning ran 250 ms instead of 2 s and blocked with `delay()`. Replaced by `lib/TubeCare`.
- Fixed: the edge buffer now holds 255 entries, and the display adds one frame.
- Open: NeoPixel `show()` disables interrupts for about 320 us on the tube chain, longer than an LTC half-bit. Animation needs DMA-driven output (prompt 06).
- Open: 24 and 25 fps are easy to confuse from pulse timing, especially with pitch changes. See [ltc-design.md](ltc-design.md).

## Resources

- LTC input: hardware timer capture with DMA would timestamp edges even with interrupts off.

## Grand Central M4 vs. Mega

The code is already ported to the Grand Central, and it is the better choice: 120 MHz against 16 MHz, far more RAM, DMA and capture timers. Its pins are 3.3 V and not 5 V tolerant. It has more pins than needed, so a Feather M4 Express (same chip family, smaller) is worth considering for a final PCB.
