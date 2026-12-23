# Task: design the audio front end and level shifting (document, no firmware)

**Ask the owner first:** input and output connector types, and whether an output isolation transformer is wanted.

## Cover
- Protected active balanced input, comparator with hysteresis to 3.3 V. It must work at slow scrub speeds.
- A tap before the comparator, scaled and centred to 0-3.3 V, for the waveform screen.
- Analog reshaped output: filter for rounded edges (verify the rise time in SMPTE ST 12-1), level trim, line driver, source select.
- Relay that passes input to output when unpowered.
- HV5530 logic level shifting to 12 V, BL with pull-down, power sequencing.
- Layout guidance to keep audio away from the Nixie high-voltage supply.

## Done when
- `notes/analog-board.md` has a block diagram, proposed parts with datasheet links, values with the reasoning, and a bench test plan. Mark anything not verified.
