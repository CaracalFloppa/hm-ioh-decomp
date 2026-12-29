/* PlayerMotion.cpp: the player's sprite. It loads the player's motion files, the boy's or the
 * girl's, makes a cell for each of a motion's animations and shows one of them. */
#include "game/player/PlayerMotion.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nnsys/g2d/load/g2d_NCG_load.h>
#include <nnsys/gfd/VramManager/gfd_TexVramMan_Types.h>
#include <nitro/os/ARM9/cache.h>
#include <nitro/os/common/tick.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/game_state/game_state.hpp"
#include "game/player/motion.hpp"
#include "game/player/player.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/loader.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/scene/scratch_buffer.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cellVramTrans.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The scratch area's first part, where a cell's tiles are unpacked; the base motion's file lies
 * after it. */
#define MOTION_UNPACK_SIZE 0x10000

// --------------------
// DATA
// --------------------

/* Each motion's file, the boy's and the girl's. */
const char *player_motion_boy_paths[PLAYER_MOTION_COUNT] = {
    /* PLAYER_MOTION_BASE */ "rom/pics/char/boy/boy1.xbb",
    /* PLAYER_MOTION_AXE */ "rom/pics/char/boy/boy_axe.xbb",
    /* PLAYER_MOTION_FISHING_ROD */ "rom/pics/char/boy/boy_fishing_rod.xbb",
    /* PLAYER_MOTION_HAMMER */ "rom/pics/char/boy/boy_hammer.xbb",
    /* PLAYER_MOTION_HOE */ "rom/pics/char/boy/boy_hoe.xbb",
    /* PLAYER_MOTION_HORSE */ "rom/pics/char/boy/boy_horse.xbb",
    /* PLAYER_MOTION_RAISE */ "rom/pics/char/boy/boy_raise.xbb",
    /* PLAYER_MOTION_SICK */ "rom/pics/char/boy/boy_sick.xbb",
    /* PLAYER_MOTION_SICKLE */ "rom/pics/char/boy/boy_sickle.xbb",
    /* PLAYER_MOTION_ANIMAL_DRUG */ "rom/pics/char/boy/boy_use_animal_drug.xbb",
    /* PLAYER_MOTION_BELL */ "rom/pics/char/boy/boy_use_bell.xbb",
    /* PLAYER_MOTION_BRUSH */ "rom/pics/char/boy/boy_use_brush.xbb",
    /* PLAYER_MOTION_CATTLE_SEED */ "rom/pics/char/boy/boy_use_cattle_seed.xbb",
    /* PLAYER_MOTION_HAIR_CLIP */ "rom/pics/char/boy/boy_use_hair_clip.xbb",
    /* PLAYER_MOTION_MILK_MACHINE */ "rom/pics/char/boy/boy_use_milk_machine.xbb",
    /* PLAYER_MOTION_SEED */ "rom/pics/char/boy/boy_use_seed.xbb",
    /* PLAYER_MOTION_SHEEP_SEED */ "rom/pics/char/boy/boy_use_sheep_seed.xbb",
    /* PLAYER_MOTION_WATERING_CAN */ "rom/pics/char/boy/boy_watering_can.xbb",
};

const char *player_motion_girl_paths[PLAYER_MOTION_COUNT] = {
    /* PLAYER_MOTION_BASE */ "rom/pics/char/girl/girl1.xbb",
    /* PLAYER_MOTION_AXE */ "rom/pics/char/girl/girl_axe.xbb",
    /* PLAYER_MOTION_FISHING_ROD */ "rom/pics/char/girl/girl_fishing_rod.xbb",
    /* PLAYER_MOTION_HAMMER */ "rom/pics/char/girl/girl_hammer.xbb",
    /* PLAYER_MOTION_HOE */ "rom/pics/char/girl/girl_hoe.xbb",
    /* PLAYER_MOTION_HORSE */ "rom/pics/char/girl/girl_horse.xbb",
    /* PLAYER_MOTION_RAISE */ "rom/pics/char/girl/girl_raise.xbb",
    /* PLAYER_MOTION_SICK */ "rom/pics/char/girl/girl_sick.xbb",
    /* PLAYER_MOTION_SICKLE */ "rom/pics/char/girl/girl_sickle.xbb",
    /* PLAYER_MOTION_ANIMAL_DRUG */ "rom/pics/char/girl/girl_use_animal_drug.xbb",
    /* PLAYER_MOTION_BELL */ "rom/pics/char/girl/girl_use_bell.xbb",
    /* PLAYER_MOTION_BRUSH */ "rom/pics/char/girl/girl_use_brush.xbb",
    /* PLAYER_MOTION_CATTLE_SEED */ "rom/pics/char/girl/girl_use_cattle_seed.xbb",
    /* PLAYER_MOTION_HAIR_CLIP */ "rom/pics/char/girl/girl_use_hair_clip.xbb",
    /* PLAYER_MOTION_MILK_MACHINE */ "rom/pics/char/girl/girl_use_milk_machine.xbb",
    /* PLAYER_MOTION_SEED */ "rom/pics/char/girl/girl_use_seed.xbb",
    /* PLAYER_MOTION_SHEEP_SEED */ "rom/pics/char/girl/girl_use_sheep_seed.xbb",
    /* PLAYER_MOTION_WATERING_CAN */ "rom/pics/char/girl/girl_watering_can.xbb",
};

/* The cells in each motion's file, by motion + 1. The first number, 0, is where the first motion's
 * cells start in PlayerMotion::cells. */
const int player_motion_cell_counts[PLAYER_MOTION_COUNT + 1] = {
    /* The counts sum to PLAYER_ANIM_COUNT, the size of PlayerMotion::cells, and number the
     * PlayerAnim cells in this order: a motion file with another cell count needs both changed. */
    /* the first cell */ 0,
    /* PLAYER_MOTION_BASE */ 18,
    /* PLAYER_MOTION_AXE */ 3,
    /* PLAYER_MOTION_FISHING_ROD */ 5,
    /* PLAYER_MOTION_HAMMER */ 3,
    /* PLAYER_MOTION_HOE */ 3,
    /* PLAYER_MOTION_HORSE */ 3,
    /* PLAYER_MOTION_RAISE */ 4,
    /* PLAYER_MOTION_SICK */ 1,
    /* PLAYER_MOTION_SICKLE */ 3,
    /* PLAYER_MOTION_ANIMAL_DRUG */ 1,
    /* PLAYER_MOTION_BELL */ 1,
    /* PLAYER_MOTION_BRUSH */ 3,
    /* PLAYER_MOTION_CATTLE_SEED */ 1,
    /* PLAYER_MOTION_HAIR_CLIP */ 3,
    /* PLAYER_MOTION_MILK_MACHINE */ 3,
    /* PLAYER_MOTION_SEED */ 1,
    /* PLAYER_MOTION_SHEEP_SEED */ 1,
    /* PLAYER_MOTION_WATERING_CAN */ 4,
};

// --------------------
// FUNCTIONS
// --------------------

/* The base motion, with the player idle on the screen. The first loop clears PLAYER_ANIM_COUNT
 * entries of largest_cell too, which has PLAYER_MOTION_COUNT: the members after it are cleared
 * as well, and set again below, and so are the 128 bytes behind the object. Those are Player's
 * own members, whose constructor runs after this one. */
PlayerMotion::PlayerMotion() : shadow(ACTOR_SHADOW_LARGE, -4)
{
    int i;
    u32 len;
    const char *path;
    const MICompressionHeader *compressed;

    active_cell = 0;
    for (i = 0; i < PLAYER_ANIM_COUNT; i++) {
        cells[i] = 0;
        largest_cell[i] = 0;
    }
    for (i = 0; i < PLAYER_MOTION_COUNT; i++)
        largest_cell[i] = 0;
    unk_1EC = -1;
    unk_1F0 = 0;
    motion = 0;
    cell_base = -1;
    cell_count = 0;
    motion_data = 0;
    load_state = MOTION_LOAD_DONE;
    base_motion_data = scratch_buffer() + MOTION_UNPACK_SIZE;
    if (GameState::s_instance->stat_get(STAT_PLAYER_IS_GIRL) == 0)
        path = player_motion_boy_paths[0];
    else
        path = player_motion_girl_paths[0];
    base_motion_file.open(path);
    len = base_motion_file.length();
    base_motion_file.read(len, base_motion_data);
    DC_FlushRange(base_motion_data, len);
    XbbTable table(base_motion_data);
    cells_rebuild(&table);
    active_cell = cells[PLAYER_ANIM_IDLE];
    compressed = static_cast<const MICompressionHeader *>(
        cell_data(&table, PLAYER_ANIM_IDLE, MOTION_FILE_TILES));
    MI_UncompressLZ8(compressed, scratch_buffer());
    DC_FlushRange(scratch_buffer(), MOTION_UNPACK_SIZE);
    NNS_G2dInitImageProxy(&active_cell->image_proxy);
    NNS_G2dGetUnpackedCharacterData(scratch_buffer(), &active_cell->character);
    NNS_G2dLoadImageVramTransfer(active_cell->character,
                                 NNS_GfdGetTexKeyAddr(active_cell->vram_key),
                                 NNS_G2D_VRAM_TYPE_3DMAIN, &active_cell->image_proxy);
    active_cell->chr_data = scratch_buffer();
    if (active_cell->transfer_state_handle == -1)
        active_cell->transfer_state_handle = CellVramTrans::s_instance->state_handle_acquire();
    CellVramTrans *trans = CellVramTrans::s_instance;
    Cell *cell = active_cell;
    NNSG2dCharacterData *chr = cell->character;
    trans->cell_animation_init(
        active_cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0),
        cell->cell_bank, cell->transfer_state_handle, NNS_GfdGetTexKeyAddr(cell->vram_key),
        NNS_G2D_VRAM_ADDR_NONE, NNS_G2D_VRAM_ADDR_NONE, 0, (const u8 *)chr->pRawData, chr->szByte);
    load_ticks = 0;
}

PlayerMotion::~PlayerMotion()
{
    release_motion();
    release_base_motion();
}

/* Draw the player nearer the camera and without a shadow, in front of the horse or of the bed
 * they sleep in. */
void PlayerMotion::cells_layer_update(int over_horse)
{
    int i;

    if (over_horse != 0 || anim == PLAYER_ANIM_SLEEP) {
        for (i = 0; i < PLAYER_ANIM_COUNT; i++) {
            if (cells[i] != 0)
                cells[i]->z += FX32_CONST(5);
        }
        shadow.hide();
    } else {
        shadow.show();
    }
}

/* Put every cell and the shadow at a point. */
void PlayerMotion::cells_place(VecFx32 *pos)
{
    int x;
    int y;
    int i;

    world_to_screen(pos, &x, &y);
    for (i = 0; i < PLAYER_ANIM_COUNT; i++) {
        if (cells[i] != 0) {
            cells[i]->x = x << 12;
            cells[i]->y = y << 12;
            cells[i]->world_z = pos->z;
            cells[i]->z = pos->z;
        }
    }
    shadow.place(pos);
}

/* One step of a motion's loading, then the shown cell's animation. */
void PlayerMotion::load_step()
{
    switch (load_state) {
    case MOTION_LOAD_START:
        load_start();
        break;
    case MOTION_LOAD_OPEN:
        motion_file_open();
        break;
    case MOTION_LOAD_READ:
        motion_file_poll();
        break;
    case MOTION_LOAD_BUILD:
        build_cells();
        break;
    case MOTION_LOAD_DONE:
        break;
    }
    active_cell_submit();
}

/* Start to load another motion instead of the loaded one, or say why not (MotionResult). */
MotionResult PlayerMotion::set_motion(int motion)
{
    if (load_state != MOTION_LOAD_DONE)
        return MOTION_BUSY;
    if (motion >= PLAYER_MOTION_COUNT)
        return MOTION_OUT_OF_RANGE;
    if (this->motion == motion)
        return MOTION_UNCHANGED;
    release_motion();
    this->motion = motion;
    load_state = MOTION_LOAD_START;
    return MOTION_STARTED;
}

/* The same as motion_cell_count, for set_cell. */
static inline int cell_count_of(int motion)
{
    return player_motion_cell_counts[motion + 1];
}

/* Show an animation at one of its sequences, or say why not (MotionResult). Its tiles are
 * unpacked in the scratch area and sent to its motion's VRAM block. */
MotionResult PlayerMotion::set_cell(int animation, int sequence)
{
    int base;
    const MICompressionHeader *compressed;

    if (load_state != MOTION_LOAD_DONE)
        return MOTION_BUSY;
    if (motion == 0) {
        if (animation >= cell_count_of(motion))
            return MOTION_OUT_OF_RANGE;
    } else if (animation >= cell_base + cell_count)
        return MOTION_OUT_OF_RANGE;
    if (cells[animation] == 0)
        return MOTION_UNCHANGED;
    base = player_motion_cell_counts[1];
    XbbTable table(animation < base ? base_motion_data : motion_data);
    active_cell = cells[animation];
    compressed = static_cast<const MICompressionHeader *>(
        cell_data(&table, animation < base ? animation : animation - cell_base, MOTION_FILE_TILES));
    MI_UncompressLZ8(compressed, scratch_buffer());
    DC_FlushRange(scratch_buffer(), MOTION_UNPACK_SIZE);
    NNS_G2dInitImageProxy(&active_cell->image_proxy);
    NNS_G2dGetUnpackedCharacterData(scratch_buffer(), &active_cell->character);
    NNS_G2dLoadImageVramTransfer(active_cell->character,
                                 NNS_GfdGetTexKeyAddr(active_cell->vram_key),
                                 NNS_G2D_VRAM_TYPE_3DMAIN, &active_cell->image_proxy);
    active_cell->chr_data = scratch_buffer();
    CellVramTrans *trans = CellVramTrans::instance();
    Cell *cell = active_cell;
    NNSG2dCharacterData *chr = cell->character;
    trans->cell_animation_init(
        active_cell->cell_animation, NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, 0),
        cell->cell_bank, cell->transfer_state_handle, NNS_GfdGetTexKeyAddr(cell->vram_key),
        NNS_G2D_VRAM_ADDR_NONE, NNS_G2D_VRAM_ADDR_NONE, 0, (const u8 *)chr->pRawData, chr->szByte);
    cell_sequence_set(sequence);
    active_cell->cell_animation->animCtrl.bActive = TRUE;
    anim = animation;
    return MOTION_STARTED;
}

/* Show another sequence of the same cell; -1 when it has none of that number. */
int PlayerMotion::cell_sequence_set(int sequence)
{
    const NNSG2dAnimBankData *bank = active_cell->anim_bank;

    if (sequence >= bank->numSequences)
        return -1;
    NNS_G2dSetCellAnimationSequence(active_cell->cell_animation,
                                    NNS_G2dGetAnimSequenceByIdx(bank, (u16)sequence));
    return 1;
}

/* Release every cell of the base motion. base_motion_data lies in the scratch area, so the heap
 * refuses this delete[] and nothing is freed. */
void PlayerMotion::release_base_motion()
{
    int count;
    int i;

    delete[] base_motion_data;
    count = player_motion_cell_counts[1];
    for (i = 0; i < count; i++) {
        if (cells[i]->transfer_state_handle != -1) {
            CellVramTrans::instance()->state_handle_free(cells[i]->transfer_state_handle);
            cells[i]->transfer_state_handle = -1;
        }
        if (cells[i]->cell_animation != 0)
            delete cells[i]->cell_animation;
        if (i == largest_cell_get(0))
            NNS_GfdFreeTexVram(cells[i]->vram_key);
        palette_cache_release_by_vram_key(cells[i]->palette_key);
        cell_cache_release_by_key(cells[i]->cells_key, cells[i]->cells_key_type);
        anim_cache_release_by_key(cells[i]->anims_key, cells[i]->anims_key_type);
        delete cells[i];
        cells[i] = 0;
    }
}

void PlayerMotion::release_motion()
{
    int i;
    Cell *cell;

    if (motion == 0)
        return;
    delete[] motion_data;
    for (i = 0; i < cell_count; i++) {
        cell = cell_get(i);
        if (cell->transfer_state_handle != -1) {
            CellVramTrans::instance()->state_handle_free(cell->transfer_state_handle);
            cell->transfer_state_handle = -1;
        }
        if (cell->cell_animation != 0)
            delete cell->cell_animation;
        if (i == largest_cell_get(motion))
            NNS_GfdFreeTexVram(cell->vram_key);
        palette_cache_release_by_vram_key(cell->palette_key);
        cell_cache_release_by_key(cell->cells_key, cell->cells_key_type);
        anim_cache_release_by_key(cell->anims_key, cell->anims_key_type);
        delete cell;
        cell_set(i, 0);
    }
    motion = 0;
}

bool PlayerMotion::active_cell_animating()
{
    return active_cell->cell_animation->animCtrl.bActive != 0;
}

void PlayerMotion::active_cell_submit()
{
    active_cell->draw_flags_set(CELL_DEPTH_STEPPED);
    WidgetList::instance()->add(active_cell);
}

bool PlayerMotion::load_start()
{
    load_state = MOTION_LOAD_OPEN;
    return true;
}

/* Start to read the motion's file. */
bool PlayerMotion::motion_file_open()
{
    const char *path;

    if (GameState::instance()->stat_get(STAT_PLAYER_IS_GIRL) == 0)
        path = player_motion_boy_paths[motion];
    else
        path = player_motion_girl_paths[motion];
    motion_data = (u8 *)motion_file.load_all_async(path);
    load_state = MOTION_LOAD_READ;
    return true;
}

/* Whether the file is read. */
bool PlayerMotion::motion_file_poll()
{
    if (!motion_file.is_busy()) {
        load_state = MOTION_LOAD_BUILD;
        return true;
    }
    return false;
}

/* Make the motion's cells; load_ticks says how long it took. */
bool PlayerMotion::build_cells()
{
    XbbTable handle(motion_data);

    load_ticks = OS_GetTick();
    cells_rebuild(&handle);
    load_ticks = OS_GetTick() - load_ticks;
    load_state = MOTION_LOAD_DONE;
    return true;
}

int PlayerMotion::motion_cell_count(int motion)
{
    return player_motion_cell_counts[motion + 1];
}

/* The index of the loaded motion's first cell in cells[]. */
int PlayerMotion::cell_base_index()
{
    int base = 0;
    int i;

    for (i = 0; i <= motion; i++)
        base += player_motion_cell_counts[i];
    return base;
}

void PlayerMotion::cell_set(int index, Cell *value)
{
    cells[cell_base + index] = value;
}

Cell *PlayerMotion::cell_get(int index)
{
    return cells[cell_base + index];
}

int PlayerMotion::largest_cell_get(int index)
{
    return largest_cell[index];
}

void PlayerMotion::cells_rebuild(XbbTable *table)
{
    int count;

    count = motion_cell_count(motion);
    cell_base = cell_base_index();
    cells_create(table);
    cells_vram_create(table);
    cells_anims_load(table);
    cells_palette_load(table, 0);
    cells_animation_create();
    if (cell_base != 0)
        cell_count = count;
}

/* Make the cells and find the one with the most tiles, which sizes the VRAM block. */
void PlayerMotion::cells_create(XbbTable *table)
{
    int count;
    Cell *best;
    int best_index;
    int i;
    Cell *node;
    NNSG2dBinaryFileHeader *data;
    int index;
    const char *name;

    count = motion_cell_count(motion);
    best_index = 0;
    best = 0;
    for (i = 0; i < count; i++) {
        node = new ("PlayerMotion.cpp(784)") Cell;
        data = static_cast<NNSG2dBinaryFileHeader *>(cell_data(table, i, MOTION_FILE_CELLS));
        index = cell_file_index(table, i, MOTION_FILE_CELLS);
        name = table->name_at(index);
        cell_cache_acquire(&node->cell_bank, data, &node->vram_transfer_size, name,
                           &node->cells_key, &node->cells_key_type);
        node->cells_data = data;
        if (best == 0 || best->vram_transfer_size < node->vram_transfer_size) {
            best = node;
            best_index = i;
        }
        cells[cell_base + i] = node;
    }
    largest_cell[motion] = best_index;
}

/* One VRAM block for all of the motion's cells: only one is shown at a time. */
void PlayerMotion::cells_vram_create(XbbTable *unused)
{
    int count;
    int largest;
    int i;
    Cell *shared_cell;

    count = motion_cell_count(motion);
    largest = this->largest_cell[motion];
    shared_cell = cells[cell_base + largest];
    shared_cell->vram_key = NNS_GfdAllocTexVram(shared_cell->vram_transfer_size, FALSE, 0);
    for (i = 0; i < count; i++) {
        if (i != largest)
            cells[cell_base + i]->vram_key = shared_cell->vram_key;
    }
}

void PlayerMotion::cells_anims_load(XbbTable *table)
{
    int count;
    int i;
    NNSG2dBinaryFileHeader *data;
    int index;
    const char *name;
    Cell *cell;

    count = motion_cell_count(motion);
    for (i = 0; i < count; i++) {
        cell = cells[cell_base + i];
        data = static_cast<NNSG2dBinaryFileHeader *>(cell_data(table, i, MOTION_FILE_ANIMS));
        index = cell_file_index(table, i, MOTION_FILE_ANIMS);
        name = table->name_at(index);
        anim_cache_acquire(&cell->anim_bank, data, name, &cell->anims_key, &cell->anims_key_type);
        cell->anims_data = data;
    }
}

void PlayerMotion::cells_palette_load(XbbTable *table, int palette)
{
    int count;
    int i;
    NNSG2dBinaryFileHeader *data;
    int size;
    int index;
    Cell *cell;

    count = motion_cell_count(motion);
    for (i = 0; i < count; i++) {
        cell = cells[cell_base + i];
        data =
            static_cast<NNSG2dBinaryFileHeader *>(cell_data(table, palette, MOTION_FILE_PALETTE));
        size = cell_data_size(table, palette, MOTION_FILE_PALETTE);
        DC_FlushRange(data, size);
        index = cell_file_index(table, palette, MOTION_FILE_PALETTE);
        palette_cache_load_transfer(&cell->palette_proxy, data, &cell->palette_key,
                                    table->name_at(index));
        cell->palette_data = data;
    }
}

void PlayerMotion::cells_animation_create()
{
    int count;
    int i;
    Cell *cell;

    count = motion_cell_count(motion);
    for (i = 0; i < count; i++) {
        cell = cells[cell_base + i];
        cell->transfer_state_handle = CellVramTrans::instance()->state_handle_acquire();
        cell->cell_animation = 0;
        cell->cell_animation = new ("PlayerMotion.cpp(927)") NNSG2dCellAnimation;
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
void *PlayerMotion::cell_data(XbbTable *table, int index, MotionCellFile file)
{
    int value = 0;
    switch (file) {
    case MOTION_FILE_TILES:
    case MOTION_FILE_CELLS:
    case MOTION_FILE_ANIMS:
        value = index * MOTION_FILES_PER_CELL + file;
        break;
    case MOTION_FILE_PALETTE:
        value = index + motion_cell_count(motion) * MOTION_FILES_PER_CELL;
        break;
    }
    return table->data_at(value);
}

int PlayerMotion::cell_data_size(XbbTable *table, int index, MotionCellFile file)
{
    int value = 0;
    switch (file) {
    case MOTION_FILE_TILES:
    case MOTION_FILE_CELLS:
    case MOTION_FILE_ANIMS:
        value = index * MOTION_FILES_PER_CELL + file;
        break;
    case MOTION_FILE_PALETTE:
        value = index + motion_cell_count(motion) * MOTION_FILES_PER_CELL;
        break;
    }
    return table->size_at(value);
}

/* Where cell_data's file is in the archive. */
int PlayerMotion::cell_file_index(XbbTable *unused, int index, MotionCellFile file)
{
    int value = 0;
    switch (file) {
    case MOTION_FILE_TILES:
    case MOTION_FILE_CELLS:
    case MOTION_FILE_ANIMS:
        value = index * MOTION_FILES_PER_CELL + file;
        break;
    case MOTION_FILE_PALETTE:
        value = index + motion_cell_count(motion) * MOTION_FILES_PER_CELL;
        break;
    }
    return value;
}

void PlayerMotion::active_cell_pause(bool paused)
{
    if (paused)
        active_cell->draw_flags_set(CELL_ANIM_PAUSED);
    else
        active_cell->draw_flags_clear(CELL_ANIM_PAUSED);
}
