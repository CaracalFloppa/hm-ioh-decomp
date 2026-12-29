/* Structure.cpp: a forage pickup on the field, its sprite and pictures. The class is Structure
 * (game/development/Structure.hpp), a FieldObject. */
#include "game/development/Structure.hpp"

#include "common/heap.h"

#include "game/development/StructureData.hpp"
#include "game/field/crop_data.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

Structure::Structure(int forage_type, int x, int y, int z)
{
    this->forage_type = forage_type;
    removed = 0;
    sprite = 0;
    set_xyz(x, y, z);
    texture_image = 0;
    palette_image = 0;
    load(forage_type);
}

Structure::~Structure()
{
    free();
}

/* The pickup stays until it is removed. */
bool Structure::update()
{
    return removed == 0;
}

void Structure::render()
{
    if (sprite == 0) {
        return;
    }
    BillboardDrawList::instance()->submit(sprite);
}

/* Release the sprite and the two images. */
void Structure::free()
{
    if (sprite != 0) {
        CellSprite::destroy(sprite);
        sprite = 0;
    }
    if (texture_image != 0) {
        delete[] texture_image;
    }
    if (palette_image != 0) {
        delete[] palette_image;
    }
}

/* Build the pickup's sprite: a field tile for a forage type with a crop look
 * (not a mushroom), else the item's icon from its two item.bin segments. */
void Structure::load(int forage_type)
{
    {
        CropType crop = map_forage_type_crop_type(forage_type);
        if (crop != CROP_NONE && !crop_type_is_mushroom(crop)) {
            sprite = ground_object_sprite_create(crop, 0, pos(), 0);
            sprite->draw_flags_set(CELL_SPRITE_LIT_BRIGHT);
            return;
        }
    }
    {
        int item = map_forage_type_item_id(forage_type);
        ResourceBank *bank = new ("Structure.cpp(135)") ResourceBank("rom/pics/item/item.bin");
        int seg = item * ITEM_ICON_SEGMENTS;
        int cells_size = bank->size(seg);
        int palette_size = bank->size(seg + 1);
        texture_image = new ("Structure.cpp(143)") u8[cells_size];
        palette_image = new ("Structure.cpp(144)") u8[palette_size];
        bank->read(seg, cells_size, texture_image);
        bank->read(seg + 1, palette_size, palette_image);
        sprite = item_icon_sprite_create_world(item, texture_image, palette_image, pos(),
                                               CELL_SPRITE_LIT_BRIGHT | CELL_SPRITE_PROJECTED, 1);
        delete bank;
    }
}
