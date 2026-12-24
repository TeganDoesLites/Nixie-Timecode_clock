# Agent prompts

**Done:** 01, 02, 03, 10, 11, 12, 13. **Partly:** 05. All on 2026-12-23, PC-tested, not run on hardware.

**Left:** 04, 06, 07, 08, 09, 14 and the rest of 05.

One task per file. To use one, tell the agent: "Read notes/prompts/00-shared-context.md, then do notes/prompts/NN-name.md."

| Prompt | Depends on | Needs from the owner first | Needs hardware to finish |
|---|---|---|---|
| [01-hv5530-driver](01-hv5530-driver.md) | none | POL wiring, level shifters, BL pin, supply control level | Yes |
| [02-decoder-hardening](02-decoder-hardening.md) | none | nothing | No |
| [03-flywheel](03-flywheel.md) | 02 | nothing | No |
| [04-shuttle-and-capture](04-shuttle-and-capture.md) | 03 | a recording or capture of a real source (helpful) | No |
| [05-hold-and-tube-saver](05-hold-and-tube-saver.md) | 01, 03 | idle time range | No |
| [06-lighting](06-lighting.md) | 04 | nothing | Yes |
| [07-waveform-screen](07-waveform-screen.md) | 04 | display in hand | Yes |
| [08-generator-and-reference](08-generator-and-reference.md) | 03 | which references to support first | Yes |
| [09-analog-board](09-analog-board.md) | none | connector types | Design document only |
| [10-dead-code](10-dead-code.md) | none | nothing | No |
| [11-comments](11-comments.md) | 10 | nothing | No |
| [12-code-fixes](12-code-fixes.md) | none | behaviour on a long pause | No |
| [13-stale-docs](13-stale-docs.md) | none | what to do with `FIRMWARE_PLAN.md` | No |
| [14-settings-menu](14-settings-menu.md) | 05, 07 | nothing | Yes |

10 to 13 come from a code review on 2026-12-23.

Several others edit `src/main.cpp`, so run those one at a time, or each in its own git worktree. Commit these prompts before using worktrees.

Not covered here: RTC wall clock, environmental sensor and web interface (see [FIRMWARE_PLAN.md](../../FIRMWARE_PLAN.md), chunks 10, 11 and 14 path B).
