#pragma once

// ---------------------------------------------------------------------------
// Default user settings. For now, edit here, then rebuild and upload. A menu on
// the clock is planned (notes/prompts/14).
// Serial commands override most of these until the next reset.
// ---------------------------------------------------------------------------

// When timecode stops: false = hold the last frame at once,
// true = keep counting first.
#define FREEWHEEL_ON_LOSS       false

// How long to keep counting, if enabled above.
#define FREEWHEEL_SECONDS       1UL

// How long the last time stays on the tubes before cathode poisoning prevention
// starts. 30 to 3600.
#define IDLE_SECONDS            300UL

// Every cathode should get at least this share of its tube's lit time.
// 0 to 5. The default is a guess, not from tube data.
#define CATHODE_TARGET_PERCENT  2

// How long each cathode stays lit during prevention, before picking again.
#define PREVENT_STEP_MS         500UL

// When prevention has caught up: true = sleep (tubes, 170 V supply and LEDs
// off), false = keep cycling the least-used cathodes.
#define SLEEP_WHEN_DONE         true

// How often to save cathode lit times to flash while the tubes are on. They
// are also saved on sleep and on power loss.
#define SAVE_MINUTES            30UL

// Tube brightness, 0 to 255 (PWM on the driver blanking pin).
#define TUBE_BRIGHTNESS         255

// ---------------------------------------------------------------------------
// Status colours: red, green, blue, white, each 0-255.
// ---------------------------------------------------------------------------
#define COLOUR_LOCKED           80, 30,  0, 20     // amber
#define COLOUR_FREEWHEEL         0, 20, 80,  0     // blue
#define COLOUR_HOLD             60,  0,  0,  0     // red
#define COLOUR_NO_SIGNAL        30,  0,  0,  0     // dim red
#define COLOUR_SHUTTLE           0, 60, 40,  0     // teal
