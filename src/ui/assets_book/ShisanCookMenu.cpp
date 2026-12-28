/* ShisanCookMenu.cpp: the cooking page's course menu of the assets book: six course tabs and the
 * list of the selected course.
 *
 * The class is in ui/assets_book/ShisanCookMenu.hpp.
 */
#include "system/filesystem/File.hpp"
#include "ui/assets_book/ShisanCookMenu.hpp"

#include "common/heap.h"
#include "common/types.h"

#include "game/cooking/SubRecipe.hpp"
#include "game/game_state/game_state.hpp"

#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"

#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanCook.hpp"
#include "ui/assets_book/ShisanCookList.hpp"
#include "ui/assets_book/ShisanCookMenuTab.hpp"

// --------------------
// DATA
// --------------------

/* The courses' recipe lists, by tab. */
static const char *s_course_files[SHISAN_COOK_COURSE_COUNT] = {
    /* SHISAN_COOK_SALAD */ "rom/shisan/cooksalad.bin",
    /* SHISAN_COOK_SOUP */ "rom/shisan/cooksoup.bin",
    /* SHISAN_COOK_APPETIZER */ "rom/shisan/cookhorsdoeuvre.bin",
    /* SHISAN_COOK_MAIN */ "rom/shisan/cookmain.bin",
    /* SHISAN_COOK_DESSERT */ "rom/shisan/cookdessert.bin",
    /* SHISAN_COOK_OTHER */ "rom/shisan/cookother.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* The item pictures, the six course tabs, the course to open (the page argument's third
 * byte, else the first course with a known recipe) and its list at the argument's first
 * recipe. */
ShisanCookMenu::ShisanCookMenu(ShisanCook *page)
{
    unsigned char idx;
    unsigned char i;
    unsigned int page_arg;

    this->page = page;
    item_bank = new ("ShisanCookMenu.cpp(44)") XbbArcManager("rom/pics/item/item.bin");
    tabs = ShisanCookMenuTab::array_create(this);
    page_arg = (unsigned int)this->page->page_arg_get();
    idx = (unsigned char)(page_arg >> 16);

    /* course stays unset when no course has a known recipe. That can't happen: the page needs
     * STAT_KITCHEN_OWNED, and buying the kitchen teaches two recipes of cookother.bin. */
    if (idx == 0) {
        for (i = 0; i < SHISAN_COOK_COURSE_COUNT; i++) {
            if (tabs[i].has_content_get()) {
                course = i;
                tabs[i].selected_set(1);
                break;
            }
        }
    } else {
        course = idx;
        tabs[idx].selected_set(1);
    }

    list = new ("ShisanCookMenu.cpp(71)") ShisanCookList(this, page_arg & 0xff);
}

ShisanCookMenu::~ShisanCookMenu()
{
    delete list;
    delete[] tabs;
    delete item_bank;
}

/* Drop the item pictures no row uses, then update the list. */
bool ShisanCookMenu::update()
{
    item_bank->remove_inactive();
    list->update();
    return true;
}

/* The six tabs, then the list's rows. */
void ShisanCookMenu::draw()
{
    int i;

    for (i = 0; i < SHISAN_COOK_COURSE_COUNT; i++)
        tabs[i].render();
    list->draw();
}

/* Move the tab selection to course `index` and replace the list with the
 * course's, opened at its start. */
void ShisanCookMenu::select_course(int index)
{
    ShisanCookList *next;

    tabs[course].selected_set(0);
    course = index;
    tabs[course].selected_set(1);
    next = new ("ShisanCookMenu.cpp(128)") ShisanCookList(this, 0);
    delete list;
    list = next;
}

/* Whether any recipe of course `course` is known, checked against the course file, loaded for
 * the test: an s16 count, then that many recipe ids. */
bool ShisanCookMenu::course_known_recipe_check(int course)
{
    File file;
    s16 *ids = (s16 *)file.load_all(s_course_files[course]);
    s16 count = ids[0];
    s16 *id = ids + 1;
    GameState *game_state = GameState::instance();
    int i;

    for (i = 0; i < count; i++, id++) {
        if (game_state->recipe_known_get(*id)) {
            delete[] ids;
            return true;
        }
    }
    delete[] ids;
    return false;
}

/* The course in the third byte, the list's first visible recipe in the low
 * bytes. */
int ShisanCookMenu::page_arg_make()
{
    unsigned int page_arg = 0;
    page_arg |= list->first_get();
    page_arg |= course << 16;
    return page_arg;
}

/* The list lets go of its cursor and the recipe panel's item is cleared. */
void ShisanCookMenu::cursor_clear()
{
    list->cursor_clear();
    page->panel_get()->clear_item();
}

ShisanCook *ShisanCookMenu::page_get()
{
    return page;
}

TouchManager *ShisanCookMenu::touch_get()
{
    return page->touch_get();
}

XbbTable *ShisanCookMenu::gfx_table_get()
{
    return page->gfx_table_get();
}

FontManager *ShisanCookMenu::fonts_get()
{
    return page->fonts_get();
}

XbbArcManager *ShisanCookMenu::item_bank_get()
{
    return item_bank;
}

SubRecipe *ShisanCookMenu::panel_get()
{
    return page->panel_get();
}

const char *ShisanCookMenu::course_path_get()
{
    return s_course_files[course];
}
