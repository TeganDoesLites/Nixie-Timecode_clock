#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "hardware.h"
#include "smpte_ltc.h"
#include "flywheel.h"
#include "hv5530.h"
#include "nixie_lighting.h"

#define POISON_INTERVAL_MS  30000UL

static Flywheel fly;
static bool     raw_mode = false;

// ---------------------------------------------------------------------------
// Outputs
// ---------------------------------------------------------------------------
static void set_colons(bool on) {
    for (uint8_t i = 0; i < NIXIE_COLON_COUNT; i++) hv5530_set_colon(i, on);
}

static void set_lighting(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    lighting_set_all_tubes(r, g, b, w);
    for (uint8_t i = 0; i < NEOPIXEL_COLONS_COUNT; i++) lighting_set_colon(i, r, g, b, w);
    lighting_show();
}

// Amber = locked, blue = freewheel, red = lost. Only written on a change,
// because an LED update blocks interrupts and can cost an LTC frame.
static void update_lighting(FlyState state) {
    static FlyState lit = FLY_LOCKING;          // never a lit state
    if (state == lit || state == FLY_LOCKING) return;
    lit = state;
    switch (state) {
        case FLY_LOCKED:    set_lighting(80, 30, 0, 20); break;
        case FLY_FREEWHEEL: set_lighting(0, 20, 80, 0);  break;
        case FLY_HOLD:      set_lighting(60, 0, 0, 0);   break;
        default:            set_lighting(30, 0, 0, 0);   break;
    }
}

static void update_tubes(void) {
    static bool     shown = false;
    static Timecode last;
    Timecode tc;

    if (!fly.display(&tc)) {
        if (shown) {
            set_colons(false);
            hv5530_blank();
            shown = false;
        }
        return;
    }
    if (shown && memcmp(&tc, &last, sizeof(tc)) == 0) return;

    set_colons(true);
    hv5530_show(tc.h / 10, tc.h % 10, tc.m / 10, tc.m % 10,
                tc.s / 10, tc.s % 10, tc.f / 10, tc.f % 10);
    last  = tc;
    shown = true;
}

// ---------------------------------------------------------------------------
// Serial: status and settings
// ---------------------------------------------------------------------------
static const char *state_name(FlyState s) {
    switch (s) {
        case FLY_LOCKING:   return "LOCKING";
        case FLY_LOCKED:    return "LOCKED";
        case FLY_FREEWHEEL: return "FREEWHEEL";
        case FLY_HOLD:      return "HOLD";
        default:            return "NO SIGNAL";
    }
}

static void print_status(void) {
    static FlyState prev_state = FLY_NO_SIGNAL;
    static uint8_t  prev_sec   = 0xFF;
    Timecode tc;
    bool have = fly.display(&tc);
    FlyState state = fly.state();

    if (state == prev_state && (!have || tc.s == prev_sec)) return;
    prev_state = state;
    prev_sec   = have ? tc.s : 0xFF;

    char buf[64];
    if (!have) {
        snprintf(buf, sizeof(buf), "%s", state_name(state));
    } else {
        const char *rate = fly.fps() == 25 ? "25"
                         : fly.fps() == 24 ? (fly.pulledDown() ? "23.976" : "24")
                         : (fly.pulledDown() ? "29.97" : "30");
        snprintf(buf, sizeof(buf), "%s %02d:%02d:%02d:%02d  %s%s%s", state_name(state),
                 tc.h, tc.m, tc.s, tc.f, rate, fly.dropFrame() ? " DF" : "",
                 fly.fpsConfirmed() ? "" : " (unconfirmed)");
    }
    Serial.println(buf);
}

static void print_raw(const LTCFrame &f) {
    if (!raw_mode) return;
    char buf[32];
    snprintf(buf, sizeof(buf), "raw %02d:%02d:%02d:%02d",
             f.hours, f.minutes, f.seconds, f.frames);
    Serial.println(buf);
}

// Commands: "loss stop", "loss free", "free <seconds|forever>",
// "hold <seconds>", "raw" (toggle).
static void run_command(const char *cmd) {
    if (strcmp(cmd, "loss stop") == 0)        fly.settings.freewheel_on_loss = false;
    else if (strcmp(cmd, "loss free") == 0)   fly.settings.freewheel_on_loss = true;
    else if (strcmp(cmd, "free forever") == 0) fly.settings.freewheel_ms = FLY_FOREVER;
    else if (strncmp(cmd, "free ", 5) == 0)   fly.settings.freewheel_ms = strtoul(cmd + 5, 0, 10) * 1000UL;
    else if (strncmp(cmd, "hold ", 5) == 0)   fly.settings.hold_ms = strtoul(cmd + 5, 0, 10) * 1000UL;
    else if (strcmp(cmd, "raw") == 0)         raw_mode = !raw_mode;
    else { Serial.println("unknown command"); return; }
    Serial.println("ok");
}

static void poll_serial(void) {
    static char    line[24];
    static uint8_t len = 0;
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            line[len] = '\0';
            if (len) run_command(line);
            len = 0;
        } else if (len < sizeof(line) - 1) {
            line[len++] = c;
        }
    }
}

// ---------------------------------------------------------------------------
void setup(void) {
    Serial.begin(115200);
    Serial.println("Nixie Timecode Clock - boot");

    hv5530_init(NIXIE_SPI_CS_PIN);
    lighting_init(NEOPIXEL_TUBES_PIN,  NEOPIXEL_TUBES_COUNT,
                  NEOPIXEL_COLONS_PIN, NEOPIXEL_COLONS_COUNT);
    ltc_init(LTC_INPUT_PIN);

    Serial.println("Ready");
}

void loop(void) {
    static bool     was_silent     = true;
    static uint32_t last_poison_ms = 0;
    LTCFrame frame;

    bool silent = ltc_silent();                 // sample before draining
    while (ltc_get_frame(&frame)) {
        fly.onFrame(frame, micros(), millis());
        print_raw(frame);
    }
    if (silent && !was_silent && ltc_flush(&frame)) {
        fly.onFrame(frame, micros(), millis());
        print_raw(frame);
    }
    was_silent = silent;
    fly.tick(silent, micros(), millis());

    update_tubes();
    update_lighting(fly.state());
    print_status();
    poll_serial();

    // Anti cathode poisoning while there is nothing to show. Still blocking:
    // see notes/prompts/01 and 05.
    if (fly.state() != FLY_NO_SIGNAL || !silent) {
        last_poison_ms = millis();
    } else if ((uint32_t)(millis() - last_poison_ms) >= POISON_INTERVAL_MS) {
        last_poison_ms = millis();
        hv5530_poison_cycle(2000);
    }
}
