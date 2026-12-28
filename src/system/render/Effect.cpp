/* Effect.cpp: Effect, a one-shot field effect: a cell drawn through the widget list until its life
 * runs out. */
#include "system/render/Effect.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>

#include "common/effect_ids.hpp"
#include "common/heap.h"
#include "common/object_manager.hpp"
#include "common/sound_labels.hpp"

#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

Effect::Effect(const char *chr_path, const char *pltt_path, const char *cells_path,
               const char *anims_path, int id, short x, short y, u16 sequence, u8 endless,
               int warmup, u8 alpha)
{
    cell = 0;
    life = 0;
    this->warmup = warmup;
    cell_from_files = true;
    owned = 0;
    sound_played = false;
    follows_position = false;
    this->id = id;
    alive = true;
    cell = cell_create_files_transfer(chr_path, pltt_path, cells_path, anims_path, x, y);
    cell->sequence_set(sequence);
    cell->alpha = alpha;
    if (endless != 0)
        life = -1;
    else
        life = life_from_cell(cell, sequence);
    cell_lit_setup(id, cell);
}

Effect::Effect(CellImage image, int id, short x, short y, u16 sequence, u8 endless, int warmup)
{
    const NNSG2dAnimSequence *first_sequence;
    Cell *copy;

    cell = 0;
    life = 0;
    this->warmup = warmup;
    cell_from_files = false;
    owned = 0;
    sound_played = false;
    follows_position = false;
    this->id = id;
    alive = true;
    cell = (Cell *)new ("Effect.cpp(74)") CellImage(image);
    cell->cell_animation = new ("Effect.cpp(78)") NNSG2dCellAnimation;
    copy = cell;
    first_sequence = NNS_G2dGetAnimSequenceByIdx(copy->anim_bank, 0);
    NNS_G2dInitCellAnimation(cell->cell_animation, first_sequence, copy->cell_bank);
    cell->set_position(x, y);
    cell->sequence_set(sequence);
    cell->draw_flags_clear(CELL_HIDDEN);
    if (endless != 0)
        life = -1;
    else
        life = life_from_cell(cell, sequence);
    cell_lit_setup(id, cell);
}

Effect::~Effect()
{
    release_cell();
}

/* Free the cell: through Cell::release when it was built from files, else its cell animation and
 * the cell block themselves. */
void Effect::release_cell()
{
    if (cell == 0)
        return;
    if (cell_from_files) {
        Cell::release(cell, 0);
    } else {
        delete cell->cell_animation;
        delete cell;
    }
    cell = 0;
}

/* Wait out the warm-up, then draw the cell through the widget list until the life timer runs out
 * (-1: never). The animation test fires only for a looping sequence that stopped: a finished
 * one-shot sequence fails sequence_loops, so the test reads as inverted and life is what ends an
 * effect. Returns false from the update after `alive` clears. */
bool Effect::update()
{
    if (warmup > 0) {
        warmup--;
        return true;
    }
    if (!alive)
        return false;
    if ((!cell->animation_active() && cell->sequence_loops(cell->sequence)) || life == 0) {
        alive = false;
    } else {
        if (follows_position)
            set_cell_position(&position);
        sound_play_once();
        WidgetList::instance()->add(cell);
        if (life > 0) {
            /* The step WidgetList::update ticks the cell animations by, so life runs out with the
             * sequence. */
            life -= CELL_ANIM_TICK;
            if (life < 0)
                life = 0;
        }
    }
    return true;
}

/* The effect draws in update, so render does nothing. */
void Effect::render()
{
}

void Effect::set_owned(u8 owned)
{
    this->owned = owned;
}

u8 Effect::is_owned()
{
    return owned;
}

Cell *Effect::get_cell()
{
    return cell;
}

bool Effect::is_alive()
{
    return alive;
}

void *Effect::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_EFFECT]);
}

/* The length of animation sequence `sequence` of the cell (the sum of its frames' durations) as a
 * fixed-point life, one frame short of it. */
int Effect::life_from_cell(Cell *cell, u16 sequence)
{
    int total = 0;
    int i;

    for (i = 0; i < cell->anim_bank->pSequenceArrayHead[sequence].numFrames; i++)
        total += cell->anim_bank->pSequenceArrayHead[sequence].pAnmFrameArray[i].frames;
    return (total - 1) << FX32_SHIFT;
}

void Effect::set_cell_sequence(u16 sequence)
{
    cell->sequence_set(sequence);
}

void Effect::set_cell_position(VecFx32 *source)
{
    cell->set_world_position(source);
}

/* Follow `source`: update places the cell there. */
void Effect::position_set(VecFx32 *source)
{
    follows_position = true;
    position = *source;
}

/* The first update of a MENTALICON effect 00..0B (but 06) plays SEQ_RAISE. */
void Effect::sound_play_once()
{
    if (sound_played)
        return;
    if (id >= EFFECT_MENTALICON_00 && id <= EFFECT_MENTALICON_0B && id != EFFECT_MENTALICON_06)
        sound_play(SEQ_RAISE, SOUND_VOICE_SE);
    sound_played = true;
}

/* The effect kinds whose cell is lit (CELL_LIT: the scene's light color as its diffuse color). */
void Effect::cell_lit_setup(int id, Cell *cell)
{
    switch (id) {
    case EFFECT_MENTALICON_00:
        break;
    case EFFECT_MENTALICON_0C:
    case EFFECT_MENTALICON_0D:
    case EFFECT_MENTALICON_0E:
    case EFFECT_MENTALICON_0F:
    case EFFECT_MENTALICON_10:
    case EFFECT_MENTALICON_11:
    case EFFECT_MENTALICON_12:
    case EFFECT_MENTALICON_13:
    case EFFECT_MENTALICON_14:
    case EFFECT_MENTALICON_15:
    case EFFECT_MENTALICON_16:
    case EFFECT_MENTALICON_17:
    case EFFECT_MENTALICON_18:
    case EFFECT_MENTALICON_19:
    case EFFECT_MENTALICON_1A:
    case EFFECT_MENTALICON_1B:
    case EFFECT_MENTALICON_1C:
    case EFFECT_MENTALICON_1D:
    case EFFECT_MENTALICON_1E:
    case EFFECT_MENTALICON_1F:
    case EFFECT_MENTALICON_20:
    case EFFECT_MENTALICON_21:
    case EFFECT_HAIR_CLIP:
    case EFFECT_SMOKE:
    case EFFECT_BREAK_BIG_STONE:
    case EFFECT_BREAK_BRANCH:
    case EFFECT_BREAK_GOLD_MATERIAL:
    case EFFECT_BREAK_ORE_STONE:
    case EFFECT_BREAK_ROCK:
    case EFFECT_BREAK_STONE:
    case EFFECT_BREAK_STONE_MATERIAL:
    case EFFECT_BREAK_STUMP_L:
    case EFFECT_BREAK_STUMP_M:
    case EFFECT_BREAK_TIMBER_MATERIAL:
    case EFFECT_BREAK_TREE_L:
    case EFFECT_BREAK_TREE_M:
    case EFFECT_BROKEN_TIMBER_MATERIAL_BREAK:
    case EFFECT_STEAM_S:
    case EFFECT_STEAM_L:
    case EFFECT_WATER_EDGE_WALK_FRONT:
    case EFFECT_WATER_EDGE_WALK_BACK:
    case EFFECT_WATER_EDGE_WALK_RIGHT:
    case EFFECT_WATER_EDGE_WALK_RIGHT_135:
    case EFFECT_WATER_EDGE_WALK_LEFT:
    case EFFECT_WATER_EDGE_WALK_LEFT_45:
    case EFFECT_WATER_EDGE_STOP_FRONT:
    case EFFECT_WATER_EDGE_STOP_LEFT:
    case EFFECT_WATER_EDGE_STOP_RIGHT:
    case EFFECT_WATER_EDGE_RUN_FRONT:
    case EFFECT_WATER_EDGE_RUN_BACK:
    case EFFECT_WATER_EDGE_RUN_RIGHT:
    case EFFECT_WATER_EDGE_RUN_RIGHT_135:
    case EFFECT_WATER_EDGE_RUN_LEFT:
    case EFFECT_WATER_EDGE_RUN_LEFT_45:
    case EFFECT_G_AXE_SWING_E:
    case EFFECT_G_HAMMER_SWING_E:
    case EFFECT_G_HOE_SWING_E:
    case EFFECT_G_SICKLE_SWING_E:
    case EFFECT_G_USE_SEED_E:
    case EFFECT_G_WATERING_CAN_SWING_E:
    case EFFECT_SICKLE_SWING_GLASS:
    case EFFECT_WATER_EDGE:
    case EFFECT_SPRAY:
    case EFFECT_SUNAKEMURI:
        cell->draw_flags_set(CELL_LIT);
        break;
    }
}
