#include <Arduino.h>
#include "hardware.h"
#include "smpte_ltc.h"
#include "hv5530.h"
#include "nixie_lighting.h"

// ltc_init() attaches the interrupt internally.
// ltc_isr_edge() is the handler; it is referenced only inside smpte_ltc.cpp.

static bool     signal_was_valid = false;
static uint32_t last_poison_ms   = 0;

static void colons_on(void) {
    hv5530_set_colon(0, true);
    hv5530_set_colon(1, true);
    hv5530_set_colon(2, true);
    hv5530_latch();
}

static void colons_off(void) {
    hv5530_set_colon(0, false);
    hv5530_set_colon(1, false);
    hv5530_set_colon(2, false);
    hv5530_latch();
}

static void lighting_active(void) {
    lighting_set_all_tubes(80, 30, 0, 20);   // warm amber matching Nixie glow
    for (uint8_t i = 0; i < NEOPIXEL_COLONS_COUNT; i++)
        lighting_set_colon(i, 80, 30, 0, 20);
    lighting_show();
}

static void lighting_lost(void) {
    lighting_set_all_tubes(30, 0, 0, 0);
    for (uint8_t i = 0; i < NEOPIXEL_COLONS_COUNT; i++)
        lighting_set_colon(i, 30, 0, 0, 0);
    lighting_show();
}

void setup(void) {
    Serial.begin(115200);
    Serial.println("Nixie Timecode Clock - boot");

    hv5530_init(NIXIE_SPI_CS_PIN);

    lighting_init(NEOPIXEL_TUBES_PIN,  NEOPIXEL_TUBES_COUNT,
                  NEOPIXEL_COLONS_PIN, NEOPIXEL_COLONS_COUNT);

    ltc_init(LTC_INPUT_PIN, LTC_SIGNAL_TIMEOUT_MS);

    Serial.println("Ready");
}

void loop(void) {
    LTCFrame frame;
    bool got_frame = ltc_get_frame(&frame);
    bool signal_ok = ltc_signal_valid();

    if (got_frame) {
        hv5530_show(frame.hours   / 10, frame.hours   % 10,
                    frame.minutes / 10, frame.minutes % 10,
                    frame.seconds / 10, frame.seconds % 10,
                    frame.frames  / 10, frame.frames  % 10);

        if (!signal_was_valid) {
            colons_on();
            lighting_active();
            signal_was_valid = true;
            Serial.println("LTC signal acquired");
        }

        static uint8_t prev_sec = 0xFF;
        if (frame.seconds != prev_sec) {
            prev_sec = frame.seconds;
            const char *fps_str;
            switch (frame.fps) {
                case LTC_FPS_24:     fps_str = "24fps";     break;
                case LTC_FPS_25:     fps_str = "25fps";     break;
                case LTC_FPS_30_NDF: fps_str = "30fps NDF"; break;
                case LTC_FPS_30_DF:  fps_str = "30fps DF";  break;
                default:             fps_str = "?fps";      break;
            }
            char buf[24];
            snprintf(buf, sizeof(buf), "%s %02d:%02d:%02d:%02d",
                     fps_str, frame.hours, frame.minutes, frame.seconds, frame.frames);
            Serial.println(buf);
        }
    }

    if (!signal_ok && signal_was_valid) {
        hv5530_blank();
        colons_off();
        lighting_lost();
        signal_was_valid = false;
        last_poison_ms   = millis();
        Serial.println("LTC signal lost");
    }

    // Anti-cathode-poisoning cycle every 30s while signal is absent
    if (!signal_ok && (uint32_t)(millis() - last_poison_ms) >= 30000UL) {
        last_poison_ms = millis();
        hv5530_poison_cycle(2000);
    }
}
