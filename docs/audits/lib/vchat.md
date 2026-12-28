# Boundary audit: lib/vchat

The divide sites of the library sources under `src/lib/vchat/`. Library code is attributed vendor source: it gets verdicts and notes, never a code change. A library's page lists the divide class only (a divide by zero is what the game's data or a mod can reach through a library call). Each row's verdict is the reviewer's: `safe:` and why the divisor is never 0, or `bug:` and what goes wrong (the bug is then an entry of evidence/library_bugs.toml, in docs/bugs.md). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (what reaches it is never 0) or `callers` (no caller passes 0, or nothing in IoH's link calls it); each `data` / `callers` one is an invariant in [libraries.md](../../systems/libraries.md)'s "For modders" section.

## `src/lib/vchat/stream.c`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `vct_calc_jitter_and_skew` | divide | `stream->spike = Dn / (int)OS_MilliSecondsToTicks(VCT_AUDIO_FRAME_LENGTH) + 2` | by int OS_MilliSecondsToTicks VCT_AUDIO_FRAME_LENGTH | safe: guarded: a constant: OS_MilliSecondsToTicks(VCT_AUDIO_FRAME_LENGTH) is a frame's length in ticks, well above 0 |
| `vct_calc_jitter_and_skew` | divide | `int div = stdev / (int)OS_MilliSecondsToTicks(VCT_AUDIO_FRAME_LENGTH)` | by int OS_MilliSecondsToTicks VCT_AUDIO_FRAME_LENGTH | safe: guarded: a constant: OS_MilliSecondsToTicks(VCT_AUDIO_FRAME_LENGTH) is a frame's length in ticks, well above 0 |

