/* BoxTrunkRuck.hpp: the rucksack trunk of the box consoles. */
#ifndef IOH_BOXTRUNKRUCK_HPP
#define IOH_BOXTRUNKRUCK_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"

struct Cell;
struct CellSprite;

/* BoxTrunkRuck::page_digits: "page / pages". */
enum RuckPageDigit {
    RUCK_DIGIT_PAGE,  /* the page shown */
    RUCK_DIGIT_SLASH, /* PAGE_DIGIT_SEQ_SLASH */
    RUCK_DIGIT_PAGES, /* the page count (STAT_RUCKSACK_PAGES) */
    RUCK_DIGIT_COUNT
};

/* BoxTrunkRuck: a ConsoleTrunk whose pages are rucksack pages and that can carry the equipment
 * page. It overrides only the destructor. Built by BoxSuteki, BoxTool and the rucksack console
 * (ruck.cpp). */
struct BoxTrunkRuck : ConsoleTrunk {
    BoxTrunkRuck(ConsoleBase *console, int with_equip);
    virtual ~BoxTrunkRuck();
    void equip_add();
    void page_digits_show(u8 value);
    void page_digits_create();
    CellSprite *page_sprite_get();
    CellSprite *title_get();
    static int digit_x(int index);

    BoxPageRuck *ruck_pages; /* BoxPageRuck::array_create */
    EquipPage *equip_page;
    CellSprite *page_sprite;             /* equip_rucksack_sprite_create; page_sprite_get */
    CellSprite *title;                   /* with the equipment page; title_get */
    Cell *page_digits[RUCK_DIGIT_COUNT]; /* 0 for one page */
};

IOH_CHECK_OFFSET(BoxTrunkRuck, ruck_pages, 0x18);
IOH_CHECK_OFFSET(BoxTrunkRuck, equip_page, 0x1C);
IOH_CHECK_OFFSET(BoxTrunkRuck, page_sprite, 0x20);
IOH_CHECK_OFFSET(BoxTrunkRuck, title, 0x24);
IOH_CHECK_OFFSET(BoxTrunkRuck, page_digits, 0x28);
IOH_CHECK_SIZE(BoxTrunkRuck, 0x34);

#endif
