/* PlayerEquipmentIcon.hpp: the player's equipment icons, the four tool slots of the field toolbar,
 * each with the item's icon cells and its count digits. */
#ifndef IOH_PLAYEREQUIPMENTICON_HPP
#define IOH_PLAYEREQUIPMENTICON_HPP

#include "common/types.h"

#include "game/items/item_stack.hpp"

#include "system/sprite/cell.hpp"

struct CellSprite;
struct ItemStack;
struct ResourceBank;

/* A slot's item icons: the item's own, and the Alexandrite's second look (item_icon_create's
 * `icon`). */
#define TOOLBAR_SLOT_ICONS 2
/* An icon's two item.bin segments: its tiles, then its palette. */
enum ToolbarIconBuffer { TOOLBAR_ICON_TILES, TOOLBAR_ICON_PALETTE, TOOLBAR_ICON_BUFFERS };
#define TOOLBAR_COUNT_DIGITS 2 /* a slot's count: tens and units */

/* One toolbar slot's pictures. */
struct PlayerToolbarSlot {
    s16 item_id; /* stays when slots_clear empties the slot */
    u8 *icon_files[TOOLBAR_SLOT_ICONS]
                  [TOOLBAR_ICON_BUFFERS]; /* per icon: the tiles and palette read from item.bin */
    CellSprite *icon[TOOLBAR_SLOT_ICONS]; /* item_icon_sprite_create */
};
IOH_CHECK_SIZE(PlayerToolbarSlot, 0x1C);
IOH_CHECK_OFFSET(PlayerToolbarSlot, icon_files, 0x04);

/* The toolbar. The player's input code (PlayerUser.cpp) reads and sets the last four fields. */
struct PlayerEquipmentIcon {
    PlayerEquipmentIcon();
    virtual ~PlayerEquipmentIcon();

    void cells_create(); /* the circle and count-digit cells */
    void release();
    void circles_place();
    void circle_sequences_set();
    u16 class_sequence(int item_class);
    s8 first_empty_slot();
    void slots_clear();
    void slot_install(ItemStack *stack, s8 slot);
    void item_icon_create(ResourceBank *bank, s16 item_id, int slot, int icon);
    void slot_teardown(s8 slot);
    void item_icons_place();
    bool slot_is_empty(u8 slot);
    void slots_swap(int first, int second);
    void count_digits_update();
    void count_digits_place(int index, int x, int y, int count);
    int slot_hit_test();

    Cell *slot_circles[TOOLBAR_SLOT_COUNT]; /* the circles behind the slots (circles_place) */
    PlayerToolbarSlot slots[TOOLBAR_SLOT_COUNT];
    Cell *count_digit[TOOLBAR_COUNT_DIGITS]
                     [TOOLBAR_SLOT_COUNT]; /* per slot: [0] tens (counts >= 10), [1] units */
    u8 *gfx;                               /* the equipment icon .bin; freed by release */
    s8 pressed_slot;                       /* the slot picked last */
    s8 swap_second_slot;                   /* the slot it swaps with */
    u8 equipped_slot; /* the slot in the player's hand (GameState's copy follows it) */
    s8 on_area_map;   /* item_icons_place shows the Alexandrite's second icon */
};
IOH_CHECK_OFFSET(PlayerEquipmentIcon, slot_circles, 0x04);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, slots, 0x14);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, count_digit, 0x84);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, gfx, 0xA4);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, pressed_slot, 0xA8);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, equipped_slot, 0xAA);
IOH_CHECK_OFFSET(PlayerEquipmentIcon, on_area_map, 0xAB);
IOH_CHECK_SIZE(PlayerEquipmentIcon, 0xAC);

#endif
