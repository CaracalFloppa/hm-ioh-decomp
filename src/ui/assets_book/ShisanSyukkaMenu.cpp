/* ShisanSyukkaMenu.cpp: the shipping page's category menu of the assets book: six category tabs,
 * the four list rows and the list of the selected category.
 *
 * The class is in ui/assets_book/ShisanSyukkaMenu.hpp.
 */
#include "ui/assets_book/ShisanSyukkaMenu.hpp"

#include "common/heap.h"
#include "common/object_manager.hpp"

#include "system/filesystem/XbbArcManager.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_syukka_list.hpp"
#include "ui/assets_book/ShisanSyukka.hpp"
#include "ui/assets_book/ShisanSyukkaLabel.hpp"
#include "ui/assets_book/ShisanSyukkaMenuTab.hpp"
#include "ui/SubItemDetail.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The item pictures, the row cursor, the tabs (the first selected), the rows, the
 * item detail panel and the first category's list. */
ShisanSyukkaMenu::ShisanSyukkaMenu(ShisanSyukka *page)
{
    this->page = page;
    item_bank = new ("ShisanSyukkaMenu.cpp(29)") XbbArcManager("rom/pics/item/item.bin");
    cursor = new ("ShisanSyukkaMenu.cpp(32)")
        ShisanCursor(SHISAN_CURSOR_SHIPPING, this->page->gfx_table_get());
    tabs = ShisanSyukkaMenuTab::array_create(this);
    category = SHISAN_SYUKKA_CROPS;
    tabs->selected_set(1);
    rows = ShisanSyukkaLabel::array_create(this->page->gfx_table_get(), this->page->touch_get(),
                                           this->page->fonts_get());
    panel = new (g_object_manager.pool[POOL_SUB_ITEM_DETAIL]) SubItemDetail;
    list = new ("ShisanSyukkaMenu.cpp(46)") ShisanSyukkaList(this);
}

ShisanSyukkaMenu::~ShisanSyukkaMenu()
{
    delete panel;
    delete list;
    delete[] rows;
    delete[] tabs;
    delete cursor;
    delete item_bank;
}

/* Drop the item pictures no row uses, then update the list. */
bool ShisanSyukkaMenu::update()
{
    item_bank->remove_inactive();
    list->update();
    return true;
}

/* The six tabs, then the list's rows. */
void ShisanSyukkaMenu::draw()
{
    int i;

    for (i = 0; i < SHISAN_SYUKKA_CATEGORY_COUNT; i++)
        tabs[i].render();
    list->draw();
}

/* Move the tab selection to `category`, clear the detail panel and replace the
 * list with the category's. */
void ShisanSyukkaMenu::select_category(int category)
{
    ShisanSyukkaList *next;

    tabs[category].selected_set(1);
    tabs[this->category].selected_set(0);
    this->category = category;
    panel->build_shipped_item(-1);
    next = new ("ShisanSyukkaMenu.cpp(112)") ShisanSyukkaList(this);
    delete list;
    list = next;
}

SubItemDetail *ShisanSyukkaMenu::panel_get()
{
    return panel;
}

XbbTable *ShisanSyukkaMenu::gfx_table_get()
{
    return page->gfx_table_get();
}

FontManager *ShisanSyukkaMenu::fonts_get()
{
    return page->fonts_get();
}

XbbArcManager *ShisanSyukkaMenu::item_bank_get()
{
    return item_bank;
}

ShisanSyukkaLabel *ShisanSyukkaMenu::rows_get()
{
    return rows;
}

ShisanCursor *ShisanSyukkaMenu::cursor_get()
{
    return cursor;
}

TouchManager *ShisanSyukkaMenu::touch_get()
{
    return page->touch_get();
}

u8 ShisanSyukkaMenu::category_get()
{
    return category;
}
