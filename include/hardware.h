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
#define PSU_ON_LEVEL            HIGH // unconfirmed: check the supply

// ---------------------------------------------------------------------------
// Power-loss backup (notes/net-sheet.md). Set POWER_SENSE_FITTED to 1 once the
// divider and battery switch are wired: a floating pin reads anything.
// ---------------------------------------------------------------------------
#define POWER_SENSE_FITTED      0
#define POWER_SENSE_PIN         A3   // VIN through 100k over 27k
#define POWER_SENSE_TOP_OHMS    100000UL
#define POWER_SENSE_BOTTOM_OHMS 27000UL
#define BATT_HOLD_PIN           24   // high = keep the backup booster on

// ---------------------------------------------------------------------------
// LTC input, 3.3 V logic from the front end (protected balanced receiver, then
// comparator). Never connect raw LTC audio here.
// ---------------------------------------------------------------------------
#define LTC_INPUT_PIN           3    // interrupt-capable

// ---------------------------------------------------------------------------
// LED chains, through a 74HCT125 (3.3 V to 5 V).
// The chosen parts are SK6812 RGBW warm white, on a single chain. The firmware
// still drives two chains until notes/prompts/06.
// ---------------------------------------------------------------------------
#define NEOPIXEL_TUBES_PIN      5    // tube base LEDs
#define NEOPIXEL_COLONS_PIN     6    // colon LEDs

#define NEOPIXEL_TUBES_COUNT    8    // one per tube
#define NEOPIXEL_COLONS_COUNT   6    // placeholder, not final

// ---------------------------------------------------------------------------
// Display layout. Tubes left to right: HH MM SS FF.
// ---------------------------------------------------------------------------
#define NIXIE_TUBE_COUNT        8
#define NIXIE_COLON_COUNT       3
#define NIXIE_CATHODES_PER_TUBE 12   // digits 0-9, left comma, right comma
#define HV5530_TOTAL_CHANNELS   128  // 99 used: 8 * 12 + 3 colons
