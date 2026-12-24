#include <Arduino.h>
#include <string.h>
#include "hardware.h"
#include "settings.h"
#include "smpte_ltc.h"
#include "flywheel.h"
#include "hv5530.h"
#include "nixie_lighting.h"
#include "tube_care.h"
#include "parse_uint.h"
#include "nvm_flash.h"
#include "power_guard.h"

#define IDLE_MIN_SECONDS    30UL
#define IDLE_MAX_SECONDS    3600UL
#define TARGET_MAX_PERCENT  5

static_assert(IDLE_SECONDS >= IDLE_MIN_SECONDS && IDLE_SECONDS <= IDLE_MAX_SECONDS,
              "IDLE_SECONDS out of range");
static_assert(CATHODE_TARGET_PERCENT <= TARGET_MAX_PERCENT,
              "CATHODE_TARGET_PERCENT out of range");

static Flywheel  fly;
static TubeUsage usage;       // kept in RAM only: lost at power off
static TubeCare  care;
static bool      raw_mode = false;
static NvmFlash  flash;
static UsageStore store(flash);
static PowerGuard power;
static int       lit = -1;    // what the LEDs are showing

// ---------------------------------------------------------------------------
// Outputs
// ---------------------------------------------------------------------------
static uint8_t shown[NIXIE_TUBE_COUNT];   // what the drivers hold
static bool    shown_colons = false;
static bool    supply_on    = false;

static void show_tubes(const uint8_t *cathode, bool colons) {
    if (colons == shown_colons && memcmp(cathode, shown, sizeof(shown)) == 0) return;
    memcpy(shown, cathode, sizeof(shown));
    shown_colons = colons;
    hv5530_show(shown, colons);
}

// The drivers are blanked before the supply goes off.
static void set_supply(bool on) {
    if (on == supply_on) return;
    if (!on) {
        uint8_t none[NIXIE_TUBE_COUNT];
        memset(none, NIXIE_BLANK, sizeof(none));
        show_tubes(none, false);
    }
    digitalWrite(PSU_ENABLE_PIN, on ? PSU_ON_LEVEL : !PSU_ON_LEVEL);
    supply_on = on;
}

static void set_lighting(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    lighting_set_all_tubes(r, g, b, w);
    for (uint8_t i = 0; i < NEOPIXEL_COLONS_COUNT; i++) lighting_set_colon(i, r, g, b, w);
    lighting_show();
}

// Status colours are in settings.h. Only written on a change, because an LED
// update blocks interrupts and can cost an LTC frame.
static void update_lighting(FlyState state, bool asleep) {
    if (!asleep && state == FLY_LOCKING) return;
    int want = asleep ? -2 : (int)state;
    if (want == lit) return;
    lit = want;
    if (asleep) { set_lighting(0, 0, 0, 0); return; }
    switch (state) {
        case FLY_LOCKED:    set_lighting(COLOUR_LOCKED);    break;
        case FLY_FREEWHEEL: set_lighting(COLOUR_FREEWHEEL); break;
        case FLY_HOLD:      set_lighting(COLOUR_HOLD);      break;
        case FLY_SHUTTLE:   set_lighting(COLOUR_SHUTTLE);   break;
        default:            set_lighting(COLOUR_NO_SIGNAL); break;
    }
}

static void update_tubes(CareMode mode, const Timecode &tc) {
    uint8_t cathode[NIXIE_TUBE_COUNT];
    bool colons = false;

    if (mode == CARE_CLOCK) {
        const uint8_t parts[4] = { tc.h, tc.m, tc.s, tc.f };
        for (uint8_t i = 0; i < 4; i++) {
            cathode[2 * i]     = parts[i] / 10;
            cathode[2 * i + 1] = parts[i] % 10;
        }
        colons = true;
    } else if (mode == CARE_PREVENT || mode == CARE_CYCLE) {
        memcpy(cathode, care.cathodes(), sizeof(cathode));
    } else {
        memset(cathode, NIXIE_BLANK, sizeof(cathode));
    }
    show_tubes(cathode, colons);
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
        case FLY_SHUTTLE:   return "SHUTTLE";
        default:            return "NO SIGNAL";
    }
}

static const char *mode_name(CareMode m) {
    switch (m) {
        case CARE_CLOCK:   return "clock";
        case CARE_WAIT:    return "waiting";
        case CARE_PREVENT: return "poisoning prevention";
        case CARE_CYCLE:   return "cycling";
        default:           return "sleep";
    }
}

// One line when the state, the mode or the displayed second changes.
static void print_status(CareMode mode) {
    static FlyState prev_state = FLY_NO_SIGNAL;
    static CareMode prev_mode  = CARE_WAIT;
    static uint8_t  prev_sec   = 0xFF;
    static uint32_t prev_ms    = 0;
    Timecode tc;
    bool have = fly.display(&tc);
    FlyState state = fly.state();

    if (state == prev_state && mode == prev_mode && (!have || tc.s == prev_sec)) return;
    // Scrubbing changes the second constantly: limit the chatter.
    if (state == FLY_SHUTTLE && state == prev_state && millis() - prev_ms < 200) return;
    prev_ms    = millis();
    prev_state = state;
    prev_mode  = mode;
    prev_sec   = have ? tc.s : 0xFF;

    char buf[96];
    if (!have) {
        snprintf(buf, sizeof(buf), "%s (%s)", state_name(state), mode_name(mode));
    } else {
        const char *rate = fly.fps() == 25 ? "25"
                         : fly.fps() == 24 ? (fly.pulledDown() ? "23.976" : "24")
                         : (fly.pulledDown() ? "29.97" : "30");
        snprintf(buf, sizeof(buf), "%s %02d:%02d:%02d:%02d  %s%s%s", state_name(state),
                 tc.h, tc.m, tc.s, tc.f, rate, fly.dropFrame() ? " DF" : "",
                 fly.fpsConfirmed() ? "" : " (unconfirmed)");
    }
    Serial.print(buf);
    if (state == FLY_SHUTTLE) {
        snprintf(buf, sizeof(buf), "  %s %u%%", fly.reverse() ? "REV" : "FWD",
                 (unsigned)fly.speedPercent());
        Serial.print(buf);
    }
    if (ltc_overflow_count()) {
        Serial.print("  overflows=");
        Serial.print(ltc_overflow_count());
    }
    Serial.println();
}

static void print_raw(const LTCFrame &f) {
    if (!raw_mode) return;
    char buf[48];
    snprintf(buf, sizeof(buf), "raw %02d:%02d:%02d:%02d %s",
             f.hours, f.minutes, f.seconds, f.frames, f.reverse ? "rev" : "fwd");
    Serial.println(buf);
}

// Raw capture: edge intervals in microseconds, 16 to a line, for tools/replay.py.
static void print_edge(uint32_t us) {
    static uint8_t n = 0;
    Serial.print(n == 0 ? "e " : " ");
    Serial.print(us);
    if (++n == 16) {
        n = 0;
        Serial.println();
    }
}

// Lit seconds per cathode, one line per tube.
static void print_usage(void) {
    for (uint8_t t = 0; t < NIXIE_TUBE_COUNT; t++) {
        Serial.print("tube ");
        Serial.print(t);
        for (uint8_t c = 0; c < NIXIE_CATHODES_PER_TUBE; c++) {
            Serial.print(' ');
            Serial.print((uint32_t)(usage.litMs(t, c) / 1000u));
        }
        Serial.println();
    }
}

static void set_idle(uint32_t seconds) {
    fly.settings.hold_ms  = seconds * 1000UL;
    care.settings.wait_ms = seconds * 1000UL;
}

// Commands: "loss stop", "loss free", "free <seconds|forever>",
// "idle <seconds>", "target <percent>", "done sleep", "done cycle",
// "brightness <0-255>", "usage", "usage reset", "raw" (toggle).
static bool run_command(const char *cmd) {
    uint32_t n;
    if (strcmp(cmd, "loss stop") == 0)          fly.settings.freewheel_on_loss = false;
    else if (strcmp(cmd, "loss free") == 0)     fly.settings.freewheel_on_loss = true;
    else if (strcmp(cmd, "free forever") == 0)  fly.settings.freewheel_ms = FLY_FOREVER;
    else if (strncmp(cmd, "free ", 5) == 0) {
        if (!parse_uint(cmd + 5, 86400, &n)) return false;
        fly.settings.freewheel_ms = n * 1000UL;
    } else if (strncmp(cmd, "idle ", 5) == 0) {
        if (!parse_uint(cmd + 5, IDLE_MAX_SECONDS, &n) || n < IDLE_MIN_SECONDS) return false;
        set_idle(n);
    } else if (strncmp(cmd, "target ", 7) == 0) {
        if (!parse_uint(cmd + 7, TARGET_MAX_PERCENT, &n)) return false;
        care.settings.target_percent = (uint8_t)n;
    } else if (strncmp(cmd, "brightness ", 11) == 0) {
        if (!parse_uint(cmd + 11, 255, &n)) return false;
        hv5530_set_brightness((uint8_t)n);
    }
    else if (strcmp(cmd, "done sleep") == 0)    care.settings.sleep_when_done = true;
    else if (strcmp(cmd, "done cycle") == 0)    care.settings.sleep_when_done = false;
    else if (strcmp(cmd, "usage") == 0)         print_usage();
    else if (strcmp(cmd, "usage reset") == 0)   usage.reset();
    else if (strcmp(cmd, "raw") == 0) {
        raw_mode = !raw_mode;
        ltc_set_tap(raw_mode ? print_edge : 0);
    }
    else return false;
    return true;
}

static void poll_serial(void) {
    static char    line[24];
    static uint8_t len = 0;
    static bool    too_long = false;
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            line[len] = '\0';
            if (too_long)  Serial.println("line too long");
            else if (len)  Serial.println(run_command(line) ? "ok" : "unknown command or value");
            len = 0;
            too_long = false;
        } else if (len < sizeof(line) - 1) {
            line[len++] = c;
        } else {
            too_long = true;
        }
    }
}

// ---------------------------------------------------------------------------
// Watchdog: a hang resets the board, which turns the 170 V supply off.
// ---------------------------------------------------------------------------
static void watchdog_start(void) {
    WDT->CONFIG.bit.PER = WDT_CONFIG_PER_CYC2048_Val;       // about 2 s
    WDT->CTRLA.bit.ENABLE = 1;
    while (WDT->SYNCBUSY.reg) {}
}

static void watchdog_feed(void) {
    if (!WDT->SYNCBUSY.bit.CLEAR) WDT->CLEAR.reg = WDT_CLEAR_CLEAR_KEY;
}

// ---------------------------------------------------------------------------
// Saving and power loss
// ---------------------------------------------------------------------------
// Every SAVE_MINUTES while the tubes are on, and once when they go to sleep.
static void save_periodically(uint32_t now, bool asleep) {
    static uint32_t saved_ms = 0;
    static bool     was_asleep = false;
    bool slept = asleep && !was_asleep;
    was_asleep = asleep;
    if (!slept && (asleep || now - saved_ms < SAVE_MINUTES * 60000UL)) return;
    saved_ms = now;
    store.save(usage);
}

// True while running on the backup battery. Tubes and LEDs go off, the lit
// times are saved and the battery is released, which turns the board off
// unless USB is also connected.
static bool power_lost(void) {
#if POWER_SENSE_FITTED
    static PowerState previous = POWER_UNSEEN;
    uint32_t pin_mv = (uint32_t)analogRead(POWER_SENSE_PIN) * 3300u / 1023u;
    uint32_t vin_mv = pin_mv * (POWER_SENSE_TOP_OHMS + POWER_SENSE_BOTTOM_OHMS) /
                      POWER_SENSE_BOTTOM_OHMS;
    PowerState state = power.update(vin_mv);
    if (state != previous) {
        previous = state;
        if (state == POWER_GOOD) {
            digitalWrite(BATT_HOLD_PIN, HIGH);
            lit = -1;                           // redraw the LEDs
        } else if (state == POWER_LOST) {
            set_supply(false);
            set_lighting(0, 0, 0, 0);
            store.save(usage);
            while (flash.busy()) {}
            Serial.println("power lost: usage saved");
            digitalWrite(BATT_HOLD_PIN, LOW);
        }
    }
    return state == POWER_LOST;
#else
    return false;
#endif
}

// ---------------------------------------------------------------------------
void setup(void) {
    // High voltage off before anything else.
    pinMode(PSU_ENABLE_PIN, OUTPUT);
    digitalWrite(PSU_ENABLE_PIN, !PSU_ON_LEVEL);

    pinMode(BATT_HOLD_PIN, OUTPUT);
    digitalWrite(BATT_HOLD_PIN, LOW);

    Serial.begin(115200);
    Serial.println("Nixie Timecode Clock - boot");

    memset(shown, NIXIE_BLANK, sizeof(shown));
    hv5530_init(NIXIE_SPI_CS_PIN, NIXIE_BLANK_PIN);
    hv5530_set_brightness(TUBE_BRIGHTNESS);
    lighting_init(NEOPIXEL_TUBES_PIN,  NEOPIXEL_TUBES_COUNT,
                  NEOPIXEL_COLONS_PIN, NEOPIXEL_COLONS_COUNT);
    ltc_init(LTC_INPUT_PIN);

    fly.settings.freewheel_on_loss = FREEWHEEL_ON_LOSS;
    fly.settings.freewheel_ms      = FREEWHEEL_SECONDS * 1000UL;
    care.settings.step_ms          = PREVENT_STEP_MS;
    care.settings.target_percent   = CATHODE_TARGET_PERCENT;
    care.settings.sleep_when_done  = SLEEP_WHEN_DONE;
    set_idle(IDLE_SECONDS);

    Serial.println(store.load(usage) ? "tube usage restored" : "no saved tube usage");
    if (RSTC->RCAUSE.reg & RSTC_RCAUSE_WDT) Serial.println("restarted by the watchdog");
    watchdog_start();
    Serial.println("Ready");
}

void loop(void) {
    static bool     was_silent = true;
    static uint32_t counted_ms = 0;
    LTCFrame frame;

    watchdog_feed();
    if (power_lost()) {
        counted_ms = millis();
        poll_serial();
        return;
    }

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

    uint32_t now = millis();
    if (supply_on) usage.add(shown, now - counted_ms);
    counted_ms = now;

    Timecode tc = Timecode();
    bool have = fly.display(&tc);
    CareMode mode = care.update(have, now, usage);

    set_supply(mode != CARE_SLEEP);
    if (supply_on) update_tubes(mode, tc);
    update_lighting(fly.state(), mode == CARE_SLEEP);
    save_periodically(now, mode == CARE_SLEEP);
    print_status(mode);
    poll_serial();
}
