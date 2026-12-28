/* PlayerEquipmentIcon.cpp: the field toolbar's four tool slots: the slot circles, each slot's
 * item icon cells and count digits, installing, swapping and tearing down slots. One object,
 * embedded in the player. */
#include "system/filesystem/File.hpp"
#include "ui/field/PlayerEquipmentIcon.hpp"

#include <nitro/mi/memory.h>
#include <nitro/fx/fx_vec.h>
#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <stdio.h>

#include "common/heap.h"
#include "common/item_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/item_circle.hpp"

// --------------------
// TYPES
// --------------------

/* A position in fx32. */
struct PositionPair {
    fx32 x;
    fx32 y;
};
/* A position in pixels. */
struct IconPosition {
    s16 x;
    s16 y;
};

// --------------------
// CONSTANTS
// --------------------

/* How far the toolbar moves to the right for left-handed play, in pixels. */
#define TOOLBAR_LEFT_HANDED_X 180

// --------------------
// DATA
// --------------------

/* The four slots' item icons, in pixels: the toolbar's diamond on the lower screen. */
static const IconPosition toolbar_slot_icon_positions[TOOLBAR_SLOT_COUNT] = {
    {38, 129}, {60, 151}, {38, 173}, {16, 151}};
/* The slot circles, at the icons (fx32), converted from the icon positions at startup. */
static const PositionPair toolbar_slot_circle_positions[TOOLBAR_SLOT_COUNT] = {
    {FX32_CONST(toolbar_slot_icon_positions[0].x), FX32_CONST(toolbar_slot_icon_positions[0].y)},
    {FX32_CONST(toolbar_slot_icon_positions[1].x), FX32_CONST(toolbar_slot_icon_positions[1].y)},
    {FX32_CONST(toolbar_slot_icon_positions[2].x), FX32_CONST(toolbar_slot_icon_positions[2].y)},
    {FX32_CONST(toolbar_slot_icon_positions[3].x), FX32_CONST(toolbar_slot_icon_positions[3].y)},
};
/* The count digits, 8 pixels left of and 10 below each icon (fx32). */
static const PositionPair toolbar_slot_count_digit_positions[TOOLBAR_SLOT_COUNT] = {
    {FX32_CONST(toolbar_slot_icon_positions[0].x - 8),
     FX32_CONST(toolbar_slot_icon_positions[0].y + 10)},
    {FX32_CONST(toolbar_slot_icon_positions[1].x - 8),
     FX32_CONST(toolbar_slot_icon_positions[1].y + 10)},
    {FX32_CONST(toolbar_slot_icon_positions[2].x - 8),
     FX32_CONST(toolbar_slot_icon_positions[2].y + 10)},
    {FX32_CONST(toolbar_slot_icon_positions[3].x - 8),
     FX32_CONST(toolbar_slot_icon_positions[3].y + 10)},
};

// --------------------
// FUNCTIONS
// --------------------

/* Build the circles, clear the slots and install every non-empty toolbar stack of the game state,
 * then set the circles' looks. */
PlayerEquipmentIcon::PlayerEquipmentIcon()
{
    int i;

    cells_create();
    slots_clear();
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        if (!GameState::instance()->toolbar_slot(i)->is_empty()) {
            slot_install(GameState::instance()->toolbar_slot(i), (signed char)i);
        }
    }
    circle_sequences_set();
}

/* Release the circles and digits, tear the four slots down. */
PlayerEquipmentIcon::~PlayerEquipmentIcon()
{
    signed char i;

    release();
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        slot_teardown(i);
    }
}

/* The four XBB names' suffixes of one cell: character, palette, cells, animations. */
static const char *player_equipment_icon_cell_suffixes[CELL_FILE_KIND_COUNT] = {
    /* CELL_FILE_TILES */ "NCBR",
    /* CELL_FILE_PALETTE */ "NCLR",
    /* CELL_FILE_CELLS */ "NCER",
    /* CELL_FILE_ANIMS */ "NANR",
};

/* Read the equipment icon file whole and build the four slot circles ("equip_circle") and the eight
 * count digits ("count_01") from its XBB table. */
void PlayerEquipmentIcon::cells_create()
{
    File file;
    char files[CELL_FILE_KIND_COUNT][0x20];
    int i;
    int j;

    file.open("rom/pics/equipment_icon/equipment_icon.bin");
    gfx = new ("PlayerEquipmentIcon.cpp(69)") u8[file.length()];
    file.read(file.length(), gfx);
    file.close();
    XbbTable handle(gfx);

    for (i = 0; i < ARRAY_COUNT(files); i++)
        sprintf(files[i], "equip_circle.%s", player_equipment_icon_cell_suffixes[i]);
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_TILES]));
        NNSG2dBinaryFileHeader *palette =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_PALETTE]));
        NNSG2dBinaryFileHeader *cells =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_CELLS]));
        NNSG2dBinaryFileHeader *anims =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_ANIMS]));
        slot_circles[i] = cell_create_data_animated(
            tiles, palette, cells, anims, files[CELL_FILE_TILES], files[CELL_FILE_PALETTE],
            files[CELL_FILE_CELLS], files[CELL_FILE_ANIMS], 0, 0);
        NNS_G2dSetCellAnimationSequence(slot_circles[i]->cell_animation,
                                        NNS_G2dGetAnimSequenceByIdx(slot_circles[i]->anim_bank, 0));
        slot_circles[i]->set_depth(4);
    }

    for (j = 0; j < ARRAY_COUNT(files); j++)
        sprintf(files[j], "count_01.%s", player_equipment_icon_cell_suffixes[j]);
    for (j = 0; j < TOOLBAR_SLOT_COUNT; j++) {
        for (i = 0; i < TOOLBAR_COUNT_DIGITS; i++) {
            NNSG2dBinaryFileHeader *tiles =
                static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_TILES]));
            NNSG2dBinaryFileHeader *palette = static_cast<NNSG2dBinaryFileHeader *>(
                handle.data_by_name(files[CELL_FILE_PALETTE]));
            NNSG2dBinaryFileHeader *cells =
                static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_CELLS]));
            NNSG2dBinaryFileHeader *anims =
                static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_ANIMS]));
            count_digit[i][j] = cell_create_data_animated(
                tiles, palette, cells, anims, files[CELL_FILE_TILES], files[CELL_FILE_PALETTE],
                files[CELL_FILE_CELLS], files[CELL_FILE_ANIMS], 0, 0);
            NNS_G2dSetCellAnimationSequence(
                count_digit[i][j]->cell_animation,
                NNS_G2dGetAnimSequenceByIdx(count_digit[i][j]->anim_bank, 0));
            count_digit[i][j]->set_depth(5);
        }
    }
}

/* Release the four circles and the eight count digits, free the pictures. */
void PlayerEquipmentIcon::release()
{
    int j;
    int i;

    for (j = 0; j < TOOLBAR_SLOT_COUNT; j++)
        Cell::release(slot_circles[j], 1);
    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        for (j = 0; j < TOOLBAR_COUNT_DIGITS; j++)
            Cell::release(count_digit[j][i], 1);
    }
    delete[] gfx;
}

/* Place the four slot circles, at the right edge for left-handed play, and submit them to the
 * widget list. */
void PlayerEquipmentIcon::circles_place()
{
    int i;

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        Cell *object = slot_circles[i];
        int value = toolbar_slot_circle_positions[i].x;

        if (!GameState::instance()->is_right_handed()) {
            value += FX32_CONST(TOOLBAR_LEFT_HANDED_X);
        }
        object->x = value;
        object->y = toolbar_slot_circle_positions[i].y;
        WidgetList::instance()->add(slot_circles[i]);
    }
}

/* Set each slot circle's animation sequence (which restarts it): the item class's sequence
 * (class_sequence), one further for the equipped slot, sequence 0 for an empty slot. The circles
 * are the "equip_circle" cells; the player code calls this after a slot change. */
void PlayerEquipmentIcon::circle_sequences_set()
{
    u8 slot;

    for (slot = 0; slot < TOOLBAR_SLOT_COUNT; slot++) {
        u16 sequence = 0;
        Cell *cell;

        if (!slot_is_empty(slot)) {
            ItemStack stack = *GameState::instance()->toolbar_slot(slot);

            if (slot == GameState::instance()->toolbar_slot_selected()) {
                sequence = (u16)(class_sequence((u8)stack.item_class()) + 1);
            } else {
                sequence = class_sequence((u8)stack.item_class());
            }
        }
        cell = slot_circles[slot];
        NNS_G2dSetCellAnimationSequence(cell->cell_animation,
                                        NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, sequence));
    }
}

/* The first equip_circle sequence of an item class's group (EquipCircleAnim). */
u16 PlayerEquipmentIcon::class_sequence(int item_class)
{
    u16 sequence = 0;

    switch (item_class) {
    case ITEM_CLASS_NONE:
    case ITEM_CLASS_ANIMAL:
        sequence = EQUIP_CIRCLE_EMPTY;
        break;
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
        sequence = EQUIP_CIRCLE_TOOL;
        break;
    case ITEM_CLASS_FOOD:
        sequence = EQUIP_CIRCLE_FOOD;
        break;
    case ITEM_CLASS_GOODS:
        sequence = EQUIP_CIRCLE_GOODS;
        break;
    case ITEM_CLASS_ACCESSORY:
        sequence = EQUIP_CIRCLE_ACCESSORY;
        break;
    }
    return sequence;
}

/* The first empty slot, or -1. */
s8 PlayerEquipmentIcon::first_empty_slot()
{
    int i;

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        if (slot_is_empty(i)) {
            return (signed char)i;
        }
    }
    return -1;
}

/* Clear the four slots: each keeps its item id, the icon buffers and sprites are
 * zeroed. */
void PlayerEquipmentIcon::slots_clear()
{
    int i, j, k;
    PlayerToolbarSlot *toolbar_slot = slots;

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++, toolbar_slot++) {
        for (j = 0; j < TOOLBAR_SLOT_ICONS; j++) {
            for (k = 0; k < TOOLBAR_ICON_BUFFERS; k++) {
                toolbar_slot->icon_files[j][k] = 0;
            }
        }
        for (j = 0; j < TOOLBAR_SLOT_ICONS; j++) {
            toolbar_slot->icon[j] = 0;
        }
    }
}

/* Fill one slot: open item.bin, store the item id and create the slot's icon
 * (ITEM_ALEXANDRITE also gets its second icon, id + 1, which item_icons_place shows on the area
 * maps). */
void PlayerEquipmentIcon::slot_install(ItemStack *stack, s8 slot)
{
    ResourceBank *bank;

    bank = new ("PlayerEquipmentIcon.cpp(270)") ResourceBank("rom/pics/item/item.bin");
    slots[slot].item_id = stack->item_id;
    item_icon_create(bank, stack->item_id, slot, 0);
    if (stack->item_id == ITEM_ALEXANDRITE) {
        item_icon_create(bank, stack->item_id + 1, slot, 1);
    }
    delete bank;
}

/* Read item `item_id`'s icon tiles and palette (bank segments 2 * item_id and 2 * item_id + 1) into
 * new buffers and create the slot's icon sprite `icon` from them. */
void PlayerEquipmentIcon::item_icon_create(ResourceBank *bank, s16 item_id, int slot, int icon)
{
    u32 segment;
    PlayerToolbarSlot *toolbar_slot;
    u32 icon_index;
    u32 tiles_size;
    u32 palette_size;

    segment = item_id * ITEM_ICON_SEGMENTS;
    icon_index = icon;
    tiles_size = bank->size(segment);
    palette_size = bank->size(segment + 1);
    toolbar_slot = &slots[slot];

    toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES] =
        new ("PlayerEquipmentIcon.cpp(295)") u8[tiles_size];
    toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_PALETTE] =
        new ("PlayerEquipmentIcon.cpp(296)") u8[palette_size];
    bank->read(segment, tiles_size, toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES]);
    bank->read(segment + 1, palette_size,
               toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_PALETTE]);
    toolbar_slot->icon[icon_index] = item_icon_sprite_create(
        item_id, toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_TILES],
        toolbar_slot->icon_files[icon_index][TOOLBAR_ICON_PALETTE], 0, 0, 0, 1);
    toolbar_slot->icon[icon_index]->set_depth(4);
}

/* Free a slot's buffers and delete its two sprites. */
void PlayerEquipmentIcon::slot_teardown(s8 slot)
{
    PlayerToolbarSlot *toolbar_slot = &slots[slot];
    int i, j;

    if (toolbar_slot->icon[0] == 0)
        return;
    for (i = 0; i < TOOLBAR_SLOT_ICONS; i++) {
        for (j = 0; j < TOOLBAR_ICON_BUFFERS; j++) {
            delete[] toolbar_slot->icon_files[i][j];
            toolbar_slot->icon_files[i][j] = 0;
        }
    }
    for (i = 0; i < TOOLBAR_SLOT_ICONS; i++) {
        CellSprite::destroy(toolbar_slot->icon[i]);
        toolbar_slot->icon[i] = 0;
    }
}

/* Place each non-empty slot's item icon (the second icon for ITEM_ALEXANDRITE while
 * on_area_map is set) at its slot, the equipped slot two pixels higher, and queue it. */
void PlayerEquipmentIcon::item_icons_place()
{
    u8 i;

    for (i = 0; i < TOOLBAR_SLOT_COUNT; i++) {
        if (!slot_is_empty(i)) {
            PlayerToolbarSlot *slot = &slots[i];
            CellSprite *icon;

            if (slot->item_id == ITEM_ALEXANDRITE && on_area_map != 0)
                icon = slot->icon[1];
            else
                icon = slot->icon[0];
            if (icon != 0) {
                int current = GameState::instance()->toolbar_slot_selected();
                s16 lift_y = (i == current) ? -2 : 0;
                int x = toolbar_slot_icon_positions[i].x;

                if (!GameState::instance()->is_right_handed())
                    x += TOOLBAR_LEFT_HANDED_X;
                icon->rect.x = x;
                icon->rect.y = toolbar_slot_icon_positions[i].y + lift_y;
                BillboardDrawList::instance()->submit(icon);
            }
        }
    }
}

/* Whether toolbar stack `slot` of the game state is empty. */
bool PlayerEquipmentIcon::slot_is_empty(u8 slot)
{
    return (GameState::instance()->toolbar_slot(slot))->is_empty();
}

/* Swap two toolbar stacks and their slots; the equipped slot follows. */
void PlayerEquipmentIcon::slots_swap(int first, int second)
{
    u8 first_slot = first;
    ItemStack first_stack = *GameState::instance()->toolbar_slot(first_slot);
    u8 second_slot = second;
    ItemStack second_stack = *GameState::instance()->toolbar_slot(second_slot);
    PlayerToolbarSlot saved;
    GameState::instance()->toolbar_slot_store(&second_stack, first_slot);
    GameState::instance()->toolbar_slot_store(&first_stack, second_slot);
    MI_CpuCopy8(&slots[first], &saved, sizeof(PlayerToolbarSlot));
    MI_CpuCopy8(&slots[second], &slots[first], sizeof(PlayerToolbarSlot));
    MI_CpuCopy8(&saved, &slots[second], sizeof(PlayerToolbarSlot));
    if (second == GameState::instance()->toolbar_slot_selected()) {
        GameState::instance()->toolbar_slot_selected_set(first_slot);
        equipped_slot = first;
        return;
    }
    if (first == GameState::instance()->toolbar_slot_selected()) {
        GameState::instance()->toolbar_slot_selected_set(second_slot);
        equipped_slot = second;
    }
}

/* Place the count digits of every non-empty slot. */
void PlayerEquipmentIcon::count_digits_update()
{
    u8 slot;

    for (slot = 0; slot < TOOLBAR_SLOT_COUNT; slot++) {
        if (!slot_is_empty(slot)) {
            int x = toolbar_slot_count_digit_positions[slot].x;

            if (!GameState::instance()->is_right_handed()) {
                x += FX32_CONST(TOOLBAR_LEFT_HANDED_X);
            }
            count_digits_place(slot, x, toolbar_slot_count_digit_positions[slot].y,
                               GameState::instance()->toolbar_slot(slot)->count);
        }
    }
}

/* A slot's count digits (none for counts 0 and 1; the tens digit from 10). */
void PlayerEquipmentIcon::count_digits_place(int index, int x, int y, int count)
{
    Cell *digit_cell;

    if (count <= 1) {
        return;
    }
    /* Two digits at most: ITEM_STACK_MAX (99) keeps count / 10 one of count_01's ten white digit
     * frames. The bank holds 20 sequences (the ten digits in white, then in red) and nothing checks
     * the count against them: from 100 to 199 the tens digit draws in red and the hundreds are
     * lost; from 200 up it gets no sequence, and binding none reads through a null pointer (the
     * ARM9 data-aborts and the game freezes). Two things get past 99: a take from a stack of 0
     * (Player::held_item_sync_from_toolbar), which lands on 65535, and 255 of a tool or an animal
     * (break_object_yield). */
    if (count >= 10) {
        digit_cell = count_digit[0][index];
        digit_cell->x = x;
        digit_cell->y = y;
        NNS_G2dSetCellAnimationSequence(
            digit_cell->cell_animation,
            NNS_G2dGetAnimSequenceByIdx(digit_cell->anim_bank, count / 10));
        WidgetList::instance()->add(digit_cell);
    }
    digit_cell = count_digit[1][index];
    if (count >= 10) {
        digit_cell->x = x + FX32_CONST(8);
    } else {
        digit_cell->x = x + FX32_CONST(4);
    }
    digit_cell->y = y;
    NNS_G2dSetCellAnimationSequence(digit_cell->cell_animation,
                                    NNS_G2dGetAnimSequenceByIdx(digit_cell->anim_bank, count % 10));
    WidgetList::instance()->add(digit_cell);
}

/* The slot whose circle is within 12 pixels of the stylus, or -1. The slots sit at fixed screen
 * positions (toolbar_slot_circle_positions), so the toolbar itself is not read. */
int PlayerEquipmentIcon::slot_hit_test()
{
    int slot;

    for (slot = 0; slot < ARRAY_COUNT(toolbar_slot_circle_positions); slot++) {
        VecFx32 slot_pos = {0, 0, 0};

        slot_pos.x = toolbar_slot_circle_positions[slot].x;
        slot_pos.y = toolbar_slot_circle_positions[slot].y;
        if (!GameState::instance()->is_right_handed()) {
            slot_pos.x += FX32_CONST(TOOLBAR_LEFT_HANDED_X);
        }

        VecFx32 touch_pos = {0, 0, 0};

        touch_pos.x = FX32_CONST(g_touch_x);
        touch_pos.y = FX32_CONST(g_touch_y);
        if (VEC_Distance(&slot_pos, &touch_pos) <= FX32_CONST(12)) {
            return (s8)slot;
        }
    }
    return -1;
}
