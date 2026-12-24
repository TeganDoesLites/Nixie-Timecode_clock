# Task: fix bugs found in the code review

**Done 2026-12-23.** A long pause now leads to prevention and sleep.

Found on 2026-12-23. Items 1 to 3 were reproduced or confirmed on the PC. None has been seen on hardware.

**Ask the owner first:** for item 3, what should the tubes show when a paused source keeps sending the same frame for longer than the hold time?

## Do
1. **C++17 is not in effect.** The compile line has `-std=gnu++17` followed by the framework's `-std=gnu++11`, and the last one wins. Add `build_unflags = -std=gnu++11` to the board environment and confirm with `pio run -v`, or drop the flag if C++11 is enough.
2. **A dropout can confirm the wrong frame rate.** With freewheel on loss, a 30 fps source that drops out after frame 24 and returns at frame 0 of the next second is reported as confirmed 25 fps (`accept()` in `flywheel.cpp` compares with `last_rx_`, which is stale after a gap). It corrects itself when a frame 25 or higher arrives. Only treat a rollover as proof when the two frames were received back to back. Add a test.
3. **A long pause ends with blank tubes.** Repeated frames do not restart the hold timer. After `hold_ms` the state goes to No signal, then Locking, and stays there while the source keeps sending. The anti-poisoning cycle does not run either, because the input is not silent. This may be what is wanted for cathode protection; task 05 (tube saver) touches the same path. Add a test for whichever behaviour is chosen.
4. **Serial commands accept bad input.** `free abc` sets 0 and prints `ok`, large or negative numbers overflow the conversion to milliseconds, and a line longer than 23 characters is cut short and still run. Reject all three.

## Done when
- The build and PC tests pass, with new tests for items 2 and 3.
