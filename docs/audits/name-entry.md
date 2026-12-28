# Boundary audit: name-entry

The checklist of the known bug classes for the files of [name-entry](../systems/name-entry.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/ui/name_entry/InputBirthday.cpp`

No sites.

## `src/ui/name_entry/InputBirthdayDay.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputBirthdayDay::init` | table-index | `font->text_token_decode((unsigned char *)digit_text_tokens[digit], &glyph, &token_kind)` | digit_text_tokens[digit]: digit (from a field) unchecked | safe: guarded: index is 0..29 (array_create's loop over SEASON_DAY_COUNT) and the tens digit is read only from day 10 on, so digit = (index + 1) / 10 is 1..3 of the ten digit tokens |

## `src/ui/name_entry/InputBirthdaySeason.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputBirthdaySeason::init` | table-index | `tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_files[i].tiles))` | s_files[i]: i (from a field) unchecked | safe: guarded: i and index are the season cell's index, 0..3 from array_create's loop over SEASON_COUNT, and s_files has SEASON_COUNT rows |
| `InputBirthdaySeason::init` | table-index | `palette = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_files[this->index].palette))` | s_files[this -> index]: index unchecked | safe: guarded: i and index are the season cell's index, 0..3 from array_create's loop over SEASON_COUNT, and s_files has SEASON_COUNT rows |
| `InputBirthdaySeason::init` | table-index | `sprite = sprite_create_screen_named(tiles, palette, (u8)(x() + 16), (u8)(y() + 8), s_files[i].tiles, s_files[i].palette, 0, 0)` | s_files[i]: i (from a field) unchecked | safe: guarded: i and index are the season cell's index, 0..3 from array_create's loop over SEASON_COUNT, and s_files has SEASON_COUNT rows |

## `src/ui/name_entry/InputScreen.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputScreen::update` | zero-wrap | `if (--confirm_timer == 0) state = INPUT_SCREEN_DONE` | confirm_timer is u8: taken down from 0 it wraps to 255 and the test for 0 misses it | safe: guarded: the screen enters INPUT_SCREEN_CONFIRMING only through confirm(), which sets confirm_timer to INPUT_SCREEN_CONFIRM_FRAMES (10) first, and the countdown leaves the state at 0, so it never goes below 1 here |

## `src/ui/name_entry/InputScreenDisp.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputScreenDisp::name_build` | table-index | `name[count] = 0` | name[count]: count unchecked | safe: guarded: name is allocated with count + 1 characters three lines above, so name[count] is its last |

## `src/ui/name_entry/InputScreenDispChar.cpp`

No sites.

## `src/ui/name_entry/InputScreenKeyBoardChar.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputScreenKeyBoardChar::key_pos_x` | divide | `return (gap + KEY_SIZE) * (key % columns) + left` | by columns | safe: guarded: columns is KEY_BLOCK_COLUMNS or KEY_EDIT_COLUMNS, constants above 0 |
| `InputScreenKeyBoardChar::key_pos_y` | divide | `return (key - first) / columns * 17 + 72` | by columns | safe: guarded: columns is KEY_BLOCK_COLUMNS or KEY_EDIT_COLUMNS, constants above 0 |

## `src/ui/name_entry/InputScreenKeyMode.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputScreenKeyMode::init` | table-index | `tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_tiles[index]))` | s_tiles[index]: index unchecked | safe: guarded: index is the key-mode button's, 0..1 from array_create's loop over KEY_MODE_BUTTONS, and s_tiles has KEY_MODE_BUTTONS (2) |
| `InputScreenKeyMode::init` | table-index | `sprite = sprite_create_screen_named(tiles, palette, 18, (short)(button_y(this->index) + 9), s_tiles[index], s_palette, 0, 0)` | s_tiles[index]: index unchecked | safe: guarded: index is the key-mode button's, 0..1 from array_create's loop over KEY_MODE_BUTTONS, and s_tiles has KEY_MODE_BUTTONS (2) |

## `src/ui/name_entry/input_birthday_bg.cpp`

No sites.

## `src/ui/name_entry/input_birthday_button.cpp`

No sites.

## `src/ui/name_entry/input_birthday_date.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputBirthdayDate::day_set` | table-index | `font->text_token_decode((unsigned char *)digit_text_tokens[(this->day + 1) % 10], &glyph, &token_kind)` | digit_text_tokens[( this -> day + 1 ) % 10]: day unchecked | safe: guarded: day is the day cell's index (InputBirthdayDay::apply), 0..29 from array_create's loop over SEASON_DAY_COUNT, so (day + 1) % 10 is 0..9 of the ten digit tokens |
| `InputBirthdayDate::day_set` | table-index | `font->text_token_decode((unsigned char *)digit_text_tokens[(this->day + 1) / 10], &glyph, &token_kind)` | digit_text_tokens[( this -> day + 1 ) / 10]: day unchecked | safe: guarded: day is the day cell's index (InputBirthdayDay::apply), 0..29 from array_create's loop over SEASON_DAY_COUNT, so (day + 1) / 10 is 0..3 of the ten digit tokens |
| `InputBirthdayDate::season_set` | table-index | `for (j = 0; j < strlen(season_name_table[this->season]); j++)` | season_name_table[this -> season]: season unchecked | safe: guarded: season is the season cell's index (InputBirthdaySeason::apply), 0..3 from array_create's loop over SEASON_COUNT, inside season_name_table's 20 |
| `InputBirthdayDate::season_set` | table-index | `font->text_token_decode((unsigned char *)season_name_table[this->season] + j, &glyph, &token_kind)` | season_name_table[this -> season]: season unchecked | safe: guarded: season is the season cell's index (InputBirthdaySeason::apply), 0..3 from array_create's loop over SEASON_COUNT, inside season_name_table's 20 |

## `src/ui/name_entry/input_birthday_ok.cpp`

No sites.

## `src/ui/name_entry/input_screen_bg.cpp`

No sites.

## `src/ui/name_entry/input_screen_keyboard.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `InputScreenKeyboard::render` | table-index | `BillboardDrawList::instance()->submit(key_sheets[mode])` | key_sheets[mode]: mode unchecked | safe: guarded: mode starts at 0 and mode_set takes only a key-mode button's index (InputScreenKeyMode::press: 0..1), inside key_sheets[KEY_MODES] (2) |
| `InputScreenKeyboard::key_press` | table-index | `display->char_insert(s_keys[mode][index], mode, index)` | s_keys[mode]: mode unchecked | safe: guarded: mode starts at 0 and mode_set takes only a key-mode button's index (InputScreenKeyMode::press: 0..1), inside s_keys' KEY_MODES (2) rows |

## `src/ui/name_entry/input_screen_ok.cpp`

No sites.

