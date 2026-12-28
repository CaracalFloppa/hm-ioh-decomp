/* The 3D billboard sprites and their draw list.
 *
 * The sprites are CellSprites (system/sprite/sprite.hpp): a cell image and palette from the
 * resource caches, drawn as a billboard at a world position or at a screen position. The
 * billboard draw list is a Singleton (BillboardDrawList::instance()) holding the sprites queued
 * for this frame in a vector of pointers: a scene's objects submit them, the scene draws them
 * (the title sorts them by depth first). */
#ifndef IOH_BILLBOARD_SPRITE_H
#define IOH_BILLBOARD_SPRITE_H

#include <vector>

#include "common/singleton.h"
#include "common/types.h"

#include "system/sprite/sprite_types.hpp"

/* The depths the two draw lists (WidgetList's cells, BillboardDrawList's sprites) use alike in a
 * world scene, so that a cell and a sprite at one place agree. */
#define SCREEN_SPACE_DEPTH                                                                         \
    FX32_CONST(1000) /* a screen-space picture: in front of the whole scene */
#define TOP_OF_SCREEN_DEPTH                                                                        \
    FX32_CONST(7) /* without a focus: what a picture near the top is lifted by */

#define BILLBOARD_SPRITES 512 /* the sprite vector's room (reserve) */

struct BillboardDrawList : Singleton<BillboardDrawList> {
    BillboardDrawList();
    virtual ~BillboardDrawList();

    /* Grows the sprite vector to BILLBOARD_SPRITES entries. */
    void reserve();
    /* Empties the sprite vector (count to 0). */
    void clear();
    /* Queues one sprite for this frame unless it is hidden, or a world sprite off screen. */
    void submit(CellSprite *sprite);
    /* The sort's comparison: whether `first` draws before `second` (by depth). */
    static int sort_key_less(CellSprite *first, CellSprite *second);
    /* Sorts the queued sprites by depth (sort_key_less). */
    void sort(int unused);
    /* Draws every queued sprite (draw_sprite) between a matrix push and pop. */
    void draw();
    /* In fast memory (ITCM): draws one queued sprite as a billboard quad (translate, scale and the
     * textured quad straight to the geometry engine). */
    void draw_sprite(CellSprite *sprite);
    void focus_set(const VecFx32 *pos, bool set);

    u8 in_world_scene; /* the sprites stand among 3D models, so their depth counts (draw_sprite) */
    u32 screen_base_z; /* added to a screen sprite's depth in a world scene */
    u32 focus_z;       /* the depth the field's sprites are sorted around (focus_set) */
    bool has_focus;
    std::vector<CellSprite *> sprites;
};

IOH_CHECK_OFFSET(BillboardDrawList, in_world_scene, 0x04);
IOH_CHECK_OFFSET(BillboardDrawList, focus_z, 0x0C);
IOH_CHECK_OFFSET(BillboardDrawList, sprites, 0x14);
IOH_CHECK_SIZE(BillboardDrawList, 0x20);

#endif
