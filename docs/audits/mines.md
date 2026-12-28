# Boundary audit: mines

The checklist of the known bug classes for the files of [mines](../systems/mines.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/mines/mine_tables.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `mine_bury_roll` | table-index | `if (floor >= ranges[i].first && floor <= ranges[i].last)` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |
| `mine_bury_roll` | table-index | `if (ranges[i].first == MINE_FLOOR_MAX) break` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |
| `mine_rock_roll` | table-index | `if (floor >= ranges[i].first && floor <= ranges[i].last)` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |
| `mine_rock_roll` | table-index | `if (ranges[i].first == MINE_FLOOR_MAX) break` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |
| `mine_break_roll` | table-index | `if (floor >= ranges[i].first && floor <= ranges[i].last)` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |
| `mine_break_roll` | table-index | `if (ranges[i].first == MINE_FLOOR_MAX) break` | ranges[i]: i counted up in a loop that only the data ends | safe: guarded: the loop stops at the entry whose first is MINE_FLOOR_MAX, the range table's last (the table is a const of this file), whatever floor is |

## `src/ui/assets_book/ShisanMineral.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanMineral::item_sprite` | table-index | `default: return item_sprites[item - ITEM_JUNK_ORE]` | item_sprites[item - ITEM_JUNK_ORE]: item unchecked | safe: data: its one caller, ShisanMineralLabel::set_mineral, passes the ids of rom/shisan/mineral.bin: 21 entries, ITEM_JUNK_ORE .. ITEM_THE_SPRING_SUN - 1 and ITEM_LITHOGRAPH (which takes the switch's own case), inside the 22 icons (the system page's For modders) |

