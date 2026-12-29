/* cell_sprite_handles.cpp: the minigames' cell and sprite handles, the owners of one animated cell
 * and of one screen sprite.
 *
 * The classes are in game/minigames/cell_sprite_handles.hpp.
 */
#include "game/minigames/cell_sprite_handles.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "game/minigames/minigame.hpp"
#include "game/minigames/minigame_scene.hpp"

#include "system/filesystem/file_cache.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

CellHandle::CellHandle() : cell(0)
{
}

CellHandle::~CellHandle()
{
    release();
}

/* The cell of the four files from the minigame's gfx_table at (x, y), on the UI layer `layer`. */
void CellHandle::create(const char *tiles, const char *cells, const char *anims,
                        const char *palette, int x, int y, SceneUiLayer layer)
{
    NNSG2dBinaryFileHeader *tiles_data;
    NNSG2dBinaryFileHeader *palette_data;
    NNSG2dBinaryFileHeader *cells_data;
    NNSG2dBinaryFileHeader *anims_data;

    release();
    XbbTable gfx_table(Minigame::instance()->gfx->data);
    tiles_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(tiles));
    palette_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(palette));
    cells_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(cells));
    anims_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(anims));
    cell = cell_create_data_animated(tiles_data, palette_data, cells_data, anims_data, tiles,
                                     palette, cells, anims, (short)x, (short)y);
    cell->set_depth((int)Minigame::instance()->scene->ui_layer_z(layer));
    cell->start_animation();
    cell->draw_flags_clear(CELL_SCREEN_SPACE);
}

void CellHandle::release()
{
    if (cell == 0)
        return;
    Cell::release(cell, 1);
    cell = 0;
}

void CellHandle::submit()
{
    check();
    WidgetList::instance()->add(cell);
}

void CellHandle::set_pos(int x, int y)
{
    check();
    cell->x = x << 12;
    cell->y = y << 12;
}

void CellHandle::sequence_set(int sequence)
{
    check();
    cell->sequence_set((unsigned short)sequence);
}

void CellHandle::get_pos(int *x, int *y)
{
    check();
    *x = cell->x >> 12;
    *y = cell->y >> 12;
}

void CellHandle::check()
{
}

SpriteHandle::SpriteHandle() : sprite(0)
{
}

SpriteHandle::~SpriteHandle()
{
    release();
}

/* The sprite of the files `tiles` and `palette` in the minigame's gfx_table at (x, y), on the UI
 * layer `layer`. */
void SpriteHandle::create(const char *tiles, const char *palette, int x, int y, SceneUiLayer layer)
{
    NNSG2dBinaryFileHeader *tiles_file;
    NNSG2dBinaryFileHeader *palette_file;

    release();
    XbbTable gfx_table(Minigame::instance()->gfx->data);
    tiles_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(tiles));
    palette_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(palette));
    sprite = sprite_create_screen_named(tiles_file, palette_file, (short)x, (short)y, tiles,
                                        palette, 0, 0);
    sprite->set_depth(Minigame::instance()->scene->ui_layer_z(layer));
}

/* The same with the size (w, h). */
void SpriteHandle::create_sized(const char *tiles, const char *palette, int x, int y, int w, int h,
                                SceneUiLayer layer)
{
    NNSG2dBinaryFileHeader *tiles_file;
    NNSG2dBinaryFileHeader *palette_file;

    release();
    XbbTable gfx_table(Minigame::instance()->gfx->data);
    tiles_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(tiles));
    palette_file = static_cast<NNSG2dBinaryFileHeader *>(gfx_table.data_by_name(palette));
    sprite = sprite_create_screen_named_sized(tiles_file, palette_file, (short)x, (short)y, w, h,
                                              tiles, palette, 0, 0);
    sprite->set_depth(Minigame::instance()->scene->ui_layer_z(layer));
}

void SpriteHandle::release()
{
    if (sprite == 0)
        return;
    CellSprite::destroy(sprite);
    sprite = 0;
}

void SpriteHandle::submit()
{
    check();
    BillboardDrawList::instance()->submit(sprite);
}

void SpriteHandle::set_pos(int x, int y)
{
    check();
    sprite->set_position((short)x, (short)y);
}

void SpriteHandle::set_alpha(int alpha)
{
    check();
    if ((unsigned int)alpha > CELL_ALPHA_OPAQUE)
        alpha = CELL_ALPHA_OPAQUE;
    sprite->rect.alpha = alpha;
}

void SpriteHandle::get_pos(int *x, int *y)
{
    check();
    *x = sprite->rect.x;
    *y = sprite->rect.y;
}

int SpriteHandle::get_alpha()
{
    check();
    return sprite->rect.alpha;
}

void SpriteHandle::check()
{
}
