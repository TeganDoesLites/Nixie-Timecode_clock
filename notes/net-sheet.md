# Net sheet

What connects to what. Last updated 2026-12-23. **Nothing here has been checked against your PCB or schematic, or powered up.**

Status: **FW** = the firmware uses it now. **Proposed** = a suggested pin, not in the firmware. **TBD** = not decided.

## Microcontroller pins (Grand Central M4)

| Pin | Net | Goes to | Status |
|---|---|---|---|
| 3 | LTC_IN | Comparator output, 3.3 V | FW |
| 5 | LED_TUBE_3V3 | 74HCT125 input, tube base LEDs | FW |
| 6 | LED_COLON_3V3 | 74HCT125 input, colon LEDs | FW |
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
| 24 | BATT_HOLD | Backup booster switch, see Backup battery | FW, off until fitted |
| A3 | VIN_SENSE | Input voltage divider, see Backup battery | FW, off until fitted |
| 37 | GPS_PPS | GPS pulse per second, if used | Proposed |
| A2 | WAVE_ADC | Signal before the comparator, 0-3.3 V | Proposed |
| 20 (SDA), 21 (SCL) | I2C | DS3231, if used | Proposed |
| TBD | LCD_* | Screen, on its own SPI bus (prompt 07) | TBD |

All pins are 3.3 V and **not 5 V tolerant**.

## Power rails

| Rail | Feeds | Status |
|---|---|---|
| Input | Everything. 9-12 V into the board's DC jack for the backup circuit as drawn | TBD |
| 3.3 V | Microcontroller, comparator output, knob | From the board |
| 5 V | 74HCT125, LEDs, battery charger. **Its own regulator, not the board's 5V pin** | Size it from the LED datasheets, plus up to 1.8 A for the charger |
| 12 V (10.8-13.2 V) | HV5530 VDD, 12 V level shifter, POL | TBD |
| 170 V | Tube anodes, through one resistor each | Switched by PSU_EN |
| GND | Common to all of the above | |

## Backup battery

Keeps the microcontroller alive long enough to save cathode usage when power is removed. Nothing else runs from it. **Not built or tested.**

Parts: [Adafruit PowerBoost 1000C](https://www.adafruit.com/product/2465) (charger and 5 V booster), one **protected** 18650 in a holder with leads, a Schottky diode (1N5817 or similar), one PNP (2N3906), one NPN (2N3904), resistors 3 x 10k, 2 x 100k, 1 x 27k, one 10 nF capacitor.

| Net | From | To |
|---|---|---|
| CHG_5V | 5 V rail (not the board) | PowerBoost `USB` pad |
| BATT | 18650 holder | PowerBoost battery connector. **Check polarity**: some leads are wired backwards |
| BOOST_5V | PowerBoost `5V` | Schottky anode. Cathode to the Grand Central `5V` header pin |
| GND | PowerBoost `GND` | Common ground |

Booster switch. It must be off whenever the microcontroller is not driving it, or the board would never turn off. The enable pin cannot connect to pin 24 directly: it needs 0.8 x battery voltage to turn on.

| Net | Connections |
|---|---|
| BOOST_EN | PowerBoost `EN`; 10k to GND; PNP collector |
| PNP emitter | PowerBoost `VS` |
| PNP base | 100k to `VS`; 10k to NPN collector |
| NPN emitter | GND |
| NPN base | 10k to pin 24 (BATT_HOLD); 100k to GND |

Power-loss detection:

| Net | Connections |
|---|---|
| VIN_SENSE | Board `VIN` pin, 100k, then pin A3. From A3: 27k to GND and 10 nF to GND |

Then set `POWER_SENSE_FITTED` to 1 in `include/hardware.h`.

How it works: with power on, the board's regulator feeds the 5 V net and the booster waits behind its diode. When `VIN` falls below 7.5 V the firmware turns off the 170 V supply and LEDs, saves to flash, then drops BATT_HOLD, which turns the booster and the board off.

- With the board on battery, its 5 V regulator has voltage on the output and none on the input. The [NCP1117 datasheet](https://www.onsemi.com/pdf/datasheet/ncp1117-d.pdf) says its internal diode covers this unless the output capacitance is over 50 mF.
- The PowerBoost appears not to measure battery temperature (its THERM input has a fixed 15k resistor). Keep the cell away from the regulators and the tube supply.

Test before trusting it: with the tubes disconnected, pull the DC plug, check that "power lost: usage saved" appears on a connected USB serial monitor, then repeat without USB and confirm the board goes dark, and after restoring power that it prints "tube usage restored".

## 170 V supply control

| Net | Connections |
|---|---|
| PSU_EN | Pin 7, supply control input, resistor holding the supply **off** |

The firmware assumes HIGH turns the supply on (`PSU_ON_LEVEL`). Check the supply first. The resistor goes to ground if HIGH is on, or to 3.3 V if LOW is on, and only if the input accepts 3.3 V.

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

U4 OUT4 to OUT32 are spare. IN-14 socket pin numbers and the anode resistor value are not listed: take them from the tube datasheet.

## LEDs

As the firmware drives them now:

| Net | From | To |
|---|---|---|
| LED_TUBE_5V | 74HCT125 output (input from pin 5) | 8 tube base LEDs in series |
| LED_COLON_5V | 74HCT125 output (input from pin 6) | Colon LEDs in series (firmware sends 6) |

Planned (prompt 06): one chain on one pin, in the order 8 tube base, 16 halo ring, colons, 18 screen backlight. Lay out the PCB for this, with a capacitor at each LED. The pin depends on the DMA library.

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
