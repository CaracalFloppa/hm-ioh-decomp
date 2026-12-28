/* An egg on the field: a FieldObject showing the egg sprite for one EggRecord in use
 * (GameState::eggs, game/game_state/game_state.hpp). AnimalManager::spawn_eggs makes one per
 * record on the map (`new Egg(record)`); AnimalManager::touched_egg_find finds the touched one
 * by walking the pool, and pick_up turns the record into the egg item and frees it. The sprite
 * is built from ITEM_EGG's icon in item.bin, with the cell/palette names "eggTex_77" /
 * "eggPal_77". */
#ifndef IOH_EGG_HPP
#define IOH_EGG_HPP

#include "common/types.h"

#include "game/field/field_object.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_stack.hpp"

struct CellSprite;

struct Egg : FieldObject {
    Egg(EggRecord *record);
    virtual ~Egg();
    virtual bool update(); /* always 1 */
    virtual void render();
    static void *operator new(size_t size); /* a block of pool() */
    void pick_up(ItemStack *stack);
    static ObjectPool *pool(); /* g_object_manager.pool[POOL_EGG] */
    void load();
    void free();

    CellSprite *sprite; /* sprite_create_world */
    u8 *texture_image;  /* ITEM_EGG's texture from item.bin */
    u8 *palette_image;  /* its palette */
    EggRecord *record;  /* its slot; its x/z position */
};

IOH_CHECK_OFFSET(Egg, sprite, 0x24);
IOH_CHECK_OFFSET(Egg, texture_image, 0x28);
IOH_CHECK_OFFSET(Egg, palette_image, 0x2C);
IOH_CHECK_OFFSET(Egg, record, 0x30);
IOH_CHECK_SIZE(Egg, 0x34);

#endif
