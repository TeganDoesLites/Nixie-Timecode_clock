#pragma once
#include <stdint.h>

// Dual NeoPixel chain controller for Nixie clock lighting.
//
// Chain 1 (tubes): Adafruit 2761 5050 RGBW, GRB color order.
// Chain 2 (colons): Inolux IN-PI4818QAS5R5G5BPW side-view RGBW.
//   Color order defaults to GRBW - verify against Inolux datasheet v1.3
//   before final assembly; change NEO_GRBW to NEO_RGBW in nixie_lighting.cpp
//   if colors appear shifted on hardware.
//
// Both data lines pass through a 74HCT125 level shifter (3.3V->5V).
// No software compensation needed; the shifter is transparent.
//
// Static pixel buffers are pre-allocated for LIGHTING_MAX_* counts.
// Adjust these maximums if your pixel counts exceed the defaults.
// NEVER call lighting_show() from an ISR.

#define LIGHTING_MAX_TUBE_PIXELS    8
#define LIGHTING_MAX_COLON_PIXELS   20

// Initialize both chains. Pins and counts come from the caller (hardware.h in main).
void lighting_init(uint8_t tubes_pin,  uint8_t tubes_count,
                   uint8_t colons_pin, uint8_t colons_count);

// Set one tube underglow pixel (index 0 to tubes_count-1). Does not push.
void lighting_set_tube(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Set one colon LED (index 0 to colons_count-1). Does not push.
void lighting_set_colon(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Set all tube pixels to the same color. Does not push.
void lighting_set_all_tubes(uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Push both chains to hardware. Call from loop() only.
void lighting_show(void);

// Set all pixels black and push immediately.
void lighting_off(void);
