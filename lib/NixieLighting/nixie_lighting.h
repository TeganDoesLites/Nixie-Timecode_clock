#pragma once
#include <stdint.h>

// Two NeoPixel chains: tube base LEDs and colons, through a 74HCT125.
// The chosen parts are SK6812 RGBW. The colour order (GRBW) is unverified, and
// the chains become one in notes/prompts/06.
//
// The library allocates each pixel buffer once, before setup().
// Never call lighting_show() from an ISR.

#define LIGHTING_MAX_TUBE_PIXELS    8
#define LIGHTING_MAX_COLON_PIXELS   20

// Initialize both chains. Pins and counts come from the caller (hardware.h in main).
void lighting_init(uint8_t tubes_pin,  uint8_t tubes_count,
                   uint8_t colons_pin, uint8_t colons_count);

// Set one colon LED (index 0 to colons_count-1). Does not push.
void lighting_set_colon(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Set all tube pixels to the same color. Does not push.
void lighting_set_all_tubes(uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Push both chains to hardware. Call from loop() only.
void lighting_show(void);
