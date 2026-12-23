# Task: LTC generator and reference lock

## Do
- Generate LTC from a hardware timer with DMA or equivalent: 23.976, 24, 25, 29.97 non-drop, 29.97 drop, 30.
- Set start time and rate over serial. Allow jam sync from incoming LTC.
- Reserve a timer-capable output pin and a source-select GPIO (reshaped input or generator).
- Add reference discipline in stages, each usable alone: incoming LTC, then DS3231 32 kHz, then GPS pulse per second, then video sync (LMH1981 or similar). Ask which to do first.
- Never switch the output source without the user choosing it.

## Done when
- Generated frames decode correctly with this project's decoder, rate error is measured or stated as unmeasured, and the build passes.
