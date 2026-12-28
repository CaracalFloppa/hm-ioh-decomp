# Boundary audit: maps

The checklist of the known bug classes for the files of [maps](../systems/maps.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/field/map3d_object_rules.cpp`

No sites.

## `src/game/field/summit_sky.cpp`

No sites.

## `src/game/field/triangle_collision.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `triangle_sphere_hit` | divide | `VEC_MultAdd(FX_Div(along, FX_Mul(length, length)), &segment, &zero_vector, &nearest)` | FX_Div by FX_Mul ( length , length ) | safe: guarded: it is asked only when along and along_back are both above 0, so before rounding each is at least half an fx32 step; together they are the length squared, which is then at least one step, and the divisor is not 0 |

