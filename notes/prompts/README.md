# Agent prompts

**02 and 03 are done** (2026-12-23, PC-tested, not yet run on hardware).

One task per file. To use one, tell the agent: "Read notes/prompts/00-shared-context.md, then do notes/prompts/NN-name.md."

| Prompt | Depends on | Needs from the owner first | Needs hardware to finish |
|---|---|---|---|
| [01-hv5530-driver](01-hv5530-driver.md) | none | POL wiring, level shifters, BL pin | Yes |
| [02-decoder-hardening](02-decoder-hardening.md) | none | nothing | No |
| [03-flywheel](03-flywheel.md) | 02 | nothing | No |
| [04-shuttle-and-capture](04-shuttle-and-capture.md) | 03 | a recording or capture of a real source (helpful) | No |
| [05-hold-and-tube-saver](05-hold-and-tube-saver.md) | 01, 03 | nothing | No |
| [06-lighting](06-lighting.md) | 04 | nothing | Yes |
| [07-waveform-screen](07-waveform-screen.md) | 04 | display in hand | Yes |
| [08-generator-and-reference](08-generator-and-reference.md) | 03 | which references to support first | Yes |
| [09-analog-board](09-analog-board.md) | none | connector types | Design document only |

01, 02 and 09 can run in parallel. Several others edit `src/main.cpp`, so run those one at a time, or each in its own git worktree. Commit these prompts before using worktrees.

Not covered here: RTC wall clock, environmental sensor and web interface (see [FIRMWARE_PLAN.md](../../FIRMWARE_PLAN.md), chunks 10, 11 and 14).
