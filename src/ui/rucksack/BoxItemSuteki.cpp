/* BoxItemSuteki.cpp: BoxItemSuteki, the Wonderful slots, one per color, of a tool's view
 * (BoxSutekiWeapon).
 *
 * The class is in ui/rucksack/BoxItemSuteki.hpp. */
#include "ui/rucksack/BoxItemSuteki.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/BoxSutekiWeapon.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

BoxItemSuteki::BoxItemSuteki()
{
    visible_set(1);
    unk_48 = 0;
}

BoxItemSuteki::~BoxItemSuteki()
{
    CellSprite::destroy(frame);
}

/* On a press of a slot with a Wonderful fitted, take the tool's quality, size and freshness, hold
 * the slot in the console and ask to take one off. */
void BoxItemSuteki::press()
{
    ItemStack *source;
    ItemStack *target;
    if (!press_gate() || fitted == 0) {
        return;
    }
    source = weapon->stack_get();
    target = slot_stack();
    target->quality = source->quality;
    target->size = source->size;
    target->freshness = source->freshness;
    console_get()->hold_all(this, 1, 1);
    remove_request();
}

void BoxItemSuteki::outside()
{
}

void BoxItemSuteki::not_touching()
{
}

/* Ask to take one of the slot's Wonderfuls off the tool. An Indigo takes five slots with it, so
 * it needs four free (else MSG_CHARLIE_CANNOT_REMOVE_NOW); it goes to the rucksack's first empty
 * cell (none: MSG_CHARLIE_REMOVE_RUCKSACK_FULL). */
void BoxItemSuteki::remove_request()
{
    ConsoleBase *console = console_get();
    if (item_id_get() == ITEM_INDIGO_WONDERFUL) {
        if (weapon->slots_left() < 4) {
            static_cast<BoxSuteki *>(console)->charlie_message_show(MSG_CHARLIE_CANNOT_REMOVE_NOW);
            return;
        }
    }
    {
        /* Each Wonderful taken off needs an empty cell of its own (the equipment page counts); it
         * never joins a stack of the same Wonderful. */
        ItemCell *cell = console->trunk_get()->first_empty_cell();
        if (cell == 0) {
            static_cast<BoxSuteki *>(console)->charlie_message_show(
                MSG_CHARLIE_REMOVE_RUCKSACK_FULL);
        } else {
            weapon->remove_ask(this, cell);
        }
    }
}

/* Draw the icon when the tool has one, and the marker. */
void BoxItemSuteki::render()
{
    if (fitted != 0) {
        ItemCell::render();
    }
    BillboardDrawList::instance()->submit(frame);
}

/* Recount the Wonderfuls of the slot's color fitted to the tool. */
void BoxItemSuteki::fitted_refresh()
{
    int item_id = wonderful_item(index_get());
    fitted = (u8)weapon->wonderful_count_get(item_id);
    count_digits_refresh();
}

/* The seven slots of `weapon`. */
BoxItemSuteki *BoxItemSuteki::array_create(BoxSutekiWeapon *weapon)
{
    u8 i;
    BoxItemSuteki *slots = new ("BoxItemSuteki.cpp(162)") BoxItemSuteki[SUTEKI_COLORS];

    for (i = 0; i < SUTEKI_COLORS; i++) {
        slots[i].bind(weapon, i);
    }
    return slots;
}

/* Bind slot `index` to `weapon`. */
void BoxItemSuteki::bind(BoxSutekiWeapon *weapon, u8 index)
{
    this->weapon = weapon;
    index_set(index);
    ConsoleBase *console = this->weapon->console_get();
    console_set(console);
    ItemStack *stack = slot_stack();
    stack_read(stack);
    int item_id = wonderful_item(index_get());
    fitted = this->weapon->wonderful_count_get(item_id);
    icon_build();
    frame = frame_create();
    count_digits_refresh();
    touch_row_create(CONSOLE_TOUCH_KEY_CELL);
}

/* The slot's marker sprite at its place, on the slot's layer. */
CellSprite *BoxItemSuteki::frame_create()
{
    static const char *files[] = {"suteki_frame00.NCBR", "suteki_frame.NCLR"};

    XbbTable *gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files[0]));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files[1]));
    u8 x = slot_x();
    CellSprite *sprite =
        sprite_create_screen_named(tiles, palette, x, slot_y(), files[0], files[1], 0, 0);
    sprite->set_depth(depth());
    return sprite;
}

/* One of the slot's item. */
ItemStack *BoxItemSuteki::stack_read(ItemStack *stack)
{
    stack->reset();
    stack->item_id = (s16)wonderful_item(index_get());
    stack->count = 1;
    return stack;
}

u8 BoxItemSuteki::slot_x()
{
    int index = index_get();
    if ((unsigned)index >= SUTEKI_TOP_ROW_COLORS) {
        index = SUTEKI_TOP_ROW_COLORS - 1;
    } else {
        index = index_get();
    }
    return (u8)((index << 5) + 27);
}

u8 BoxItemSuteki::slot_y()
{
    if ((unsigned)index_get() < SUTEKI_TOP_ROW_COLORS)
        return 123;
    return 164;
}

/* The red-digit test of ItemCell::count_digits_refresh: a color at its limit shows red digits. */
bool BoxItemSuteki::count_digits_are_red()
{
    int tool = weapon->item_id_get();
    int item_id = item_id_get();
    int count = this->count();
    return is_at_limit(tool, item_id, count);
}

/* Whether the tool is under its limit for this slot's color. */
bool BoxItemSuteki::is_below_limit()
{
    int tool = weapon->item_id_get();
    int item_id = item_id_get();
    return !is_at_limit(tool, item_id, fitted);
}

/* The Wonderfuls of the slot's color fitted to the tool, its count(). */
int BoxItemSuteki::fitted_count()
{
    return count();
}

u16 BoxItemSuteki::count()
{
    return fitted;
}

/* The Wonderful of slot `index` (0 Blue .. 6 Indigo). */
int BoxItemSuteki::wonderful_item(int index)
{
    return index + ITEM_BLUE_WONDERFUL;
}

/* Whether `count` is the most Wonderfuls of the color `wonderful` that can be fitted to `tool`.
 * Yellow and Orange have their own limit for each tool; false for any other tool. */
bool BoxItemSuteki::is_at_limit(unsigned int tool, int wonderful, int count)
{
    bool result = false;

    switch (wonderful) {
    /* Equality, not at-least: a count already past a limit (a lowered limit, an edited save)
     * never reads as full. */
    case ITEM_BLUE_WONDERFUL:
    case ITEM_RED_WONDERFUL:
        result = count == 15;
        break;
    case ITEM_GREEN_WONDERFUL:
        result = count == 3;
        break;
    case ITEM_YELLOW_WONDERFUL:
        switch (tool) {
        case ITEM_SICKLE:
        case ITEM_HOE:
            result = count == 1;
            break;
        case ITEM_AXE:
        case ITEM_HAMMER:
            result = count == 7;
            break;
        case ITEM_WATERING_CAN:
            result = count == 5;
            break;
        case ITEM_BRUSH:
        case ITEM_MILKER:
        case ITEM_CLIPPER:
            result = count == 10;
            break;
        }
        break;
    case ITEM_ORANGE_WONDERFUL:
        switch (tool) {
        case ITEM_BRUSH:
            result = count == 3;
            break;
        case ITEM_WATERING_CAN:
            result = count == 5;
            break;
        case ITEM_SICKLE:
        case ITEM_HOE:
        case ITEM_AXE:
        case ITEM_HAMMER:
        case ITEM_MILKER:
        case ITEM_CLIPPER:
            result = count == 9;
            break;
        }
        break;
    case ITEM_PURPLE_WONDERFUL:
        result = count == 50;
        break;
    case ITEM_INDIGO_WONDERFUL:
        result = count == 10;
        break;
    }
    return result;
}
