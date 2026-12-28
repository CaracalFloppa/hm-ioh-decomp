# Boundary audit: title-and-opening

The checklist of the known bug classes for the files of [title-and-opening](../systems/title-and-opening.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/ui/title/10thLogo.cpp`

No sites.

## `src/ui/title/LanguageButton.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `LanguageButton::init` | table-index | `for (i = 0; i < ARRAY_COUNT(s_cell_files[this->answer]); i++)` | s_cell_files[this -> answer]: answer unchecked | safe: callers: answer is init's argument, and its one caller, LanguageButton::array_create, passes 0..LANGUAGE_ANSWER_COUNT - 1 (yes, no): s_cell_files' 2 rows |
| `LanguageButton::init` | table-index | `name = s_cell_files[this->answer][i]` | s_cell_files[this -> answer]: answer unchecked | safe: callers: answer is init's argument, and its one caller, LanguageButton::array_create, passes 0..LANGUAGE_ANSWER_COUNT - 1 (yes, no): s_cell_files' 2 rows |
| `LanguageButton::init` | table-index | `cell = cell_create_data_animated( cell_files[CELL_TILE_FILE_TILES], this->window->palette_get(), cell_files[CELL_TILE_FILE_CELLS], cell_files[CELL_TILE_FILE_ANI` | s_cell_files[this -> answer]: answer unchecked | safe: callers: answer is init's argument, and its one caller, LanguageButton::array_create, passes 0..LANGUAGE_ANSWER_COUNT - 1 (yes, no): s_cell_files' 2 rows |

## `src/ui/title/LanguageLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `LanguageLabel::init` | table-index | `rect_set(s_positions[language].x, s_positions[language].y, 90, 26)` | s_positions[language]: language unchecked | safe: callers: language is init's argument, and its one caller, LanguageLabel::array_create, passes 0..LANGUAGE_COUNT - 1: s_positions' 5 rows |

## `src/ui/title/LanguageMain.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `LanguageMain::select` | table-index | `active_window = windows[language]` | windows[language]: language unchecked | safe: callers: its one caller, LanguageLabel::not_touching, passes its label's language, 0..LANGUAGE_COUNT - 1 from LanguageLabel::array_create: the 5 windows |

## `src/ui/title/LanguageWindow.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `LanguageWindow::LanguageWindow` | table-index | `for (i = 0; i < ARRAY_COUNT(s_cell_files[language]); i++)` | s_cell_files[language]: language unchecked | safe: callers: language is the constructor's argument, and its one caller, the LanguageMain constructor, passes its loop's 0..4 over the 5 windows: s_cell_files' LANGUAGE_COUNT rows |
| `LanguageWindow::LanguageWindow` | table-index | `size = this->gfx_table->size_by_name(s_cell_files[language][i])` | s_cell_files[language]: language unchecked | safe: callers: language is the constructor's argument, and its one caller, the LanguageMain constructor, passes its loop's 0..4 over the 5 windows: s_cell_files' LANGUAGE_COUNT rows |
| `LanguageWindow::LanguageWindow` | table-index | `MI_CpuCopy8(gfx_table->data_by_name(s_cell_files[language][i]), cell_files[i], size)` | s_cell_files[language]: language unchecked | safe: callers: language is the constructor's argument, and its one caller, the LanguageMain constructor, passes its loop's 0..4 over the 5 windows: s_cell_files' LANGUAGE_COUNT rows |
| `LanguageWindow::LanguageWindow` | table-index | `cell = cell_create_data_animated( cell_files[CELL_TILE_FILE_TILES], palette, cell_files[CELL_TILE_FILE_CELLS], cell_files[CELL_TILE_FILE_ANIMS], s_cell_files[la` | s_cell_files[language]: language unchecked | safe: callers: language is the constructor's argument, and its one caller, the LanguageMain constructor, passes its loop's 0..4 over the 5 windows: s_cell_files' LANGUAGE_COUNT rows |

## `src/ui/title/LicenseLogo.cpp`

No sites.

## `src/ui/title/MMVLogo.cpp`

No sites.

## `src/ui/title/NATLogo.cpp`

No sites.

## `src/ui/title/OpeningScreen.cpp`

No sites.

## `src/ui/title/Staffroll.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `Staffroll::row_spawn` | table-index | `rows[index].text = MessageManager::instance()->create_text(line, 0, 212, MSG_MODE_INSTANT, FONT_BLACKBACK_WHITE, 1)` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_spawn` | table-index | `rows[index].present = true` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_spawn` | table-index | `rows[index].stops = 0` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_spawn` | table-index | `rows[index].stops = 1` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_spawn` | table-index | `rows[index].target_y = closing_line_index * STAFFROLL_CLOSING_PITCH + STAFFROLL_CLOSING_TOP` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_spawn` | table-index | `rows[index].hold_frames = STAFFROLL_CLOSING_HOLD` | rows[index]: index (from row_free_index()) unchecked | safe: guarded: row_free_index returns an index its loop over ARRAY_COUNT(rows) found, or 0: always one of the 14 rows (with none free it is row 0 in use, overwritten: For modders) |
| `Staffroll::row_drop` | table-index | `if (!rows[index].present) return` | rows[index]: index unchecked | safe: guarded: its callers are rows_release_all's and rows_animate's loops over i < ARRAY_COUNT(rows), the 14 rows |
| `Staffroll::row_drop` | table-index | `rows[index].text->release = 1` | rows[index]: index unchecked | safe: guarded: its callers are rows_release_all's and rows_animate's loops over i < ARRAY_COUNT(rows), the 14 rows |
| `Staffroll::row_drop` | table-index | `rows[index].text = 0` | rows[index]: index unchecked | safe: guarded: its callers are rows_release_all's and rows_animate's loops over i < ARRAY_COUNT(rows), the 14 rows |
| `Staffroll::row_drop` | table-index | `rows[index].stops = 0` | rows[index]: index unchecked | safe: guarded: its callers are rows_release_all's and rows_animate's loops over i < ARRAY_COUNT(rows), the 14 rows |
| `Staffroll::row_drop` | table-index | `rows[index].present = false` | rows[index]: index unchecked | safe: guarded: its callers are rows_release_all's and rows_animate's loops over i < ARRAY_COUNT(rows), the 14 rows |

## `src/ui/title/TitleBack.cpp`

No sites.

## `src/ui/title/TitleLabel.cpp`

No sites.

## `src/ui/title/TitleMain.cpp`

No sites.

## `src/ui/title/WifiInit.cpp`

No sites.

## `src/ui/title/language_back.cpp`

No sites.

## `src/ui/title/title_fade.cpp`

No sites.

## `src/ui/title/title_logo.cpp`

No sites.

## `src/ui/title/title_scene.cpp`

No sites.

