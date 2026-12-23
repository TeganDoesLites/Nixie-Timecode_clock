# Task: hold timer and tube saver

See `FIRMWARE_PLAN.md` chunk 12 for animation ideas and the cathode usage table.

## Do
- After the user-set hold time (for example 30 s, 1, 5 or 10 minutes), start the tube saver.
- Exercise the least-used cathodes most, including the two comma cathodes on each tube.
- Non-blocking, driven by `millis()`.
- Returning timecode ends it at once. The flywheel decides what to show next.
- Call it cathode poisoning prevention in code and docs.

## Done when
- Tests show every cathode gets exercised over time, decoding continues during the saver, and the build passes.
