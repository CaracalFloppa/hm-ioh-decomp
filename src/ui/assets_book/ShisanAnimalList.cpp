/* ShisanAnimalList.cpp: ShisanAnimalList, the animals page's list (assets book): the animals
 * of the selected tab's category, three rows shown, scrolled one row per step.
 *
 * The class is in ui/assets_book/ShisanAnimalList.hpp.
 */
#include "ui/assets_book/ShisanAnimalList.hpp"

#include "common/animal_types.hpp"
#include "common/heap.h"

#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/assets_book/ShisanAnimalLabel.hpp"
#include "ui/assets_book/ShisanAnimalMenu.hpp"
#include "ui/assets_book/ShisanArrow.hpp"
#include "ui/assets_book/SubAnimal.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The tab's animals; with more than three, three rows shown, the spare row
 * hidden and the forward arrow on. */
ShisanAnimalList::ShisanAnimalList(ShisanAnimalMenu *menu, int new_tab)
{
    this->menu = menu;
    panel = menu->panel_get();
    tab = new_tab;
    sliding = 0;
    first = 0;
    panel->show_animal(-1);
    count = category_count();
    if (count > ANIMAL_LIST_ROWS)
        row_count = ANIMAL_LIST_ROWS;
    else
        row_count = count;
    build_animal_indices();
    rows = ShisanAnimalLabel::array_create(this);
    if (row_count == ANIMAL_LIST_ROWS) {
        for (int i = 0; i < ANIMAL_LIST_VISIBLE; i++)
            rows[i].set_animal(animal_indices[i]);
        spare = ANIMAL_LIST_VISIBLE;
        rows[spare].visible_set(0);
        create_arrows(9, SHISAN_TOUCH_KEY_BUTTON, 204, 28, 140);
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        for (int i = 0; i < row_count; i++)
            rows[i].set_animal(animal_indices[i]);
        spare = 0xff;
    }
    cursor_row = 0;
    cursor = new ("ShisanAnimalList.cpp(70)")
        ShisanCursor(SHISAN_CURSOR_ANIMALS, this->menu->page_get()->gfx_table_get());
}

ShisanAnimalList::~ShisanAnimalList()
{
    delete cursor;
    delete[] animal_indices;
    delete[] rows;
}

/* Update the visible rows, then the arrows. */
bool ShisanAnimalList::update()
{
    int i;
    for (i = 0; i < row_count; i++) {
        rows[i].update();
    }
    ShisanListBase::update();
    return true;
}

/* Render the visible rows. */
void ShisanAnimalList::draw()
{
    int i;
    for (i = 0; i < row_count; i++) {
        rows[i].render();
    }
}

/* Scroll one row, a ShisanArrowDirection; ignored while a scroll is running (slide_end ends it). */
void ShisanAnimalList::scroll(int direction)
{
    if (sliding)
        return;
    sliding = true;
    switch (direction) {
    case SHISAN_ARROW_UP:
        scroll_back();
        break;
    case SHISAN_ARROW_DOWN:
        scroll_forward();
        break;
    }
}

/* Scroll back one animal: the spare row takes the animal before the first one
 * above the list and every row slides down. */
void ShisanAnimalList::scroll_back()
{
    int i;
    ShisanAnimalLabel *row;
    u8 slot;
    rows[spare].y_above_set();
    rows[spare].set_animal((animal_indices + first)[-1]);
    rows[spare].visible_set(1);
    for (i = 0; i < ANIMAL_LIST_ROWS; i++)
        rows[i].slide_down_begin();
    spare = (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + ANIMAL_LIST_ROWS - 1) % ANIMAL_LIST_ROWS;
        row = &rows[slot];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first - 1;
    if (first != 0) {
        arrow_get(SHISAN_ARROW_UP)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_UP)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
}

/* Scroll forward one animal: the spare row takes the animal after the last
 * visible one below the list and every row slides up. */
void ShisanAnimalList::scroll_forward()
{
    int i;
    ShisanAnimalLabel *row;
    u8 slot;
    rows[spare].y_below_set();
    rows[spare].set_animal((animal_indices + first)[ANIMAL_LIST_VISIBLE]);
    rows[spare].visible_set(1);
    for (i = 0; i < ANIMAL_LIST_ROWS; i++)
        rows[i].slide_up_begin();
    spare = (spare + 1) % ANIMAL_LIST_ROWS;
    row = &rows[spare];
    if (row == cursor_row) {
        cursor_row->cursor_clear();
        slot = (spare + 1) % ANIMAL_LIST_ROWS;
        row = &rows[slot];
        cursor_row = row;
        row->cursor_show(cursor, panel);
    }
    first = first + 1;
    if (first + ANIMAL_LIST_VISIBLE < count) {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(1);
    } else {
        arrow_get(SHISAN_ARROW_DOWN)->active_set(0);
    }
    arrow_get(SHISAN_ARROW_UP)->active_set(1);
}

/* The row in ring slot `slot` finished sliding; once it is the spare row it is
 * hidden and the scroll is over. */
void ShisanAnimalList::slide_end(int slot)
{
    u8 spare = this->spare;
    if (spare != slot)
        return;
    rows[spare].visible_set(0);
    sliding = false;
}

/* Put the cursor on `row` and show its animal on the page. */
void ShisanAnimalList::select_row(ShisanAnimalLabel *row)
{
    cursor_clear();
    cursor_row = row;
    row->cursor_show(cursor, panel);
    menu->page_get()->select_row(cursor_row->animal_index_get());
}

/* Take the cursor off its row. */
void ShisanAnimalList::cursor_clear()
{
    if (cursor_row == 0)
        return;
    cursor_row->cursor_clear();
    cursor_row = 0;
}

/* The indices of the tab's animals among the 26 animal records. */
void ShisanAnimalList::build_animal_indices()
{
    AnimalRecord *objects;
    AnimalRecord *record;
    int filled;
    u8 i;
    animal_indices = new ("ShisanAnimalList.cpp(291)") u8[count];
    objects = GameState::instance()->animals;
    filled = 0;
    for (i = 0; i < ANIMAL_RECORD_COUNT; i++) {
        record = &objects[i];
        if (!record->is_free() && type_in_category(record->type)) {
            animal_indices[filled] = i;
            filled++;
        }
    }
}

/* Whether animal type `type` belongs to the tab (ShisanAnimalTab: chickens,
 * cows, sheep with the shorn ones, or the pets: the dog and the horse). */
bool ShisanAnimalList::type_in_category(int type)
{
    bool belongs = false;
    switch (tab) {
    case SHISAN_TAB_CHICKENS:
        if ((unsigned)type <= ANIMAL_CHICKEN)
            belongs = true;
        break;
    case SHISAN_TAB_COWS:
        if (type >= ANIMAL_CALF && type <= ANIMAL_COW_PREGNANT)
            belongs = true;
        break;
    case SHISAN_TAB_SHEEP:
        if (type >= ANIMAL_LAMB && type <= ANIMAL_SHEEP_PREGNANT)
            belongs = true;
        break;
    case SHISAN_TAB_PETS:
        if ((unsigned)(type - ANIMAL_DOG) <= ANIMAL_HORSE - ANIMAL_DOG)
            belongs = true;
        break;
    }
    return belongs;
}

/* The number of animals in the tab's category. */
u8 ShisanAnimalList::category_count()
{
    GameState *game_state = GameState::instance();
    int value = 0;
    switch (tab) {
    case SHISAN_TAB_CHICKENS:
        value = game_state->animal_category_count(ANIMAL_CHICK);
        break;
    case SHISAN_TAB_COWS:
        value = game_state->animal_category_count(ANIMAL_CALF);
        break;
    case SHISAN_TAB_SHEEP:
        value = game_state->animal_category_count(ANIMAL_LAMB);
        break;
    case SHISAN_TAB_PETS:
        value = game_state->animal_category_count(ANIMAL_DOG) +
                game_state->animal_category_count(ANIMAL_HORSE);
        break;
    }
    return value;
}

TouchManager *ShisanAnimalList::touch_get()
{
    return menu->page_get()->touch_get();
}

ShisanAnimalMenu *ShisanAnimalList::menu_get()
{
    return menu;
}

unsigned int ShisanAnimalList::row_count_get()
{
    return row_count;
}

FontManager *ShisanAnimalList::fonts_get()
{
    return menu->page_get()->fonts_get();
}
