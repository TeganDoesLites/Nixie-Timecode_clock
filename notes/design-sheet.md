# Design sheet: read this when laying out parts

Last updated 2026-12-23. None of the lighting below has been built or tested.

## Measure first

- [ ] IN-14 width and depth at the height where the halo ring will sit (calipers). Trace the cross-section shape.
- [ ] Centre-to-centre spacing between tubes. It must fit the ring, the two side LEDs and the collar.
- [ ] Height available under the tube base for the base LED and the collar.

## Tube halo rings

```
Looking down at one tube

      LED A             LED B      side-view, aimed inward
          \             /
            .---------.
           /           \
          |      o      |          o = base LED underneath
           \           /
            '---------'

              FRONT (viewer)
```

- Clear acrylic ring around the base of each tube, top edge frosted, other faces polished.
- Starting size (a guess to mock up): 3 mm wall, 6 to 8 mm tall, about 0.5 mm clearance to the glass.
- LEDs at about 4 and 8 o'clock, with 6 o'clock as straight back. Each faces a small flat on the ring.
- Black collar hides the LEDs and leaves the frosted edge showing.
- Ring colour and brightness are set separately from the base LED.

Mock up one tube in a dark room and check:

- [ ] Is the halo even, or does it need a third LED or more frosting?
- [ ] Does it wash out the digits?
- [ ] Do the tube and side LEDs match in colour?

## LEDs

All on one data line, in this order:

| Section | Count | Part |
|---|---|---|
| Tube base | 8 | SK6812 RGBW 5050, warm white, black casing: [Adafruit 2760](https://www.adafruit.com/product/2760) (10-pack) |
| Halo rings | 16 | SK6812 4020 side-view RGBW, 3000 K |
| Colons | not final | same 4020 |
| Screen backlight | 18 (6 top, 6 bottom, 3 each side, clockwise) | same 4020 |

- [ ] Get the chip part number and datasheet for the RGBW 4020 from the strip seller. None has been found. Do this before making its footprint.
- [ ] Order spare 2760s. Some resellers list it as discontinued.
- The side LEDs have no black version that I found. A black paint pen works: paint after soldering, keep it off the lens, test one first.
- 5 V data through a 74HCT125. Add a capacitor at each LED.
- [ ] Add up the worst-case LED current from the final datasheets and size the 5 V supply for it.

## HV5530 tube driver: check before powering the board

- [ ] Logic inputs need about 10 V when the chip runs on 12 V. Level-shift CLK, DATA, LE and BL (for example two TC4427).
- [ ] Tie POL to VDD (12 V). Then BL low turns every output off. With POL on ground, BL low turns every output **on**.
- [ ] Wire BL to pin 8 through the level shifter, with a pull-down, so outputs stay off at power-up.
- [ ] Full wiring is in [net-sheet.md](net-sheet.md).

## 170 V supply control

- [ ] Wire the supply's control input to pin 7 (`PSU_ENABLE_PIN`). Move it off pin 5, which now carries the tube LED data.
- [ ] Check the supply's datasheet: which level turns it on, and whether 3.3 V is enough to drive it.
- [ ] Add a pull resistor so the supply stays off while the microcontroller is in reset or being programmed.

## Hold-up capacitor

- [ ] Room for a 10,000 uF 25 V capacitor, a 47 ohm 1 W resistor and a 1N5817. Wiring is in [net-sheet.md](net-sheet.md).
- [ ] USB-C 12 V trigger module: check the charger offers 12 V.

## Controls

- [ ] Endless rotary encoder with push switch (three pins in `hardware.h`: A, B, push).
- [ ] Decide whether to add a Menu/Back button (one more pin). The knob alone can run the menu.
- [ ] Leave room for the controls on the enclosure.

## Layout

- Keep LED pads, LED traces and audio traces well away from the high-voltage tube pins and supply.
- Never wire raw LTC audio straight to a microcontroller pin. It swings negative and can exceed 3.3 V.

## Still to decide

- [ ] Input power.
- [ ] LTC input and output connectors, and whether the output needs an isolation transformer.
- [ ] Enclosure.

## More detail

- [display-and-lighting.md](display-and-lighting.md): timing table, screen, light effects.
- [code-review.md](code-review.md): HV5530 and code findings.
- [ltc-design.md](ltc-design.md): audio path, generator, sync.
