# Nixie Timecode Clock - Firmware Architecture Plan

## Status Legend
- [ ] Not started
- [~] In progress
- [x] Complete

---

## Chunk 1 - Project Configuration
**File:** `platformio.ini`
- [x] Switch board from `megaatmega2560` to `adafruit_grandcentral_m4`
- [x] Switch platform from `atmelavr` to `atmelsam`
- [x] Add Adafruit NeoPixel library dependency
- [x] Add Adafruit SPI / BusIO dependency
- [x] Set C++17 build flags
- [x] Set monitor speed 115200

---

## Chunk 2 - Hardware Constants Header
**File:** `include/hardware.h`
- [x] SPI pins for HV5530: MOSI, SCK, CS (LATCH)
- [x] LTC input pin (interrupt-capable GPIO)
- [x] NeoPixel chain 1 pin (tube underglow, 8x RGBW 5050, GRB)
- [x] NeoPixel chain 2 pin (colon LEDs, side-view RGBW)
- [x] NeoPixel counts: NEOPIXEL_TUBES_COUNT = 8, NEOPIXEL_COLONS_COUNT = placeholder
- [x] HV5530 constants: NUM_ICS = 4, TOTAL_CHANNELS = 128, CATHODE_COUNT = 99
- [x] Tube layout constants: NUM_TUBES = 8, NUM_COLONS = 3
- [x] LTC timing tolerances (25% window around nominal half-bit period)

---

## Chunk 3 - LTC Header
**File:** `include/ltc.h`
- [x] `LTCFrameRate` enum: FPS_24, FPS_25, FPS_30_DF, FPS_30_NDF, FPS_UNKNOWN
- [x] `LTCFrame` struct: hours, minutes, seconds, frames (all uint8_t), fps, drop_frame flag
- [x] `LTCDecodeState` struct: all volatile decoder state (bit buffer, sync detection, timing)
- [x] `ltc_init()` - initialize decoder and TCC0 timer
- [x] `ltc_isr_edge()` - called from ISR on each LTC edge, captures timing only
- [x] `ltc_get_frame()` - main-loop safe read of latest decoded frame, returns bool if new frame available
- [x] `ltc_signal_valid()` - returns true if signal seen within timeout window

---

## Chunk 4 - Nixie Header
**File:** `include/nixie.h`
- [x] `NixieDisplay` struct or opaque state
- [x] `nixie_init()` - configure SPI, set CS high, blank all tubes
- [x] `nixie_show(uint8_t hh_tens, uint8_t hh_units, uint8_t mm_tens, uint8_t mm_units, uint8_t ss_tens, uint8_t ss_units, uint8_t ff_tens, uint8_t ff_units)` - display 8 digits
- [x] `nixie_blank()` - all tubes off (anti-poisoning or signal loss)
- [x] `nixie_set_colon(uint8_t index, bool on)` - control individual colon cathodes
- [x] Cathode mapping table documented: which bit in which IC drives which cathode

---

## Chunk 5 - Lighting Header
**File:** `include/lighting.h`
- [x] `lighting_init()` - initialize both NeoPixel chains
- [x] `lighting_set_tube(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w)` - set one tube underglow pixel
- [x] `lighting_set_colon(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w)` - set one colon LED
- [x] `lighting_show()` - push both chains (never call from ISR)
- [x] `lighting_set_all_tubes(uint8_t r, uint8_t g, uint8_t b, uint8_t w)` - convenience
- [x] `lighting_off()` - all pixels black

---

## Chunk 6 - LTC Decoder Implementation
**File:** `src/ltc.cpp`

### Key Algorithm: Biphase Mark Decoding
LTC biphase mark: transition always occurs at bit boundary. Mid-bit transition = 1, no mid-bit transition = 0.

**ISR captures edge timestamps using TCC0. Main state machine runs outside ISR.**

State machine stages:
1. **SYNC_HUNT** - Watching for 12 consecutive 1-bits (the sync preamble leading to the sync word)
2. **COLLECTING** - Accumulating 80 bits, LSB first within each group
3. **VALIDATE** - Check sync word (bits 64-79 = 0011 1111 1111 1101, received LSB first)
4. **PUBLISH** - Extract HH MM SS FF and frame rate, set ready flag

Frame rate auto-detection from bit timing:
- Nominal half-bit period at each fps:
  - 24fps: 1,000,000 / (24 * 80 * 2) = ~260 us
  - 25fps: 1,000,000 / (25 * 80 * 2) = ~250 us
  - 30fps: 1,000,000 / (30 * 80 * 2) = ~208 us
- TCC0 counts at a known clock rate; compare measured half-period to thresholds
- Drop frame flag is bit 10 of the LTC word (second nibble of frame count group, bit 2)

CDJ handling:
- Speed changes = half-bit period changes; re-measure each frame
- Loops / jumps = simply accept next valid sync word; no history dependency
- Dropout detection: if no valid frame within ~200ms, assert signal_lost

- [x] TCC0 initialization for edge capture on LTC_PIN
- [x] ISR edge handler (ultra-short: record TCC0 count, reset, set flag)
- [x] Biphase decode state machine (called from main loop)
- [x] Frame rate detector from measured half-period
- [x] 80-bit shift register and sync word checker
- [x] LTC field extraction (HH, MM, SS, FF, drop frame bit)
- [x] Signal timeout / validity tracking
- [x] Atomic read of published frame for main loop

---

## Chunk 7 - Nixie Driver Implementation
**File:** `src/nixie.cpp`

### HV5530 Cathode Mapping
128 outputs across 4 daisy-chained ICs (IC1 is last shifted in = drives first outputs).
Active low: 0 = cathode ON, 1 = OFF.

Tube order on PCB: HH_tens, HH_units, MM_tens, MM_units, SS_tens, SS_units, FF_tens, FF_units

**Per IN-14 tube:** 10 digit cathodes (0-9) + left comma + right comma = 12 cathodes
**3 colon cathodes** (one per colon position)

Total assigned = 8 * 12 + 3 = 99 cathodes. 29 spares on IC4.

Bit packing strategy:
- Send 128 bits (16 bytes) MSB first per IC chain convention
- Build a `uint8_t buf[16]` = all 1s (all off), then clear bits for active cathodes
- SPI: assert CS low, transfer 16 bytes, deassert CS high (latch)

- [x] Cathode index table: `cathode_for_digit[tube][digit]` -> bit index in 128-bit buffer
- [x] Comma cathode index table: `cathode_left_comma[tube]`, `cathode_right_comma[tube]`
- [x] Colon cathode index table: `cathode_colon[3]`
- [x] `nixie_init()`: SPI.begin(), CS pin output high, blank display
- [x] `nixie_show()`: build 16-byte buffer, SPI transfer
- [x] `nixie_blank()`: send all 1s
- [x] `nixie_set_colon()`: set individual colon bits then push

---

## Chunk 8 - Lighting Implementation
**File:** `src/lighting.cpp`

Two independent Adafruit_NeoPixel instances:
- Chain 1: `NEO_GRB + NEO_KHZ800` (tube underglow, 5050 RGBW format uses NEO_GRBW)
- Chain 2: verify color order from Inolux IN-PI4818QAS5R5G5BPW datasheet before finalizing

74HCT125 level shifter on both data lines - no software compensation needed; shifter handles 3.3V->5V transparently.

NEOPIXEL_COLONS_COUNT is a `#define` in `hardware.h` - only place to change it.

- [x] Two static `Adafruit_NeoPixel` instances (no dynamic allocation)
- [x] `lighting_init()`: call `.begin()` on both, clear, show
- [x] Per-chain set functions
- [x] `lighting_show()`: call `.show()` on both chains
- [x] `lighting_off()`: fill black, show

---

## Chunk 9 - Main Integration
**File:** `src/main.cpp`

Responsibilities:
- `setup()`: init Serial, init all subsystems in order (ltc, nixie, lighting)
- `loop()`: poll `ltc_get_frame()`, update display, update lighting
- ISR wiring: attach interrupt or configure TCC0 callback -> call `ltc_isr_edge()`
- Volatile discipline: all cross-ISR state owned by `ltc.cpp`, main only reads via `ltc_get_frame()`

Display update logic:
- On valid frame: extract HH MM SS FF, call `nixie_show()`
- On signal loss (ltc_signal_valid() == false): `nixie_blank()`, lighting dim/off
- Colons: always on during valid signal (or can blink at 1Hz - TBD)

- [x] Include all headers
- [x] ISR entry point wired to `ltc_isr_edge()`
- [x] setup() calls ltc_init(), nixie_init(), lighting_init()
- [x] loop() reads frame, drives nixie, drives lighting
- [x] Signal loss handling
- [x] Anti-cathode-poisoning cycle (tube cycling on signal loss - cycle all digits)

---

## Cathode Bit Layout (Reference)

Tubes are wired L->R: HH_tens(0) HH_units(1) MM_tens(2) MM_units(3) SS_tens(4) SS_units(5) FF_tens(6) FF_units(7)

Assumed physical wiring per tube (12 cathodes each, consecutive in shift register):
```
Tube 0 bits  0-11:  digits 0-9, left comma, right comma
Tube 1 bits 12-23:  digits 0-9, left comma, right comma
Tube 2 bits 24-35:  digits 0-9, left comma, right comma
Tube 3 bits 36-47:  digits 0-9, left comma, right comma
Tube 4 bits 48-59:  digits 0-9, left comma, right comma
Tube 5 bits 60-71:  digits 0-9, left comma, right comma
Tube 6 bits 72-83:  digits 0-9, left comma, right comma
Tube 7 bits 84-95:  digits 0-9, left comma, right comma
Colon 0 bit  96
Colon 1 bit  97
Colon 2 bit  98
Bits 99-127: spare (held high / off)
```
NOTE: Actual bit assignments MUST match PCB wiring. This is the assumed logical order.
Verify against schematic before first hardware test; adjust the table in nixie.cpp if needed.

---

## Build Order (Chunks 1-9 complete)
1. Chunk 1 (platformio.ini) - gates everything else compiling
2. Chunk 2 (hardware.h) - all other files depend on it
3. Chunk 3 (ltc.h) + Chunk 4 (nixie.h) + Chunk 5 (lighting.h) - headers before implementations
4. Chunk 6 (ltc.cpp) - most complex, do first
5. Chunk 7 (nixie.cpp)
6. Chunk 8 (lighting.cpp)
7. Chunk 9 (main.cpp) - wires everything together

---

## FUTURE FEATURES

---

## Chunk 10 - RTC Integration (DS3231 or similar)
**New lib:** `lib/RTClock/rtclock.h` + `rtclock.cpp`
**Modified:** `include/hardware.h`, `src/main.cpp`

### Purpose
Display wall-clock time on the Nixie tubes when no LTC signal is present.
The RTC takes over the display in signal-loss state; LTC resumes priority instantly
when a signal is detected. Colons blink at 1Hz in RTC mode to distinguish it from
locked LTC display.

### Hardware
- DS3231 recommended (TCXO, ±2 ppm, I2C, built-in 32kHz oscillator)
- I2C on Grand Central M4: SDA/SCL (hardware I2C, Wire library)
- DS3231 also provides a temperature register (0.25°C resolution) - free bonus
- Battery backup cell (CR2032) keeps time through power loss

### Display mode in RTC fallback
- HH MM SS on tubes 0-5 (wall clock, 24h format)
- FF tubes (6-7): show temperature from DS3231 in °C (e.g., "23" = 23°C)
  or blank if temperature display not desired
- All three colons: blink 1Hz to indicate RTC mode (not locked LTC)

### API design
```
lib/RTClock/
    rtclock.h
    rtclock.cpp
```
- `rtclock_init()` - Wire.begin(), detect DS3231, return false if not found
- `rtclock_get_time(RTCTime *t)` - fill struct with HH/MM/SS
- `rtclock_get_temp_c(int8_t *temp)` - integer degrees C from DS3231 register
- `rtclock_set_time(uint8_t h, uint8_t m, uint8_t s)` - set RTC from serial cmd
- `RTCTime` struct: hours, minutes, seconds (all uint8_t)

### main.cpp changes
- New display mode enum: `MODE_LTC`, `MODE_RTC`, `MODE_SAVER`
- On signal loss: switch to `MODE_RTC`, start 1Hz colon blink timer
- On LTC acquire: switch to `MODE_LTC`, colons always on, stop blink
- Serial command to set RTC time: e.g., type `T HH:MM:SS` over USB

### platformio.ini
- Add `adafruit/RTClib @ ^2.1.4` to lib_deps (wraps DS3231 cleanly)

**Tasks:**
- [ ] Add I2C pin defines to hardware.h (or note they use Wire defaults)
- [ ] Add RTC I2C address to hardware.h
- [ ] lib/RTClock/rtclock.h - struct and API
- [ ] lib/RTClock/rtclock.cpp - DS3231 read/write via RTClib or raw Wire
- [ ] main.cpp: mode enum, RTC fallback path, 1Hz colon blink, serial set-time cmd
- [ ] platformio.ini: add RTClib dependency

---

## Chunk 11 - Environmental Sensors (Optional / Additive)
**New lib:** `lib/EnvSensor/env_sensor.h` + `env_sensor.cpp`

### Sensor options (pick one or combine)
| Sensor   | Measures          | Interface | Notes |
|----------|-------------------|-----------|-------|
| BME280   | temp + humidity + pressure | I2C | Most useful; Adafruit library |
| SHT31    | temp + humidity   | I2C       | High accuracy |
| BMP390   | temp + pressure   | I2C       | Good altitude/weather |
| DS18B20  | temperature only  | 1-Wire    | Waterproof probe option |

BME280 recommended - covers temp/humidity/pressure in one chip, same I2C bus as DS3231.

### Display concept
- Sensor data shown only in a dedicated "info" mode, not mixed into LTC or RTC display
- Cycle through readings on the tubes: temp for 3s → humidity for 3s → pressure for 3s
- Trigger: dedicated button or auto-cycle after RTC display idle period
- Format examples:
  - Temp:     `  23.5  ` (tubes 2-5, decimal via comma cathode)
  - Humidity: `  65  ` + `rH` indicator (or just 65 in MM position)
  - Pressure: `1013` in the SS-FF tubes

### API
- `env_init()` - detect and init BME280
- `env_read(EnvData *d)` - fill temp_c (float), humidity_pct (float), pressure_hpa (float)
- Non-blocking; call at most 1Hz (sensor conversion time)

**Tasks:**
- [ ] Decide which sensor(s) to use and order hardware
- [ ] Add sensor I2C address to hardware.h
- [ ] lib/EnvSensor/ header and implementation
- [ ] main.cpp: info display mode with timed cycling
- [ ] platformio.ini: add Adafruit BME280 library dependency

---

## Chunk 12 - Tube Saver (Screensaver / Cathode Exerciser)
**New lib:** `lib/TubeSaver/tube_saver.h` + `tube_saver.cpp`
**Modified:** `src/main.cpp` (mode switching), `include/hardware.h` (timeout constant)

### Purpose
Prevent cathode poisoning from uneven digit usage. A Nixie tube degrades faster
on digits displayed constantly and slower on ones rarely used. The tube saver
runs elegant animations that bias toward under-exercised cathodes.

### When it activates
- Display has been static (same digits, no LTC changes, no RTC second tick) for
  `TUBE_SAVER_TIMEOUT_MS` (default: 3 minutes, defined in hardware.h)
- Any of: LTC edge received, serial input, or a future button press exits saver mode

### Cathode usage analysis
Normal operation produces highly uneven cathode wear:

| Tube       | Digits used heavily      | Digits needing extra exercise |
|------------|--------------------------|-------------------------------|
| HH tens    | 0, 1, 2 only             | 3, 4, 5, 6, 7, 8, 9          |
| HH units   | 0-9 (full range)         | balanced - minor bias for 4-9 when tens=2 |
| MM tens    | 0, 1, 2, 3, 4, 5 only   | 6, 7, 8, 9                    |
| MM units   | 0-9 (full range)         | balanced                      |
| SS tens    | same as MM tens          | 6, 7, 8, 9                    |
| SS units   | 0-9 (full range)         | balanced                      |
| FF tens    | 0, 1, 2 only (all fps)   | 3, 4, 5, 6, 7, 8, 9          |
| FF units   | 0-9 at 30fps; 0-4 at 24fps | extra 5-9 at 24/25fps      |

### Weighting strategy
Each tube maintains a `uint16_t cathode_score[10]` (static, persists across saver cycles).
- Every time a digit is displayed in normal operation: `cathode_score[digit]++`
- During saver: selection probability is inversely proportional to score
- Simple inverse: pick digit with lowest score; on ties, random among tied digits
- Scores reset after a full even-pass (all 10 digits reach the same minimum)

### Animation modes
The saver cycles through several animations, each running for ~20-30 seconds.
One tube is lit at a time (or a small subset). Colons flash or breathe via NeoPixels.

**Mode A - Slot Machine (random cascade)**
- All 8 tubes cycle independently at different speeds
- Each tube spins through digits at a rate weighted by its cathode_score
- Tubes are NOT synchronized - creates a random cascading ripple effect
- Duration: ~25s, then transition

**Mode B - Rain (one tube at a time)**
- Single tube illuminated, steps digit 0→9, pause, extinguish, next tube
- Order: left to right, then right to left, alternating
- Digits chosen by inverse-score weighting for that tube
- Duration: ~20s

**Mode C - Heartbeat / Pulse**
- All tubes show same digit simultaneously, digit increments every ~0.8s
- Digit sequence: weighted by global cathode score (sum across all tubes)
- NeoPixel breathing in sync with each digit change
- Duration: ~30s

**Mode D - Marquee / Counter**
- Count from 00:00:00:00 upward, running at ~4x real time
- Exercises all positions naturally through counting
- Frames field counts at current fps rate
- Duration: ~30s (covers a useful range of values)

### Transition between modes
- Fade: blank all tubes for 0.5s between modes
- NeoPixels cross-fade color between modes (different hue per mode)

### NeoPixel lighting during saver
- Colons: slow breathing (sine wave brightness) instead of steady on
- Tube underglow: shifts through hue slowly (HSV color wheel, 1 full rotation per ~60s)
- Each tube's underglow brightness tracks whether that tube is currently lit

### Implementation notes
- All saver state is static (no heap allocation)
- `tube_saver_tick(uint32_t now_ms)` called every loop() iteration - non-blocking
- Uses simple millis()-based state machine; no delay(), no blocking
- `tube_saver_reset()` resets the animation state (called on mode entry)
- `tube_saver_update_score(uint8_t tube, uint8_t digit)` called from main loop
  whenever normal display updates (builds the usage map)
- Random number source: `random()` (Arduino built-in, seeded from analog noise in setup)

### hardware.h additions
```c
#define TUBE_SAVER_TIMEOUT_MS   180000UL  // 3 minutes of static display
#define TUBE_SAVER_MODE_DURATION_MS  25000UL  // time per animation mode
```

### API
```
lib/TubeSaver/
    tube_saver.h
    tube_saver.cpp
```
- `tube_saver_init(uint32_t seed)` - seed RNG, zero scores, reset state
- `tube_saver_update_score(uint8_t tube, uint8_t digit)` - call on each normal display write
- `tube_saver_tick(uint32_t now_ms)` - drive animation; returns current digit for each tube via out param
- `tube_saver_reset()` - restart animation from mode A (call on saver entry)
- `TubeSaverFrame` struct: digits[8] (0-9 or HV5530_BLANK), colon_on[3], rgb for NeoPixels

**Tasks:**
- [ ] hardware.h: add TUBE_SAVER_TIMEOUT_MS and TUBE_SAVER_MODE_DURATION_MS
- [ ] lib/TubeSaver/tube_saver.h - TubeSaverFrame struct and API
- [ ] lib/TubeSaver/tube_saver.cpp - cathode score tracking
- [ ] tube_saver.cpp - Mode A: slot machine (independent per-tube weighted random)
- [ ] tube_saver.cpp - Mode B: rain (one tube at a time, L->R->L)
- [ ] tube_saver.cpp - Mode C: heartbeat (all tubes same digit, weighted global)
- [ ] tube_saver.cpp - Mode D: marquee counter (count up at 4x speed)
- [ ] tube_saver.cpp - NeoPixel breathing and hue-shift during saver
- [ ] main.cpp: MODE_SAVER state, idle timer, entry/exit logic, score update calls
- [ ] Seed random() from floating analogRead in setup()

---

## Chunk 13 - Comma Progress Bar (Sub-second indicator)
**Modified:** `lib/HV5530/hv5530.h` + `hv5530.cpp`, `src/main.cpp`

### Purpose
Use the IN-14's built-in left and right comma cathodes as a 16-pixel progress bar
that sweeps across the display once per second, driven by the LTC frame count.
In RTC mode, driven by millis() within the current second.

### The 16-pixel comma strip
The IN-14 has both a left comma (offset 10) and right comma (offset 11) within each
tube's cathode block. Across 8 tubes that gives 16 independently controllable "pixels":

```
[L0 R0] [L1 R1] [L2 R2] [L3 R3] [L4 R4] [L5 R5] [L6 R6] [L7 R7]
  HH       HH       MM       MM       SS       SS       FF       FF
  tens    units    tens    units    tens    units    tens    units
```

Sweep order (index 0 to 15): L0, R0, L1, R1, L2, R2, L3, R3, L4, R4, L5, R5, L6, R6, L7, R7

Progressive fill: all commas at index <= current_step are lit; rest are off.
This creates a solid bar that grows left-to-right across the full display width.

### Driving it from LTC frame count
```
step = frame_count * 16 / fps   (integer division, 0-15)
```
- At 30fps: step changes every ~2 frames (~66ms per step) → smooth, perceptible sweep
- At 25fps: step changes every 1-2 frames → similar
- At 24fps: step changes every 1-2 frames → similar

The bar resets to 0 on each new second (frame_count rolls over to 0).

### Driving it from millis() in RTC mode
```
step = (millis() % 1000) * 16 / 1000   (0-15, updates every ~62ms)
```
Smooth enough without LTC. Resets naturally at each second rollover.

### HV5530 API additions
New functions to add to `lib/HV5530/hv5530.h` and `hv5530.cpp`:

```c
// Set both comma cathodes for a single tube independently.
// Call hv5530_latch() to push to hardware.
void hv5530_set_tube_commas(uint8_t tube, bool left, bool right);

// Set the comma progress bar from frame count and fps.
// step = frame * 16 / fps, fills commas 0..step, clears step+1..15.
// Call hv5530_latch() after (or let the next hv5530_show() push it).
void hv5530_set_comma_progress(uint8_t frame_count, uint8_t fps_nominal);

// Set comma progress from a direct step value (0-15). For RTC/millis use.
void hv5530_set_comma_step(uint8_t step);
```

### Considerations
- Commas are dim compared to digits - they read as accent marks, not bright indicators.
  This is appropriate; the sweep should be subtle, not distracting.
- The comma state is stored in g_state[] alongside digit state and is pushed by
  hv5530_show() or hv5530_latch() - no extra SPI transfers needed.
- During tube saver mode: commas off (saver drives its own NeoPixel animations).
- During blank (signal lost, before RTC fallback): commas off.

**Tasks:**
- [ ] hv5530.cpp: add `hv5530_set_tube_commas()` - set left/right comma per tube
- [ ] hv5530.cpp: add `hv5530_set_comma_progress(frame, fps)` - frame-count driven
- [ ] hv5530.cpp: add `hv5530_set_comma_step(step)` - direct step for RTC/millis
- [ ] hv5530.h: declare all three new functions
- [ ] main.cpp: call `hv5530_set_comma_progress()` on each new LTC frame
- [ ] main.cpp: call `hv5530_set_comma_step()` from millis() in RTC mode
- [ ] main.cpp: clear all commas on signal loss / saver entry

---

## Chunk 14 - UI: Screensaver Selection and LED Control
**New lib:** `lib/UIControl/ui_control.h` + `ui_control.cpp`
**Modified:** `include/hardware.h` (button/encoder pins), `src/main.cpp`

### The hardware constraint
The Adafruit Grand Central M4 has no WiFi or Bluetooth.
A web app requires adding a WiFi module. Both paths are designed here;
pick one or implement both (hardware UI first, web layer later).

---

### Path A - Physical Hardware Controls (implement first)

#### Recommended hardware: 1 rotary encoder + 2 buttons
```
Rotary encoder (with push button):  turn = scroll, click = select/confirm
Button 1 (MODE):                    short press = cycle display mode
                                    long press (1s) = enter settings menu
Button 2 (BACK/ESC):               exit menu / cancel
```

All inputs defined in hardware.h:
```c
#define UI_ENC_A_PIN        xx   // encoder A (interrupt-capable)
#define UI_ENC_B_PIN        xx   // encoder B
#define UI_ENC_BTN_PIN      xx   // encoder push button
#define UI_MODE_BTN_PIN     xx   // mode button
#define UI_BACK_BTN_PIN     xx   // back button
```

#### Menu structure
```
[normal display]
    short press MODE → cycle: LTC → RTC → ENV → [back to LTC]

    long press MODE → SETTINGS MENU
        > Screensaver
            > Off
            > Slot Machine   ← current selection shown by lit tubes
            > Rain
            > Heartbeat
            > Marquee
            > Random (cycles all)
            > Timeout: [1 min / 3 min / 5 min / 10 min]
        > Lighting
            > Tubes
                > Color: [Amber / Warm White / Blue / Purple / Rainbow / Custom]
                > Brightness: [encoder turns adjust 0-255]
            > Colons
                > Color: [same options]
                > Brightness
            > Saver colors: [Hue shift / Solid / Off]
        > RTC
            > Set Time  [encoder sets HH:MM:SS, confirm writes to DS3231]
        > About / Version
```

#### Showing menu state on the tubes
Since there's no LCD, the tubes themselves become the UI readout:
- Menu level indicator: light one colon at a time (colon 0 = top level, 1 = submenu, 2 = value)
- Selection highlight: the digit being adjusted blinks (blank + show at 4Hz)
- Value display: show the setting value numerically across available tubes
- NeoPixel tube underglow: change hue to indicate which menu category is active

#### Rotary encoder handling
- Encoder ISR on both A and B pins (CHANGE interrupt), standard quadrature decode
- Direction stored as `volatile int8_t enc_delta` consumed in loop()
- Debounce button with 20ms filter in loop() (no ISR for buttons)

#### lib/UIControl API
```c
void ui_init(void);
UIEvent ui_poll(void);          // call every loop(); returns pending event or UI_NONE
// UIEvent values: UI_NONE, UI_ENC_CW, UI_ENC_CCW, UI_ENC_CLICK,
//                 UI_MODE_SHORT, UI_MODE_LONG, UI_BACK

typedef struct {
    uint8_t  saver_mode;         // 0=off,1=slot,2=rain,3=heartbeat,4=marquee,5=random
    uint32_t saver_timeout_ms;
    uint8_t  tube_r, tube_g, tube_b, tube_w;
    uint8_t  tube_brightness;
    uint8_t  colon_r, colon_g, colon_b, colon_w;
    uint8_t  colon_brightness;
    uint8_t  saver_lighting;     // 0=hue shift, 1=solid, 2=off
} UISettings;

void ui_settings_save(const UISettings *s);   // persist to flash (EEPROM emulation)
void ui_settings_load(UISettings *s);         // restore from flash
```

#### Settings persistence
Grand Central M4 has no EEPROM but supports FlashStorage (emulated EEPROM in flash).
- Library: `cmaglie/FlashStorage @ ^1.0.0` (PlatformIO)
- Store the entire UISettings struct; write only on explicit save (not every change)
- CRC8 checksum guards against corrupted flash on first boot

---

### Path B - Web Interface via ESP32 Co-processor (optional / future)

#### Hardware addition
An ESP32 (bare module or breakout) connected to the Grand Central M4 via UART:
```
Grand Central M4 UART1 TX  →  ESP32 RX
Grand Central M4 UART1 RX  ←  ESP32 TX
GND common
3.3V from Grand Central or separate regulator
```

The ESP32 runs its own simple firmware:
- Hosts a WiFi access point (AP mode) with SSID `NixieClock`
- Serves a single-page web app from ESP32 internal flash
- Receives HTTP requests, translates to a simple ASCII serial protocol, forwards to Grand Central
- Grand Central parses serial commands and applies settings

#### Serial protocol (Grand Central ↔ ESP32)
One command per line, newline-terminated. Grand Central also sends these
over the USB serial port for direct CLI control without the ESP32.

```
SET SAVER <0-5>           set screensaver mode
SET SAVER_TIMEOUT <ms>    set idle timeout in milliseconds
SET TUBE_COLOR R G B W    set tube underglow color (0-255 each)
SET TUBE_BRIGHT <0-255>   tube brightness
SET COLON_COLOR R G B W   colon LED color
SET COLON_BRIGHT <0-255>  colon brightness
SET TIME HH MM SS         set RTC time
GET STATUS                Grand Central replies with current mode, time, fps, signal
ACK / ERR                 responses
```

#### Web app (served from ESP32)
Single HTML file with inline CSS/JS, no external dependencies:
- Live timecode display (polls GET STATUS every 500ms)
- Screensaver selector (radio buttons, one per mode)
- RGB sliders for tube and colon lighting with real-time preview
- Brightness sliders
- RTC time setter with a clock UI
- Works from any phone browser on the same WiFi network

#### Why ESP32 and not an Ethernet module
- ESP32 is $3-5, tiny, handles WiFi stack in its own firmware
- Keeps Grand Central firmware clean - it just parses serial, no TCP/IP stack
- ESP32 firmware is a separate PlatformIO project in `esp32_wifi/`

---

### Decision matrix
| Feature               | Hardware buttons | ESP32 web |
|-----------------------|-----------------|-----------|
| Cost                  | ~$2 in parts    | ~$5 ESP32 |
| PCB complexity        | Low (5 pins)    | Medium (UART + power) |
| User experience       | Immediate       | Requires phone + WiFi join |
| Remote control        | No              | Yes (any browser) |
| Works without network | Yes             | N/A (self-hosted AP) |
| Firmware complexity   | Low             | Medium (two MCUs) |

**Recommendation:** Implement hardware buttons first (they work standalone and are
always available), then add ESP32 as an optional overlay later. Both use the same
UISettings struct; the serial protocol works for both ESP32 forwarding and direct USB CLI.

**Tasks:**
- [ ] hardware.h: add UI button/encoder pin defines (after PCB layout is final)
- [ ] lib/UIControl/ui_control.h: UIEvent enum, UISettings struct, API
- [ ] lib/UIControl/ui_control.cpp: encoder ISR + quadrature decode, button debounce
- [ ] lib/UIControl/ui_control.cpp: menu state machine
- [ ] lib/UIControl/ui_control.cpp: settings save/load via FlashStorage
- [ ] main.cpp: integrate ui_poll() into loop(), apply settings to lighting/saver
- [ ] platformio.ini: add FlashStorage dependency
- [ ] (optional) ESP32 firmware project in esp32_wifi/
- [ ] (optional) Web app single HTML file in esp32_wifi/data/

---

## Updated Build Order for Future Chunks
Build order recommendation:
1. **Chunk 13** (Comma progress bar) - pure software, no new hardware, high visual impact
2. **Chunk 10** (RTC) - most critical new hardware feature; replaces blank display
3. **Chunk 12** (TubeSaver) - high value, works with existing hardware
4. **Chunk 14 Path A** (Hardware buttons) - needed to make saver mode selectable
5. **Chunk 11** (EnvSensor) - nice to have; order hardware first
6. **Chunk 14 Path B** (ESP32 web) - optional polish layer
