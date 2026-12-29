/* actor_shadow.cpp: an actor's two effect sub-objects, ActorShadow (a spawned Effect) and
 * CellShadow (an animated cell from a named container), and the animals' sprite names
 * (game/animals/actor_shadow.hpp). */
#include "game/animals/actor_shadow.hpp"

#include "common/animal_types.hpp"
#include "common/effect_ids.hpp"
#include "common/heap.h"

#include "game/animals/animal_actor.hpp"

#include "system/filesystem/file_cache.hpp"
#include "system/filesystem/loader.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/Effect.hpp"
#include "system/render/effect_manager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cellVramTrans.hpp"

// --------------------
// DATA
// --------------------

/* The animal types' sprite file names, for animal_type_sprite_names below. */
static char cow_n_s_sprite_name[] = "COW_N_S";
static char cow_n_l_sprite_name[] = "COW_N_L";
static char cow_n_l_pregnant_sprite_name[] = "COW_N_L";
static char dog_sprite_name[] = "DOG";
static char firefly_sprite_name[] = "FIREFLY";
static char hen_s_sprite_name[] = "HEN_S";
static char hen_l_sprite_name[] = "HEN_L";
static char cicada_sprite_name[] = "CICADA";
static char horse_sprite_name[] = "HORSE";
static char butterfly_sprite_name[] = "BUTTERFLY";
static char sheep_s_sprite_name[] = "SHEEP_S";
static char sheep_l_sprite_name[] = "SHEEP_L";
static char sheep_naked_sprite_name[] = "SHEEP_NAKED";
static char sheep_l_pregnant_sprite_name[] = "SHEEP_L";
static char frog_sprite_name[] = "FROG";
static char straydog_sprite_name[] = "STRAYDOG";
static char dragonfly_sprite_name[] = "DRAGONFLY";
static char dragonfly_red_sprite_name[] = "DRAGONFLY_RED";

char *animal_type_sprite_names[ANIMAL_TYPE_COUNT] = {
    /* ANIMAL_CHICK */ hen_s_sprite_name,
    /* ANIMAL_CHICKEN */ hen_l_sprite_name,
    /* ANIMAL_CALF */ cow_n_s_sprite_name,
    /* ANIMAL_COW */ cow_n_l_sprite_name,
    /* ANIMAL_COW_PREGNANT */ cow_n_l_pregnant_sprite_name,
    /* ANIMAL_LAMB */ sheep_s_sprite_name,
    /* ANIMAL_SHEEP */ sheep_l_sprite_name,
    /* ANIMAL_SHEEP_NAKED */ sheep_naked_sprite_name,
    /* ANIMAL_SHEEP_PREGNANT */ sheep_l_pregnant_sprite_name,
    /* ANIMAL_DOG */ dog_sprite_name,
    /* ANIMAL_HORSE */ horse_sprite_name,
    /* ANIMAL_BUTTERFLY */ butterfly_sprite_name,
    /* ANIMAL_CICADA */ cicada_sprite_name,
    /* ANIMAL_FIREFLY */ firefly_sprite_name,
    /* ANIMAL_DRAGONFLY */ dragonfly_sprite_name,
    /* ANIMAL_DRAGONFLY_RED */ dragonfly_red_sprite_name,
    /* ANIMAL_FROG */ frog_sprite_name,
    /* ANIMAL_WILD_DOG */ straydog_sprite_name,
};
char *animal_sprite_dir = "rom/pics/char/animal/";

// --------------------
// FUNCTIONS
// --------------------

ActorShadow::ActorShadow() : effect(0), y_offset(0)
{
}

ActorShadow::ActorShadow(ActorShadowKind kind, int y_offset) : effect(0), y_offset(0)
{
    spawn(kind, y_offset);
}

ActorShadow::~ActorShadow()
{
    release();
}

void ActorShadow::spawn(int kind, int y_offset)
{
    int id;

    release();
    id = -1;
    switch (kind) {
    case ACTOR_SHADOW_SMALL:
        id = EFFECT_MENTALICON_1F;
        break;
    case ACTOR_SHADOW_LARGE:
        id = EFFECT_MENTALICON_20;
        break;
    case ACTOR_SHADOW_UNUSED_2:
        id = EFFECT_MENTALICON_21;
        break;
    }
    effect = EffectManager::instance()->spawn(id, 0, 0, 0, 0, 1, 0, 0);
    effect->set_owned(1);
    effect->get_cell()->alpha = CELL_ALPHA_HALF;
    this->y_offset = y_offset;
}

void ActorShadow::release()
{
    Effect *current = effect;

    if (current == 0)
        return;
    current->release = 1;
    effect = 0;
}

void ActorShadow::place(VecFx32 *position)
{
    Cell *cell;
    int offset;

    if (effect == 0)
        return;
    if (EffectManager::instance()->is_alive(effect)) {
        float rounded;

        effect->get_cell()->set_world_position(position);
        offset = y_offset << 12;
        if (y_offset > 0)
            rounded = 0.5f + (float)offset;
        else
            rounded = (float)offset - 0.5f;
        cell = effect->get_cell();
        cell->y += (int)rounded;
        effect->get_cell()->set_z(position->z - FX32_CONST(0.3));
        effect->get_cell()->draw_flags_set(CELL_POLYGON_ID_1);
        effect->get_cell()->draw_flags_set(CELL_ONSCREEN_ONLY);
    } else {
        effect = 0;
    }
}

void ActorShadow::show()
{
    Effect *current = effect;

    if (current == 0)
        return;
    current->get_cell()->draw_flags_clear(CELL_HIDDEN);
}

void ActorShadow::hide()
{
    Effect *current = effect;

    if (current == 0)
        return;
    current->get_cell()->draw_flags_set(CELL_HIDDEN);
}

CellShadow::CellShadow() : container(0), cell(0), y_offset(0)
{
}

CellShadow::~CellShadow()
{
    release();
}

void CellShadow::create(char *name, int y_offset)
{
    release();
    container = file_cache_acquire(name);
    XbbTable files(container->data);
    cell = cell_create_data_animated(
        files.data_at(CELL_SHADOW_TILES), files.data_at(CELL_SHADOW_PALETTE),
        files.data_at(CELL_SHADOW_CELLS), files.data_at(CELL_SHADOW_ANIMS),
        files.name_at(CELL_SHADOW_TILES), files.name_at(CELL_SHADOW_PALETTE),
        files.name_at(CELL_SHADOW_CELLS), files.name_at(CELL_SHADOW_ANIMS), 128, 96);
    cell->alpha = CELL_ALPHA_HALF;
    cell->draw_flags_clear(CELL_SCREEN_SPACE);
    this->y_offset = y_offset;
}

void CellShadow::release()
{
    if (cell == 0)
        return;
    if (cell->transfer_state_handle != -1) {
        CellVramTrans::instance()->state_handle_free(cell->transfer_state_handle);
        cell->transfer_state_handle = -1;
    }
    delete cell->cell_animation;
    image_cache_release_by_key(cell->chr_key, cell->chr_key_type, cell->vram_key);
    palette_cache_release_by_vram_key(cell->palette_key);
    cell_cache_release_by_key(cell->cells_key, cell->cells_key_type);
    anim_cache_release_by_key(cell->anims_key, cell->anims_key_type);
    delete cell;
    cell = 0;
    file_cache_release(&container);
}

void CellShadow::place(VecFx32 *pos, int sequence)
{
    Cell *shown_cell;
    int offset;
    float rounded;

    cell->set_world_position(pos);
    offset = y_offset << 12;
    if (y_offset > 0)
        rounded = 0.5f + (float)offset;
    else
        rounded = (float)offset - 0.5f;
    shown_cell = cell;
    shown_cell->y += (int)rounded;
    cell->set_z(pos->z - FX32_CONST(0.6));
    cell->sequence_set((unsigned short)sequence);
    cell->draw_flags_set(CELL_ONSCREEN_ONLY);
    WidgetList::instance()->add(cell);
}

void CellShadow::show()
{
    Cell *shown_cell = cell;

    if (shown_cell == 0)
        return;
    shown_cell->draw_flags_clear(CELL_HIDDEN);
}

void CellShadow::hide()
{
    Cell *shown_cell = cell;

    if (shown_cell == 0)
        return;
    shown_cell->draw_flags_set(CELL_HIDDEN);
}

u16 CellShadow::sequence_count()
{
    return cell->anim_bank->numSequences;
}
