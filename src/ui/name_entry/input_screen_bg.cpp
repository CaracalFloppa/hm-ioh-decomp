/* input_screen_bg.cpp: the name entry screen's background picture, under the keyboard.
 *
 * The class is in ui/name_entry/input_screen_bg.hpp. */
#include "ui/name_entry/input_screen_bg.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/console_sprites.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The console background picture (when asked for) and the screen's own at `depth` + 1. */
InputScreenBg::InputScreenBg(int depth, XbbTable *gfx_table, int with_background)
{
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;

    if (with_background != 0) {
        console_background = console_bg_sprite_create(depth, 128, 96, 256, 192);
    } else {
        console_background = 0;
    }
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("name00.NCBR"));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("name00.NCLR"));
    sprite = sprite_create_screen_named_sized(tiles, palette, 128, 96, 256, 192, "name00.NCBR",
                                              "name00.NCLR", 0, 0);
    sprite->set_depth(depth + 1);
}

InputScreenBg::~InputScreenBg()
{
    if (console_background != 0)
        CellSprite::destroy(console_background);
    CellSprite::destroy(sprite);
}

/* Submit both pictures to the billboard list. */
void InputScreenBg::render()
{
    if (console_background != 0)
        BillboardDrawList::instance()->submit(console_background);
    BillboardDrawList::instance()->submit(sprite);
}
