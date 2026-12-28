/* ShisanAnimalMenu.cpp: the tab menu of the animals page (assets book): four category tabs and the
 * animal list of the selected one.
 *
 * The class is in ui/assets_book/ShisanAnimalMenu.hpp.
 */
#include "ui/assets_book/ShisanAnimalMenu.hpp"

#include "common/heap.h"

#include "system/input/TouchManager.hpp"

#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/assets_book/ShisanAnimalList.hpp"
#include "ui/assets_book/ShisanAnimalMenuTab.hpp"
#include "ui/assets_book/ShisanMain.hpp"
#include "ui/assets_book/SubAnimal.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The tabs and the first tab's list. The page argument picks the first tab: 0
 * the first category with animals, 1..4 that category. */
ShisanAnimalMenu::ShisanAnimalMenu(ShisanAnimal *page)
{
    unsigned char i;

    this->page = page;
    tabs = ShisanAnimalMenuTab::array_create(this);
    switch (this->page->page_arg_get()) {
    case SHISAN_ANIMAL_ARG_FIRST_FILLED:
        for (i = 0; i < SHISAN_TAB_COUNT; i++) {
            if (tabs[i].has_content_get()) {
                tab = i;
                tabs[i].selected_set(1);
                break;
            }
        }
        break;
    case SHISAN_ANIMAL_ARG_CHICKENS:
        tab = SHISAN_TAB_CHICKENS;
        tabs[tab].selected_set(1);
        break;
    case SHISAN_ANIMAL_ARG_COWS:
        tab = SHISAN_TAB_COWS;
        tabs[tab].selected_set(1);
        break;
    case SHISAN_ANIMAL_ARG_SHEEP:
        tab = SHISAN_TAB_SHEEP;
        tabs[tab].selected_set(1);
        break;
    case SHISAN_ANIMAL_ARG_PETS:
        tab = SHISAN_TAB_PETS;
        tabs[tab].selected_set(1);
        break;
    }
    list = new ("ShisanAnimalMenu.cpp(68)") ShisanAnimalList(this, tab);
}

ShisanAnimalMenu::~ShisanAnimalMenu()
{
    delete list;
    delete[] tabs;
}

/* The list. */
bool ShisanAnimalMenu::update()
{
    list->update();
    return true;
}

/* The four tabs, then the list. */
void ShisanAnimalMenu::draw()
{
    int i;

    for (i = 0; i < SHISAN_TAB_COUNT; i++)
        tabs[i].render();
    list->draw();
}

/* Switch to tab `index` and a new list for it. */
void ShisanAnimalMenu::select_tab(int index)
{
    ShisanAnimalList *next;

    tabs[tab].selected_set(0);
    tab = index;
    tabs[tab].selected_set(1);
    next = new ("ShisanAnimalMenu.cpp(120)") ShisanAnimalList(this, tab);
    delete list;
    list = next;
}

/* The page's animal panel. */
SubAnimal *ShisanAnimalMenu::panel_get()
{
    return page->panel_get();
}

ShisanAnimal *ShisanAnimalMenu::page_get()
{
    return page;
}

ShisanAnimalList *ShisanAnimalMenu::list_get()
{
    return list;
}

/* The page's touch rows. */
TouchManager *ShisanAnimalMenu::touch_get()
{
    return page->touch_get();
}
