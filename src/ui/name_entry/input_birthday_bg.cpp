/* input_birthday_bg.cpp: the birthday entry screen's background: three pictures from the screen's
 * .bin.
 *
 * The class is in ui/name_entry/input_birthday_bg.hpp. */
#include "ui/name_entry/input_birthday_bg.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/name_entry/InputBirthday.hpp"

// --------------------
// DATA
// --------------------

/* The pictures' cell and palette files in the screen's .bin; birthday_bg is drawn with birthday02's
 * palette. */
static const char *s_02_palette = "birthday02.NCLR";
static const char *s_bg_tiles = "birthday_bg.NCBR";
static TileFiles s_00_files = {"birthday00.NCBR", "birthday00.NCLR"};
static const char *s_02_tiles = "birthday02.NCBR";

// --------------------
// FUNCTIONS
// --------------------

/* birthday_bg and birthday00 (256x192 at the screen's center), birthday02 at (64, 24), at depths
 * 0, 1 and 2. */
InputBirthdayBg::InputBirthdayBg(InputBirthday *screen)
{
    XbbTable *gfx_table;

    this->screen = screen;
    gfx_table = screen->gfx_table_get();

    sprites[BIRTHDAY_SPRITE_BG] = sprite_create_screen_named_sized(
        gfx_table->data_by_name(s_bg_tiles), gfx_table->data_by_name(s_02_palette), 128, 96, 256,
        192, s_bg_tiles, s_02_palette, CELL_SPRITE_SCROLL, 0);
    sprites[BIRTHDAY_SPRITE_BG]->set_depth(0);
    sprites[BIRTHDAY_SPRITE_BG]->scroll_s_step = -1;
    sprites[BIRTHDAY_SPRITE_BG]->scroll_t_step = -1;

    sprites[BIRTHDAY_SPRITE_BOARD] = sprite_create_screen_named_sized(
        gfx_table->data_by_name(s_00_files.tiles), gfx_table->data_by_name(s_00_files.palette), 128,
        96, 256, 192, s_00_files.tiles, s_00_files.palette, 0, 0);
    sprites[BIRTHDAY_SPRITE_BOARD]->set_depth(1);

    sprites[BIRTHDAY_SPRITE_TITLE] = sprite_create_screen_named(
        gfx_table->data_by_name(s_02_tiles), gfx_table->data_by_name(s_02_palette), 64, 24,
        s_02_tiles, s_02_palette, 0, 0);
    sprites[BIRTHDAY_SPRITE_TITLE]->set_depth(2);
}

/* Deletes the three pictures. */
InputBirthdayBg::~InputBirthdayBg()
{
    CellSprite::destroy(sprites[BIRTHDAY_SPRITE_BOARD]);
    CellSprite::destroy(sprites[BIRTHDAY_SPRITE_BG]);
    CellSprite::destroy(sprites[BIRTHDAY_SPRITE_TITLE]);
}

/* Submits the three pictures to the billboard draw list. */
void InputBirthdayBg::render()
{
    BillboardDrawList &list = *BillboardDrawList::instance();

    list.submit(sprites[BIRTHDAY_SPRITE_BOARD]);
    list.submit(sprites[BIRTHDAY_SPRITE_BG]);
    list.submit(sprites[BIRTHDAY_SPRITE_TITLE]);
}
