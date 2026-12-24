# Task: on-clock settings menu

The owner's requirement (2026-12-23): every setting a user may change is editable from a menu on the clock, with no rebuild or upload.

The menu is shown on the screen (decided), so task 07 must get the screen working first.

## Controls (2026-12-23)

An endless rotary encoder with a push switch must be able to do everything on its own. A separate Menu/Back button is optional; the owner will decide at enclosure layout.

| Knob | Action |
|---|---|
| Turn | Move through the list, or change a value |
| Press | Open the menu from the clock, open a submenu, or confirm a value |
| Hold 1 s | Go up one level, or cancel a change |
| Hold 3 s | Return to the clock |

Every submenu also has a "Back" item. If the button is fitted: short press does what a 1 s hold does, and a 1 s hold returns to the clock.

Menus nest to any depth the settings need. Lists wrap around; number values stop at their limits.

## Do
- Keep all user settings in one struct, with defaults from `include/settings.h`. A new setting gets a default there and a menu entry.
- Cover what is in `settings.h` now (loss behaviour, freewheel time, hold time, prevention interval and run length, status colours), plus whatever tasks 05, 06 and 08 have added (idle time, after-prevention behaviour, sleep mode, usage target and reset, brightness, effect on/off switches, generator rate and start time).
- Give each value a sensible range and step, so the menu cannot set something unsafe. Lighting brightness stays within the caps from task 06.
- Save to non-volatile memory when the user confirms, with a version number and checksum. Offer "restore defaults".
- Serial commands change the same struct.
- Put the menu logic in a library with no Arduino dependency. Never block `loop()`; decoding continues while the menu is open.
- Put control pins in `include/hardware.h`.

## Done when
- Tests cover navigation, range limits, save and load, and corrupted or old saved data. The build passes.
