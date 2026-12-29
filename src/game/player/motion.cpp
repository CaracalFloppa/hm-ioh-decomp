/* motion.cpp: MotionCellSet, the cells of one motion file, one of them shown. The
 * inhabitants, the animals and other actors of the field use it. */
#include "game/player/motion.hpp"

#include <nnsys/gfd/VramManager/gfd_TexVramMan_Types.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/heap.h"

#include "system/filesystem/file_cache.hpp"
#include "system/filesystem/loader.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cellVramTrans.hpp"

// --------------------
// FUNCTIONS
// --------------------

MotionCellSet::MotionCellSet() : container(0), cell(0), shown(0), vram_cell(0)
{
}

MotionCellSet::~MotionCellSet()
{
    release();
}

/* Load a motion file and make its `count` cells (all of them: the palettes come after them in the
 * file), all with one palette; show one of them. */
void MotionCellSet::create(const char *name, int count, int palette, int shown, int sequence)
{
    u32 i;

    release();
    container = file_cache_acquire(name);
    cells.resize(count);
    XbbTable table(container->data);
    cells_create(&table);
    cells_tiles_load(&table);
    cells_anims_load(&table);
    for (i = 0; i < cell_count(); i++)
        cells_palette_load(&table, i, palette);
    cells_animation_create();
    cell_sequence_set(shown, sequence);
}

/* The same with a palette for each cell. */
void MotionCellSet::create_from_array(const char *name, int count, const int *palettes, int shown,
                                      int sequence)
{
    u32 i;

    release();
    container = file_cache_acquire(name);
    cells.resize(count);
    XbbTable table(container->data);
    cells_create(&table);
    cells_tiles_load(&table);
    cells_anims_load(&table);
    for (i = 0; i < cell_count(); i++)
        cells_palette_load(&table, i, palettes[i]);
    cells_animation_create();
    cell_sequence_set(shown, sequence);
}

/* Release the cells and the file. */
void MotionCellSet::release()
{
    u32 i;

    if (cell_count() == 0)
        return;
    for (i = 0; i < cell_count(); i++) {
        Cell *cell = cells[i];

        if (cell->transfer_state_handle != -1) {
            CellVramTrans::instance()->state_handle_free(cell->transfer_state_handle);
            cell->transfer_state_handle = -1;
        }
        delete cell->cell_animation;
        if (i == vram_cell)
            image_cache_release_by_key(cell->chr_key, cell->chr_key_type, cell->vram_key);
        else
            image_cache_release_by_key_keep_vram(cell->chr_key, cell->chr_key_type);
        palette_cache_release_by_vram_key(cell->palette_key);
        cell_cache_release_by_key(cell->cells_key, cell->cells_key_type);
        anim_cache_release_by_key(cell->anims_key, cell->anims_key_type);
        delete cell;
        cells[i] = 0;
    }
    cells.clear();
    file_cache_release(&container);
}

void MotionCellSet::cell_submit()
{
    cell->draw_flags_set(CELL_ONSCREEN_ONLY);
    WidgetList::instance()->add(cell);
}

void MotionCellSet::cell_sequence_set(int index, int sequence)
{
    cell = cells[index];
    shown = index;
    cell->sequence_set(sequence);
    cell->start_animation();
    shown = index;
}

/* Make the cells and find the largest, whose VRAM block they will share. */
void MotionCellSet::cells_create(XbbTable *table)
{
    u32 largest_index = 0;
    Cell *largest = 0;
    u32 i;

    for (i = 0; i < cell_count(); i++) {
        Cell *cell = new ("motion.cpp(190)") Cell;
        void *data = cell_data(table, i, MOTION_FILE_CELLS);
        int index = cell_file_index(table, i, MOTION_FILE_CELLS);

        cell_cache_acquire(&cell->cell_bank, data, &cell->vram_transfer_size, table->name_at(index),
                           &cell->cells_key, &cell->cells_key_type);
        cell->cells_data = data;
        if (largest == 0 || largest->vram_transfer_size < cell->vram_transfer_size) {
            largest = cell;
            largest_index = i;
        }
        cells[i] = cell;
    }
    vram_cell = largest_index;
}

/* Load the largest cell's tiles first and then the others' into the same VRAM block. Each cell
 * notes which file its tiles came from. */
void MotionCellSet::cells_tiles_load(XbbTable *table)
{
    Cell *current_cell;
    unsigned int i;
    Cell *cell;
    int file_index;
    void *tiles_file;
    const char *name;

    current_cell = cells[vram_cell];

    tiles_file = cell_data(table, vram_cell, MOTION_FILE_TILES);
    file_index = cell_file_index(table, vram_cell, MOTION_FILE_TILES);
    name = table->name_at(file_index);
    image_cache_load_ex(&current_cell->image_proxy, &current_cell->character, tiles_file,
                        &current_cell->vram_key, name, &current_cell->chr_key,
                        &current_cell->chr_key_type, current_cell->vram_transfer_size);
    current_cell->chr_data = tiles_file;

    for (i = 0; i < cell_count(); i++) {
        if (i != vram_cell) {
            cell = cells[i];

            tiles_file = cell_data(table, i, MOTION_FILE_TILES);
            file_index = cell_file_index(table, i, MOTION_FILE_TILES);
            name = table->name_at(file_index);
            image_cache_load_shared_vram(&cell->image_proxy, &cell->character, tiles_file,
                                         &current_cell->vram_key, &cell->vram_key, name,
                                         &cell->chr_key, &cell->chr_key_type);
            cell->chr_data = tiles_file;
        }
    }
}

void MotionCellSet::cells_anims_load(XbbTable *table)
{
    u32 i;

    for (i = 0; i < cell_count(); i++) {
        Cell *cell = cells[i];
        void *data = cell_data(table, i, MOTION_FILE_ANIMS);
        int index = cell_file_index(table, i, MOTION_FILE_ANIMS);

        anim_cache_acquire(&cell->anim_bank, data, table->name_at(index), &cell->anims_key,
                           &cell->anims_key_type);
        cell->anims_data = data;
    }
}

/* Load a palette for the cell at `position`. */
void MotionCellSet::cells_palette_load(XbbTable *table, int position, int palette)
{
    Cell *cell = cells[position];
    void *data = cell_data(table, palette, MOTION_FILE_PALETTE);
    int index = cell_file_index(table, palette, MOTION_FILE_PALETTE);

    palette_cache_load_ex(&cell->palette_proxy, data, &cell->palette_key, table->name_at(index));
    cell->palette_data = data;
}

void MotionCellSet::cells_animation_create()
{
    u32 i;

    for (i = 0; i < cell_count(); i++) {
        Cell *cell = cells[i];

        cell->transfer_state_handle = CellVramTrans::s_instance->state_handle_acquire();
        cell->cell_animation = 0;
        cell->cell_animation = new ("motion.cpp(296)") NNSG2dCellAnimation;
        CellVramTrans *trans = CellVramTrans::s_instance;
        NNSG2dCharacterData *chr = cell->character;
        trans->cell_animation_init(
            cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0), cell->cell_bank,
            cell->transfer_state_handle, NNS_GfdGetTexKeyAddr(cell->vram_key),
            NNS_G2D_VRAM_ADDR_NONE, NNS_G2D_VRAM_ADDR_NONE, 0, (const u8 *)chr->pRawData,
            chr->szByte);
        cell->world_z = 0;
        cell->z = 0;
        cell->first_cell_oam_count = 0;
        cell->unk_02 = 0;
        cell->scale_x = FX32_ONE;
        cell->scale_y = FX32_ONE;
        cell->x = FX32_CONST(128);
        cell->y = FX32_CONST(96);
        cell->alpha = CELL_ALPHA_OPAQUE;
        cell->draw_flags_assign(CELL_LIT);
    }
}

/* One of a cell's files (MotionCellFile). The archive has each cell's files in turn, then the
 * palettes. */
void *MotionCellSet::cell_data(XbbTable *table, int index, MotionCellFile file)
{
    int file_index = 0;

    switch (file) {
    case MOTION_FILE_TILES:
    case MOTION_FILE_CELLS:
    case MOTION_FILE_ANIMS:
        file_index = index * MOTION_FILES_PER_CELL + file;
        break;
    case MOTION_FILE_PALETTE:
        file_index = index + cell_count() * MOTION_FILES_PER_CELL;
        break;
    }
    return table->data_at(file_index);
}

/* Where cell_data's file is in the archive. */
int MotionCellSet::cell_file_index(XbbTable *unused, int index, MotionCellFile file)
{
    int file_index = 0;

    switch (file) {
    case MOTION_FILE_TILES:
    case MOTION_FILE_CELLS:
    case MOTION_FILE_ANIMS:
        file_index = index * MOTION_FILES_PER_CELL + file;
        break;
    case MOTION_FILE_PALETTE:
        file_index = index + cell_count() * MOTION_FILES_PER_CELL;
        break;
    }
    return file_index;
}

u32 MotionCellSet::cell_count()
{
    return cells.size();
}
