# Boundary audit: input

The checklist of the known bug classes for the files of [input](../systems/input.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/system/input/TouchManager.cpp`

No sites.

## `src/system/input/input.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `input_update` | table-index | `if (s_input_state.samples[j].touch == TP_TOUCH_OFF)` | samples[j]: j (from TP_GetLatestIndexInAuto()) unchecked | bug: j is base + i with base the newest sample's index less 3, and the touch is tested before the `j < 0` wrap: with the newest sample at 0..2 the first passes read a halfword before the ring (input_update's BUG comment; docs/bugs.md). The later `samples[j]` reads come after the wrap, 0..4 |

## `src/system/input/input_touch_init.cpp`

No sites.

## `src/system/input/touch_manager_row.cpp`

No sites.

