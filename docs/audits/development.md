# Boundary audit: development

The checklist of the known bug classes for the files of [development](../systems/development.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/development/BuildSchedule.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_BUILD], 1)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_BUILD][j].type, 4)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_BUILD][j].op, 1)` | data[pos + 4]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_BUILD][j].compare_value, 4)` | data[pos + 5]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_REMODEL], 1)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_REMODEL][j].type, 4)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_REMODEL][j].op, 1)` | data[pos + 4]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_REMODEL][j].compare_value, 4)` | data[pos + 5]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].count[BUILD_LIST_REMODEL_2], 1)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos], &entries[i].list[BUILD_LIST_REMODEL_2][j].type, 4)` | data[pos]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 4], &entries[i].list[BUILD_LIST_REMODEL_2][j].op, 1)` | data[pos + 4]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |
| `BuildSchedule::load` | table-index | `MI_CpuCopy8(&data[pos + 5], &entries[i].list[BUILD_LIST_REMODEL_2][j].compare_value, 4)` | data[pos + 5]: pos counted up in a loop that only the data ends | safe: data: build.xbb's table is 594 bytes, and the walk over its 15 entries' three lists (counts 0..4, 9-byte items) ends exactly at byte 594; a count past 127 reads as negative (the function's comment) |

## `src/game/development/Structure.cpp`

No sites.

## `src/game/development/StructureData.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `map_forage_type_cap` | table-index | `int cap = file_data[(forage_type * FORAGE_START_COLUMNS + FORAGE_START_CAP) * sizeof(u16)]` | file_data[( forage_type * FORAGE_START_COLUMNS + FORAGE_START_CAP ) * sizeof ( u16 )]: forage_type unchecked | safe: callers: map_forage_place passes its loop index, below FORAGE_TYPE_COUNT, and each area's start file holds a row per forage type |
| `map_forage_type_effect` | table-index | `return effect_types[forage_type]` | effect_types[forage_type]: forage_type unchecked | safe: data: ForageManager passes a selected forage record's type, a group below FORAGE_TYPE_COUNT (MapForageRecord::spawn writes only those; an empty record, -1, is never selected) |
| `MapForageRecord::clear` | table-index | `records[index].type = -1` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].pos.x = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].pos.y = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].pos.z = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].quality = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].size = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].freshness = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `MapForageRecord::clear` | table-index | `records[index].count = 0` | records[index]: index unchecked | safe: guarded: ForageManager::break_hit refuses an index below 0 or past map_forage_record_count, and pickup's index is index_at_touch's, a loop index below that count (-1 refused) |
| `forage_filename` | table-index | `strncpy(forage_filename_buffer, forage_area_names[map], 0x20)` | forage_area_names[map]: map unchecked | safe: callers: the drop-data lookups pass a map area, the island's forage maps (0..MAP_MEADOW_AREA, map_forage_place's loop) or the ranch (8), all below FORAGE_FILE_AREAS (MAP_RICE_FIELD_AREA + 1) |
| `map_forage_random_position` | table-index | `x = rand_range(areas[idx].x_min + 5000, areas[idx].x_max + 5000)` | areas[idx]: idx (from rand_up_to()) unchecked | safe: guarded: each forage map's case sets areas and its length in count together, and rand_up_to(count - 1) gives 0..count - 1; a map with no case has no records (map_forage_record_count gives 0), so MapForageRecord::spawn never asks for one |
| `map_forage_random_position` | table-index | `z = rand_range(areas[idx].z_min + 5000, areas[idx].z_max + 5000)` | areas[idx]: idx (from rand_up_to()) unchecked | safe: guarded: each forage map's case sets areas and its length in count together, and rand_up_to(count - 1) gives 0..count - 1; a map with no case has no records (map_forage_record_count gives 0), so MapForageRecord::spawn never asks for one |

## `src/game/development/SubExtension.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubExtension::material_icon_draw` | table-index | `case MATERIAL_LUMBER: screen_entries_copy(gfx_table->data_by_name("zouchiku_wood.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2)` | bg_screen_buffers[pos . screen_entry ( )]: screen_entry unchecked | safe: callers: the pages pass constant tiles, x 24 and y 10 at most: with the icon's rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::material_icon_draw` | table-index | `case MATERIAL_STONE: screen_entries_copy(gfx_table->data_by_name("zouchiku_stone.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2)` | bg_screen_buffers[pos . screen_entry ( )]: screen_entry unchecked | safe: callers: the pages pass constant tiles, x 24 and y 10 at most: with the icon's rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::material_icon_draw` | table-index | `case MATERIAL_GOLD: screen_entries_copy(gfx_table->data_by_name("zouchiku_gold.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2)` | bg_screen_buffers[pos . screen_entry ( )]: screen_entry unchecked | safe: callers: the pages pass constant tiles, x 24 and y 10 at most: with the icon's rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::material_icon_draw` | table-index | `case MATERIAL_MYTHIC_STONE: screen_entries_copy(gfx_table->data_by_name("zouchiku_sage.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][pos.screen_entry()], 2, 2)` | bg_screen_buffers[pos . screen_entry ( )]: screen_entry unchecked | safe: callers: the pages pass constant tiles, x 24 and y 10 at most: with the icon's rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::level_meter_draw` | table-index | `screen_entries_copy(picture, &tbl[idx], 8, 2)` | tbl[idx]: idx (from screen_entry()) unchecked | safe: callers: the pages pass constant tiles, x 17 and y 10 at most: with the cap 8 tiles on and the pictures' rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::level_meter_draw` | table-index | `screen_entries_copy(picture, &tbl[idx], 3, 2)` | tbl[idx]: idx (from screen_entry()) unchecked | safe: callers: the pages pass constant tiles, x 17 and y 10 at most: with the cap 8 tiles on and the pictures' rows, below 32 * 24 of the buffer's 2048 |
| `SubExtension::level_meter_draw` | table-index | `screen_entries_copy(picture, &tbl[idx], 4, 2)` | tbl[idx]: idx (from screen_entry()) unchecked | safe: callers: the pages pass constant tiles, x 17 and y 10 at most: with the cap 8 tiles on and the pictures' rows, below 32 * 24 of the buffer's 2048 |

## `src/game/development/build_schedule_conditions.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BuildSchedule::build_conditions_hold` | table-index | `BuildCondition *condition = entries[slot].list[BUILD_LIST_BUILD]` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15), the entries' count |
| `BuildSchedule::build_conditions_hold` | table-index | `for (; i < entries[slot].count[BUILD_LIST_BUILD]; i++)` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15), the entries' count |
| `BuildSchedule::remodel_conditions_hold` | table-index | `condition = entries[slot].list[BUILD_LIST_REMODEL]` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15) |
| `BuildSchedule::remodel_conditions_hold` | table-index | `for (i = 0; i < entries[slot].count[BUILD_LIST_REMODEL]; i++)` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15) |
| `BuildSchedule::remodel_2_conditions_hold` | table-index | `condition = entries[slot].list[BUILD_LIST_REMODEL_2]` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15) |
| `BuildSchedule::remodel_2_conditions_hold` | table-index | `for (i = 0; i < entries[slot].count[BUILD_LIST_REMODEL_2]; i++)` | entries[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15) |

## `src/game/development/build_schedule_stats.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BuildSchedule::list_for_stage` | table-index | `if (entry_stat_ids[slot] == -1) return BUILD_LIST_NONE` | entry_stat_ids[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15), entry_stat_ids' length |
| `BuildSchedule::list_for_stage` | table-index | `stage = GameState::instance()->stat_get(entry_stat_ids[slot])` | entry_stat_ids[slot]: slot unchecked | safe: callers: its one caller, update_stats, passes its loop index, below BUILD_SLOT_COUNT (15), entry_stat_ids' length |

## `src/game/game_state/game_stats_daily_refresh.cpp`

No sites.

## `src/game/npcs/AppearData.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `AppearData::arrive_conds_hold` | table-index | `AppearCond *cond = records[idx].arrive_conds` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id from its loops over the inhabitants, below the 102 records |
| `AppearData::arrive_conds_hold` | table-index | `for (i = 0; i < records[idx].arrive_count; i++)` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id from its loops over the inhabitants, below the 102 records |
| `AppearData::leave_conds_hold` | table-index | `AppearCond *cond = records[idx].leave_conds` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id, below the 102 records |
| `AppearData::leave_conds_hold` | table-index | `for (i = 0; i < records[idx].leave_count; i++)` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id, below the 102 records |
| `AppearData::return_conds_hold` | table-index | `AppearCond *cond = records[idx].return_conds` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id, below the 102 records |
| `AppearData::return_conds_hold` | table-index | `for (i = 0; i < records[idx].return_count; i++, cond++)` | records[idx]: idx unchecked | safe: callers: InhabitantManager::appear_process passes an inhabitant id, below the 102 records |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].arrive_count, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].arrive_conds[j].kind, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 1], &records[i].arrive_conds[j].op, 1)` | src[pos + 1]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 2], &records[i].arrive_conds[j].operand, 4)` | src[pos + 2]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].leave_count, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].leave_conds[j].kind, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 1], &records[i].leave_conds[j].op, 1)` | src[pos + 1]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 2], &records[i].leave_conds[j].operand, 4)` | src[pos + 2]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].return_count, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos], &records[i].return_conds[j].kind, 1)` | src[pos]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 1], &records[i].return_conds[j].op, 1)` | src[pos + 1]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |
| `AppearData::table_load` | table-index | `MI_CpuCopy8(&src[pos + 2], &records[i].return_conds[j].operand, 4)` | src[pos + 2]: pos counted up in a loop that only the data ends | safe: data: appear.xbb's two tables are 2826 and 990 bytes, and the walk over their inhabitants' three lists (counts 0..4, 6-byte conditions) ends exactly at each table's last byte |

## `src/ui/assets_book/ShisanBuild.cpp`

No sites.

## `src/ui/assets_book/ShisanBuildCard.cpp`

No sites.

