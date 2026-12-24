# Task: harden the LTC decoder and make it testable

**Done 2026-12-23.**

The sync word, sliding window and realignment bugs are already fixed. None of it has run on hardware.

## Do
- Grow the edge buffer from 16 to 256 entries. Count overflows and reset the decoder after one.
- Reject frames with invalid digits or out-of-range hours, minutes, seconds or frames.
- Separate the decode logic from Arduino calls so it can be fed edge intervals in a test.
- Fix the downward bias of the integer running average for the pulse length (260 us settles near 257).
- Write tests: 24, 25, 30 and 30 drop-frame, mid-stream start, jitter, glitches, dropouts, plus and minus 5% speed. Check decoded values, not only frame counts.

## Done when
- Tests pass with no wrong values accepted, and the build passes.
