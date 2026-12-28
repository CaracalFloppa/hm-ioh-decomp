/* BoxTrunkCook.hpp: the cook console's trunk. */
#ifndef IOH_BOX_TRUNK_COOK_HPP
#define IOH_BOX_TRUNK_COOK_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxPage.hpp"
#include "ui/rucksack/BoxPageRuck.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/equip_page.hpp"

struct Cell;
struct CellSprite;

/* The page counter's digit cells (BoxTrunkCook::digits): "page/pages", each count in two digits. */
enum TrunkCookDigit {
    TRUNK_DIGIT_PAGE_TENS,
    TRUNK_DIGIT_PAGE_ONES,
    TRUNK_DIGIT_SLASH,
    TRUNK_DIGIT_PAGES_TENS,
    TRUNK_DIGIT_PAGES_ONES,
    TRUNK_DIGIT_COUNT
};
#define TRUNK_DIGIT_SLASH_CELL 10 /* the digit font's slash (cells 0..9 are the digits) */
#define TRUNK_DIGITS_X 0x80       /* the first digit's x */
#define TRUNK_DIGIT_WIDTH 8
#define TRUNK_DIGIT_ONE_SHIFT 4 /* a one-digit count's shift left, half a digit */
#define TRUNK_TWO_DIGITS 10     /* a count from here takes two digits */

/* The cook console's trunk: the rucksack pages, the equipment page and the refrigerator's pages.
 * It draws the page number on every page but the equipment page and the page of a one-page
 * rucksack; the pages draw its backdrop (by the refrigerator's material), title and page
 * sprites. */
struct BoxTrunkCook : ConsoleTrunk {
    BoxTrunkCook(ConsoleBase *console);
    virtual ~BoxTrunkCook();
    virtual void turn(int direction);
    virtual bool update();
    void page_number_update();
    void digits_create();
    void select_page(int source); /* a CookSource */
    CellSprite *page_sprite_get(int index);
    Cell *backdrop_get();
    CellSprite *title_get();
    static const char *backdrop_file(int material,
                                     int file); /* a StorageMaterial, a CellFileKind */

    static void digit_x_set(Cell *cell, int x);
    static int digit_x(int index, unsigned int count);

    ConsoleBase *owner;          /* ctor arg, as the base's console */
    BoxPageRuck *ruck_pages;     /* BoxPageRuck::array_create */
    EquipPage *equip_page;       /* the ctor's, on the page list; the dtor deletes it */
    BoxPage *storage_pages;      /* BoxPage::array_create */
    CellSprite *title;           /* the refrigerator title */
    CellSprite *page_sprites[2]; /* the rucksack pages' and the equipment page's */
    Cell *backdrop;              /* the box, in the refrigerator's material */
    Cell *digits[TRUNK_DIGIT_COUNT];
};

IOH_CHECK_OFFSET(BoxTrunkCook, owner, 0x18);
IOH_CHECK_OFFSET(BoxTrunkCook, ruck_pages, 0x1C);
IOH_CHECK_OFFSET(BoxTrunkCook, equip_page, 0x20);
IOH_CHECK_OFFSET(BoxTrunkCook, storage_pages, 0x24);
IOH_CHECK_OFFSET(BoxTrunkCook, title, 0x28);
IOH_CHECK_OFFSET(BoxTrunkCook, page_sprites, 0x2C);
IOH_CHECK_OFFSET(BoxTrunkCook, backdrop, 0x34);
IOH_CHECK_OFFSET(BoxTrunkCook, digits, 0x38);
IOH_CHECK_SIZE(BoxTrunkCook, 0x4C);

#endif
