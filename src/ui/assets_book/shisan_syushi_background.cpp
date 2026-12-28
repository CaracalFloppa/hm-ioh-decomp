/* shisan_syushi_background.cpp: ShisanSyushiBackground, the balance sheet's background: the title
 * picture, the page background and the season picture.
 *
 * The class is in ui/assets_book/shisan_syushi_background.hpp.
 */
#include "ui/assets_book/shisan_syushi_background.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "game/calendar/game_clock.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Today's date by value. */
static inline GameDate game_date()
{
    GameDate date;
    game_date_get(&date);
    return date;
}

/* The background (z 0), the title picture (z 7) and the season picture (z 6),
 * showing the season (the previous one before 6:00 on its first day). */
ShisanSyushiBackground::ShisanSyushiBackground(XbbTable *gfx_table)
{
    /* The background's sprites and its season picture, by name in the gfx table. */
    static const char *s_palette = "syushi_00.NCLR";
    static const char *s_background = "syushi_00.NCBR";
    static const char *s_title = "syushi_title.NCBR";
    static CellFiles s_season = {"syushi_season.NCBR", "syushi_season.NCLR", "syushi_season.NCER",
                                 "syushi_season.NANR"};
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_palette));
    sprites[1] = sprite_create_screen_named(gfx_table->data_by_name(s_background), palette, 128,
                                            128, s_background, s_palette, 0, 0);
    sprites[1]->set_depth(0);
    sprites[0] = sprite_create_screen_named(gfx_table->data_by_name(s_title), palette, 128, 32,
                                            s_title, s_palette, 0, 0);
    sprites[0]->set_depth(7);
    season = cell_create_data_animated(
        gfx_table->data_by_name(s_season.tiles), gfx_table->data_by_name(s_season.palette),
        gfx_table->data_by_name(s_season.cells), gfx_table->data_by_name(s_season.anims),
        s_season.tiles, s_season.palette, s_season.cells, s_season.anims, 128, 96);
    season->set_depth(6);
    GameDate today = game_date();
    u16 sequence;
    if (today.day != season_day(1) || game_clock_get()->hour >= DAY_START_HOUR) {
        sequence = today.season;
    } else {
        sequence = (u16)((today.season + SEASON_COUNT - 1) % SEASON_COUNT);
    }
    season->sequence_set(sequence);
}

ShisanSyushiBackground::~ShisanSyushiBackground()
{
    for (int i = 0; i < ARRAY_COUNT(sprites); i++) {
        CellSprite::destroy(sprites[i]);
    }
    Cell::release(season, 1);
}

/* The season picture onto the widget list. */
bool ShisanSyushiBackground::update()
{
    WidgetList::instance()->add(season);
    return true;
}

/* Queue the two sprites for drawing. */
void ShisanSyushiBackground::draw()
{
    BillboardDrawList &draw_list = *BillboardDrawList::instance();
    for (int i = 0; i < ARRAY_COUNT(sprites); i++) {
        draw_list.submit(sprites[i]);
    }
}
