# Display and lighting

## Waveform screen

Shows the shape of the incoming signal, sampled **before the comparator** (scaled and centred to 0-3.3 V on one analog input). Also shows rate, direction, speed, level, state and error count, and could hold the settings menu. Sampling and drawing run in the background so decoding comes first.

Verdicts: clean (slightly rounded edges are normal), low level, clipped, noisy, distorted, jittery.

## Display choice (leaning, not final)

**EA DOGL128S-6** ([datasheet](https://www.lcd-module.de/eng/pdf/grafik/dogl128-6e.pdf)): 128x64, 68 x 51 mm, black background (`S` version), backlight sold separately so we can build our own. It needs a backlight to be readable. Stock and price not checked. Give it its own SPI bus so it does not hold up the tube drivers.

Alternatives considered:

- Colour TFT (candidate: Adafruit 4311, 2.0" 320x240 ST7789, from memory): finer waveform and any colour per element.
- [Adafruit 438](https://www.adafruit.com/product/438): black 128x64 with RGB backlight, no longer stocked.
- No RGBW-backlit black LCD turned up in searches.

## DIY backlight

Addressable side-view RGBW LEDs (Inolux IN-PI4818, same as the colons) edge-lighting a light guide on **all four edges**.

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
- One chain, clockwise, on its own data line using a spare 74HCT125 channel. One more MCU pin.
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
