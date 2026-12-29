/* actor_shadow.hpp: an actor's two effect sub-objects. ActorShadow is a spawned Effect;
 * CellShadow is an animated cell from a named container. The actor's own effect methods are
 * FieldActor's effect_* members. */
#ifndef IOH_ACTOR_SHADOW_HPP
#define IOH_ACTOR_SHADOW_HPP

#include "common/fx.hpp"
#include "common/types.h"

struct Cell;
struct CachedFile;
struct Effect;

/* ActorShadow::spawn's kinds: an actor's ground shadow (MENTALICON 0x1F / 0x20 / 0x21): the small
 * one (the animals whose animal_type_shadows is ANIMAL_SHADOW_EFFECT, the children, the Harvest
 * Sprites, the babies), the large one (the player, the other inhabitants:
 * InhabitantManager::has_large_shadow); no caller spawns the third. */
enum ActorShadowKind {
    ACTOR_SHADOW_SMALL,
    ACTOR_SHADOW_LARGE,
    ACTOR_SHADOW_UNUSED_2,
};

/* The spawned effect and a signed height offset. */
class ActorShadow
{
  public:
    ActorShadow();
    ActorShadow(ActorShadowKind kind, int y_offset); /* spawn(kind, y_offset) */
    ~ActorShadow();                                  /* release() */

    void spawn(int kind, int y_offset); /* the ActorShadowKind's effect */
    void release();                     /* the effect's release byte, then none */
    void place(VecFx32 *position);      /* at `position`, raised by y_offset */
    void show();                        /* clears the effect cell's CELL_HIDDEN */
    void hide();                        /* sets it */

    Effect *effect;
    s32 y_offset; /* signed; place() scales it by 0x1000 into the cell's y */
};
IOH_CHECK_OFFSET(ActorShadow, y_offset, 0x04);
IOH_CHECK_SIZE(ActorShadow, 0x8);

/* A CellShadow container's entries (CellShadow::create reads them by index). */
enum CellShadowFile {
    CELL_SHADOW_TILES,
    CELL_SHADOW_CELLS,
    CELL_SHADOW_ANIMS,
    CELL_SHADOW_PALETTE,
};

/* The named container it came from, the animated Cell and the signed height offset. */
class CellShadow
{
  public:
    CellShadow();
    ~CellShadow(); /* release() */

    void create(char *name, int y_offset); /* the cell from container `name` */
    void release();
    void place(VecFx32 *pos, int sequence); /* at `pos`, raised by y_offset, in the widget list */
    void show();                            /* clears the cell's CELL_HIDDEN */
    void hide();                            /* sets it */
    u16 sequence_count();                   /* the cell's animation sequences (4 or 8 facings) */

    CachedFile *container; /* file_cache_acquire result */
    Cell *cell;            /* cell_create_data_animated result */
    s32 y_offset;          /* scaled by 0x1000 into the cell's y */
};
IOH_CHECK_OFFSET(CellShadow, cell, 0x04);
IOH_CHECK_OFFSET(CellShadow, y_offset, 0x08);
IOH_CHECK_SIZE(CellShadow, 0xC);

#endif /* IOH_ACTOR_SHADOW_HPP */
