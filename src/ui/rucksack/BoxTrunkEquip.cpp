/* BoxTrunkEquip.cpp: the equipment trunk: one equipment page under the "under title" sprite.
 *
 * The class is in ui/rucksack/BoxTrunkEquip.hpp.
 */
#include "ui/rucksack/BoxTrunkEquip.hpp"

#include "common/heap.h"

#include "system/sprite/sprite.hpp"

#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxTrunkEquip::BoxTrunkEquip(ConsoleBase *console) : ConsoleTrunk(console, CONSOLE_TRUNK_LOWER)
{
    title = console_under_title_sprite_create(2, 64, 176);
    page_array_create(1);
    equip_page = new ("BoxTrunkEquip.cpp(28)") EquipPage(this);
    page_append(equip_page);
    equip_page->cells_activate();
}

BoxTrunkEquip::~BoxTrunkEquip()
{
    delete equip_page;
    CellSprite::destroy(title);
}

/* Commit the equipment page's cells to their stacks. */
void BoxTrunkEquip::cells_commit()
{
    equip_page->commit();
}

CellSprite *BoxTrunkEquip::title_get()
{
    return title;
}
