/* BoxTrunkEquip.hpp: the equipment trunk of the box consoles. */
#ifndef IOH_BOXTRUNKEQUIP_HPP
#define IOH_BOXTRUNKEQUIP_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"

struct CellSprite;

/* BoxTrunkEquip: the equipment trunk, a ConsoleTrunk that overrides only the destructor. */
struct BoxTrunkEquip : ConsoleTrunk {
    BoxTrunkEquip(ConsoleBase *console);
    virtual ~BoxTrunkEquip();

    void cells_commit(); /* the page's cells_commit (ruck.cpp, the rucksack changed) */
    CellSprite *title_get();

    EquipPage *equip_page; /* the constructor */
    CellSprite *title;     /* console_under_title_sprite_create */
};

IOH_CHECK_OFFSET(BoxTrunkEquip, equip_page, 0x18);
IOH_CHECK_OFFSET(BoxTrunkEquip, title, 0x1C);
IOH_CHECK_SIZE(BoxTrunkEquip, 0x20);

#endif
