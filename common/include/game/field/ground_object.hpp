/* What stands on a ground cell, on screen. */
#ifndef IOH_GROUND_OBJECT_HPP
#define IOH_GROUND_OBJECT_HPP

#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/field/field_object.hpp"
#include "game/field/ground.hpp"

#include "system/sprite/sprite_types.hpp"

/* The sprites of one ground cell's crop, tree, mushroom, stone or ore. Ground makes one for a cell
 * it fills, and the cell points to it. */
class GroundObject : public FieldObject
{
  public:
    GroundObject(int x, int y, int z, int index, MapId map);
    virtual ~GroundObject();
    virtual bool update();
    virtual void render();
    static void set_context(Ground *context);

    void sprite_release();
    bool finish_unless_regrows();
    bool set_done();
    bool regrows();
    void regrow_sprites_create();
    /* `type` is a CropType. */
    void crop_sprites_create(int type, int stage);
    void fruit_sprite_create(int type, int stage);
    void break_object_sprite_create(int type);
    void mine_rock_sprite_create();

    MapId map;
    u16 index; /* the cell; from MUSHROOM_LOG_INDEX a mushroom log */
    bool done; /* the object is to be removed */
    CellSprite *sprites[2];
};
IOH_CHECK_OFFSET(GroundObject, map, 0x24);
IOH_CHECK_OFFSET(GroundObject, index, 0x28);
IOH_CHECK_OFFSET(GroundObject, done, 0x2A);
IOH_CHECK_OFFSET(GroundObject, sprites, 0x2C);
IOH_CHECK_SIZE(GroundObject, 0x34);

#endif
