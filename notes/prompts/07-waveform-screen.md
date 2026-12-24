# Task: waveform screen

Display candidate: EA DOGL128S-6 (128x64, black background). Confirm with the owner what was actually bought and read its datasheet for the controller and wiring.

## Do
- Sample the input before the comparator with the ADC and DMA, triggered so the trace holds still.
- Use an SPI bus separate from the tube drivers, without blocking `loop()`.
- Show the trace, frame rate, direction, speed, level, state and error count.
- Verdicts: clean, low level, clipped, noisy, distorted, jittery. Slightly rounded edges are normal for LTC. Keep thresholds in one place so they can be tuned.
- Blank or dim after idle.
- The screen also shows the settings menu (task 14), so let other code take over drawing from the waveform view.

## Done when
- Verdict logic is tested against synthetic waveforms, the build passes, and the required analog input range is documented for task 09.
