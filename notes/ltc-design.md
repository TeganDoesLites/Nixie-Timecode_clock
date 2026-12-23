# LTC design

**Goal:** read and display LTC audio from any source (not necessarily a CDJ; Pioneer CDJs are not believed to output LTC themselves), clean it up and pass it on, and cope with bad data.

## Signal path

```
LTC in -> protect + active balanced receiver -> comparator with hysteresis -+-> MCU (decode, display)
                                                                            |
                                                                            +-> filter -> level trim -> line driver -> LTC out
                                      MCU generated LTC --------------------+   (selectable source)
```

## Pass-through (decided: analog reshaping)

- Restores level and edges with only microseconds of delay, and works even if the firmware crashes. Bad data passes through unchanged.
- Filter the output to rounded edges (about 40 us rise time; from memory, verify against SMPTE ST 12-1).
- Proposed: a relay that connects input to output when unpowered.
- Use an active balanced receiver on the input. Transformers lose the low frequencies present at slow scrub speeds. An output isolation transformer is an option.
- Keep the audio section away from the Nixie high-voltage supply.

## Generator (decided)

The clock can also generate its own LTC. At 30 fps that is at most 4,800 transitions per second, easy for a hardware timer (not yet tested on the board). Reserve a timer-capable output pin and a GPIO to select the source.

### Reference lock, in order of preference

| Reference | Fixes | Extra hardware |
|---|---|---|
| Video sync (black burst or tri-level) | Frame-exact lock to the video system | 75 ohm input and a sync separator such as LMH1981 |
| Incoming LTC | Follows the source, carries on at that rate if it drops | None |
| GPS pulse per second | Long-term drift and time of day, but not video frame alignment | GPS module and antenna |
| DS3231 (32 kHz output) | About 0.17 s/day drift at 2 ppm | Already planned |

For comparison, a 20 ppm crystal drifts about 1.7 s/day. At 29.97 drop-frame the count still slips from wall-clock time by about 86 ms/day, so re-set daily.

## Frame rates (must support PAL and all standard rates)

23.976, 24, 25 (PAL), 29.97 non-drop, 29.97 drop, 30.

- Measure timing over about a second to separate pairs that differ by 0.1%. This works on a steady source.
- Use the highest frame number seen to tell 24, 25 and 30 apart, and the drop-frame bit for drop-frame.
- 50 and 60 fps video normally carries 25 or 30 fps LTC.
- The generator needs a rate setting.

## Flywheel and frame lock (decided)

| State | Display | Moves on when |
|---|---|---|
| No signal | Blank or wall clock | Valid frames appear |
| Locking | Holds | 3 frames arrive in sequence |
| Locked | Internal count, checked every frame | A frame disagrees or goes missing |
| Freewheel | Keeps counting at the last measured rate | Signal matches again, or a time limit expires |
| Shuttle (reverse or off-speed) | Each valid frame as read, no prediction; holds on stop | Normal forward speed returns |

- A single garbled frame is ignored.
- A real jump or loop shows as 3 new frames that agree; snap to them (about 0.1 s).
- Freewheel time is a setting: off, 1 s, 10 s, continuous.
- The counter must handle drop-frame skipping.
- Raw mode over USB serial shows every frame as received.

## Stop, hold and tube saver

- Detect silence within about two bit times (under 1 ms at normal speed). Silence alone cannot tell a stop from a dropout.
- Setting "on signal loss": **Stop** (hold the last received frame at once) or **Freewheel** (keep counting for the chosen time, then return to the last received frame and hold it).
- A source that repeats the same frame is paused: hold it.
- While running, the display adds one frame to make up decode delay. When held, show the last received frame without it.
- Hold time is set by the user (for example 30 s, 1, 5 or 10 minutes), then the tube saver runs to prevent cathode poisoning.
- Returning timecode ends the hold or saver. The clock shows whatever is being received now and never resumes from the held time. It takes 3 frames in sequence (about 0.1 s) first, to keep bad data off the tubes.

## Scrubbing

- Direction: the sync word reads differently in reverse (`0x3FFD` instead of `0xBFFC`).
- Speed: track the time of every bit and report it as a percentage of normal. The fixed pulse limits in the decoder must go.
- Target to test, not a promise: 0.1x to 4x.
- Depends on the source. Some mute LTC while scrubbing or repeat small chunks of audio, which cannot be read reliably. Tape gets weaker as it slows.

## Diagnostics

USB serial is enough (a laptop is always available): raw edge capture, direction, speed, bad-frame count. The clock can act as the interface when there is no audio interface. No SD card for now. A DMXcat is a DMX/RDM tool and, as far as known, does not read LTC.
