#pragma once
#include <stdint.h>

// One SK6812 RGBW chain through a 74HCT125, in this order: 8 under the tubes,
// 16 on the sides of the tube glass (two per tube), 6 in the colons.
// The colour order (GRBW) is unverified: check it on the parts you buy.
//
// The data is sent by DMA, so updating the LEDs does not turn interrupts off
// and cannot disturb timecode capture. On the Grand Central this only works on
// pins 11, 14, 23 and MOSI.
//
// Never call lighting_show() from an ISR.

// Call once from setup(). Pin and count come from hardware.h.
// Returns false if the DMA output could not be started; the other calls then
// do nothing.
bool lighting_init(uint8_t pin, uint8_t count);

// Set every LED to the same colour. Does not push.
void lighting_set_all(uint8_t r, uint8_t g, uint8_t b, uint8_t w);

// Push the chain to hardware. Call from loop() only.
void lighting_show(void);
