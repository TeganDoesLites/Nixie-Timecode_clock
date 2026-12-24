#include <Arduino.h>
#include <SPI.h>
#include "hv5530.h"

static uint8_t g_le;
static uint8_t g_bl;

// Highest byte first, so bit 127 ends up furthest down the chain.
// The transaction ends after each frame, so other devices can use the bus with
// their own settings.
static void push(const uint8_t *buf) {
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, HV5530_SPI_MODE));
    for (int8_t i = NIXIE_FRAME_BYTES - 1; i >= 0; i--) SPI.transfer(buf[i]);
    digitalWrite(g_le, HIGH);                   // latch
    digitalWrite(g_le, LOW);
    SPI.endTransaction();
}

void hv5530_init(uint8_t le_pin, uint8_t bl_pin) {
    g_le = le_pin;
    g_bl = bl_pin;
    pinMode(g_bl, OUTPUT);
    digitalWrite(g_bl, LOW);                    // blank while the chips are unknown
    pinMode(g_le, OUTPUT);
    digitalWrite(g_le, LOW);

    SPI.begin();

    hv5530_blank();
    digitalWrite(g_bl, HIGH);
}

void hv5530_show(const uint8_t cathode[NIXIE_TUBE_COUNT], bool colons) {
    uint8_t buf[NIXIE_FRAME_BYTES];
    nixie_pack(cathode, colons, buf);
    push(buf);
}

void hv5530_blank(void) {
    uint8_t none[NIXIE_TUBE_COUNT];
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++) none[t] = NIXIE_BLANK;
    hv5530_show(none, false);
}

void hv5530_set_brightness(uint8_t level) {
    if (level == 0 || level == 255) {
        pinMode(g_bl, OUTPUT);                  // takes the pin back from PWM
        digitalWrite(g_bl, level ? HIGH : LOW);
    } else {
        analogWrite(g_bl, level);
    }
}
