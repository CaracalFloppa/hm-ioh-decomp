# Boundary audit: fishing

The checklist of the known bug classes for the files of [fishing](../systems/fishing.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/fishing/FishDataBase.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `FishDataBase::species_name` | table-index | `return species[fish].name` | species[fish]: fish unchecked | safe: callers: every caller passes a fish below FISH_SPECIES_COUNT: fish_catch_roll's pick, AppearData's and the assets book's loops over the fish, the script's caught fish |
| `FishDataBase::species_kind` | table-index | `return species[fish].kind` | species[fish]: fish unchecked | safe: callers: every caller passes a fish below FISH_SPECIES_COUNT |
| `FishDataBase::species_size_min` | table-index | `return species[fish].size_min` | species[fish]: fish unchecked | safe: callers: fish_catch_roll's pick and the script's caught fish, below FISH_SPECIES_COUNT |
| `FishDataBase::species_size_max` | table-index | `return species[fish].size_max` | species[fish]: fish unchecked | safe: callers: fish_catch_roll's pick and the script's caught fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_RANCH_AREA: case MAP_RICE_FIELD_AREA: lives = (species[fish].water_mask & FISH_WATER_RANCH) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_FOREST_AREA: lives = (species[fish].water_mask & FISH_WATER_POND) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_WEST_TOWN_AREA: lives = (species[fish].water_mask & FISH_WATER_WEST_TOWN) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_EAST_TOWN_AREA: case MAP_MEADOW_AREA: lives = (species[fish].water_mask & FISH_WATER_EAST_TOWN) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_JUNGLE_AREA: lives = (species[fish].water_mask & FISH_WATER_JUNGLE) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::lives_in_map` | table-index | `case MAP_BEACH_AREA: lives = (species[fish].water_mask & FISH_WATER_OCEAN) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::is_in_season` | table-index | `return (species[fish].season_mask & (1 << season)) != 0` | species[fish]: fish unchecked | safe: callers: fish_can_bite's and AppearData's loops over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::species_rarity` | table-index | `return species[fish].rarity` | species[fish]: fish unchecked | safe: callers: fish_can_bite's loop over the fish, below FISH_SPECIES_COUNT |
| `FishDataBase::species_item_id` | table-index | `switch (species[fish].kind)` | species[fish]: fish unchecked | safe: callers: the assets book's rows and the script's caught fish, below FISH_SPECIES_COUNT |

## `src/game/fishing/fish_catch.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `fish_bite_delay_base` | divide | `delay = (int)(FISH_WAIT_MORNING / wait_scale)` | by wait_scale | safe: data: wait_scale is 12 x GameState::time_scale, which only the GameState constructor (1.0) and the time rings' update (2.0, 0.5 or 1.0) set; a saved 0.0 would divide by 0.0 and give the cast of an infinity |
| `fish_bite_delay_base` | divide | `delay = (int)(FISH_WAIT_NOON / wait_scale)` | by wait_scale | safe: data: wait_scale is 12 x GameState::time_scale, which only the GameState constructor (1.0) and the time rings' update (2.0, 0.5 or 1.0) set; a saved 0.0 would divide by 0.0 and give the cast of an infinity |
| `fish_bite_delay_base` | divide | `delay = (int)(FISH_WAIT_EVENING / wait_scale)` | by wait_scale | safe: data: wait_scale is 12 x GameState::time_scale, which only the GameState constructor (1.0) and the time rings' update (2.0, 0.5 or 1.0) set; a saved 0.0 would divide by 0.0 and give the cast of an infinity |
| `fish_bite_delay_base` | divide | `delay = (int)(FISH_WAIT_NIGHT / wait_scale)` | by wait_scale | safe: data: wait_scale is 12 x GameState::time_scale, which only the GameState constructor (1.0) and the time rings' update (2.0, 0.5 or 1.0) set; a saved 0.0 would divide by 0.0 and give the cast of an infinity |
| `fish_catch_roll` | table-index | `matches[count] = i` | matches[count]: count counted up in a loop that only the data ends | safe: guarded: count adds at most one per pass of the loop over FISH_SPECIES_COUNT, matches' length |
| `fish_catch_roll` | table-index | `out->fish = matches[rand_up_to(count - 1)]` | matches[rand_up_to ( count - 1 )]: rand_up_to unchecked | safe: guarded: rand_up_to(count - 1) gives 0..count - 1, after the return on count == 0 |

## `src/game/milestones/fish_book_milestone_check.cpp`

No sites.

## `src/ui/assets_book/ShisanFish.cpp`

No sites.

## `src/ui/assets_book/ShisanFishLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanFishLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: pos moves only while a slide's timer runs (four updates, velocity -15 or 15 changing by its acceleration), and y_above_set / y_below_set put it back at a row's place before each slide in |

## `src/ui/assets_book/ShisanFishList.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanFishList::ShisanFishList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_back` | table-index | `rows[spare].set_fish(first - 1)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_back` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_forward` | table-index | `rows[spare].set_fish(first + FISH_LIST_VISIBLE)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::scroll_forward` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |
| `ShisanFishList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: spare starts at FISH_LIST_VISIBLE (3) and only ever becomes (spare + 1) % FISH_LIST_ROWS or (spare + FISH_LIST_ROWS - 1) % FISH_LIST_ROWS, so it stays 0..3, the ring's four rows |

## `src/ui/assets_book/SubFishing.cpp`

No sites.

