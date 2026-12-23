#pragma once
#include <stdint.h>
#include <stdbool.h>

// HV5530 shift register chain driver for IN-14 Nixie tube display.
// Configured for 4x daisy-chained ICs = 128 channels, active low.
// Drives 8 tubes (HH MM SS FF) and 3 colon cathodes.
//
// Physical cathode assignment is defined in hv5530.cpp as a const table.
// Verify the table against your PCB schematic before first hardware test.
//
// cs_pin: the HV5530 LE (latch enable) pin. Pulsed high after each SPI transfer.
// SPI MOSI and SCK use the hardware SPI bus (no pin argument needed).

void hv5530_init(uint8_t cs_pin);

// Drive all 8 tubes. Pass HV5530_BLANK for any tube to suppress that digit.
void hv5530_show(uint8_t hh_tens, uint8_t hh_units,
                 uint8_t mm_tens, uint8_t mm_units,
                 uint8_t ss_tens, uint8_t ss_units,
                 uint8_t ff_tens, uint8_t ff_units);

// Set all cathodes off and push to hardware.
void hv5530_blank(void);

// Set a colon cathode state (index 0-2). Accumulated; call hv5530_latch() to push.
void hv5530_set_colon(uint8_t index, bool on);

// Push current buffer (digits + colon state) to hardware.
void hv5530_latch(void);

// Anti-cathode-poisoning: cycle all 10 digits across all tubes.
// Blocking; only call when the display is blank and signal is absent.
// duration_ms sets the total cycle time.
void hv5530_poison_cycle(uint32_t duration_ms);

#define HV5530_BLANK 0xFF
