#pragma once

// ---------------------------------------------------------------------------
// SPI - HV5530 Nixie driver chain (4x ICs, 128 channels total)
// MOSI and SCK are the hardware SPI pins on the Grand Central M4.
// CS/LATCH is a GPIO; pulse high after transfer to latch outputs.
// ---------------------------------------------------------------------------
#define NIXIE_SPI_CS_PIN        10   // HV5530 LE (latch enable), active high pulse

// ---------------------------------------------------------------------------
// LTC input
// Must be an interrupt-capable pin. Signal comes pre-conditioned via
// comparator / Schmitt trigger frontend (5V -> 3.3V level shift handled externally).
// TCC0 is reserved exclusively for LTC edge timing capture.
// ---------------------------------------------------------------------------
#define LTC_INPUT_PIN           3    // interrupt-capable GPIO

// ---------------------------------------------------------------------------
// NeoPixel chains
// Both data lines pass through a 74HCT125 level shifter (3.3V -> 5V).
// No software compensation needed; the shifter is transparent.
// ---------------------------------------------------------------------------
#define NEOPIXEL_TUBES_PIN      5    // chain 1: tube underglow (8x Adafruit 2761, 5050 RGBW GRB)
#define NEOPIXEL_COLONS_PIN     6    // chain 2: colon LEDs (Inolux IN-PI4818QAS5R5G5BPW RGBW)

#define NEOPIXEL_TUBES_COUNT    8    // one per tube
#define NEOPIXEL_COLONS_COUNT   6    // PLACEHOLDER - finalize from visual testing

// ---------------------------------------------------------------------------
// HV5530 shift register chain
// ---------------------------------------------------------------------------
#define HV5530_IC_COUNT         4
#define HV5530_CHANNELS_PER_IC  32
#define HV5530_TOTAL_CHANNELS   128  // 4 * 32

// ---------------------------------------------------------------------------
// Nixie display layout
// ---------------------------------------------------------------------------
#define NIXIE_TUBE_COUNT        8    // HH MM SS FF = 8 tubes
#define NIXIE_COLON_COUNT       3    // three colon positions
#define NIXIE_CATHODES_PER_TUBE 12   // 10 digits + left comma + right comma (IN-14)
#define NIXIE_TOTAL_CATHODES    99   // (8 * 12) + 3 colons; 29 spares on IC4

// Tube indices (display order left to right)
#define TUBE_HH_TENS            0
#define TUBE_HH_UNITS           1
#define TUBE_MM_TENS            2
#define TUBE_MM_UNITS           3
#define TUBE_SS_TENS            4
#define TUBE_SS_UNITS           5
#define TUBE_FF_TENS            6
#define TUBE_FF_UNITS           7

// Colon indices
#define COLON_HH_MM             0
#define COLON_MM_SS             1
#define COLON_SS_FF             2

// ---------------------------------------------------------------------------
// LTC timing constants
// Tolerance window: +/- 25% of nominal half-bit period.
// TCC0 is clocked at 48 MHz after SAMD51 clock configuration.
// Half-bit periods in microseconds at each frame rate:
//   24fps  -> 1e6 / (24 * 80 * 2) = 260.42 us
//   25fps  -> 1e6 / (25 * 80 * 2) = 250.00 us
//   30fps  -> 1e6 / (30 * 80 * 2) = 208.33 us
// ---------------------------------------------------------------------------
#define LTC_HALFBIT_24FPS_US    260
#define LTC_HALFBIT_25FPS_US    250
#define LTC_HALFBIT_30FPS_US    208
#define LTC_TIMING_TOLERANCE    25   // percent

// Signal loss declared after this many milliseconds with no valid frame
#define LTC_SIGNAL_TIMEOUT_MS   200
