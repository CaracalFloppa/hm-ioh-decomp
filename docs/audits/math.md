# Boundary audit: math

The checklist of the known bug classes for the files of [math](../systems/math.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/system/math/random.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `rand_up_to` | divide | `return rand_u32() % (max + 1)` | by max 1 | safe: callers: max + 1 is 0 only for max 0xFFFFFFFF; the callers pass a table spread, 0xFFFF, rand_range's max - min of a count they test first (the comment above says so), or n - 1 of a count they test first themselves (fish_catch.cpp's matches, ground.cpp's candidate cells, DSFarmScriptPlayer's slot table; ground.cpp's `rand_up_to(list_count - 1)` takes the floor's record count, never 0) |

## `src/system/math/triangle_test.cpp`

No sites.

