# Task: flywheel and frame lock

**Done 2026-12-23.**

Implement the state table and "Stop, hold and tube saver" rules in `notes/ltc-design.md`, in a new library with no Arduino dependency in its logic.

## Requirements
- States: No signal, Locking, Locked, Freewheel, Hold. Leave room for Shuttle (task 04).
- Digits appear after 3 frames in sequence (about 0.15 s). Do not wait for the frame rate.
- Frame rate comes from the highest frame number before rollover (up to about 1 s). Use pulse timing as the provisional guess, and accept a rollover to 0 after frame 23 or 24 while unconfirmed.
- Drop-frame comes from its flag bit, with correct number skipping. Separate 23.976/24 and 29.97/30 by timing over about a second.
- Add one frame while running to make up decode delay. In Hold, show the last received frame without it.
- One bad frame is ignored. Three agreeing new frames are a jump.
- Silence is detected within about two bit times.
- Setting "on signal loss": Stop, or Freewheel then return to the last received frame.
- After Hold, show what is being received now. Never resume from the held time.
- Settings (loss behaviour, freewheel time, hold time) live in one struct. No UI yet; serial commands are enough.

## Done when
- Tests cover every transition, rollovers at each rate including drop-frame minutes, and midnight. The build passes.
