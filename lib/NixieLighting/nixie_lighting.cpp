#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "nixie_lighting.h"

// Static instances pre-allocated at maximum count - no dynamic allocation at runtime.
// setPin() in lighting_init() reconfigures the pin without reallocating.
// The Adafruit_NeoPixel pixel buffer is allocated once inside begin().
static Adafruit_NeoPixel g_tubes(LIGHTING_MAX_TUBE_PIXELS,  0, NEO_GRBW + NEO_KHZ800);
static Adafruit_NeoPixel g_colons(LIGHTING_MAX_COLON_PIXELS, 0, NEO_GRBW + NEO_KHZ800);
// To change colon color order: replace NEO_GRBW above with NEO_RGBW (verify datasheet v1.3)

static uint8_t g_n_tubes  = 0;
static uint8_t g_n_colons = 0;

void lighting_init(uint8_t tubes_pin,  uint8_t tubes_count,
                   uint8_t colons_pin, uint8_t colons_count)
{
    g_n_tubes  = (tubes_count  <= LIGHTING_MAX_TUBE_PIXELS)  ? tubes_count  : LIGHTING_MAX_TUBE_PIXELS;
    g_n_colons = (colons_count <= LIGHTING_MAX_COLON_PIXELS) ? colons_count : LIGHTING_MAX_COLON_PIXELS;

    g_tubes.setPin(tubes_pin);
    g_tubes.begin();
    g_tubes.clear();
    g_tubes.show();

    g_colons.setPin(colons_pin);
    g_colons.begin();
    g_colons.clear();
    g_colons.show();
}

void lighting_set_tube(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    if (index < g_n_tubes)
        g_tubes.setPixelColor(index, g_tubes.Color(r, g, b, w));
}

void lighting_set_colon(uint8_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    if (index < g_n_colons)
        g_colons.setPixelColor(index, g_colons.Color(r, g, b, w));
}

void lighting_set_all_tubes(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    for (uint8_t i = 0; i < g_n_tubes; i++)
        g_tubes.setPixelColor(i, g_tubes.Color(r, g, b, w));
}

void lighting_show(void) {
    g_tubes.show();
    g_colons.show();
}

void lighting_off(void) {
    g_tubes.clear();
    g_colons.clear();
    g_tubes.show();
    g_colons.show();
}
