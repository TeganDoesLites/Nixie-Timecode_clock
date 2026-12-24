#pragma once
#include <stdint.h>
#include "nixie_frame.h"

// Sends frames to the HV5530 chain over hardware SPI.

// Leaves all outputs blanked and latched off, then releases BL at full
// brightness.
void hv5530_init(uint8_t le_pin, uint8_t bl_pin);

// cathode[] as in nixie_frame.h.
void hv5530_show(const uint8_t cathode[NIXIE_TUBE_COUNT], bool colons);

void hv5530_blank(void);

// 0 = off, 255 = full. PWM on BL.
void hv5530_set_brightness(uint8_t level);
