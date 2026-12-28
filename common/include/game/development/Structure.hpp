/* A forage pickup on the field (the class name is the developers'; it is no building): a
 * FieldObject that shows one forage type's sprite, either a field tile
 * (ground_object_sprite_create) or a picture built from two segments of rom/pics/item/item.bin.
 * ForageManager::build_objects places one per forage record. */
#ifndef IOH_STRUCTURE_HPP
#define IOH_STRUCTURE_HPP

#include "common/types.h"

#include "game/field/field_object.hpp"

#include "system/sprite/sprite_types.hpp"

struct Structure : FieldObject {
    Structure(int forage_type, int x, int y, int z);
    virtual ~Structure();
    virtual bool update(); /* 0 once removed */
    virtual void render();
    void free();
    void load(int forage_type);

    int forage_type; /* the record's forage type */
    u8 removed;      /* update returns 0 (release) once set */
    CellSprite *sprite;
    u8 *texture_image; /* item.bin segment item * 2 (new[]) */
    u8 *palette_image; /* item.bin segment item * 2 + 1 (new[]) */
};

IOH_CHECK_OFFSET(Structure, forage_type, 0x24);
IOH_CHECK_OFFSET(Structure, removed, 0x28);
IOH_CHECK_OFFSET(Structure, sprite, 0x2C);
IOH_CHECK_OFFSET(Structure, texture_image, 0x30);
IOH_CHECK_OFFSET(Structure, palette_image, 0x34);
IOH_CHECK_SIZE(Structure, 0x38);

#endif
