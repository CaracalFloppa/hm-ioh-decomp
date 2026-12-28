# Boundary audit: menus

The checklist of the known bug classes for the files of [menus](../systems/menus.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/system/render/widget_list.cpp`

No sites.

## `src/ui/assets_book/ShisanMain.cpp`

No sites.

## `src/ui/assets_book/SubBalance.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubBalance::SubBalance` | calendar-wrap | `++display_year` | display_year moves with no wrap | safe: guarded: the shown year is capped at 255 before it is drawn (`value >= 255`); display_year itself is an unsigned long that only feeds that sum |
| `SubBalance::SubBalance` | table-index | `blit_screen = static_cast<GXScrFmtText *>(gfx_table->data_by_name(season_tiles.names[season]))` | names[season]: season (from game_date_season_get()) unchecked | safe: data: the first row's season is the date's (0..3, game_date_season_get) or Winter when the day turns over before 6:00 on day 0; each next row steps it down and wraps below 0 to Winter, so it stays 0..3 (four names) |
| `SubBalance::SubBalance` | calendar-wrap | `season_y += 5` | season_y moves with no wrap | safe: guarded: a tile row on the panel, no date: it starts at 4 and moves 5 rows for each of the four seasons |
| `SubBalance::SubBalance` | calendar-wrap | `year_y += 5` | year_y moves with no wrap | safe: guarded: a tile row on the panel, no date: it starts at 5 and moves 5 rows for each of the four seasons |

## `src/ui/assets_book/SubMine.cpp`

No sites.

## `src/ui/diary/DiaryButton.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DiaryButton::build_text` | table-index | `x = text_x(index, labels[index])` | labels[index]: index (from a field) unchecked | safe: callers: index is set once by init, whose one caller array_create passes its loop's 0..DIARY_BUTTON_COUNT - 1 (two labels) |
| `DiaryButton::build_text` | table-index | `text = manager->add_text(labels[this->index], x, y, 4, 1, style)` | labels[this -> index]: index (from a field) unchecked | safe: callers: as labels[index] above (array_create's 0..1) |

## `src/ui/diary/DiaryLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `DiaryLabel::build_record` | table-index | `texts[DIARY_TEXT_SEASON] = fonts->add_text(season_name_table[record->season], 128, y + 8, 4, 1, FONT_MENU_YELLOW)` | season_name_table[record -> season]: season unchecked | safe: guarded: DiaryScreen::slot_header_load keeps a record only when slot_record_is_valid passes (season 0..3, day 0..29, status 0..1) and marks any other one corrupted, which build never takes to build_record |
| `DiaryLabel::build_record` | table-index | `len = strlen(season_name_table[record->season])` | season_name_table[record -> season]: season unchecked | safe: guarded: as the season text above (slot_record_is_valid) |
| `DiaryLabel::build_record` | calendar-wrap | `day_x += (len + 2) * 8` | day_x moves with no wrap | safe: data: the day's x on the label, no date; the longest season name has six letters, so it reaches 72 (the small-counter row here) |
| `DiaryLabel::build_record` | small-counter | `day_x += (len + 2) * 8` | day_x is s8 | safe: data: the longest season name has six letters, so day_x reaches 8 + 8 * 8 = 72 (s8 to 127) |
| `DiaryLabel::refresh_date` | table-index | `texts[DIARY_TEXT_SEASON] = fonts->add_text(season_name_table[today.season], 128, y + 8, 4, 1, FONT_MENU_YELLOW)` | season_name_table[today . season]: season unchecked | safe: data: the live date's season is 0..3 (game_day_index_to_date makes it (index % 120) / 30, date_reset 0); DATE_SET would take a script's value, and no retail script calls it |
| `DiaryLabel::refresh_date` | table-index | `len = strlen(season_name_table[today.season])` | season_name_table[today . season]: season unchecked | safe: data: as the live season text above |
| `DiaryLabel::refresh_date` | calendar-wrap | `day_x += (len + 2) * 8` | day_x moves with no wrap | safe: data: the day's x on the label, no date; the longest season name has six letters, so it reaches 72 (the small-counter row here) |
| `DiaryLabel::refresh_date` | small-counter | `day_x += (len + 2) * 8` | day_x is s8 | safe: data: as in build_record (six letters at most: day_x 72) |

## `src/ui/diary/SubDiary.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubDiary::heart_row_draw` | table-index | `screen_entries_copy( gfx_table->data_by_name(green == true ? "diary_heart_g.knsc" : "diary_heart_r.knsc"), &screen[x + (y << 5)], 1, 1)` | screen[x + ( y << 5 )]: x, y unchecked | safe: callers: its four callers draw the rows at (4, 8), (19, 8), (4, 16) and (19, 16) with heart_count's 0..10 hearts (HEART_ROW_HEARTS): entries up to 16 * 32 + 28 of BG_SCREEN_ENTRIES |

## `src/ui/diary/diary_message_row.cpp`

No sites.

## `src/ui/diary/diary_return_button.cpp`

No sites.

## `src/ui/field/MiniMap.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `MiniMap::draw_clock` | table-index | `blit_part(bg_parts[clock_part(HUD_CLOCK_SEASONS, today.season)], 21, 20, 3, 2)` | bg_parts[clock_part ( HUD_CLOCK_SEASONS , today . season )]: clock_part, season unchecked | safe: data: the date's season is 0..3 (as SubEvent's card): cells 14..17 of MINIMAP_BG_PARTS (75) |
| `MiniMap::draw_clock` | table-index | `blit_part(bg_parts[clock_part(HUD_CLOCK_WEEKDAYS, today.weekday)], 28, 20, 2, 2)` | bg_parts[clock_part ( HUD_CLOCK_WEEKDAYS , today . weekday )]: clock_part, weekday unchecked | safe: data: every date write recomputes the weekday with game_date_weekday (0..6): cells 18..24 |
| `MiniMap::draw_clock` | table-index | `blit_part(bg_parts[hud_clock_minute_tens(clock)], 26, 22, 1, 2)` | bg_parts[hud_clock_minute_tens ( clock )]: hud_clock_minute_tens unchecked | safe: data: the game clock is kept as seconds of the day and turned back into hour and minute (game_clock_seconds_to_hhmm), so the minute is 0..59: cells 0..5, the digits |
| `MiniMap::draw_clock` | table-index | `blit_part(bg_parts[weather_part], 29, 22, 3, 2)` | bg_parts[weather_part]: weather_part (from clock_part()) unchecked | safe: data: weather_get returns a Weather, 0..7 (WEATHER_COUNT 8): cells 25..32 |
| `MiniMap::clear_block` | table-index | `for (i = 0; i < h; i++) MI_CpuFill8(&bg_screen_buffers[SUB_LAYER_BG1][bg_screen_entry(x, y) + i * BG_SCREEN_WIDTH], 0, w * 2)` | bg_screen_buffers[bg_screen_entry ( x , y ) + i * BG_SCREEN_WIDTH]: bg_screen_entry, x, y unchecked | safe: callers: its one caller, the gauge draw, clears GAUGE_CELLS (15) cells from tile (3, 20) or (3, 22) for 2 rows: entries up to 3 + 23 * 32 + 15 of 2048 |
| `road_color_set` | table-index | `if (GameState::instance()->stat_get(stat) < BUILD_DONE) MIi_CpuCopy16(&road_colors[1], (GXRgb *)(HW_DB_BG_PLTT + road_palette_offsets[road]), 2)` | road_palette_offsets[road]: road unchecked | safe: callers: its one caller, set_road_colors, passes the eight MINIMAP_ROAD_* constants, 0..7 (eight offsets) |
| `road_color_set` | table-index | `else MIi_CpuCopy16(&road_colors[0], (GXRgb *)(HW_DB_BG_PLTT + road_palette_offsets[road]), 2)` | road_palette_offsets[road]: road unchecked | safe: callers: as above (the eight MINIMAP_ROAD_* constants) |

## `src/ui/field/PlayerEquipmentIcon.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `PlayerEquipmentIcon::slot_install` | table-index | `slots[slot].item_id = stack->item_id` | slots[slot]: slot unchecked | safe: data: its callers pass 0..3: the constructor's, picked_stack_store's, item_helpers' and TOOLBAR_REFRESH's loops over the four slots, pick_up_animal and FISH_CATCH_TO_TOOLBAR after first_empty_slot tested >= 0, and the scripts' TOOLBAR_STORE_HELD / _RAISE, whose Script.bin arguments are STACK_FIND's slot, a variable tested against -1 or PLAYER_THROW_TO's selected slot (a walk of all 101 calls; toolbar-stores). With -1 it writes the record before slots[0]: the 8 bytes before the toolbar in Player (the end of unk_3A4, which no code reads), the toolbar's vtable and frame cells |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `toolbar_slot = &slots[slot]` | slots[slot]: slot unchecked | safe: callers: its one caller, slot_install, passes its own slot (0..3, as there) |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES] = new ("PlayerEquipmentIcon.cpp(295)") u8[tiles_size]` | icon_files[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_PALETTE] = new ("PlayerEquipmentIcon.cpp(296)") u8[palette_size]` | icon_files[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `bank->read(segment, tiles_size, toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES])` | icon_files[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `bank->read(segment + 1, palette_size, toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_PALETTE])` | icon_files[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `toolbar_slot->icon[icon_index] = item_icon_sprite_create( item_id, toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES], toolbar_slot->icon_files[icon_index` | icon[icon_index]: icon_index (from the parameter icon) unchecked; icon_files[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::item_icon_create` | table-index | `toolbar_slot->icon[icon_index]->set_depth(4)` | icon[icon_index]: icon_index (from the parameter icon) unchecked | safe: callers: its one caller, slot_install, passes icon 0, and 1 for the Alexandrite's second icon: the TOOLBAR_SLOT_ICONS two |
| `PlayerEquipmentIcon::slot_teardown` | table-index | `PlayerToolbarSlot *toolbar_slot = &slots[slot]` | slots[slot]: slot unchecked | bug: a left-over pick-up (Player::action_cancel's BUG) put away before any slot was used, or thrown into a bin with none selected, comes here with 0xFF: slots[-1], a data abort. Otherwise slot is 0..3: the loops pass 0..3; TOOL_USE_UP tests the selection against 0xFF; the use-up and put-back paths pass the slot they took the item from; PLAYER_EXEC_PUT_IN passes equipped_slot, which every path that fills the hand sets (pick_up_animal, the take-out, slots_swap, TOOLBAR_STORE_HELD_RAISE, the fish catch, the field's load from the selection); the toss, the dog's put-down and the stow pass toolbar_slot_selected() with an animal in the hand, which pick_up_animal selected, and every path that clears the selection to 0xFF also empties the hand (HELD_PUT_AWAY, TOOL_USE_UP, the takes; bug_proofs.md's throw flight). Slot -1 deletes the word in Player just before the toolbar (the end of unk_3A4) and the toolbar's vtable, and frees its frame cells (toolbar-edges tears slot 1 down) |
| `PlayerEquipmentIcon::slots_swap` | table-index | `MI_CpuCopy8(&slots[first], &saved, sizeof(PlayerToolbarSlot))` | slots[first]: first unchecked | safe: callers: its one caller, PLAYER_EXEC_SLOT_SWAP, passes swap_second_slot (slot_hit_test's 0..3 hit or a face button's slot) and pressed_slot, which slot_press_handler sets to a non-empty 0..3 slot together with PLAYER_TAP_SLOT_KEY / _TOUCH, the only states that lead to a swap (toolbar-edges swaps 0 and 2, 3 and 2) |
| `PlayerEquipmentIcon::slots_swap` | table-index | `MI_CpuCopy8(&slots[second], &slots[first], sizeof(PlayerToolbarSlot))` | slots[second]: second unchecked; slots[first]: first unchecked | safe: callers: its one caller, PLAYER_EXEC_SLOT_SWAP, passes swap_second_slot (slot_hit_test's 0..3 hit or a face button's slot) and pressed_slot, which slot_press_handler sets to a non-empty 0..3 slot together with PLAYER_TAP_SLOT_KEY / _TOUCH, the only states that lead to a swap (toolbar-edges swaps 0 and 2, 3 and 2) |
| `PlayerEquipmentIcon::slots_swap` | table-index | `MI_CpuCopy8(&saved, &slots[second], sizeof(PlayerToolbarSlot))` | slots[second]: second unchecked | safe: callers: its one caller, PLAYER_EXEC_SLOT_SWAP, passes swap_second_slot (slot_hit_test's 0..3 hit or a face button's slot) and pressed_slot, which slot_press_handler sets to a non-empty 0..3 slot together with PLAYER_TAP_SLOT_KEY / _TOUCH, the only states that lead to a swap (toolbar-edges swaps 0 and 2, 3 and 2) |
| `PlayerEquipmentIcon::count_digits_place` | table-index | `digit_cell = count_digit[0][index]` | count_digit[index]: index unchecked | safe: callers: its one caller, count_digits_update, passes its loop's slot, 0..TOOLBAR_SLOT_COUNT - 1 |
| `PlayerEquipmentIcon::count_digits_place` | table-index | `digit_cell = count_digit[1][index]` | count_digit[index]: index unchecked | safe: callers: its one caller, count_digits_update, passes its loop's slot, 0..TOOLBAR_SLOT_COUNT - 1 |

## `src/ui/field/PlayerMenuIcon.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `FieldMenuTab::update` | small-counter | `index = (u16)(index + base)` | index is u16 | safe: guarded: both terms are constants (a TAB_FRAME_* frame and 0 or TAB_FRAMES_LEFT_HANDED); nothing counts |
| `FieldMenuRowButton::update` | table-index | `row_offset = label_x[LANGUAGE_ENGLISH][index]` | label_x[index]: index unchecked | safe: callers: PlayerMenuIcon's constructor builds the rows with index 0..PLAYER_MENU_ROW_COUNT - 1 (four columns) |

## `src/ui/field/SubEvent.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubEvent::SubEvent` | table-index | `card_gfx = (u8 *)file.load_all(card_paths[date.season])` | card_paths[date . season]: season unchecked | safe: data: the saved date's season is 0..3 (SEASON_COUNT 4, card_paths has 7): game_day_index_to_date makes it (index % 120) / 30, date_reset 0; DATE_SET would take a script's value, and no retail script calls it |
| `SubEvent::SubEvent` | table-index | `GXS_LoadBGPltt(card_gfx_table->data_by_name(card_palettes[card]), 0x40, card_gfx_table->size_by_name(card_palettes[card]))` | card_palettes[card]: card (from a field) unchecked | safe: data: index is the season (0..3, as the card_paths row) or one of the constant cards 4..6 (EVENT_CARDS 7) |
| `SubEvent::SubEvent` | table-index | `GXS_LoadBG1Char(card_gfx_table->data_by_name(bg_chars[layer]), 0x2800, card_gfx_table->size_by_name(bg_chars[layer]))` | bg_chars[layer]: layer (from a field) unchecked | safe: data: row is the season * 2 (0..6) or a constant card's * 2 (8..12), and the frame's row + 1 at most 13 (14 entries); the season as the card_paths row |
| `SubEvent::SubEvent` | table-index | `MI_CpuCopy32(card_gfx_table->data_by_name(bg_screens[layer]), bg_screen_buffers[SUB_LAYER_BG1], card_gfx_table->size_by_name(bg_screens[layer]))` | bg_screens[layer]: layer (from a field) unchecked | safe: data: as bg_chars[row] above (row at most 12, 14 entries) |
| `SubEvent::SubEvent` | table-index | `GXS_LoadBG1Char(card_gfx_table->data_by_name(bg_chars[layer]), 0x6c00, card_gfx_table->size_by_name(bg_chars[layer]))` | bg_chars[layer]: layer (from a field) unchecked | safe: data: the frame's row: the card's row + 1, at most 13 (14 entries) |
| `SubEvent::SubEvent` | table-index | `GXS_LoadBG2Scr(card_gfx_table->data_by_name(bg_screens[layer]), 0, card_gfx_table->size_by_name(bg_screens[layer]))` | bg_screens[layer]: layer (from a field) unchecked | safe: data: as the frame's bg_chars[row] above (at most 13, 14 entries) |

## `src/ui/item_detail_base.cpp`

No sites.

## `src/ui/menu_widget.cpp`

No sites.

## `src/ui/name_entry/SubNameBirth.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubNameBirth::SubNameBirth` | table-index | `picture_gfx = (u8 *)file.load_all(picture_files[type])` | picture_files[type]: type unchecked | safe: callers: its two callers pass a SubNameBirthType 0..9, inside the ten-entry tables: InputScreen's constructor one per input mode (SUB_NAME_BIRTH_COW_S when no case names the mode), InputBirthday's SUB_NAME_BIRTH_HERO or SUB_NAME_BIRTH_HEROINE by STAT_PLAYER_IS_GIRL |
| `SubNameBirth::SubNameBirth` | table-index | `palette = static_cast<const GXRgb *>(picture_gfx_table->data_by_name(picture_palettes[type]))` | picture_palettes[type]: type unchecked | safe: callers: its two callers pass a SubNameBirthType 0..9, inside the ten-entry tables: InputScreen's constructor one per input mode (SUB_NAME_BIRTH_COW_S when no case names the mode), InputBirthday's SUB_NAME_BIRTH_HERO or SUB_NAME_BIRTH_HEROINE by STAT_PLAYER_IS_GIRL |
| `SubNameBirth::SubNameBirth` | table-index | `size = picture_gfx_table->size_by_name(picture_palettes[type])` | picture_palettes[type]: type unchecked | safe: callers: its two callers pass a SubNameBirthType 0..9, inside the ten-entry tables: InputScreen's constructor one per input mode (SUB_NAME_BIRTH_COW_S when no case names the mode), InputBirthday's SUB_NAME_BIRTH_HERO or SUB_NAME_BIRTH_HEROINE by STAT_PLAYER_IS_GIRL |
| `SubNameBirth::SubNameBirth` | table-index | `characters = static_cast<const GXCharFmt16 *>( picture_gfx_table->data_by_name(picture_characters[type]))` | picture_characters[type]: type unchecked | safe: callers: its two callers pass a SubNameBirthType 0..9, inside the ten-entry tables: InputScreen's constructor one per input mode (SUB_NAME_BIRTH_COW_S when no case names the mode), InputBirthday's SUB_NAME_BIRTH_HERO or SUB_NAME_BIRTH_HEROINE by STAT_PLAYER_IS_GIRL |
| `SubNameBirth::SubNameBirth` | table-index | `size = picture_gfx_table->size_by_name(picture_characters[type])` | picture_characters[type]: type unchecked | safe: callers: its two callers pass a SubNameBirthType 0..9, inside the ten-entry tables: InputScreen's constructor one per input mode (SUB_NAME_BIRTH_COW_S when no case names the mode), InputBirthday's SUB_NAME_BIRTH_HERO or SUB_NAME_BIRTH_HEROINE by STAT_PLAYER_IS_GIRL |
| `SubNameBirth::update` | table-index | `corner = &place.by_type[picture_type]` | by_type[picture_type]: picture_type (from a field) unchecked | safe: guarded: the switch on type reaches it only for the eight animated types SUB_NAME_BIRTH_DOG .. SUB_NAME_BIRTH_SHEEP_L (2..9), inside the ten rows |
| `SubNameBirth::update` | table-index | `name = picture_screens[picture_type]` | picture_screens[picture_type]: picture_type (from a field) unchecked | safe: guarded: the switch on type reaches it only for the eight animated types SUB_NAME_BIRTH_DOG .. SUB_NAME_BIRTH_SHEEP_L (2..9), inside the ten rows |
| `SubNameBirth::update` | table-index | `screen_entries_copy( picture_gfx_table->data_at(anim_frame + picture_gfx_table->index_by_name(name)), bg_screen_buffers[SUB_LAYER_BG1] + screen_entry, size.by_t` | by_type[picture_type]: picture_type (from a field) unchecked | safe: guarded: the switch on type reaches it only for the eight animated types SUB_NAME_BIRTH_DOG .. SUB_NAME_BIRTH_SHEEP_L (2..9), inside the ten rows |

## `src/ui/sprite_screen.cpp`

No sites.

## `src/ui/sub_bg_scroll.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubBgScroll::update` | small-counter | `bg3_offset_x -= 1` | bg3_offset_x is u16 | safe: guarded: the wrap is the scroll: the BG offset register keeps the low 9 bits, so 0 - 1 = 0xFFFF shows as 511, the pixel before 0 on the 512-px plane |
| `SubBgScroll::update` | small-counter | `bg3_offset_y -= 1` | bg3_offset_y is u16 | safe: guarded: as bg3_offset_x (9 bits of the offset) |

## `src/ui/sub_screen_base.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `SubScreenBase::draw_number` | table-index | `screen_entries_copy(gfx_table->data_at(first_digit + digit), bg_screen_buffers[layer] + bg_screen_entry(x - 2, y), width, height)` | bg_screen_buffers[layer]: layer unchecked | safe: callers: every caller (SubDiary, SubAnimal, SubShisanMain) passes layer 1 (BG_SCREEN_BUFFERS 4) |
| `SubScreenBase::draw_number` | table-index | `screen_entries_copy(gfx_table->data_at(first_digit + digit), bg_screen_buffers[layer] + bg_screen_entry(x - 1, y), width, height)` | bg_screen_buffers[layer]: layer unchecked | safe: callers: as above (layer 1) |
| `SubScreenBase::draw_number` | table-index | `screen_entries_copy(gfx_table->data_at(first_digit + ones), bg_screen_buffers[layer] + bg_screen_entry(x, y), width, height)` | bg_screen_buffers[layer]: layer unchecked | safe: callers: as above (layer 1) |

