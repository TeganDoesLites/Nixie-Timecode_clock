# Net sheet

What connects to what. The schematic is [hardware/nixie-clock.kicad_sch](../hardware/nixie-clock.kicad_sch). Last updated 2026-12-24. **Nothing here has been checked against your PCB or schematic, or powered up.**

Status: **FW** = the firmware uses it now. **Proposed** = a suggested pin, not in the firmware. **TBD** = not decided.

## Microcontroller pins (Grand Central M4)

| Pin | Net | Goes to | Status |
|---|---|---|---|
| 3 | LTC_IN | Comparator output, 3.3 V | FW |
| 11 (DMA capable) | LED_TUBE_3V3 | SN74AHCT125 input, the whole LED chain | FW |
| 7 | PSU_EN | Control input of the 170 V supply | FW |
| 8 | HV_BL_3V3 | 12 V level shifter, to BL | FW |
| 10 | HV_LE_3V3 | 12 V level shifter, to LE | FW |
| 51 (MOSI, also ICSP) | HV_DATA_3V3 | 12 V level shifter, to DATA IN of U1 | FW |
| 52 (SCK, also ICSP) | HV_CLK_3V3 | 12 V level shifter, to CLK | FW |
| 30 | ENC_A | Knob, phase A | Proposed |
| 31 | ENC_B | Knob, phase B | Proposed |
| 32 | ENC_SW | Knob push switch | Proposed |
| 33 | BTN_BACK | Menu/Back button, if fitted | Proposed |
| 22 | SRC_SEL | Output source: low = reshaped input, high = generator | Proposed |
| 23 (timer capable) | LTC_GEN | Generated LTC, to the output circuit | Proposed |
| 29 | RELAY_EN | High = the clock drives the output; low = input wired to output | Proposed |
| A3 | VIN_SENSE | Input voltage divider, see Hold-up capacitor | FW, off until fitted |
| A2 | WAVE_ADC | Copy of the signal before the comparator, 0-3.3 V | Proposed |
| 14 | LCD_MOSI | Both screens, data | Proposed |
| 15 | LCD_SCK | Both screens, clock | Proposed |
| 24 | LCD_A0 | Mono screen, command or data | Proposed |
| 25 | LCD_RST | Both screens, reset | Proposed |
| 26 | LCD_CS | Mono screen, chip select | Proposed |
| 27 | TFT_DC | Colour screen, command or data | Proposed |
| 28 | TFT_CS | Colour screen, chip select | Proposed |
| 12 | TFT_BL | Colour screen backlight (PWM) | Proposed |
| 1 (TX) | BT_RX | ESP32 serial input, through 1k | Proposed |
| 0 (RX) | BT_TX | ESP32 serial output, through 499R | Proposed |
| 20 (SDA), 21 (SCL) | I2C | DS3231 clock chip | Proposed |
| 2 | CLK_32K | DS3231 32 kHz output | Proposed |
| SWD header | SWCLK, SWDIO, RESET | Cable from J10, so the ESP32 can load firmware | Proposed |

All pins are 3.3 V and **not 5 V tolerant**.

## Power rails

| Rail | Feeds | Status |
|---|---|---|
| 12 V in | USB-C through a PD trigger set to 12 V, then a 2 A fuse. Feeds everything below and the Grand Central DC jack | Decided, not built |
| 3.3 V | Microcontroller, comparator, knob, mono screen, clock chip, source switch | From the board |
| BT_3V3 | ESP32-C3 module only | Its own AP2112K-3.3 regulator from 5 V |
| 5 V | SN74AHCT125, LEDs, colour screen, ESP32 regulator. **A 12 V to 5 V module, not the board's 5V pin** | 3 A. **48 LEDs (30 plus 18 screen edge) full on is estimated at about 2.9 A, so cap the brightness** |
| 12 V (10.8-13.2 V) | HV5530 VDD and POL, level shifters, 170 V module, output driver, relay | From USB-C |
| 170 V | Tube and colon anodes, through one resistor each | NCH8200HV module (170 V fixed, 30 mA max, no enable pin). Q1 switches its 12 V from PSU_EN |
| GND | Common to all of the above | |

## Hold-up capacitor

Keeps the microcontroller alive long enough to save cathode usage when power is removed. **Not built or tested.**

| Net | Connections |
|---|---|
| HOLDUP | Capacitor plus side (10,000 uF, 25 V). Minus side to GND |
| VIN | Board `VIN` pin. 47 ohm, 1 W to HOLDUP |
| Diode | 1N5817 across the 47 ohm: anode on HOLDUP, striped end (cathode) on VIN |
| VIN_SENSE | `+12V` rail, 100k, then pin A3. From A3: 27k to GND and 10 nF to GND |

The resistor limits the charging surge and the diode lets the capacitor discharge freely. Feed the 170 V module, the 5 V module and the driver chips from the 12 V rail, never from `VIN`, or they drain the capacitor.

Then set `POWER_SENSE_FITTED` to 1 in `include/hardware.h`. The sense is on the 12 V rail, ahead of the diode in the Grand Central DC jack, so it drops as soon as power goes. When it falls below 9.5 V the firmware turns off the 170 V supply and LEDs and saves to flash. At a guessed 100 mA board draw the capacitor gives about 250 ms after that, and writing the record takes a few ms. Measure the real draw.

Test before trusting it: with the tubes disconnected and a USB serial monitor connected, unplug the 12 V supply and check that "power lost: usage saved" appears. Then unplug both, restore power and check for "tube usage restored".

## Protection and series parts

| Parts | Value | Why |
|---|---|---|
| R46-R50 | 1k, in series after D11, D8, D10, D51, D52 | Limits current into the buffer and level shifters when the board runs on USB with 12 V off |
| R30-R45 | 68k, one in each decimal point cathode | With the 18k anode resistor gives about 0.3 mA (the point's rating), assuming 145 V across the tube |
| R53 | 330R, buffer output to the first LED | Protects the first data input |
| R52 | 1M, 250 V rating, 170 V to GND | Bleeds the 170 V rail after switch-off |
| R4, R51, C49, C48 | 100k, 47k, 1u, 100n around Q1 | Turns the 170 V module's supply on over several ms to limit the surge. Calculated, not simulated |
| C9, C10 | 1u film, 63 V | Survives phantom power on the timecode input |

- Use a USB-C supply that lists 12 V. Many do not, and the trigger then gives a lower voltage.
- Before ordering: test one colon to see that both lamps light, and measure one tube's digit current (rated 2-3.5 mA).

## 170 V supply control

Omnixie NCH8200HV, fed from 12 V: 2.5-15 V in, 170 V fixed out, 30 mA max, 18 x 17 mm, four pins (VIN, GND, VOUT, GND). It has no enable pin, so Q1 switches its 12 V input. Its sheet says to enable the module before turning on the tubes: check on the bench that it starts cleanly, since the firmware does both at once. Footprint `nixie:NCH8200HV`: VIN top left, GND 7.62 mm below it, 170 V 15.24 mm to the right, the other GND 12.70 mm below that (from the maker's wiring picture at docs.omnixie.com/nch8200hv.html). Print it 1:1 and set the module on it before ordering.

| Net | Connections |
|---|---|
| Switch | IRF9540N (P-channel): source to 12 V, drain to module input. 10k from gate to source |
| Gate drive | 2N3904: collector to the MOSFET gate, emitter to GND, base to pin 7 through 10k, 100k from base to GND |
| Module input | 470 uF, 25 V to GND |

The firmware assumes HIGH on pin 7 turns the supply on (`PSU_ON_LEVEL`).

## 12 V level shifting

Four non-inverting channels, for example two TC4427. Put a pull-down on each 3.3 V input, so the outputs are low during reset. Confirm in its datasheet that the shifter reads 3.3 V as high.

| Channel | Input | Output |
|---|---|---|
| 1 | HV_CLK_3V3 | CLK, all four HV5530 |
| 2 | HV_DATA_3V3 | DATA IN, U1 only |
| 3 | HV_LE_3V3 | LE, all four |
| 4 | HV_BL_3V3 | BL, all four |

## HV5530 chain

U1 is nearest the microcontroller: DATA OUT of U1 goes to DATA IN of U2, and so on to U4.

| Pin | PQFP (PG) | PLCC (PJ) | Connect to |
|---|---|---|---|
| POL | 27 | 22 | **VDD (12 V)** |
| CLK | 28 | 23 | HV_CLK |
| VSS | 29 | 24 | GND |
| VDD | 30 | 25 | 12 V, with a capacitor at each chip |
| LE | 31 | 26 | HV_LE |
| DATA IN | 32 | 27 | HV_DATA (U1), or DATA OUT of the chip before |
| BL | 33 | 28 | HV_BL, with a pull-down on the 12 V side |
| DATA OUT | 23 | 18 | DATA IN of the next chip. U4: not connected |
| HVOUT1-10 | 35-44 | 30-39 | Cathodes, see below |
| HVOUT11-15 | 1-5 | 40-44 | Cathodes |
| HVOUT16-32 | 6-22 | 1-17 | Cathodes |

Source: [HV5530 datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/20005851A.pdf), tables 2-1, 2-2 and 3-2.

**POL must go to VDD.** Then BL low turns every output off, and a 1 bit lights a cathode. With POL on ground, BL low turns every output **on**. If your board already ties POL to ground, do not add the BL pull-down; change the wiring.

Power up in this order (datasheet table 3-1): ground, then VDD, then inputs. Apply 170 V last.

## Cathode map

U2 OUT5 means chip U2, output HVOUT5. This is the order the firmware assumes (`lib/NixieFrame`). Change one or the other to match the board.

| Cathode | HH tens | HH units | MM tens | MM units | SS tens | SS units | FF tens | FF units |
|---|---|---|---|---|---|---|---|---|
| 0 | U1 OUT1 | U1 OUT13 | U1 OUT25 | U2 OUT5 | U2 OUT17 | U2 OUT29 | U3 OUT9 | U3 OUT21 |
| 1 | U1 OUT2 | U1 OUT14 | U1 OUT26 | U2 OUT6 | U2 OUT18 | U2 OUT30 | U3 OUT10 | U3 OUT22 |
| 2 | U1 OUT3 | U1 OUT15 | U1 OUT27 | U2 OUT7 | U2 OUT19 | U2 OUT31 | U3 OUT11 | U3 OUT23 |
| 3 | U1 OUT4 | U1 OUT16 | U1 OUT28 | U2 OUT8 | U2 OUT20 | U2 OUT32 | U3 OUT12 | U3 OUT24 |
| 4 | U1 OUT5 | U1 OUT17 | U1 OUT29 | U2 OUT9 | U2 OUT21 | U3 OUT1 | U3 OUT13 | U3 OUT25 |
| 5 | U1 OUT6 | U1 OUT18 | U1 OUT30 | U2 OUT10 | U2 OUT22 | U3 OUT2 | U3 OUT14 | U3 OUT26 |
| 6 | U1 OUT7 | U1 OUT19 | U1 OUT31 | U2 OUT11 | U2 OUT23 | U3 OUT3 | U3 OUT15 | U3 OUT27 |
| 7 | U1 OUT8 | U1 OUT20 | U1 OUT32 | U2 OUT12 | U2 OUT24 | U3 OUT4 | U3 OUT16 | U3 OUT28 |
| 8 | U1 OUT9 | U1 OUT21 | U2 OUT1 | U2 OUT13 | U2 OUT25 | U3 OUT5 | U3 OUT17 | U3 OUT29 |
| 9 | U1 OUT10 | U1 OUT22 | U2 OUT2 | U2 OUT14 | U2 OUT26 | U3 OUT6 | U3 OUT18 | U3 OUT30 |
| Left comma | U1 OUT11 | U1 OUT23 | U2 OUT3 | U2 OUT15 | U2 OUT27 | U3 OUT7 | U3 OUT19 | U3 OUT31 |
| Right comma | U1 OUT12 | U1 OUT24 | U2 OUT4 | U2 OUT16 | U2 OUT28 | U3 OUT8 | U3 OUT20 | U3 OUT32 |

| Colon | Output |
|---|---|
| HH:MM | U4 OUT1 |
| MM:SS | U4 OUT2 |
| SS:FF | U4 OUT3 |

U4 OUT4 to OUT32 are spare. Each colon is two IN-3 lamps in parallel in a glass tube, with one pair of wires: one 220k, 1/4 W resistor from 170 V, then the lamps, then the HV5530 output. IN-14 anode resistors are 18k, the value Omnixie gives for IN-14 with this module (your NIXIE_TC design had 20k).

## LEDs

One SK6812 RGBW chain from the SN74AHCT125 output (input from pin 11), in this order. One 100 nF capacitor at each LED.

| Ref | Count | Where | Part |
|---|---|---|---|
| D11-D18 | 8 | Under the tubes | SK6812 RGBW 5050, about 3000 K (Adafruit 2757 or 2760) or 4500 K (2758) |
| D19-D34 | 16 | Sides of the tube glass, two per tube | Side-facing RGBW. **Part not chosen** |
| D35-D40 | 6 | Colons, two each | Same as D19-D34 |
| Off board | 18 | Edge light for the mono screen, on J8 (5 V, GND, data from D40) | SK6812 4020 side view |

The side LEDs are drawn with the 6-pin pinout of the [Normand SK6812SIDE-FRGBW](https://www.normandled.com/upload/202011/SK6812SIDE-FRGBW%20LED%20Datasheet.pdf). Its white is 5500-7500 K, so do not buy that one: a warm part must match its pinout, or the symbol must change.

LED data is sent by DMA (Adafruit DMA neopixel library, pin 11), so LED updates do not block interrupts. Not yet tried on hardware.

## Screens

Both share pins 14 and 15. Fit either or both.

| Screen | Connector | Power | Notes |
|---|---|---|---|
| EA DOGL128S-6, mono 128x64 | J5 (LCD pins 1-20, nothing connected) and J6 (pins 21-40) | 3.3 V | Nine 1 uF capacitors (C50-C58). Its row 21-40 is numbered in the opposite direction to row 1-20: check the footprint |
| Adafruit 4311, 2.0" colour | J7, 11 pins in the header's own order | 5 V | Its SD card is not connected |

## Bluetooth

ESP32-C3-WROOM-02 (U9) on its own regulator (U10). For firmware updates, phone settings and setting the time.

- Serial link to the Grand Central on pins 0 and 1.
- Firmware update: J10 cables to the Grand Central SWD header (2x5, 1.27 mm; check that yours has the connector fitted). The plan is to use the Adafruit_DAP library on the ESP32. **Adafruit does not list the ESP32-C3 as a tested host, so prove this before ordering boards.**
- USB on J11 loads the ESP32 itself. SW3 is its boot button.
- Keep copper and metal away from the module's antenna.

## Clock chip

DS3231 (U11) with a CR2032 cell (BT1). I2C on pins 20 and 21 with 4.7k pull-ups, 32 kHz output to pin 2. Do not fit a charger on the cell.

## LTC audio

| Stage | Parts | Notes |
|---|---|---|
| Input | J3, C9/C10, R12/R13, comparator U7 | Never wire raw LTC to a microcontroller pin |
| Waveform copy | U14 buffer, R84 | To A2 |
| Source select | U12, NC7SB3157 | SRC_SEL low = input, high = generator |
| Edge shaping | R72 1k2, C69 10n | About 24 us rise time (calculated). The figure to meet, 25 us +/- 5 us, comes from a [secondary source](http://www.philrees.co.uk/articles/timecode.htm), not the SMPTE standard |
| Level | RV1 10k trim | |
| Balanced driver | U13 OPA1678 on 12 V, C71/C72 47u non-polar, R76/R77 47R | Up to about 5.9 V peak to peak between pins 2 and 3 (calculated) |
| Relay | K1 G6K-2F-Y 12 V, Q3, D41 | Off or unpowered: J3 wired straight to J4. On: J4 driven by the clock |

## Check before applying 170 V

1. Supply control: with the microcontroller held in reset, the supply stays off.
2. POL reads 12 V on all four chips. BL reads low in reset.
3. Supply output disconnected from the tubes, run the firmware and check CLK, DATA, LE and BL swing 0-12 V.
4. With a low current-limited test voltage through a resistor and LED on an output, feed timecode and confirm the cathode map digit by digit.

## PCB trace widths and clearances

Set as net classes in `hardware/nixie-clock.kicad_pro`, so KiCad applies them when routing. Board: 4 layers (signal, ground, power, signal), 1.6 mm, 1 oz outer and 0.5 oz inner.

| Net class | Nets | Track (mm) | Clearance (mm) | Via / drill (mm) |
|---|---|---|---|---|
| HV_170V | `HV_170V`, the 11 anode nets after the resistors | 0.5 | 0.6 | 0.8 / 0.4 |
| HV_CATHODE | `H10_*`, `H1_*`, `M10_*`, `M1_*`, `S10_*`, `S1_*`, `F10_*`, `F1_*`, `COLON*` (99 driver nets) and the 16 decimal point tube pins | 0.3 | 0.6 | 0.6 / 0.3 |
| PWR_12V | `12V_RAW`, `+12V`, `VIN`, `HOLDUP` | 1.5 | 0.25 | 1.0 / 0.5 |
| PWR_HV_FEED | `Net-(Q1-D)`, the switched 12 V to the 170 V module | 0.8 | 0.25 | 1.0 / 0.5 |
| PWR_5V | `+5V` (use a copper pour) | 2.0 | 0.25 | 1.0 / 0.5 |
| PWR_3V3 | `BT_3V3`, the ESP32 supply | 0.6 | 0.2 | 0.8 / 0.4 |
| GROUND | `GND` (use the ground plane) | 0.5 | 0.2 | 0.8 / 0.4 |
| Default | everything else: logic, LED data, LTC, `+3V3` | 0.25 | 0.2 | 0.6 / 0.3 |

- Neck the wide tracks down where they meet small pads. Use several vias where a power net changes layer.
- `hardware/nixie-clock.kicad_dru` relaxes clearance to 0.2 mm inside the HV5530 courtyards only.
- The 0.6 mm high voltage clearance assumes solder mask over the tracks. Keep bare pads and test points on those nets farther apart (about 1.25 mm).
- Anode and `Net-(Q1-D)` names are generated by KiCad from part references. If parts are renumbered, check the classes still match.

### Inner layers

The two inner layers are meant to be planes. If a track has to go there:

| Nets | Inner track (mm) | Inner clearance (mm) |
|---|---|---|
| PWR_12V | 3.0 | 0.25 |
| PWR_HV_FEED | 0.8 | 0.25 |
| PWR_5V | 4.0 (better as a plane) | 0.25 |
| HV_170V | 0.5 | 0.25 |
| HV_CATHODE | 0.3 | 0.25 |
| Logic and the rest | 0.25 | 0.2 |

Widths are for about 10 C rise in 0.5 oz copper (IPC-2221 internal formula). Set in `hardware/nixie-clock.kicad_dru`.

