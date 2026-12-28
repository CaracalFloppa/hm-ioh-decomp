/* Egg.cpp: an egg on the field, its sprite and resources. The class is Egg (game/animals/Egg.hpp),
 * a FieldObject. */
#include "game/animals/Egg.hpp"

#include <nitro/mi/memory.h>
#include <stdio.h>
#include <string.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/object_manager.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Constructor: no sprite yet, placed at the slot's x/z, then load. */
Egg::Egg(EggRecord *record)
{
    sprite = 0;
    this->record = record;
    set_xyz(record->x, 0, record->z);
    load();
}

Egg::~Egg()
{
    free();
}

bool Egg::update()
{
    return true;
}

/* Draw the sprite. */
void Egg::render()
{
    if (sprite == 0) {
        return;
    }
    BillboardDrawList::instance()->submit(sprite);
}

/* Take a new egg's memory from the eggs' pool. */
void *Egg::operator new(size_t size)
{
    return ObjectNode::operator new(size, pool());
}

/* The egg is picked up: its record fills `stack` and is freed, and the node is released. */
void Egg::pick_up(ItemStack *stack)
{
    record->build_stack(stack);
    record->set_free();
    release = 1;
}

/* The eggs' pool. */
ObjectPool *Egg::pool()
{
    return g_object_manager.pool[POOL_EGG];
}

/* Build the sprite from item.bin's ITEM_EGG icon segments, named after the
 * item: "eggTex_77" and "eggPal_77". */
void Egg::load()
{
    free();
    ResourceBank bank("rom/pics/item/item.bin");
    int texture_size = bank.size(ITEM_EGG * ITEM_ICON_SEGMENTS);
    int palette_size = bank.size(ITEM_EGG * ITEM_ICON_SEGMENTS + 1);
    texture_image = new ("Egg.cpp(115)") u8[texture_size];
    palette_image = new ("Egg.cpp(116)") u8[palette_size];
    bank.read(ITEM_EGG * ITEM_ICON_SEGMENTS, texture_size, texture_image);
    bank.read(ITEM_EGG * ITEM_ICON_SEGMENTS + 1, palette_size, palette_image);
    char texture_name[16] = "eggTex_";
    char palette[16] = "eggPal_";
    char number[4];
    MI_CpuClearFast(number, 4);
    sprintf(number, "%d", ITEM_EGG);
    strncat(texture_name, number, 4);
    strncat(palette, number, 4);
    sprite = sprite_create_world(texture_image, palette_image, *pos(), texture_name, palette,
                                 CELL_SPRITE_LIT_BRIGHT | CELL_SPRITE_PROJECTED, 1);
}

/* Release the sprite and both images. */
void Egg::free()
{
    if (sprite == 0) {
        return;
    }
    CellSprite::destroy(sprite);
    sprite = 0;
    delete[] texture_image;
    delete[] palette_image;
}

/* One word, 0x4D; no code reads it. */
static const s32 s_unk_020ce3b8[] = {0x4D};
