/* SubExtension.hpp: the upper screen of the ranch-building pages: what each building has.
 * ShisanBuild and ShopPanel open it. */
#ifndef IOH_SUBEXTENSION_HPP
#define IOH_SUBEXTENSION_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_bg_scroll.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* The pages, one for each building. */
enum ExtensionPage {
    EXTENSION_PAGE_COOP = 0,
    EXTENSION_PAGE_GREENHOUSE = 1,
    EXTENSION_PAGE_STABLE = 2,
    EXTENSION_PAGE_MAKER_SHED = 3,
    EXTENSION_PAGE_SUPPLY_SHED = 4,
    EXTENSION_PAGE_HOUSE = 5, /* the house and the furniture in it */
    EXTENSION_PAGE_BARN = 6
};

/* SubExtension::level_meter_draw's values: the size bar's cap (none draws the "None" label). */
enum SizeMeter {
    SIZE_METER_NONE,
    SIZE_METER_SMALL,
    SIZE_METER_MIDDLE,
    SIZE_METER_LARGE,
    SIZE_METER_MAXIMUM
};

/* The upper screen of the ranch-building pages. update and vblank override SubBgScroll's too. */
struct SubExtension : ObjectNode, SubScreenBase, SubFontManager, SubBgScroll {
    SubExtension();
    virtual ~SubExtension();
    virtual bool update(); /* draws the rows that open left for it, once */
    virtual void render();
    virtual void vblank(); /* BG3 scroll, the BG uploads */

    void open(int new_page); /* show the sub screen's BGs and page `new_page`'s title */
    /* title_only: the title and the size; else the rows below */
    void page_coop(bool title_only);
    void page_greenhouse(bool title_only);
    void page_stable();
    void page_maker_shed(bool title_only);
    void page_supply_shed(bool title_only);
    void page_house(bool title_only);
    void page_barn(bool title_only);
    void material_icon_draw(int x, int y, int material);
    void level_meter_draw(int x, int y, int size, bool white);
    void yes_no_draw(int x, int y, int value, int unused);

    struct GameState *game_state; /* GameState::instance() */
    u8 *gfx;                      /* SubExtension_Eng.bin, loaded whole */
    XbbTable *gfx_table;          /* the .bin's XBB table */
    u8 unk_44;                    /* cleared by the ctor */
    s8 draw_pending;              /* update draws the page's rows, then clears it */
    s8 page;                      /* the page to draw, -1 none */
};

IOH_CHECK_OFFSET(SubExtension, game_state, 0x38);
IOH_CHECK_OFFSET(SubExtension, gfx, 0x3C);
IOH_CHECK_OFFSET(SubExtension, gfx_table, 0x40);
IOH_CHECK_OFFSET(SubExtension, unk_44, 0x44);
IOH_CHECK_OFFSET(SubExtension, draw_pending, 0x45);
IOH_CHECK_OFFSET(SubExtension, page, 0x46);
IOH_CHECK_SIZE(SubExtension, 0x48);

GameState *game_state_get(void);

#endif
