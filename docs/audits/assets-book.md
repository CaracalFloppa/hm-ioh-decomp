# Boundary audit: assets-book

The checklist of the known bug classes for the files of [assets-book](../systems/assets-book.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/ui/assets_book/ShisanAnimal.cpp`

No sites.

## `src/ui/assets_book/ShisanAnimalLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanAnimalLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (slide_up_begin / slide_down_begin: velocity -15 / +15, accel +2 / -2), 48 pixels, one row; top_y stays a screen y |
| `ShisanAnimalLabel::set_animal` | table-index | `record = &GameState::instance()->animals[animal_index]` | animals[animal_index]: animal_index unchecked | safe: callers: set_animal sets animal_index from its argument, an entry of the list's animal_indices, which ShisanAnimalList::build_animal_indices fills with record numbers below ANIMAL_RECORD_COUNT; build_stress and build_mental_icon run only from set_animal |
| `ShisanAnimalLabel::build_stress` | table-index | `record = &GameState::instance()->animals[animal_index]` | animals[animal_index]: animal_index unchecked | safe: callers: set_animal sets animal_index from its argument, an entry of the list's animal_indices, which ShisanAnimalList::build_animal_indices fills with record numbers below ANIMAL_RECORD_COUNT; build_stress and build_mental_icon run only from set_animal |
| `ShisanAnimalLabel::build_mental_icon` | table-index | `unsigned char state = GameState::instance()->animals[animal_index].condition` | animals[animal_index]: animal_index unchecked | safe: callers: set_animal sets animal_index from its argument, an entry of the list's animal_indices, which ShisanAnimalList::build_animal_indices fills with record numbers below ANIMAL_RECORD_COUNT; build_stress and build_mental_icon run only from set_animal |

## `src/ui/assets_book/ShisanAnimalList.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanAnimalList::ShisanAnimalList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_back` | table-index | `rows[spare].set_animal((animal_indices + first)[-1])` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_back` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_forward` | table-index | `rows[spare].set_animal((animal_indices + first)[ANIMAL_LIST_VISIBLE])` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::scroll_forward` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is ANIMAL_LIST_VISIBLE when the list is built (rows holds ANIMAL_LIST_ROWS) and moves only as (spare + 1) % ANIMAL_LIST_ROWS or (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS, so it stays in 0..ANIMAL_LIST_ROWS - 1; the 0xFF of a list of three or fewer animals is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanAnimalList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare (from a field) unchecked | safe: guarded: slide_end returns unless the spare slot equals `slot`, the finished row's own ring index (0..3, the rows' array_create loop); the 0xFF of a list with no spare row never equals one |
| `ShisanAnimalList::build_animal_indices` | table-index | `animal_indices[filled] = i` | animal_indices[filled]: filled counted up in a loop that only the data ends | safe: guarded: `animal_indices` is allocated with category_count() entries, and filled counts the same records (animal_category_count counts the records in use of the tab's types, the range type_in_category tests) |

## `src/ui/assets_book/ShisanAnimalMenu.cpp`

No sites.

## `src/ui/assets_book/ShisanAnimalMenuTab.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanAnimalMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_files[this->index][SHISAN_ANIMAL_BODY_EMPTY]))` | s_body_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_ANIMAL_PALETTE_EMPTY]))` | s_body_palettes[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `body[1] = sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][SHISAN_ANIMAL_BODY_EMPTY], s_body_palettes[idx][SHISAN_ANI` | s_body_files[idx]: idx (from a field) unchecked; s_body_palettes[idx]: idx (from a field) unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_files[this->index][i]))` | s_body_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name( s_body_palettes[this->index][SHISAN_ANIMAL_PALETTE_FILLED]))` | s_body_palettes[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `body[i] = sprite_create_screen_named( tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][i], s_body_palettes[idx][SHISAN_ANIMAL_PALETTE_FILLED], 0` | s_body_files[idx]: idx (from a field) unchecked; s_body_palettes[idx]: idx (from a field) unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_title_files[this->index]))` | s_title_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |
| `ShisanAnimalMenuTab::init` | table-index | `title = sprite_create_screen_named(tiles, palette, 128, 40, s_title_files[this->index], palette_name, 0, 0)` | s_title_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_TAB_COUNT (4), the tables' first dimension |

## `src/ui/assets_book/ShisanArrow.cpp`

No sites.

## `src/ui/assets_book/ShisanBasePart.cpp`

No sites.

## `src/ui/assets_book/ShisanCook.cpp`

No sites.

## `src/ui/assets_book/ShisanCookLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanCookLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (slide_up_begin / slide_down_begin: velocity -12 / +12, accel +2 / -2), 36 pixels, one row; top_y stays a screen y |

## `src/ui/assets_book/ShisanCookList.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanCookList::ShisanCookList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_back` | table-index | `rows[spare].set_recipe((ids + first)[-1])` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_back` | table-index | `row = &rows[spare & 0xff]` | rows[spare & 0xff]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_forward` | table-index | `rows[spare].set_recipe((ids + first)[COOK_LIST_VISIBLE])` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::scroll_forward` | table-index | `row = &rows[spare & 0xff]` | rows[spare & 0xff]: spare unchecked | safe: guarded: `spare` is COOK_LIST_VISIBLE when the list is built (rows holds COOK_LIST_ROWS) and moves only as (spare + 1) % COOK_LIST_ROWS or (spare + COOK_LIST_ROWS - 1) % COOK_LIST_ROWS, so it stays in 0..COOK_LIST_ROWS - 1 |
| `ShisanCookList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare (from a field) unchecked | safe: guarded: spare is always a ring slot (the constructor's visible count, then each scroll's step modulo COOK_LIST_ROWS), and slide_end acts only when it equals `slot`, the finished row's own index |

## `src/ui/assets_book/ShisanCookMenu.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanCookMenu::course_known_recipe_check` | table-index | `s16 *ids = (s16 *)file.load_all(s_course_files[course])` | s_course_files[course]: course unchecked | safe: callers: its one caller, ShisanCookMenuTab::init, passes the tab's own index 0..5 (array_create's loop below SHISAN_COOK_COURSE_COUNT), the table's size |
| `ShisanCookMenu::course_path_get` | table-index | `return s_course_files[course]` | s_course_files[course]: course unchecked | safe: callers: `course` is set only to a tab's index 0..5 (the constructor's loop below SHISAN_COOK_COURSE_COUNT, select_course from ShisanCookMenuTab's own index) or to the page argument's third byte, which page_arg_make writes from `course`; the table has SHISAN_COOK_COURSE_COUNT entries |

## `src/ui/assets_book/ShisanCookMenuTab.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanCookMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_files[this->index][SHISAN_COOK_BODY_EMPTY]))` | s_body_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_COOK_PALETTE_EMPTY]))` | s_body_palettes[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `body[1] = sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][SHISAN_COOK_BODY_EMPTY], s_body_palettes[idx][SHISAN_COOK_` | s_body_files[idx]: idx (from a field) unchecked; s_body_palettes[idx]: idx (from a field) unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_files[this->index][i]))` | s_body_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_body_palettes[this->index][SHISAN_COOK_PALETTE_FILLED]))` | s_body_palettes[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `body[i] = sprite_create_screen_named( tiles, palette, 248, (short)(tab_y(idx) + 16), s_body_files[idx][i], s_body_palettes[idx][SHISAN_COOK_PALETTE_FILLED], 0, ` | s_body_files[idx]: idx (from a field) unchecked; s_body_palettes[idx]: idx (from a field) unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(s_title_files[this->index]))` | s_title_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |
| `ShisanCookMenuTab::init` | table-index | `title = sprite_create_screen_named(tiles, palette, 128, 40, s_title_files[this->index], "cooking_00.NCLR", 0, 1)` | s_title_files[this -> index]: index unchecked | safe: callers: `index` is the tab's own, set by array_create's loop below SHISAN_COOK_COURSE_COUNT (6) (the six courses), the tables' first dimension |

## `src/ui/assets_book/ShisanInhabitant.cpp`

No sites.

## `src/ui/assets_book/ShisanInhabitantLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanInhabitantLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (slide_up_begin / slide_down_begin: velocity -12 / +12, accel +2 / -2), 36 pixels, one row; top_y stays a screen y |

## `src/ui/assets_book/ShisanInhabitantList.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanInhabitantList::ShisanInhabitantList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_back` | table-index | `rows[spare].set_inhabitant((ids + first)[-1])` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_back` | table-index | `row = &rows[spare & 0xff]` | rows[spare & 0xff]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_forward` | table-index | `rows[spare].set_inhabitant((ids + first)[INHABITANT_LIST_VISIBLE])` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::scroll_forward` | table-index | `row = &rows[spare & 0xff]` | rows[spare & 0xff]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |
| `ShisanInhabitantList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is INHABITANT_LIST_VISIBLE when the list is built (rows holds INHABITANT_LIST_ROWS) and moves only as (spare + 1) % INHABITANT_LIST_ROWS or (spare + INHABITANT_LIST_ROWS - 1) % INHABITANT_LIST_ROWS, so it stays in 0..INHABITANT_LIST_ROWS - 1 |

## `src/ui/assets_book/ShisanMenu.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanMenu::page_select` | table-index | `icons[page].selected_set(1)` | icons[page]: page unchecked | safe: callers: ShisanMain::page_build passes next_page_kind, which request_page sets from a ShisanPage constant (the screen's modes, the asset list's icons, the return button) or a page icon's own page (0..8, ShisanMenuIcon::array_create); icons has SHISAN_PAGE_COUNT entries |

## `src/ui/assets_book/ShisanMenuIcon.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanMenuIcon::init` | table-index | `sprite_data[0] = new ("ShisanMenuIcon.cpp(141)") u8[gfx_table->size_by_name(grayed[this->page])]` | grayed[this -> page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the table's dimension |
| `ShisanMenuIcon::init` | table-index | `MI_CpuCopy8(gfx_table->data_by_name(grayed[this->page]), sprite_data[0], gfx_table->size_by_name(grayed[this->page]))` | grayed[this -> page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the table's dimension |
| `ShisanMenuIcon::init` | table-index | `sprite = sprite_create_screen_named(sprite_data[0], sprite_data[1], (u8)(icon_x(this->page) + 11), 12, grayed[this->page], palette, 0, 0)` | grayed[this -> page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the table's dimension |
| `ShisanMenuIcon::selected_set` | table-index | `sprite_data[0] = new ("ShisanMenuIcon.cpp(198)") u8[gfx_table->size_by_name(tile_files[page])]` | tile_files[page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the tables' dimension |
| `ShisanMenuIcon::selected_set` | table-index | `MI_CpuCopy8(gfx_table->data_by_name(tile_files[page]), sprite_data[0], gfx_table->size_by_name(tile_files[page]))` | tile_files[page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the tables' dimension |
| `ShisanMenuIcon::selected_set` | table-index | `sprite_data[1] = new ("ShisanMenuIcon.cpp(201)") u8[gfx_table->size_by_name(palettes[page])]` | palettes[page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the tables' dimension |
| `ShisanMenuIcon::selected_set` | table-index | `MI_CpuCopy8(gfx_table->data_by_name(palettes[page]), sprite_data[1], gfx_table->size_by_name(palettes[page]))` | palettes[page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the tables' dimension |
| `ShisanMenuIcon::selected_set` | table-index | `sprite = sprite_create_screen_named(sprite_data[0], sprite_data[1], (u8)(icon_x(page) + 11), 12, tile_files[page], palettes[page], 0, 0)` | tile_files[page]: page unchecked; palettes[page]: page unchecked | safe: callers: `page` is the page icon's own, set by array_create's loop below SHISAN_PAGE_COUNT (9) (one icon per page), the tables' dimension |

## `src/ui/assets_book/ShisanMineralLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanMineralLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (velocity -15 / +15, accel +2 / -2), 48 pixels, one row; top_y stays a screen y |

## `src/ui/assets_book/ShisanShisan.cpp`

No sites.

## `src/ui/assets_book/ShisanShisanIcon.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanShisanIcon::init` | table-index | `y = s_icon_y[this->index] + 8` | s_icon_y[this -> index]: index unchecked | safe: callers: `index` is the icon's own, set by array_create's loop below SHISAN_ICON_COUNT (18), the tables' first dimension |
| `ShisanShisanIcon::init` | table-index | `sprite = sprite_create_screen_named( gfx_table->data_by_name(s_icon_tiles[this->index]), gfx_table->data_by_name(s_icon_palettes[this->index]), (s_icon_x[this->` | s_icon_tiles[this -> index]: index unchecked; s_icon_palettes[this -> index]: index unchecked; s_icon_x[this -> index]: index unchecked | safe: callers: `index` is the icon's own, set by array_create's loop below SHISAN_ICON_COUNT (18), the tables' first dimension |
| `ShisanShisanIcon::init` | table-index | `this->page->touch_get()->row_add(this, s_icon_x[this->index], s_icon_y[this->index], 16, 16, SHISAN_TOUCH_KEY_BUTTON)` | s_icon_x[this -> index]: index unchecked; s_icon_y[this -> index]: index unchecked | safe: callers: `index` is the icon's own, set by array_create's loop below SHISAN_ICON_COUNT (18), the tables' first dimension |

## `src/ui/assets_book/ShisanSyukka.cpp`

No sites.

## `src/ui/assets_book/ShisanSyukkaLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanSyukkaLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (velocity -15 / +15, accel +2 / -2), 48 pixels, one row; top_y stays a screen y |
| `ShisanSyukkaLabel::init` | table-index | `backgrounds[0] = sprite_create_screen_named(gfx_table->data_by_name(s_backgrounds[this->slot & 1]), gfx_table->data_by_name(s_background_palette), 128, 0, s_bac` | s_backgrounds[this -> slot & 1]: slot unchecked | safe: guarded: `slot & 1` is 0 or 1, the two backgrounds |

## `src/ui/assets_book/ShisanSyukkaMenu.cpp`

No sites.

## `src/ui/assets_book/ShisanSyukkaMenuTab.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanSyukkaMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(tile_files[index][i]))` | tile_files[index]: index (from a field) unchecked | safe: callers: `category` (copied to `index`) is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the tables' first dimension |
| `ShisanSyukkaMenuTab::init` | table-index | `NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>( gfx_table->data_by_name(palettes[this->category]))` | palettes[this -> category]: category unchecked | safe: callers: `category` (copied to `index`) is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the tables' first dimension |
| `ShisanSyukkaMenuTab::init` | table-index | `body[i] = sprite_create_screen_named(tiles, palette, 248, (short)(tab_y(index) + 16), tile_files[index][i], palettes[index], 0, 1)` | tile_files[index]: index (from a field) unchecked; palettes[index]: index (from a field) unchecked | safe: callers: `category` (copied to `index`) is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the tables' first dimension |
| `ShisanSyukkaMenuTab::selected_set` | table-index | `title_name = titles[category]` | titles[category]: category unchecked | safe: callers: `category` is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the table's dimension |
| `ShisanSyukkaMenuTab::selected_set` | table-index | `MI_CpuCopy8(gfx_table->data_by_name(titles[category]), title_tiles, gfx_table->size_by_name(titles[category]))` | titles[category]: category unchecked | safe: callers: `category` is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the table's dimension |
| `ShisanSyukkaMenuTab::selected_set` | table-index | `title = sprite_create_screen_named(title_tiles, gfx_table->data_by_name("syukka_title.NCLR"), 128, 40, titles[category], "syukka_title.NCLR", 0, 1)` | titles[category]: category unchecked | safe: callers: `category` is the tab's own, set by array_create's loop below SHISAN_SYUKKA_CATEGORY_COUNT (6) (the six categories), the table's dimension |

## `src/ui/assets_book/ShisanSyushi.cpp`

No sites.

## `src/ui/assets_book/ShisanSyushiLabel.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanSyushiLabel::update` | small-counter | `top_y += velocity` | top_y is s16 | safe: guarded: a slide runs 4 frames (velocity -9 / +9, accel +2 / -2), 24 pixels, one row; top_y stays a screen y |

## `src/ui/assets_book/SubShisanMain.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `season_name` | table-index | `return names[LANGUAGE_ENGLISH][season]` | names[season]: season unchecked | safe: data: season is STAT_PLAYER_BIRTHDAY_SEASON (its one caller, the player row), the season picked on the birthday picker at the start (0..3, SEASON_COUNT 4); a save edited past 3 reads a name pointer past the row |
| `SubShisanMain::draw_spouse_block` | table-index | `draw_text(season_short_names[LANGUAGE_ENGLISH][game_state->stat_get(STAT_WEDDING_SEASON)], 9, 21, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1)` | season_short_names[game_state -> stat_get ( STAT_WEDDING_SEASON )]: stat_get unchecked | safe: data: STAT_WEDDING_SEASON is the season the wedding was held in, set by the wedding's script command from the date (0..3); a save edited past 3 reads a name pointer past the row |
| `SubShisanMain::draw_child_block` | table-index | `draw_text( season_short_names[LANGUAGE_ENGLISH][game_state->stat_get(STAT_CHILD_BIRTHDAY_SEASON)], 25, 21, SUB_FONT_MENU_WHITE, SUB_FONT_ROW_TEXT_ALT, 1)` | season_short_names[game_state -> stat_get ( STAT_CHILD_BIRTHDAY_SEASON )]: stat_get unchecked | safe: data: STAT_CHILD_BIRTHDAY_SEASON is the season of the child's birth (birthday.cpp sets it from the date, 0..3); a save edited past 3 reads a name pointer past the row |
| `SubShisanMain::draw_hearts` | table-index | `screen_entries_copy(gfx_table->data_by_name(file_name), &screen[bg_screen_entry(x, y)], 1, 1)` | screen[bg_screen_entry ( x , y )]: bg_screen_entry, x, y unchecked | safe: callers: its two callers pass (3, 19) and (19, 19) and a count from heart_count, capped at HEART_ROW_HEARTS (10), so the last cell is (28, 19), inside row 19 of the BG1 screen (32 tiles wide) |

## `src/ui/assets_book/shisan_animal_background.cpp`

No sites.

## `src/ui/assets_book/shisan_build_background.cpp`

No sites.

## `src/ui/assets_book/shisan_cook_background.cpp`

No sites.

## `src/ui/assets_book/shisan_cursor.cpp`

No sites.

## `src/ui/assets_book/shisan_fish_background.cpp`

No sites.

## `src/ui/assets_book/shisan_inhabitant_background.cpp`

No sites.

## `src/ui/assets_book/shisan_list_base.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanListBase::arrow_get` | table-index | `return &arrows[index]` | arrows[index]: index unchecked | safe: callers: every caller passes 0 or 1 (or SHISAN_ARROW_UP / _DOWN), the pair array_create makes |

## `src/ui/assets_book/shisan_mineral_background.cpp`

No sites.

## `src/ui/assets_book/shisan_mineral_list.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanMineralList::ShisanMineralList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_back` | table-index | `rows[spare].set_mineral((ids + first)[-1])` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_forward` | table-index | `rows[spare].set_mineral((ids + first)[MINERAL_LIST_VISIBLE])` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is MINERAL_LIST_VISIBLE when the list is built (rows holds MINERAL_LIST_ROWS) and moves only as (spare + 1) % MINERAL_LIST_ROWS or (spare + MINERAL_LIST_ROWS - 1) % MINERAL_LIST_ROWS, so it stays in 0..MINERAL_LIST_ROWS - 1 |
| `ShisanMineralList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare (from a field) unchecked | safe: guarded: spare is always a ring slot (the constructor's visible count, then each scroll's step modulo MINERAL_LIST_ROWS), and slide_end acts only when it equals `slot`, the finished row's own index |

## `src/ui/assets_book/shisan_return_button.cpp`

No sites.

## `src/ui/assets_book/shisan_shisan_background.cpp`

No sites.

## `src/ui/assets_book/shisan_syukka_background.cpp`

No sites.

## `src/ui/assets_book/shisan_syukka_list.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanSyukkaList::ShisanSyukkaList` | table-index | `bin = (s16 *)file.load_all(s_files[this->menu->category_get()])` | s_files[this -> menu -> category_get ( )]: category_get unchecked | safe: callers: category_get returns the menu's category, 0 at construction and otherwise a tab's own category (select_category from ShisanSyukkaMenuTab::press, 0..5 from array_create's loop); s_files has one file per category |
| `ShisanSyukkaList::ShisanSyukkaList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_back` | table-index | `rows[spare].y_above_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_back` | table-index | `rows[spare].set_item((ids + first)[-1])` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_back` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_back` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_forward` | table-index | `rows[spare].y_below_set()` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_forward` | table-index | `rows[spare].set_item((ids + first)[SYUKKA_LIST_VISIBLE])` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_forward` | table-index | `rows[spare].visible_set(1)` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::scroll_forward` | table-index | `row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |
| `ShisanSyukkaList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUKKA_LIST_VISIBLE when the list is built (rows holds SYUKKA_LIST_ROWS) and moves only as (spare + 1) % SYUKKA_LIST_ROWS or (spare + SYUKKA_LIST_ROWS - 1) % SYUKKA_LIST_ROWS, so it stays in 0..SYUKKA_LIST_ROWS - 1 |

## `src/ui/assets_book/shisan_syushi_background.cpp`

No sites.

## `src/ui/assets_book/shisan_syushi_list.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `ShisanSyushiList::ShisanSyushiList` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUSHI_LIST_VISIBLE when a full list is built (rows holds SYUSHI_LIST_ROWS) and moves only as (spare + 1) % SYUSHI_LIST_ROWS or (spare + SYUSHI_LIST_ROWS - 1) % SYUSHI_LIST_ROWS; the 0xFF of a shorter list is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanSyushiList::scroll_back` | table-index | `ShisanSyushiLabel *spare_row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUSHI_LIST_VISIBLE when a full list is built (rows holds SYUSHI_LIST_ROWS) and moves only as (spare + 1) % SYUSHI_LIST_ROWS or (spare + SYUSHI_LIST_ROWS - 1) % SYUSHI_LIST_ROWS; the 0xFF of a shorter list is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanSyushiList::scroll_forward` | table-index | `ShisanSyushiLabel *spare_row = &rows[spare]` | rows[spare]: spare unchecked | safe: guarded: `spare` is SYUSHI_LIST_VISIBLE when a full list is built (rows holds SYUSHI_LIST_ROWS) and moves only as (spare + 1) % SYUSHI_LIST_ROWS or (spare + SYUSHI_LIST_ROWS - 1) % SYUSHI_LIST_ROWS; the 0xFF of a shorter list is never scrolled: only a full list creates the arrows (ShisanArrow calls scroll) |
| `ShisanSyushiList::scroll_forward` | calendar-wrap | `top_day = top_day - 1` | top_day moves with no wrap | safe: guarded: top_day is a day of this season's ledger (0..29), no date; the down arrow that calls it is active only while top_day - SYUSHI_LIST_VISIBLE >= 0, and ShisanArrow::press ignores an inactive arrow, so top_day stays >= 0 |
| `ShisanSyushiList::scroll_forward` | small-counter | `top_day = top_day - 1` | top_day is s8 | safe: guarded: the same arrow test keeps top_day >= 0, and scroll_back's up arrow keeps it below day_count (at most 30) |
| `ShisanSyushiList::slide_end` | table-index | `rows[spare].visible_set(0)` | rows[spare]: spare (from a field) unchecked | safe: guarded: slide_end returns unless the spare slot equals `slot`, the finished row's own ring index (0..5, the rows' array_create loop); the 0xFF of a list with no spare row never equals one |

