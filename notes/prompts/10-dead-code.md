# Task: remove dead code

**Done 2026-12-23**, except `.vscode/settings.json`, which needs the owner's answer.

Found in a review on 2026-12-23. Search `src`, `lib`, `include` and `test` again before deleting; other tasks may have started using something.

## Do
- `lib/HV5530`: `hv5530_latch()` is never called. `main.cpp` calls `set_colons(false)` just before `hv5530_blank()`, which already clears the colons. Remove the redundant call. Keep `latch` only if a caller needs colons pushed without digits, otherwise remove it and fix the comment on `hv5530_set_colon()`.
- `lib/SMPTE_LTC`: `ltc_isr_edge()` is only used inside `smpte_ltc.cpp`. Make it `static` and drop it from the header.
- `lib/SMPTE_LTC`: `ltc_overflow_count()` is never called. The diagnostics notes want error counts, so prefer printing it in the serial status over removing it.
- `lib/NixieLighting`: `lighting_set_tube()` and `lighting_off()` are never called. Task 06 rewrites this library, so skip these if 06 is next.
- `platformio.ini`: nothing includes Adafruit BusIO. Remove it from `lib_deps`.
- `platformio.ini`: nothing in our code reads `ARDUINO_SAMD_GRAND_CENTRAL_M4`, and the board definition already defines `ARDUINO_GRAND_CENTRAL_M4`. Check the libraries too, then remove the flag.
- `include/README`, `lib/README`, `test/README`: unedited PlatformIO boilerplate. Delete them.
- `test/PSU_TEST.cpp`: a one-off bench check (owner, 2026-12-23) that a pin could drive the control input of the 170 V DC tube supply. It holds pin 5 high and is not built (`test_dir` is `test/host`). Delete it: the supply now has `PSU_ENABLE_PIN` in `hardware.h`, and task 01 drives it.
- `.vscode/settings.json` is tracked and holds CircuitPython and Python paths from this PC. Ask before removing them.

## Leave alone
The unused constants in `include/hardware.h` (`HV5530_*`, `NIXIE_TUBE_COUNT`, `NIXIE_CATHODES_PER_TUBE`, `NIXIE_TOTAL_CATHODES`, `TUBE_*`, `COLON_*`). `hv5530.cpp` duplicates them, and task 01 makes it use them.

## Done when
- The build and PC tests pass.
