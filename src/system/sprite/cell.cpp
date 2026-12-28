/* cell.cpp: the cell (2D sprite) object: its setters and queries, constructors and setup.
 */
#include "system/sprite/cell.hpp"

#include <nnsys/gfd.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <nnsys/g2d/g2d_Image.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/heap.h"

#include "system/filesystem/loader.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sprite/cellVramTrans.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Starts the cell's animation. */
void Cell::start_animation()
{
    NNS_G2dStartAnimCtrl(&cell_animation->animCtrl);
}

/* Plays animation sequence `index` of the cell's bank (kept in `sequence`). */
void Cell::sequence_set(u16 index)
{
    sequence = index;
    NNS_G2dSetCellAnimationSequence(cell_animation, NNS_G2dGetAnimSequenceByIdx(anim_bank, index));
}

/* The speed of the cell's animation. Callers pass 0 (stopped) up to FX32_CONST(4); FX32_ONE is
 * normal. */
void Cell::set_animation_speed(fx32 speed)
{
    NNS_G2dSetAnimCtrlSpeed(&cell_animation->animCtrl, speed);
}

/* True while the cell's animation runs. */
bool Cell::animation_active() const
{
    return NNS_G2dIsAnimCtrlActive(&cell_animation->animCtrl) != 0;
}

/* True when sequence `index` of the cell's animation bank plays forward in a loop. */
bool Cell::sequence_loops(int index) const
{
    return anim_bank->pSequenceArrayHead[index].playMode == NNS_G2D_ANIMATIONPLAYMODE_FORWARD_LOOP;
}

/* The cell's z, a whole depth (stored <<12). */
void Cell::set_depth(int z)
{
    this->z = z << 12;
}

void Cell::set_z(int z)
{
    this->z = z;
}

/* A pixel position (stored <<12). */
void Cell::set_position(int x, int y)
{
    this->x = x << 12;
    this->y = y << 12;
}

/* Places the cell at a world position: the projected screen point as its position, the world z as
 * both its world z and its drawing z. Returns world_to_screen's result (0: on screen). */
int Cell::set_world_position(VecFx32 *pos)
{
    int x;
    int y;
    int result = world_to_screen(pos, &x, &y);

    this->x = x << 12;
    this->y = y << 12;
    world_z = pos->z;
    z = pos->z;
    return result;
}

/* set_world_position(VecFx32 *) with the world position given as three values. */
void Cell::set_world_position(int x, int y, int z)
{
    VecFx32 pos;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    world_z = z;
    this->z = z;
    set_world_position(&pos);
}

void Cell::draw_flags_set(u16 mask)
{
    draw_flags |= mask;
}

void Cell::draw_flags_assign(u16 value)
{
    draw_flags = value;
}

void Cell::draw_flags_clear(u16 mask)
{
    draw_flags &= ~mask;
}

Cell *cell_create_data(void *chr, void *pltt, void *cells, const char *chr_name,
                       const char *pltt_name, const char *cells_name, short x, short y)
{
    Cell *cell = new ("cell.cpp(348)") Cell;

    cell_cache_acquire(&cell->cell_bank, cells, &cell->vram_transfer_size, cells_name,
                       &cell->cells_key, &cell->cells_key_type);
    image_cache_load_transfer(&cell->image_proxy, &cell->character, chr, &cell->vram_key, chr_name,
                              &cell->chr_key, &cell->chr_key_type);
    palette_cache_load_transfer(&cell->palette_proxy, pltt, &cell->palette_key, pltt_name);

    cell->cells_data = cells;
    cell->chr_data = chr;
    cell->palette_data = pltt;
    /* anims_data is not set: release tests what the heap block held there. The shop's enlarge
     * window and the opening keep their buffers, so nothing is deleted through it. */
    cell->transfer_state_handle = -1;
    cell->cell_animation = 0;
    cell->unk_02 = 0;
    cell->scale_x = FX32_ONE;
    cell->scale_y = FX32_ONE;
    cell->x = x << 12;
    cell->y = y << 12;
    cell->alpha = CELL_ALPHA_OPAQUE;
    cell->draw_flags = CELL_SCREEN_SPACE;
    cell->world_z = 0;
    cell->z = 0;
    cell->first_cell_oam_count = cell->cell_bank->pCellDataArrayHead->numOAMAttrs;
    return cell;
}

/* An animated cell from four files already in memory (a screen's archive), registered in the
 * resource caches under their names: sequence 0 of its animation bank, at (x, y) in screen space,
 * opaque and unscaled. */
Cell *cell_create_data_animated(void *chr, void *pltt, void *cells, void *anims,
                                const char *chr_name, const char *pltt_name, const char *cells_name,
                                const char *anims_name, short x, short y)
{
    Cell *cell = new ("cell.cpp(418)") Cell;

    cell_cache_acquire(&cell->cell_bank, cells, &cell->vram_transfer_size, cells_name,
                       &cell->cells_key, &cell->cells_key_type);
    image_cache_load_transfer(&cell->image_proxy, &cell->character, chr, &cell->vram_key, chr_name,
                              &cell->chr_key, &cell->chr_key_type);
    palette_cache_load_transfer(&cell->palette_proxy, pltt, &cell->palette_key, pltt_name);
    anim_cache_acquire(&cell->anim_bank, anims, anims_name, &cell->anims_key,
                       &cell->anims_key_type);

    cell->cells_data = cells;
    cell->chr_data = chr;
    cell->palette_data = pltt;
    cell->anims_data = anims;
    cell->transfer_state_handle = -1;
    cell->cell_animation = 0;
    cell->cell_animation = new ("cell.cpp(443)") NNSG2dCellAnimation;
    NNS_G2dInitCellAnimation(cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0),
                             cell->cell_bank);
    cell->unk_02 = 0;
    cell->scale_x = FX32_ONE;
    cell->scale_y = FX32_ONE;
    cell->x = x << 12;
    cell->y = y << 12;
    cell->alpha = CELL_ALPHA_OPAQUE;
    cell->draw_flags = CELL_SCREEN_SPACE;
    cell->world_z = 0;
    cell->z = 0;
    cell->first_cell_oam_count = cell->cell_bank->pCellDataArrayHead->numOAMAttrs;
    return cell;
}

/* An animated cell loaded from its four files, whose tiles go to VRAM a frame at a time: it takes
 * a cell transfer state of CellVramTrans (freed by release) and copies each animation frame's
 * tiles when it shows. Unlike the other constructors it starts with no draw flags (not in screen
 * space). */
Cell *cell_create_files_transfer(const char *chr_path, const char *pltt_path,
                                 const char *cells_path, const char *anims_path, short x, short y)
{
    Cell *cell = new ("cell.cpp(489)") Cell;

    cell->cells_data = cell_file_load(&cell->cell_bank, cells_path, &cell->vram_transfer_size,
                                      &cell->cells_key, &cell->cells_key_type);
    cell->chr_data =
        image_cache_load(&cell->image_proxy, &cell->character, chr_path, &cell->vram_key,
                         &cell->chr_key, &cell->chr_key_type, cell->vram_transfer_size);
    cell->palette_data = palette_cache_load(&cell->palette_proxy, pltt_path, &cell->palette_key);
    cell->anims_data =
        anim_file_load(&cell->anim_bank, anims_path, &cell->anims_key, &cell->anims_key_type);
    cell->transfer_state_handle = CellVramTrans::instance()->state_handle_acquire();
    cell->cell_animation = 0;
    cell->cell_animation = new ("cell.cpp(510)") NNSG2dCellAnimation;
    CellVramTrans::instance()->cell_animation_init(
        cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0), cell->cell_bank,
        cell->transfer_state_handle, NNS_GfdGetTexKeyAddr(cell->vram_key), (u32)-1, (u32)-1, NULL,
        (const u8 *)cell->character->pRawData, cell->character->szByte);
    cell->world_z = 0;
    cell->z = 0;
    cell->first_cell_oam_count = cell->cell_bank->pCellDataArrayHead->numOAMAttrs;
    cell->unk_02 = 0;
    cell->scale_x = FX32_ONE;
    cell->scale_y = FX32_ONE;
    cell->x = x << 12;
    cell->y = y << 12;
    cell->alpha = CELL_ALPHA_OPAQUE;
    cell->draw_flags = 0;
    return cell;
}

/* An animated cell loaded from its four files through the resource caches: sequence 0, at (x, y)
 * in screen space, opaque and unscaled. */
Cell *cell_create_files(const char *chr_path, const char *pltt_path, const char *cells_path,
                        const char *anims_path, short x, short y)
{
    Cell *cell = new ("cell.cpp(637)") Cell;

    cell->cells_data = cell_file_load(&cell->cell_bank, cells_path, &cell->vram_transfer_size,
                                      &cell->cells_key, &cell->cells_key_type);
    cell->chr_data =
        image_cache_load(&cell->image_proxy, &cell->character, chr_path, &cell->vram_key,
                         &cell->chr_key, &cell->chr_key_type, cell->vram_transfer_size);
    cell->palette_data = palette_cache_load(&cell->palette_proxy, pltt_path, &cell->palette_key);
    cell->anims_data =
        anim_file_load(&cell->anim_bank, anims_path, &cell->anims_key, &cell->anims_key_type);
    cell->transfer_state_handle = -1;
    cell->cell_animation = 0;
    cell->cell_animation = new ("cell.cpp(668)") NNSG2dCellAnimation;
    NNS_G2dInitCellAnimation(cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0),
                             cell->cell_bank);
    cell->unk_02 = 0;
    cell->scale_x = FX32_ONE;
    cell->scale_y = FX32_ONE;
    cell->x = x << 12;
    cell->y = y << 12;
    cell->alpha = CELL_ALPHA_OPAQUE;
    cell->draw_flags = CELL_SCREEN_SPACE;
    cell->world_z = 0;
    cell->z = 0;
    cell->first_cell_oam_count = cell->cell_bank->pCellDataArrayHead->numOAMAttrs;
    return cell;
}

/* Releases a cell: drops its VRAM-transfer slot and its four cache entries,
 * frees the cell animation and the cell itself, and frees the loaded buffers
 * too unless keep_buffers is set. */
void Cell::release(Cell *cell, int keep_buffers)
{
    if (cell == 0)
        return;
    if (cell->transfer_state_handle != -1) {
        CellVramTrans::instance()->state_handle_free(cell->transfer_state_handle);
        cell->transfer_state_handle = -1;
    }
    if (cell_cache_release_by_key(cell->cells_key, cell->cells_key_type) && keep_buffers == 0)
        delete static_cast<u8 *>(cell->cells_data);
    if (cell->cell_animation != 0)
        delete cell->cell_animation;
    if (cell->anims_data != 0) {
        if (anim_cache_release_by_key(cell->anims_key, cell->anims_key_type) && keep_buffers == 0)
            delete static_cast<u8 *>(cell->anims_data);
    }
    /* The caches have deleted the image and the palette of a cell from files already; the heap
     * refuses the second delete. */
    if (image_cache_release_by_key(cell->chr_key, cell->chr_key_type, cell->vram_key) &&
        keep_buffers == 0) {
        if (cell->chr_data != 0)
            delete static_cast<u8 *>(cell->chr_data);
    }
    if (palette_cache_release_by_vram_key(cell->palette_key) && keep_buffers == 0) {
        if (cell->palette_data != 0)
            delete static_cast<u8 *>(cell->palette_data);
    }
    delete cell;
}
