# Boundary audit: shops

The checklist of the known bug classes for the files of [shops](../systems/shops.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/game_state/records_object.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `RecordsObject::day_catch_length_add` | calendar-wrap | `day_catch_length += length` | day_catch_length moves with no wrap | safe: data: a day's sum of fish lengths, no date: the night sets it to 0 (day_catch_length_set), and a day holds far fewer catches than an s32 needs |
| `RecordsObject::day_fullness_add` | calendar-wrap | `day_fullness += amount` | day_fullness moves with no wrap | safe: data: a day's sum of the food eaten, no date: the night sets it to 0 (day_fullness_set), and a day holds far fewer meals than an s32 needs |
| `RecordsObject::stat_bank_set` | table-index | `stat_bank[stat] = value` | stat_bank[stat]: stat unchecked | safe: callers: every caller passes a stat below RECORDS_STAT_COUNT (0x37): records_object.cpp's own setters a named stat, season_income_set 8..11 after its own season test, shipping_stat_add / shipping_quality_stat_raise the lookups' 0x0D..0x16 / 0x17..0x20 or a weekly stat after a RECORDS_STAT_NONE test; rank_week_reset the rank table's stats (week_stats_fill: named stats, the shipping and quality ones moved by at most 5 inside their ten) |
| `RecordsObject::stat_bank_get` | table-index | `int masked = stat_bank[stat]` | stat_bank[stat]: stat unchecked | safe: callers: the same stats as stat_bank_set's; stat_entry_init (WifiGame's prize and summary pages) passes 0..4 or the rank table's stats |
| `RecordsObject::stat_entry_init` | table-index | `stats[i].score = stat_bank_get(i)` | stats[i]: i unchecked | safe: callers: WifiGame's summary page passes stats[step] for step < RANK_SUBMIT_STATS: 0..4 and rank_week_stats_fill's five stats from the rank table, all below RECORDS_STAT_COUNT |
| `RecordsObject::stat_entry_init` | table-index | `stats[i].place = STAT_PLACE_NONE` | stats[i]: i unchecked | safe: callers: as the line above |
| `RecordsObject::stat_entry_init` | table-index | `return &stats[i]` | stats[i]: i unchecked | safe: callers: as the two lines above (stats[step] on WifiGame's summary page: 0..4 and the rank table's stats) |
| `RecordsObject::stat_entry_title_prefix_set` | table-index | `stats[i].title_prefix = title_prefix` | stats[i]: i unchecked | safe: callers: WifiGame's summary page, the stats of stat_entry_init's line above |
| `RecordsObject::stat_entry` | table-index | `return &stats[i]` | stats[i]: i unchecked | safe: callers: WifiGame passes 0..4 and the rank table's stats (week_stats_fill), RankingDisp the chosen list row's stat (row_id) or first_record + row, kept below record_count (RECORDS_STAT_COUNT on the my-ranks page) |
| `RecordsObject::regular_rank` | table-index | `return &regular_grid[stat][place]` | regular_grid[stat]: stat unchecked; regular_grid[place]: place unchecked | safe: callers: RankingDisp passes its list cursor (a touched list row, 0..4) and a place, i + first_record or first_record + row with first_record kept below record_count - RANKING_DETAIL_ROWS (10 places on the summary page): inside the 5 x 10 grid |
| `RecordsObject::weekly_rank` | table-index | `return &weekly_grid[stat][place]` | weekly_grid[stat]: stat unchecked; weekly_grid[place]: place unchecked | safe: callers: as regular_rank's: the list cursor 0..4 and a place below 10 |
| `RecordsObject::rank_week_reset` | table-index | `if (records_stat_reset_flags[row[i]] != 0) stat_bank_set(row[i], 0)` | records_stat_reset_flags[row [ i ]]: row[...] (an entry) unchecked | safe: data: row is rank_week_stats_fill's: a row of records_rank_stat_id_table, whose stat ids are below RECORDS_STAT_COUNT and whose shipping and quality ids are the first five of each run, so the odd ten-week blocks' shift by RECORDS_RANK_SHIPPING_HALF stays in the run; and the date is the caller's: the one caller, WifiGame's registration (WIFI_RECORDS_REGISTERED_DELAY), is reached only through WIFI_RECORDS_TIME_CHECK (is_ranking_open refuses a date before the ranking epoch, 2006-09-10) and WIFI_RECORDS_WEEK_CHECK (week -1 goes to the calculating notice), with the server date read once before both, so the week's row is always filled |
| `RecordsObject::rank_week_reset` | table-index | `stats[row[i]].place = 0` | stats[row [ i ]]: row[...] (an entry) unchecked | safe: data: row is rank_week_stats_fill's: a row of records_rank_stat_id_table, whose stat ids are below RECORDS_STAT_COUNT and whose shipping and quality ids are the first five of each run, so the odd ten-week blocks' shift by RECORDS_RANK_SHIPPING_HALF stays in the run; and the date is the caller's: the one caller, WifiGame's registration (WIFI_RECORDS_REGISTERED_DELAY), is reached only through WIFI_RECORDS_TIME_CHECK (is_ranking_open refuses a date before the ranking epoch, 2006-09-10) and WIFI_RECORDS_WEEK_CHECK (week -1 goes to the calculating notice), with the server date read once before both, so the week's row is always filled |
| `RecordsObject::stat_entry_place_set` | table-index | `stats[i].place = place` | stats[i]: i unchecked | safe: callers: WifiGame's records download, stats[i] for i < RANK_SUBMIT_STATS: 0..4 and the rank table's stats |
| `RecordsObject::regular_rank_write` | table-index | `MI_CpuCopy8(record, &regular_grid[stat][place], sizeof(RankRecord))` | regular_grid[stat]: stat unchecked; regular_grid[place]: place unchecked | safe: callers: WifiGame's records download loops row 0..RANK_GRID_STATS - 1 and col 0..RANK_GRID_PLACES - 1 |
| `RecordsObject::weekly_rank_write` | table-index | `MI_CpuCopy8(record, &weekly_grid[stat][place], sizeof(RankRecord))` | weekly_grid[stat]: stat unchecked; weekly_grid[place]: place unchecked | safe: callers: WifiGame's records download loops row 0..RANK_GRID_STATS - 1 and col 0..RANK_GRID_PLACES - 1 |

## `src/game/shops/ShopMain.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShopMain::enlarge_page_build` | table-index | `text = MessageManager::instance()->create_text(stock[stock_index].name, 0, 0, MSG_MODE_INSTANT, FONT_BLUE02, 1)` | stock[stock_index]: stock_index unchecked | safe: data: SHOP_BUILD_ENLARGE_PAGE's two calls (Script.bin 821) pass SHOP_SELECTED_STOCK_INDEX inside a switch on it whose cases here are the upgrade lines 81, 83, 85..87, 89 and 91..95, below ShopMainMenuU.bin's 191 lines |
| `ShopMain::stock_price_get` | table-index | `return stock[i].price` | stock[i]: i unchecked | safe: data: from quantity_dialog_open the dialog's line (its rows here), and no retail script calls SHOP_STOCK_PRICE |
| `ShopMain::stock_category_get` | table-index | `return stock[i].category` | stock[i]: i unchecked | safe: data: SHOP_STOCK_CATEGORY's two calls (Script.bin 818) pass SHOP_SELECTED_STOCK_INDEX after a switch on it whose cases are the general store's lines 0..36, below ShopMainMenuU.bin's 191 lines |
| `ShopMain::quantity_dialog_open` | divide | `max = money / price` | by price | safe: data: the three scripts that open the quantity dialog (Script.bin 818, 820, 821: SHOP_QUANTITY_DIALOG, index = SHOP_SELECTED_STOCK_INDEX) do so from a switch on the class whose cases are stock lines 0..36 (the general store), 57..62 (animal goods) and 73..75 (lumber); every one costs more than 0 in ShopMainMenuU.bin, whose 0 G line (116) and -1 lines (56, 68, 70, 72, 81, 83, 85..87, 89, 91..95, 165..190) never reach it |
| `ShopMain::quantity_dialog_open` | table-index | `name_text = MessageManager::instance()->create_text(stock[index].name, 42, 36, MSG_MODE_INSTANT, FONT_MENU_YELLOW, 1)` | stock[index]: index unchecked | safe: data: the three scripts that open the quantity dialog (Script.bin 818, 820, 821) pass SHOP_SELECTED_STOCK_INDEX inside a switch on it whose cases are stock lines 0..36, 57..62 and 73..75, below ShopMainMenuU.bin's 191 lines |
| `ShopMain::quantity_dialog_open` | table-index | `total_price = quantity * stock[index].price` | stock[index]: index unchecked | safe: data: the three scripts that open the quantity dialog (Script.bin 818, 820, 821) pass SHOP_SELECTED_STOCK_INDEX inside a switch on it whose cases are stock lines 0..36, 57..62 and 73..75, below ShopMainMenuU.bin's 191 lines |
| `ShopMain::material_order_show` | table-index | `panel->show_material_order(ids[material + level * MATERIAL_COUNT])` | ids[material + level * MATERIAL_COUNT]: material, level unchecked | safe: data: SHOP_SHOW_MATERIAL_ORDER's one call (Script.bin 821) passes a choice cursor after its -1 and 4 (cancel) tests, so 0..3, and a material set only from the constants 0..3: at most 15 of the 16 orders |
| `ShopMain::arrow_press` | table-index | `total_price = quantity * stock[selected_stock_index].price` | stock[selected_stock_index]: selected_stock_index unchecked | safe: data: the line quantity_dialog_open stored when it opened the dialog whose arrows call this (its rows here), below ShopMainMenuU.bin's 191 lines |
| `ShopMain::row_create` | table-index | `row_pool[row_pool_count] = new ("ShopMain.cpp(1725)") ShopMainMenu(this, gfx_table, index, item_id, stock[index], 128, 96, 1)` | row_pool[row_pool_count]: row_pool_count unchecked; stock[index]: index unchecked | safe: data: index is the shop's entry table's stock_index, a constant in each of the seven entry tables, every one below ShopMainMenuU.bin's 191 lines |
| `ShopMain::row_create` | table-index | `row_pool[row_pool_count]->visible_set(0)` | row_pool[row_pool_count]: row_pool_count unchecked | safe: callers: one row per entry of the shop's table (row_pool_build_step stops at entry_count), at most 57 (the general store) of row_pool's 64; the menu is built afresh for each visit |
| `ShopMain::row_create` | table-index | `row_pool[row_pool_count]->enabled_set(0)` | row_pool[row_pool_count]: row_pool_count unchecked | safe: callers: one row per entry of the shop's table (row_pool_build_step stops at entry_count), at most 57 (the general store) of row_pool's 64; the menu is built afresh for each visit |
| `ShopMain::row_create` | small-counter | `row_pool_count += 1` | row_pool_count is u8 | safe: callers: one row per entry of the shop's table (row_pool_build_step stops at entry_count), at most 57 (the general store) of row_pool's 64; the menu is built afresh for each visit |
| `ShopMain::row_append` | table-index | `rows[row_count] = row_pool[index]` | rows[row_count]: row_count unchecked; row_pool[index]: index unchecked | safe: callers: every list builder appends the shop's own SHOP_* entry constants, each below its entry count, so a row row_create made |
| `ShopMain::row_append` | table-index | `rows[row_count]->position_set(128, (short)row_count * SHOP_ROW_HEIGHT + SHOP_LIST_FIRST_ROW_Y)` | rows[row_count]: row_count unchecked | safe: callers: rows_clear sets row_count to 0 before each list, and a list appends at most its shop's entries (at most 57 of rows' 64) |
| `ShopMain::row_append` | small-counter | `row_count++` | row_count is s16/u8 | safe: callers: rows_clear sets it to 0 before each list, and a list appends at most its shop's entries (at most 57 of rows' 64) |
| `ShopMain::enlarge_row_create` | table-index | `ShopEnlargeRow *row = new ("ShopMain.cpp(1758)") ShopEnlargeRow( this, gfx_table, index, enlarge[index], 128, enlarge_row_count * SHOP_ROW_HEIGHT + 52, 6)` | enlarge[index]: index unchecked | safe: callers: the eleven info_page_*_build functions (house, coop, barn, stable, supply shed, maker shed, greenhouse, tool box, refrigerator, cabinet, beauty box) create the rows, each with a SHOP_ENLARGE_* constant 0..0x2C, below ShopEnlargeMenuU.bin's 45 records |
| `ShopMain::enlarge_row_create` | table-index | `enlarge_rows[enlarge_row_count] = row` | enlarge_rows[enlarge_row_count]: enlarge_row_count unchecked | safe: callers: enlarge_page_build releases the rows (count 0) before it calls one page's builder, and a page creates at most five rows (enlarge_row_count++ below), enlarge_rows' five |
| `ShopMain::enlarge_row_create` | small-counter | `enlarge_row_count++` | enlarge_row_count is u8 | safe: callers: enlarge_page_build releases the rows (count 0) before it calls one page's builder, and a page creates at most five rows: the coop page one size, the feeder, the incubator, one Feed Dispenser stage and the shipping bin, the barn page the same with the birthing pen for the incubator; the other pages fewer. The coop and barn pages fill enlarge_rows' 5 with no room to spare |
| `ShopMain::list_mode_update` | table-index | `rows[i]->move(0, scroll_step * shop_list_scroll_step_ramp[ARRAY_COUNT(shop_list_scroll_step_ramp) - scroll_frames])` | shop_list_scroll_step_ramp[ARRAY_COUNT ( shop_list_scroll_step_ramp ) - scroll_frames]: shop_list_scroll_step_ramp unchecked | safe: guarded: scroll_frames is above 0 here, and arrow_press sets it to the table's length and only this function lowers it |

## `src/game/shops/ShopMainMenu.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShopMainMenu::look_set` | table-index | `frame->sequence_set(shop_row_looks[look].frame_sequence)` | shop_row_looks[look]: look unchecked | safe: callers: mode is SHOP_ROW_LOOK_FOCUSED or the row's idle_look, one of IDLE / BUILDING / WORKS (the constructor's three cases): all below SHOP_ROW_LOOKS |
| `ShopMainMenu::look_set` | table-index | `color = shop_row_looks[look].text_color` | shop_row_looks[look]: look unchecked | safe: callers: as the cell color above |

## `src/game/shops/shop_arrow_widget.cpp`

No sites.

## `src/game/shops/shop_button_widget.cpp`

No sites.

## `src/game/shops/shop_enlarge_row.cpp`

No sites.

## `src/game/shops/shop_panel.cpp`

No sites.

