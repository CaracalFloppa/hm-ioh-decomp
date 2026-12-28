# Boundary audit: forage-and-field-objects

The checklist of the known bug classes for the files of [forage-and-field-objects](../systems/forage-and-field-objects.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/field/ground_object.cpp`

No sites.

## `src/game/field/map_forage_tables.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `map_forage_place` | table-index | `if (present_type != -1) counts[present_type]++` | counts[present_type]: present_type (from a field) unchecked | safe: data: a forage record's type is -1 (tested here) or the group MapForageRecord::spawn wrote, which is a loop index below FORAGE_TYPE_COUNT; the save's records hold only those values |

