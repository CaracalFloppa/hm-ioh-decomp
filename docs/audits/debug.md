# Boundary audit: debug

The checklist of the known bug classes for the files of [debug](../systems/debug.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/main/FarmMain.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `GameApp::run` | unsigned-sub | `if ((float)(OS_TicksToMilliSeconds(OS_GetTick()) - OS_TicksToMilliSeconds(start)) <= RENDER_DEADLINE_MS)` | start is 32-bit unsigned | safe: guarded: OSTick is the SDK's 64-bit tick count, which only grows, so the difference is this frame's elapsed milliseconds |

## `src/system/debug/debug_assert_ctx.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DebugAssertCtx::ignore` | table-index | `ignored[ignore_next].file = file` | ignored[ignore_next]: ignore_next unchecked | safe: guarded: ignore_next starts at 0 and moves only by the wrap below (`% ignore_capacity`), so it stays below the capacity `ignored` was allocated with; the function returns while `ignored` is null |
| `DebugAssertCtx::ignore` | table-index | `ignored[ignore_next].line = line` | ignored[ignore_next]: ignore_next unchecked | safe: guarded: ignore_next starts at 0 and moves only by the wrap below (`% ignore_capacity`), so it stays below the capacity `ignored` was allocated with; the function returns while `ignored` is null |
| `DebugAssertCtx::ignore` | divide | `ignore_next = (ignore_next + 1) % ignore_capacity` | by ignore_capacity | safe: guarded: the function returns while `ignored` is null, and the constructor allocates `ignored` only with ignore_capacity > 0, setting the capacity with it |

## `src/system/debug/debug_print.cpp`

No sites.

