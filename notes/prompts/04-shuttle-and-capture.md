# Task: scrubbing (both directions, any speed) and raw capture

## Do
- Read forward and reverse. In reverse the sync word reads `0x3FFD` and the bits arrive in the opposite order.
- Replace the fixed pulse-length limits with tracking that follows speed per bit. Target 0.1x to 4x; report what is actually reached.
- Expose direction and speed as a percentage of normal.
- Add the Shuttle state: show each valid frame as read, no prediction, hold on stop.
- If too fast to decode, keep reporting the last known direction.
- Add a USB serial mode that streams raw edge intervals and decoded frames without disturbing decoding, plus a PC script that replays a capture through the tests.

## Done when
- Tests cover reverse, speed ramps, direction changes mid-frame and stop-start, with no wrong values accepted.
