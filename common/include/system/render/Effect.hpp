/* Effect.hpp: the header of Effect.cpp. A one-shot field effect: an ObjectNode in the effect
 * pool (Effect::operator new) that owns a widget cell (system/sprite/cell.hpp), draws it through
 * the widget list while its life timer runs, then lets the pool retire it. EffectManager::build
 * makes them. */
#ifndef IOH_EFFECT_H
#define IOH_EFFECT_H

#include "common/fx.hpp"
#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/sprite/cell.hpp"

/* A widget cell's bytes as the template constructor receives them by value: a plain word
 * image, copied as one block (a Cell, with its byte and halfword members, copies member by
 * member). */
struct CellImage {
    u32 words[sizeof(Cell) / 4];
};

struct Effect : public ObjectNode {
    /* The cell from four effect files (cell_create_files_transfer). `id` is an EffectId here and
     * below. */
    Effect(const char *chr_path, const char *pltt_path, const char *cells_path,
           const char *anims_path, int id, short x, short y, u16 sequence, u8 endless, int warmup,
           u8 alpha);
    /* A copy of a template cell (EffectManager's preloaded cells). */
    Effect(CellImage image, int id, short x, short y, u16 sequence, u8 endless, int warmup);
    virtual ~Effect();
    virtual bool update();
    virtual void render();                  /* empty */
    static void *operator new(size_t size); /* a block of the effect pool */

    void release_cell();
    void set_owned(u8 owned);
    u8 is_owned();
    Cell *get_cell();
    bool is_alive();
    int life_from_cell(Cell *cell, u16 sequence);
    void set_cell_sequence(u16 sequence);
    void set_cell_position(VecFx32 *source);
    void position_set(VecFx32 *source);
    void sound_play_once();
    void cell_lit_setup(int id, Cell *cell);

    Cell *cell;
    u8 unk_18[4];
    s32 life;              /* counts down by CELL_ANIM_TICK per update; -1 = no limit */
    s32 warmup;            /* updates to wait before the first draw */
    bool cell_from_files;  /* 1: built by cell_create_files_transfer, freed by Cell::release */
    u8 owned;              /* 1: a holder keeps it (EffectManager::retire_effects skips it) */
    bool sound_played;     /* sound_play_once has played the effect's sound */
    bool follows_position; /* 1: update places the cell at `position` (position_set) */
    VecFx32 position;
    s32 id;
    bool alive;
};

IOH_CHECK_OFFSET(Effect, cell, 0x14);
IOH_CHECK_OFFSET(Effect, life, 0x1C);
IOH_CHECK_OFFSET(Effect, warmup, 0x20);
IOH_CHECK_OFFSET(Effect, cell_from_files, 0x24);
IOH_CHECK_OFFSET(Effect, owned, 0x25);
IOH_CHECK_OFFSET(Effect, sound_played, 0x26);
IOH_CHECK_OFFSET(Effect, follows_position, 0x27);
IOH_CHECK_OFFSET(Effect, position, 0x28);
IOH_CHECK_OFFSET(Effect, id, 0x34);
IOH_CHECK_OFFSET(Effect, alive, 0x38);
IOH_CHECK_SIZE(Effect, 0x3C);

#endif
