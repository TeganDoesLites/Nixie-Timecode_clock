# Display and lighting

## Waveform screen

Shows the shape of the incoming signal, sampled **before the comparator** (scaled and centred to 0-3.3 V on one analog input). Also shows rate, direction, speed, level, state and error count. It also shows the settings menu (decided). Sampling and drawing run in the background so decoding comes first.

Verdicts: clean (slightly rounded edges are normal), low level, clipped, noisy, distorted, jittery.

## Display choice (decided 2026-12-24: both designed in)

The schematic has a socket for the DOGL128S-6 and a header for the Adafruit 4311 on one shared bus, so either or both can be fitted.

**EA DOGL128S-6** ([datasheet](https://www.lcd-module.de/eng/pdf/grafik/dogl128-6e.pdf)): 128x64, 68 x 51 mm, black background (`S` version), backlight sold separately so we can build our own. It needs a backlight to be readable. Stock and price not checked. Give it its own SPI bus so it does not hold up the tube drivers.

Alternatives considered:

- Colour TFT (candidate: Adafruit 4311, 2.0" 320x240 ST7789, from memory): finer waveform and any colour per element.
- [Adafruit 438](https://www.adafruit.com/product/438): black 128x64 with RGB backlight, no longer stocked.
- No RGBW-backlit black LCD turned up in searches.

## DIY backlight

Addressable side-view RGBW LEDs (SK6812 4020, same as the colons) edge-lighting a light guide on **all four edges**.

```
          0   1   2   3   4   5
        +-----------------------+
     17 |                       | 6
     16 |        screen         | 7
     15 |                       | 8
        +-----------------------+
         14  13  12  11  10   9
```

- 18 LEDs to start: 6 top, 6 bottom, 3 each side. Adjust after testing.
- Clockwise, at the end of the single LED chain (see below).
- Stack: LCD, diffuser film, light guide, white reflector.
- Different zones can be different colours (gradients, edge status, direction). The light guide blends neighbours, so zones are soft, and the text has no colour of its own.
- The datasheet lists a light guide (`EA LED68X51-PC6A`) that may not take light from all four sides; we might cut our own.
- Check the display drawing so the connector and mounting do not block an edge.
- Include all 18 in the power budget and cap brightness.

## Fast-scrub wave (tube uplights, backlight can match)

- Backwards: sweeps from the frames side to the hours side.
- Fast forward: sweeps from hours to frames.
- Instant attack, 400 ms decay (requested 250-500 ms), 60 ms between tubes, one new wave every 700 ms.
- Flash safety: about 1.4 flashes per second, under the usual limit of three. Keep dim, avoid saturated red, include an off switch.
- Enter above 2x speed, return to digits below 1.5x.
- If too fast to decode, keep the last known direction.
- Needs DMA LED output so it does not disrupt decoding.

## Status colours

Amber = locked, blue = freewheel, red = lost.

## Single LED chain (checked against datasheets 2026-12-23)

Order: tube base (8), halo rings (16), colons, backlight (18), on one data line with DMA output. Not yet built or tested. The timing table compares the earlier Inolux part with the SK6812RGBW; the chosen 4020 part still needs its datasheet.

Sources: [Inolux IN-PI4818 v1.3](https://www.inolux-corp.com/datasheet/SMDLED/Addressable%20LED/IN-PI4818QAS5R5G5BPW_v1.3.pdf), [SK6812RGBW](https://cdn-shop.adafruit.com/product-files/2757/p2757_SK6812RGBW_REV01.pdf) (linked from Adafruit 2761).

| Time (us) | SK6812RGBW | Inolux | Both accept |
|---|---|---|---|
| 0 high | 0.15-0.45 | 0.2-0.4 | 0.2-0.4 |
| 1 high | 0.45-0.75 | 0.62-1.0 | 0.62-0.75 |
| 0 low | 0.75-1.05 | at least 0.8 | 0.8-1.05 |
| 1 low | 0.45-0.75 | at least 0.2 | 0.45-0.75 |

- Target: 0 = 0.33 high / 1.0 low, 1 = 0.67 high / 0.67 low (4 bits per LED bit at 3.0 MHz).
- What the DMA library (1.3.3) actually sends: 3 bits per LED bit at 2.4 MHz, so 0 = 0.42 high / 0.83 low (in spec) and 1 = 0.83 high / 0.42 low (about 0.08 us outside the SK6812RGBW limits). Test on the real LEDs; if they misread, send our own encoding.
- Reset: more than 80 us low.
- Colour order: Inolux sends G,R,B,W. The SK6812 sheet says R,G,B,W, while the current code uses G,R,B,W. Test on hardware; make the order settable per section.
- White: tubes are natural white (about 4500 K), Inolux is 5500-10000 K. Expect a visible mismatch.
- Inolux is driven at 5 mA per colour and 12 mA white, so balance brightness per section.
- Inolux: connect both supply pins (1 and 5), add a capacitor per LED. 5 V data needed (VIH = 0.7 x VDD), so keep the 74HCT125.

## LED choice (decided 2026-12-23): fixed warm white (~3000 K) everywhere

Replaces the natural-white Adafruit 2761 and the cool-white Inolux above.

- Tubes: SK6812 RGBW 5050 warm white, black casing: Adafruit [2760](https://www.adafruit.com/product/2760), 10-pack (page showed in stock on 2026-12-23; some resellers list it as discontinued). White casing is [2757](https://www.adafruit.com/product/2757). Bare chips, so they need a PCB.
- Colons and backlight: SK6812 4020 side-view RGBW, 3000 K. Seen as strips ([Superlighting](https://www.superlightingled.com/product_spec.php?products_id=6686), [iPixel](https://static.chipdip.ru/lib/859/DOC044859559.pdf)). A source for loose chips is not yet confirmed.
- No black-body RGBW side-view part and no chip datasheet for an RGBW 4020 has been found. The [SK6812 SIDE-A-001 datasheet](https://www.ledlightinghut.com/files/SK6812SIDE-A-001.pdf) is for an RGB (24-bit) part, so it does not cover the RGBW one.
- Before the PCB: test a strip and a 5050 together for colour match, timing, colour order and light-guide blending. The timing table above covers the Inolux, not the 4020 part.

## Tube halo rings (decided 2026-12-23)

A clear acrylic ring around each tube's base, lit by side-view LEDs, gives a halo coloured separately from the base LED. Not yet built or tested.

- Ring: clear acrylic, top edge frosted, other faces polished. Starting point to mock up: 3 mm wall, 6-8 mm tall, about 0.5 mm clearance to the glass. Take the shape from a measured IN-14.
- LEDs: two side-view RGBW per tube (16 total), at about 4 and 8 o'clock with 6 o'clock as straight back, emitting face against a small flat on the ring.
- A black collar hides the LEDs and leaves the frosted edge visible.
- Keep LED pads and traces well clear of the high-voltage tube pins.
- Chain order: tube base (8), rings (16), colons, backlight. Ring colour and brightness are set separately from the base.
- Mock up one tube first: halo evenness with two LEDs, hot spots, and whether it washes out the digits.
