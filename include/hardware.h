#pragma once

// Pins and hardware constants. Wiring is listed in notes/net-sheet.md.

// ---------------------------------------------------------------------------
// HV5530 tube drivers, 4 in a chain, through a 3.3 V to 12 V level shifter.
// Data and clock are the hardware SPI pins (MOSI 51, SCK 52, also on the ICSP
// header). The shifter is assumed not to invert.
// ---------------------------------------------------------------------------
#define NIXIE_SPI_CS_PIN        10   // LE (latch enable), active high pulse
#define NIXIE_BLANK_PIN         8    // BL, low = all off. Needs a pull-down.

// The chip shifts on the falling clock edge.
#define HV5530_SPI_MODE         SPI_MODE1
// Bit value that lights a cathode. 1 requires POL tied to VDD (datasheet table
// 3-2), which also makes BL low turn everything off. With POL tied to ground,
// BL low turns every output ON.
#define HV5530_LIT_BIT          1

// ---------------------------------------------------------------------------
// 170 V tube supply control input. Needs a resistor that holds the supply off
// while the pin is floating (reset, programming).
// ---------------------------------------------------------------------------
#define PSU_ENABLE_PIN          7
#define PSU_ON_LEVEL            HIGH // through Q2 and Q1, see the schematic

// ---------------------------------------------------------------------------
// Power loss: a capacitor holds the board up while usage is saved
// (notes/net-sheet.md). Set POWER_SENSE_FITTED to 1 once the divider and
// capacitor are wired: a floating pin reads anything.
// ---------------------------------------------------------------------------
#define POWER_SENSE_FITTED      0
#define POWER_SENSE_PIN         A3   // 12 V rail through 100k over 27k
#define POWER_SENSE_TOP_OHMS    100000UL
#define POWER_SENSE_BOTTOM_OHMS 27000UL

// ---------------------------------------------------------------------------
// LTC input, 3.3 V logic from the front end (protected balanced receiver, then
// comparator). Never connect raw LTC audio here.
// ---------------------------------------------------------------------------
#define LTC_INPUT_PIN           3    // interrupt-capable

// ---------------------------------------------------------------------------
// LED chain, through an SN74AHCT125 (3.3 V to 5 V). SK6812 RGBW, in chain order:
// under the tubes, sides of the tube glass, colons.
// ---------------------------------------------------------------------------
#define NEOPIXEL_PIN            11   // one of the pins that can send the data by DMA
#define NEOPIXEL_BASE_COUNT     8    // one under each tube
#define NEOPIXEL_SIDE_COUNT     16   // two per tube
#define NEOPIXEL_COLON_COUNT    6    // two per colon
#define NEOPIXEL_COUNT          (NEOPIXEL_BASE_COUNT + NEOPIXEL_SIDE_COUNT + NEOPIXEL_COLON_COUNT)

// ---------------------------------------------------------------------------
// Display layout. Tubes left to right: HH MM SS FF.
// ---------------------------------------------------------------------------
#define NIXIE_TUBE_COUNT        8
#define NIXIE_COLON_COUNT       3
#define NIXIE_CATHODES_PER_TUBE 12   // digits 0-9, left comma, right comma
#define HV5530_TOTAL_CHANNELS   128  // 99 used: 8 * 12 + 3 colons
