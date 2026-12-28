/* ruck.hpp: the rucksack console Ruck.
 *
 * The rucksack console builds two RuckButtons (RuckButton.hpp; RuckButton::array_create) beside its
 * pages, and a button hands a dropped cell to Ruck::button_drop.
 */
#ifndef IOH_RUCK_H
#define IOH_RUCK_H

#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/RuckButton.hpp"
#include "ui/SubItemDetail.hpp"

/* Ruck: the rucksack console, a ConsoleBase (a slot of g_object_manager.pool[POOL_GROUND_OBJECT],
 * console kind CONSOLE_KIND_RUCKSACK). Its trunks are the rucksack pages (BoxTrunkRuck) and the
 * equipment page (BoxTrunkEquip); the detail panel shows the held cell. */
struct Ruck : ConsoleBase {
    Ruck(FieldScene *scene);
    virtual ~Ruck();
    virtual bool update();
    virtual void detail_show(ItemCell *cell);
    virtual void detail_clear();
    virtual ItemCell *make_drag(ItemCell *cell); /* a RuckDragCell */
    virtual void input_enabled_set(int enabled);

    void eat_item(ItemStack *stack);              /* the player eats it (RuckCell::eat) */
    void handle_keys();                           /* update's; not a virtual here */
    void contents_changed();                      /* the equipment page and accessories */
    bool button_drop(int button, ItemCell *cell); /* button: a RuckButtonKind */
    bool discard_drop(ItemCell *cell);
    bool eat_drop(ItemCell *cell);

    RuckButton *buttons;   /* [2]; RuckButton::array_create */
    SubItemDetail *detail; /* new (pool) SubItemDetail(scene) */
};
IOH_CHECK_OFFSET(Ruck, buttons, 0x44);
IOH_CHECK_OFFSET(Ruck, detail, 0x48);
IOH_CHECK_SIZE(Ruck, 0x4C);

#endif
