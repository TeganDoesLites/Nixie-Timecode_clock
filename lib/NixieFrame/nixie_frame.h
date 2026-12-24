#pragma once
#include <stdint.h>
#include "hardware.h"

// Builds the bit pattern for the HV5530 chain. No Arduino dependency.
//
// A "cathode" is 0-9 for a digit, then the two commas. Bit 0 of the buffer is
// output 1 of the chip nearest the microcontroller; each tube takes 12 bits in
// order, then the 3 colons. This assumed wiring must be checked on the board.

#define NIXIE_COMMA_LEFT    10
#define NIXIE_COMMA_RIGHT   11
#define NIXIE_BLANK         0xFF
#define NIXIE_FRAME_BYTES   (HV5530_TOTAL_CHANNELS / 8)

void nixie_pack(const uint8_t cathode[NIXIE_TUBE_COUNT], bool colons,
                uint8_t buf[NIXIE_FRAME_BYTES]);
