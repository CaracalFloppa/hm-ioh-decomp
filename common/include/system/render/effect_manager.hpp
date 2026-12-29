/* The effect manager (effect_manager.cpp): a Singleton that spawns the field's one-shot effects
 * (Effect, system/render/Effect.hpp) into the effect pool. It keeps four widget cells as
 * templates: the MENTALICON icon and the three water-walk cells (WATER_EDGE, SPRAY, SUNAKEMURI).
 * An effect id (common/effect_ids.hpp) below EFFECT_GLITTER clones MENTALICON, the three water ids
 * (EFFECT_WATER_EDGE, EFFECT_SPRAY, EFFECT_SUNAKEMURI) clone their own cell; every other id loads
 * its cell files. */
#ifndef IOH_EFFECT_MANAGER_HPP
#define IOH_EFFECT_MANAGER_HPP

#include "common/effect_ids.hpp"
#include "common/singleton.h"
#include "common/types.h"

#include "system/sprite/cell.hpp"

struct Effect;

class EffectManager : public Singleton<EffectManager>
{
  public:
    EffectManager();
    virtual ~EffectManager();
    void create_mentalicon();
    void release_all_effects();    /* marks the whole effect pool for release too */
    void retire_effects();         /* marks the effects no one keeps for release, finished or not */
    bool is_alive(Effect *effect); /* `effect` is live in the effect pool */
    /* Spawn effect `id` at (x, y, z), the field code's entry; build sets cell_z as the cell's
     * depth, then set_world_position replaces it with z. `id` is an EffectId here and below. */
    Effect *spawn(unsigned int id, int x, int y, int z, int cell_z, unsigned char endless,
                  int warmup, unsigned short sequence);
    Effect *build(int id, short x, short y, int cell_z, u8 endless, int warmup, u16 sequence);
    const char *
    tool_palette_name(int id); /* the tool effects' picture (from EFFECT_G_AXE_ACCUMULATE_2E on) */
    void create_water_effects();
    void release_water_effects(); /* marks the whole effect pool for release too */
    bool is_screen_space(int id); /* the effect id's cell is CELL_SCREEN_SPACE */
    void unk_file_reader();       /* nothing calls it (effect_manager.cpp) */

    Cell *mentalicon;
    Cell *water_edge;
    Cell *spray;
    Cell *sunakemuri;
};

IOH_CHECK_OFFSET(EffectManager, mentalicon, 0x04);
IOH_CHECK_OFFSET(EffectManager, sunakemuri, 0x10);
IOH_CHECK_SIZE(EffectManager, 0x14);

#endif
