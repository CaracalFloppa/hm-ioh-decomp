/* BoxItemSuteki.hpp: the Wonderful slots of Charlie's fitting screen. */
#ifndef IOH_BOXITEMSUTEKI_HPP
#define IOH_BOXITEMSUTEKI_HPP

#include "common/types.h"

#include "ui/rucksack/item_cell.hpp"

struct BoxSutekiWeapon;
struct CellSprite;
struct ItemStack;

/* The seven Wonderful colors, one slot each (BoxItemSuteki::wonderful_item); a tool's own slots are
 * ItemStack::wonderful_slots. */
#define SUTEKI_COLORS 7
/* The slots in the top row; the last slot stands under the top row's last (BoxItemSuteki::slot_x /
 * slot_y). */
#define SUTEKI_TOP_ROW_COLORS 6

/* BoxItemSuteki: the slot of one Wonderful color in Charlie's fitting screen for a tool
 * (BoxSutekiWeapon), an ItemCell. The tool view makes seven (BoxItemSuteki::array_create), one
 * per Wonderful (Blue, Green, Red, Yellow, Orange, Purple, Indigo); `fitted` is how many of them
 * the tool has. */
struct BoxItemSuteki : ItemCell {
    BoxItemSuteki();
    virtual ~BoxItemSuteki();
    virtual void render();
    virtual void press();
    virtual void outside();      /* none */
    virtual void not_touching(); /* none */
    virtual bool count_digits_are_red();
    virtual ItemStack *stack_read(ItemStack *stack);
    virtual u16 count(); /* fitted */
    virtual u8 slot_x();
    virtual u8 slot_y();
    void remove_request();
    void fitted_refresh();
    void bind(BoxSutekiWeapon *weapon, u8 index);
    CellSprite *frame_create();
    bool is_below_limit();
    int fitted_count(); /* count() */

    static int wonderful_item(int index);
    static bool is_at_limit(unsigned int tool, int wonderful, int count);

    static BoxItemSuteki *array_create(BoxSutekiWeapon *weapon);

    u8 unk_48;               /* cleared by the constructor */
    u8 fitted;               /* BoxSutekiWeapon::wonderful_count_get; count() returns it */
    BoxSutekiWeapon *weapon; /* set by bind */
    CellSprite *frame;       /* frame_create */
};

IOH_CHECK_OFFSET(BoxItemSuteki, unk_48, 0x48);
IOH_CHECK_OFFSET(BoxItemSuteki, fitted, 0x49);
IOH_CHECK_OFFSET(BoxItemSuteki, weapon, 0x4C);
IOH_CHECK_OFFSET(BoxItemSuteki, frame, 0x50);
IOH_CHECK_SIZE(BoxItemSuteki, 0x54);

#endif
