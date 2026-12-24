#include <Arduino.h>
#include <Adafruit_NeoPixel_ZeroDMA.h>
#include "nixie_lighting.h"

// The library fixes pin and length at construction, so it is built at startup.
static Adafruit_NeoPixel_ZeroDMA *g_chain = nullptr;

bool lighting_init(uint8_t pin, uint8_t count) {
    if (g_chain) return true;
    g_chain = new Adafruit_NeoPixel_ZeroDMA(count, pin, NEO_GRBW);
    if (!g_chain->begin()) {
        delete g_chain;
        g_chain = nullptr;
        return false;
    }
    g_chain->show();    // all off
    return true;
}

void lighting_set_all(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    if (!g_chain) return;
    for (uint16_t i = 0; i < g_chain->numPixels(); i++)
        g_chain->setPixelColor(i, g_chain->Color(r, g, b, w));
}

void lighting_show(void) {
    if (g_chain) g_chain->show();
}
