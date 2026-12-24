# Net sheet

What connects to what. The schematic is [hardware/nixie-clock.kicad_sch](../hardware/nixie-clock.kicad_sch). Last updated 2026-12-23. **Nothing here has been checked against your PCB or schematic, or powered up.**

Status: **FW** = the firmware uses it now. **Proposed** = a suggested pin, not in the firmware. **TBD** = not decided.

## Microcontroller pins (Grand Central M4)

| Pin | Net | Goes to | Status |
|---|---|---|---|
| 3 | LTC_IN | Comparator output, 3.3 V | FW |
| 11 (DMA capable) | LED_TUBE_3V3 | 74HCT125 input, the whole LED chain | FW |
| 7 | PSU_EN | Control input of the 170 V supply | FW |
| 8 | HV_BL_3V3 | 12 V level shifter, to BL | FW |
| 10 | HV_LE_3V3 | 12 V level shifter, to LE | FW |
| 51 (MOSI, also ICSP) | HV_DATA_3V3 | 12 V level shifter, to DATA IN of U1 | FW |
| 52 (SCK, also ICSP) | HV_CLK_3V3 | 12 V level shifter, to CLK | FW |
| 30 | ENC_A | Knob, phase A | Proposed |
| 31 | ENC_B | Knob, phase B | Proposed |
| 32 | ENC_SW | Knob push switch | Proposed |
| 33 | BTN_BACK | Menu/Back button, if fitted | Proposed |
| 22 | SRC_SEL | Output source: reshaped input or generator | Proposed |
| 23 (timer capable) | LTC_GEN | Generated LTC, to the output filter | Proposed |
| A3 | VIN_SENSE | Input voltage divider, see Hold-up capacitor | FW, off until fitted |
| 37 | GPS_PPS | GPS pulse per second, if used | Proposed |
| A2 | WAVE_ADC | Signal before the comparator, 0-3.3 V | Proposed |
| 20 (SDA), 21 (SCL) | I2C | DS3231, if used | Proposed |
| TBD | LCD_* | Screen, on its own SPI bus (prompt 07) | TBD |

All pins are 3.3 V and **not 5 V tolerant**.

## Power rails

| Rail | Feeds | Status |
|---|---|---|
| 12 V in | USB-C through a PD trigger set to 12 V, then a 2 A fuse. Feeds everything below and the Grand Central DC jack | Decided, not built |
| 3.3 V | Microcontroller, comparator output, knob | From the board |
| 5 V | 74HCT125 and LEDs. **A 12 V to 5 V module, not the board's 5V pin** | 3 A. All 30 LEDs full on is estimated at about 1.8 A |
| 12 V (10.8-13.2 V) | HV5530 VDD and POL, level shifters, 170 V module | From USB-C |
| 170 V | Tube and colon anodes, through one resistor each | Your 170 V module, switched by PSU_EN |
| GND | Common to all of the above | |

## Hold-up capacitor

Keeps the microcontroller alive long enough to save cathode usage when power is removed. **Not built or tested.**

| Net | Connections |
|---|---|
| HOLDUP | Capacitor plus side (10,000 uF, 25 V). Minus side to GND |
| VIN | Board `VIN` pin. 47 ohm, 1 W to HOLDUP |
| Diode | 1N5817 across the 47 ohm: anode on HOLDUP, striped end (cathode) on VIN |
| VIN_SENSE | `VIN`, 100k, then pin A3. From A3: 27k to GND and 10 nF to GND |

The resistor limits the charging surge and the diode lets the capacitor discharge freely. Feed the 170 V module, the 5 V module and the driver chips from the 12 V rail, never from `VIN`, or they drain the capacitor.

Then set `POWER_SENSE_FITTED` to 1 in `include/hardware.h`. When `VIN` falls below 7.5 V the firmware turns off the 170 V supply and LEDs and saves to flash. At a guessed 100 mA board draw the capacitor gives about 250 ms after that, and writing the record takes a few ms. Measure the real draw.

Test before trusting it: with the tubes disconnected and a USB serial monitor connected, unplug the 12 V supply and check that "power lost: usage saved" appears. Then unplug both, restore power and check for "tube usage restored".

## 170 V supply control

Your 170 V module, fed from 12 V. The schematic switches its 12 V input, which is only needed if the module has no on/off pin of its own. If it has one, drive that from PSU_EN and leave out the switch.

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

U4 OUT4 to OUT32 are spare. Each colon is two IN-3 lamps in parallel in a glass tube, with one pair of wires: one 220k, 1/4 W resistor from 170 V, then the lamps, then the HV5530 output. IN-14 anode resistors are 20k, as in your NIXIE_TC design.

## LEDs

One SK6812 RGBW chain from the 74HCT125 output (input from pin 11), in this order. One 100 nF capacitor at each LED.

| Ref | Count | Where | Part |
|---|---|---|---|
| D11-D18 | 8 | Under the tubes | SK6812 RGBW 5050, about 3000 K (Adafruit 2757 or 2760) or 4500 K (2758) |
| D19-D34 | 16 | Sides of the tube glass, two per tube | Side-facing RGBW. **Part not chosen** |
| D35-D40 | 6 | Colons, two each | Same as D19-D34 |

The side LEDs are drawn with the 6-pin pinout of the [Normand SK6812SIDE-FRGBW](https://www.normandled.com/upload/202011/SK6812SIDE-FRGBW%20LED%20Datasheet.pdf). Its white is 5500-7500 K, so do not buy that one: a warm part must match its pinout, or the symbol must change.

LED data is sent by DMA (Adafruit DMA neopixel library, pin 11), so LED updates do not block interrupts. Not yet tried on hardware.

## LTC audio

Parts are TBD (prompt 09).

| Net | From | To |
|---|---|---|
| LTC input | Input connector | Protection, then active balanced receiver |
| Receiver output | Receiver | Comparator with hysteresis; output filter; scaling to WAVE_ADC |
| LTC_IN | Comparator | Pin 3 |
| Output | Source select (reshaped or LTC_GEN), filter, level trim, line driver | Output connector |
| Bypass | Proposed relay | Connects input to output when unpowered |

Never wire raw LTC to a microcontroller pin.

## Check before applying 170 V

1. Supply control: with the microcontroller held in reset, the supply stays off.
2. POL reads 12 V on all four chips. BL reads low in reset.
3. Supply output disconnected from the tubes, run the firmware and check CLK, DATA, LE and BL swing 0-12 V.
4. With a low current-limited test voltage through a resistor and LED on an output, feed timecode and confirm the cathode map digit by digit.
