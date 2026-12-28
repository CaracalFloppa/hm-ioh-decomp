# Boundary audit: items-and-rucksack

The checklist of the known bug classes for the files of [items-and-rucksack](../systems/items-and-rucksack.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/items/ItemDataBase.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ItemDataBase::record` | table-index | `return &records[item]` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range. Callers: the recipe and dish names (cookstuff.bin's dishes), the Wi-Fi prize (a random Wonderful) and ranking rows (the stat tables' items; the -1 of a stat outside them never pairs with the shipping / quality label), the assets book's lists (mineral.bin, syukka*.bin) and ITEM_GET_NAME (72 Script.bin calls: each pushes an ItemId constant, the hand's item after PLAYER_HOLDING, a stack's or a thrown item after its -1 test, the toolbar's selected item after TOOL_GET_SELECTED's -1 test, a recipe's dish constant, WONDERFUL_BY_RANCHER_POINTS's Wonderful, 42 + RANDOM % 250, or (842) EVENT_SHIPPING_MILESTONE's item, the shipped item the shipping bin (111) tested before shipping it) |
| `ItemDataBase::decay_class` | table-index | `return records[item].decay_class` | records[item]: item unchecked | safe: callers: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; item_grades_daily_update reads it only for a stack that holds an item (is_graded, or item_id != -1) |
| `ItemDataBase::sell_price` | table-index | `return records[item].sell_price` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; its one caller, ITEM_GET_SELL_PRICE (one Script.bin call, chunk 818), passes the selected tool slot's item after TOOL_GET_SELECTED's -1 test |
| `ItemDataBase::ship_value_scaled` | table-index | `int value = records[item].ship_value` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range. Callers: the dig's ore value (an ore or the Lithograph), the shipping bin (Script.bin 111: the item after its -1 test) and the four contests (723, 730, 741 / 754, 768), which read the script record only with their ENTERED stat set, and every scene that sets that stat to 1 sets the record from the hand (SET_SCRIPT_STACK after PLAYER_HOLDING) and queues the contest at once |
| `ItemDataBase::stamina_scaled` | table-index | `value = records[item].stamina` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; eat_item_apply passes a non-empty stack (the selected tool slot being eaten, the rucksack's eat button on a held cell), ITEM_GET_EFFECT_SUM's one Script.bin call (212) the hand's item after PLAYER_HOLDING, and ITEM_GET_STAMINA's one call (the Cooking Festival's judging, 720) the script record, only when ITEM_GET_DISH_CATEGORY of it equals STAT_COOKING_FESTIVAL_CATEGORY (0..4): a reset record's -1 is SCRIPT_DISH_NONE and never gets here (it stops the game earlier, at the record's ITEM_PLACE_XYZ: docs/bugs.md; emulator sessions cooking-festival-control / -reload) |
| `ItemDataBase::fullness_scaled` | table-index | `value = records[item].fullness` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; eat_item_apply passes a non-empty stack (the selected tool slot being eaten, the rucksack's eat button on a held cell), ITEM_GET_EFFECT_SUM's one Script.bin call (212) the hand's item after PLAYER_HOLDING, and ITEM_GET_FULLNESS's one call (the Cooking Festival's judging, 720) the script record, only when ITEM_GET_DISH_CATEGORY of it equals STAT_COOKING_FESTIVAL_CATEGORY (0..4): a reset record's -1 is SCRIPT_DISH_NONE and never gets here (it stops the game earlier, at the record's ITEM_PLACE_XYZ: docs/bugs.md; emulator sessions cooking-festival-control / -reload) |
| `ItemDataBase::eat_kind` | table-index | `return records[item].eat_kind` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; eat_item_apply's callers pass a non-empty stack (the selected tool slot being eaten, the rucksack's eat button on a held cell) and RuckCell tests the cell's item_class_get first; held_eat_kind_update runs after HELD_SHOW_ITEM put the script's item in the hand: a constant (886: 210 / 211) or the shop's chosen row (822 / 823: SHOP_SELECTED_ITEM, an item of the shop's list), so the script data keeps it in range |
| `ItemDataBase::is_discardable` | table-index | `return (records[item].discardable == 1)` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; RuckCell tests the cell's item_class_get first, and ITEM_IS_DISCARDABLE_2 (two Script.bin calls, the trash cans 117 and 139) passes the thrown or held item after its -1 test |
| `ItemDataBase::is_edible` | table-index | `return records[item].eat_kind != EAT_KIND_NONE` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; ITEM_IS_EDIBLE (three Script.bin calls) passes the hand's item after PLAYER_HOLDING or a constant |
| `ItemDataBase::is_dish` | table-index | `return (records[item].dish == 1)` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; stamina_scaled / fullness_scaled pass their own items (those rows), and ITEM_IS_DISH's one Script.bin call (198, the Cooking Festival's hand-in) the hand's item after PLAYER_HOLDING |
| `ItemDataBase::is_shippable` | table-index | `return records[item].ship_value >= 0` | records[item]: item unchecked | safe: data: ItemDataBaseU.bin holds 398 records, one per ItemId (ITEM_ID_COUNT 0x18E): an id taken from a stack that is not empty, or an ItemId constant, is in range; ITEM_IS_SHIPPABLE's one Script.bin call (the shipping bin, 111) passes the hand's item after its -1 test |

## `src/game/items/container_slots.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `stacks_find_next` | table-index | `stack = &stacks[*page * slots_per_page + *slot]` | stacks[* page * slots_per_page + * slot]: page, slots_per_page, slot unchecked | safe: callers: row and column come from the cursor of container_finders' finders, which every *_from_cursor finder resets to (0, 0) unless it is inside its container (page below its page count, column below 12; the cabinet's test is > 12, but its cursor is always a position an earlier find returned, at most 11); rows and columns are the container's |
| `stacks_find_next` | table-index | `ItemStack *end = &stacks[pages * slots_per_page]` | stacks[pages * slots_per_page]: pages, slots_per_page unchecked | safe: callers: rows and columns are the container's own (1 x 4 for the toolbar, the rucksack's page count or a box's upgrade pages x 12): end is one past its last stack |
| `freshness_daily_loss` | divide | `return (base + decay_class) / divisor` | by divisor | safe: guarded: the divisor is 1 (rucksack, toolbar) or storage_decay_divisor, 2 * material + 3, odd for every material, so never 0 |

## `src/game/items/item_containers.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `container_stack_read` | table-index | `return (GameState::instance()->*container_stack_read_ops[container])(page, slot)` | container_stack_read_ops[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls) |
| `container_stack_write` | table-index | `(GameState::instance()->*container_stack_write_ops[container])(stack, page, slot)` | container_stack_write_ops[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls); BoxPage's bank is -1 only for the rucksack and Wonderful consoles, which build BoxPageRuck pages, never BoxPage |
| `container_stack_clear` | table-index | `(GameState::instance()->*container_stack_clear_ops[container])(page, slot)` | container_stack_clear_ops[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls) |
| `ItemStack::take_units` | table-index | `(GameState::instance()->*container_stack_clear_ops[container])(page, slot)` | container_stack_clear_ops[container]: container unchecked | safe: data: its one caller, STACK_TAKE, passes Script.bin's container operand: 20 calls, each a constant 1, 2 or 5 |
| `ItemStack::count_units` | table-index | `while (container_finders[container](item_id, &page, &slot, 0) != 0)` | container_finders[container]: container unchecked | safe: data: its one caller, STACK_COUNT_ITEM, passes Script.bin's container operand: 36 calls, each a constant 1, 2 or 5 |
| `container_count_units` | table-index | `while (container_finders[container](item_id, &page, &slot, 0) != 0) count += container_stack_read(container, page, slot)->count` | container_finders[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls) |
| `container_count_units` | table-index | `while (container_finders[container](item_id, &page, &slot, 0) != 0) count++` | container_finders[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls) |
| `item_find_next` | table-index | `return container_finders[container](id, page, slot, from_start)` | container_finders[container]: container unchecked | safe: data: every C++ caller passes a ContainerKind constant (1..7), a container list of constants or CookIngredient's container after its -1 test, and every Script.bin container / kind operand is a constant 1..6 (the 545 STACK_* calls) |
| `item_find_next_in_list` | table-index | `if (container_finders[containers[*container_index]](item_id, page, slot, from_start)) return true` | container_finders[containers [ * container_index ]]: containers unchecked | safe: callers: the four lists (CookUtil's two, the hammer's, Player::pedometer_carried_update's rucksack and toolbar) are constants of two kinds with a count of 2, and the function resets *container_index to 0 when it is below 0 or at the count |

## `src/ui/SubItemDetail.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubItemDetail::update` | small-counter | `bg3_scroll_x = bg3_scroll_x - 1` | bg3_scroll_x is u16 | safe: guarded: a background scroll offset that runs down one a frame; BGxHOFS / BGxVOFS take its low 9 bits (GBATEK), so the wrap is the scroll going on |
| `SubItemDetail::update` | small-counter | `bg3_scroll_y = bg3_scroll_y - 1` | bg3_scroll_y is u16 | safe: guarded: as bg3_scroll_x |
| `SubItemDetail::quality_rank_label_set` | table-index | `case QUALITY_RANK_D: screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_d.knsc"), &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6)` | bg_screen_buffers[bg_screen_entry ( 25 , 16 )]: bg_screen_entry unchecked | safe: guarded: constant tile (25, 16), entry 537 of BG_SCREEN_ENTRIES (2048); the 6 x 6 label ends at entry 702 |
| `SubItemDetail::quality_rank_label_set` | table-index | `case QUALITY_RANK_C: screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_c.knsc"), &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6)` | bg_screen_buffers[bg_screen_entry ( 25 , 16 )]: bg_screen_entry unchecked | safe: guarded: constant tile (25, 16), entry 537 of BG_SCREEN_ENTRIES (2048); the 6 x 6 label ends at entry 702 |
| `SubItemDetail::quality_rank_label_set` | table-index | `case QUALITY_RANK_B: screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_b.knsc"), &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6)` | bg_screen_buffers[bg_screen_entry ( 25 , 16 )]: bg_screen_entry unchecked | safe: guarded: constant tile (25, 16), entry 537 of BG_SCREEN_ENTRIES (2048); the 6 x 6 label ends at entry 702 |
| `SubItemDetail::quality_rank_label_set` | table-index | `case QUALITY_RANK_A: screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_a.knsc"), &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6)` | bg_screen_buffers[bg_screen_entry ( 25 , 16 )]: bg_screen_entry unchecked | safe: guarded: constant tile (25, 16), entry 537 of BG_SCREEN_ENTRIES (2048); the 6 x 6 label ends at entry 702 |
| `SubItemDetail::quality_rank_label_set` | table-index | `case QUALITY_RANK_S: screen_entries_copy(item_gfx_table->data_by_name("item_up_rank_s.knsc"), &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry(25, 16)], 6, 6)` | bg_screen_buffers[bg_screen_entry ( 25 , 16 )]: bg_screen_entry unchecked | safe: guarded: constant tile (25, 16), entry 537 of BG_SCREEN_ENTRIES (2048); the 6 x 6 label ends at entry 702 |
| `SubItemDetail::quality_rank_label_set` | table-index | `quality_rank_timer = quality_rank_frame_timers[quality_rank_frame]` | quality_rank_frame_timers[quality_rank_frame]: quality_rank_frame unchecked | safe: guarded: the line before sets quality_rank_frame to QUALITY_RANK_FRAME_STILL, inside quality_rank_frame_timers' QUALITY_RANK_FRAME_COUNT |
| `SubItemDetail::grade_bar_draw` | table-index | `screen_entries_copy(full, &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry( column, grade_bar_row + row_offset)], 2, 2)` | bg_screen_buffers[bg_screen_entry ( column , grade_bar_row + row_offset )]: bg_screen_entry, grade_bar_row unchecked | safe: callers: its three callers, the two item panes (build_item, build_shipped_item) and SubRecipe's recipe pane, pass a u8 quality, size or freshness (DishGrades' fields are u8 too), so at most 12 full cells and a half from column 4 end at column 29 of row 21 in the item panes (entry 701 of 2048) and of row 22 in the recipe pane, which draws one row lower (RECIPE_GRADE_BAR_TOP: entry 733); a value of about 13,700 would be needed to leave the buffer |
| `SubItemDetail::grade_bar_draw` | table-index | `if (has_half) screen_entries_copy(half, &bg_screen_buffers[SUB_LAYER_BG2][bg_screen_entry( cell * ITEM_GRADE_BAR_CELL_WIDTH + ITEM_GRADE_BAR_LEFT, grade_bar_row` | bg_screen_buffers[bg_screen_entry ( cell * ITEM_GRADE_BAR_CELL_WIDTH + ITEM_GRADE_BAR_LEFT , grade_bar_row + row_offset )]: bg_screen_entry, grade_bar_row unchecked | safe: callers: its three callers, the two item panes (build_item, build_shipped_item) and SubRecipe's recipe pane, pass a u8 quality, size or freshness (DishGrades' fields are u8 too), so at most 12 full cells and a half from column 4 end at column 29 of row 21 in the item panes (entry 701 of 2048) and of row 22 in the recipe pane, which draws one row lower (RECIPE_GRADE_BAR_TOP: entry 733); a value of about 13,700 would be needed to leave the buffer |
| `SubItemDetail::axe_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kowaseru.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::sickle_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_karitoreru.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::hoe_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_tagayaseru.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant till_pos (0, 14) and paddy_pos (25, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::hoe_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_suiden.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 7, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant till_pos (0, 14) and paddy_pos (25, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::watering_can_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_infinity.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 3, 2)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant infinity_pos (25, 16): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::hammer_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kowaseru.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::brush_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_burasikake.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::milker_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_titisibori.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |
| `SubItemDetail::clipper_effects` | table-index | `screen_entries_copy(suteki_gfx_table->data_by_name("suteki_kegari.knsc"), &bg_screen_buffers[SUB_LAYER_BG1][screen_entry], 32, 3)` | bg_screen_buffers[screen_entry]: screen_entry (from screen_entry()) unchecked | safe: guarded: the position is the constant strip_pos (0, 14): entries below 32 * 24 of the buffer's 2048 with the picture's rows |

## `src/ui/rucksack/BoxBase.cpp`

No sites.

## `src/ui/rucksack/BoxItem.cpp`

No sites.

## `src/ui/rucksack/BoxItemEquip.cpp`

No sites.

## `src/ui/rucksack/BoxItemRuck.cpp`

No sites.

## `src/ui/rucksack/BoxItemSuteki.cpp`

No sites.

## `src/ui/rucksack/BoxItemSutekiEquip.cpp`

No sites.

## `src/ui/rucksack/BoxItemSutekiRuck.cpp`

No sites.

## `src/ui/rucksack/BoxPage.cpp`

No sites.

## `src/ui/rucksack/BoxPageRuck.cpp`

No sites.

## `src/ui/rucksack/BoxSuteki.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BoxSuteki::to_weapon` | zero-wrap | `case BOX_SUTEKI_STEP_SETTLE: if (--settle_timer != 0)` | settle_timer is u8: taken down from 0 it wraps to 255 and the test for 0 misses it | safe: guarded: the only way into BOX_SUTEKI_STEP_SETTLE is the step before, which sets timer = 3 as it moves there; the settle counts 2, 1, 0 and moves on |
| `BoxSuteki::from_weapon` | zero-wrap | `case BOX_SUTEKI_STEP_SETTLE: if (--settle_timer != 0)` | settle_timer is u8: taken down from 0 it wraps to 255 and the test for 0 misses it | safe: guarded: the only way into BOX_SUTEKI_STEP_SETTLE is the step before, which sets timer = 3 as it moves there; the settle counts 2, 1, 0 and moves on |

## `src/ui/rucksack/BoxSutekiWeapon.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BoxSutekiWeapon::fit_wonderful` | table-index | `slot = &slots[item - ITEM_BLUE_WONDERFUL]` | slots[item - ITEM_BLUE_WONDERFUL]: item (from item_id_get()) unchecked | safe: guarded: the cell fitted is the one SutekiCell::fit_request let through, whose item is tested to be ITEM_BLUE_WONDERFUL..ITEM_INDIGO_WONDERFUL (BOX_SUTEKI_FIT_PROMPT is set only there) |
| `BoxSutekiWeapon::picture_create` | table-index | `const char *palette = sWeaponPictures[index].palette` | sWeaponPictures[index]: index (from picture_index()) unchecked | safe: guarded: the weapon is the tool SutekiCell::press let through (item_class_get() is ITEM_CLASS_TOOL: ITEM_SICKLE..ITEM_CLIPPER but the Fishing Rod, ItemStack::item_class), and picture_index maps those eight to 0..7, sWeaponPictures' eight rows |
| `BoxSutekiWeapon::picture_create` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(sWeaponPictures[index].tiles))` | sWeaponPictures[index]: index (from picture_index()) unchecked | safe: guarded: the weapon is the tool SutekiCell::press let through (item_class_get() is ITEM_CLASS_TOOL: ITEM_SICKLE..ITEM_CLIPPER but the Fishing Rod, ItemStack::item_class), and picture_index maps those eight to 0..7, sWeaponPictures' eight rows |
| `BoxSutekiWeapon::picture_create` | table-index | `CellSprite *picture = sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 240, 120, sWeaponPictures[index].tiles, palette, 0, 0)` | sWeaponPictures[index]: index (from picture_index()) unchecked | safe: guarded: the weapon is the tool SutekiCell::press let through (item_class_get() is ITEM_CLASS_TOOL: ITEM_SICKLE..ITEM_CLIPPER but the Fishing Rod, ItemStack::item_class), and picture_index maps those eight to 0..7, sWeaponPictures' eight rows |
| `BoxSutekiWeapon::is_below_limit` | table-index | `return slots[item_id - ITEM_BLUE_WONDERFUL].is_below_limit()` | slots[item_id - ITEM_BLUE_WONDERFUL]: item_id unchecked | safe: guarded: its one caller, SutekiCell::fit_request, runs only after the cell's Wonderful range test |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_BLUE_WONDERFUL: tool->blue_count += count` | blue_count is u8 | safe: guarded: a stone is fitted only while slots_left() is above 0, so the stones fitted stay within the tool's slots (at most 10, five more per Indigo, whose own limit is 10: 60 in all), and one is taken off only from a slot with one fitted (BoxItemSuteki::press tests fitted) |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_GREEN_WONDERFUL: tool->green_count += count` | green_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_RED_WONDERFUL: tool->red_count += count` | red_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_YELLOW_WONDERFUL: tool->yellow_count += count` | yellow_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_ORANGE_WONDERFUL: tool->orange_count += count` | orange_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_PURPLE_WONDERFUL: tool->purple_count += count` | purple_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::wonderful_add` | small-counter | `case ITEM_INDIGO_WONDERFUL: tool->indigo_count += count` | indigo_count is u8 | safe: guarded: as blue_count |
| `BoxSutekiWeapon::picture_index` | small-counter | `case ITEM_BRUSH: case ITEM_MILKER: case ITEM_CLIPPER: value--` | value is unsigned char | safe: guarded: only ITEM_BRUSH, ITEM_MILKER and ITEM_CLIPPER (6..8) are taken down by one, to the picture rows after the fishing rod's missing one |

## `src/ui/rucksack/BoxTool.cpp`

No sites.

## `src/ui/rucksack/BoxTrunkEquip.cpp`

No sites.

## `src/ui/rucksack/BoxTrunkRuck.cpp`

No sites.

## `src/ui/rucksack/ConsoleArrow.cpp`

No sites.

## `src/ui/rucksack/ConsoleBase.cpp`

No sites.

## `src/ui/rucksack/ConsolePage.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ConsolePage::cell_get` | table-index | `return cells[index]` | cells[index]: index unchecked | safe: callers: every caller is a loop below the page's count (cells_alloc's) or ITEM_SLOTS_PER_PAGE, the count every page allocates |
| `ConsolePage::cell_set` | table-index | `cells[index] = cell` | cells[index]: index unchecked | safe: callers: the page builders set cells 0..ITEM_SLOTS_PER_PAGE - 1 of the array cells_alloc(12) made |

## `src/ui/rucksack/ConsoleTrunk.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ConsoleTrunk::page_array_resize` | small-counter | `pages_added = (u8)(pages_added + delta)` | pages_added is u8 | safe: callers: delta is the equipment page's +1 (BoxTrunkRuck) on a trunk of the rucksack's pages |
| `ConsoleTrunk::page_append` | table-index | `pages[pages_added] = added` | pages[pages_added]: pages_added unchecked | safe: callers: each builder (BoxTrunkRuck, BoxTrunkEquip, BoxTrunkStorage, BoxTrunkCook) appends exactly the pages page_array_create allotted, so pages_added stays below the array's length |
| `ConsoleTrunk::page_append` | small-counter | `pages_added = pages_added + 1` | pages_added is u8 | safe: callers: each builder appends exactly the pages page_array_create counted (BoxTrunkRuck, BoxTrunkEquip, BoxTrunkStorage, BoxTrunkCook) |
| `ConsoleTrunk::page_get` | table-index | `return pages[index]` | pages[index]: index unchecked | safe: callers: page is the trunk's cursor, which the arrows wrap within page_count, and page_select's callers (BoxTrunkCook) pass 0 or STAT_RUCKSACK_PAGES + 1, the Refrigerator's first page after the rucksack's pages and the equipment page (the Refrigerator has at least 3 pages, so it is inside the trunk) |

## `src/ui/rucksack/RuckButton.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `RuckButton::init` | table-index | `cell = cell_create_files(files[index & 0xff].tiles, "rom/pics/console/bin/button_eat.NCLR", files[index & 0xff].cells, files[index & 0xff].anims, 4, button_y(in` | files[index & 0xff]: index unchecked | safe: callers: RuckButton::array_create passes 0 and 1 (RUCK_BUTTON_COUNT 2) |

## `src/ui/rucksack/RuckItem.cpp`

No sites.

## `src/ui/rucksack/RuckItemEquip.cpp`

No sites.

## `src/ui/rucksack/box_drag_cell.cpp`

No sites.

## `src/ui/rucksack/box_trunk_storage.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `BoxTrunkStorage::title_name` | table-index | `name[strlen("rom/pics/console/bin/under_title0")] = kind == CONSOLE_KIND_QUALITY_IMPROVER ? QUALITY_IMPROVER_TITLE_DIGIT : (char)(BOX_TITLE_FIRST_DIGIT + kind)` | name[strlen ( " " )]: strlen unchecked | safe: guarded: strlen of a literal is a constant (33): the digit inside the path's own characters |
| `BoxTrunkStorage::box_picture_name` | table-index | `else names = boxes[material]` | boxes[material]: material unchecked | safe: data: variant is STAT_*_MATERIAL, which only game_stats_daily_refresh writes, with MATERIAL_LUMBER .. MATERIAL_MYTHIC_STONE (0..3), and the new game sets to 0; no script writes it |
| `BoxTrunkStorage::box_picture_name` | table-index | `return names[file]` | names[file]: file unchecked | safe: callers: every caller passes a CellFileKind constant |

## `src/ui/rucksack/console_background.cpp`

No sites.

## `src/ui/rucksack/console_return_button.cpp`

No sites.

## `src/ui/rucksack/console_sprites.cpp`

No sites.

## `src/ui/rucksack/drag_block.cpp`

No sites.

## `src/ui/rucksack/equip_page.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `EquipPage::EquipPage` | table-index | `cells[selected_slot].selected_set(1)` | cells[selected_slot]: selected_slot unchecked | safe: callers: game_selected_slot_get gives the selected toolbar slot, 0..3 of the four cells, or 0xFF for none, which the line above tests; the field's toolbar and this page (slot_select with a cell's own index) are all that set it |

## `src/ui/rucksack/item_cell.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ItemCell::stack_merge` | zero-wrap | `other->stack.count -= count` | other->stack.count is u16: taken down past 0 it wraps and the test for 0 misses it | bug: count is 1 (ItemCell's drag of one) or 0, which becomes other's whole count (capped to what fits below 99), so the take never passes other's count while that is 1 or more; but the storage screens' duplication puts a stack of 0 back in the selected slot (Player::held_item_sync_from_toolbar's BUG), and a drag of one from that stack of 0 leaves 65535 (code reading; the merge of two stacks of 0 is count-zero-merge). Every other retail writer keeps a stack 1 or more or resets it (items-and-rucksack.md For modders) |

## `src/ui/rucksack/item_circle.cpp`

No sites.

## `src/ui/rucksack/ruck.cpp`

No sites.

## `src/ui/rucksack/ruck_cell.cpp`

No sites.

## `src/ui/rucksack/ruck_drag_cell.cpp`

No sites.

## `src/ui/rucksack/storage_cell.cpp`

No sites.

## `src/ui/rucksack/suteki_background.cpp`

No sites.

## `src/ui/rucksack/suteki_cell.cpp`

No sites.

