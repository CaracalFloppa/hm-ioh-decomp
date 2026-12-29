/* BoxSutekiWeapon.cpp: Charlie's Wonderful-fitting screen for a tool, a view of the Wonderful
 * console BoxSuteki: the tool's picture and stack, its seven Wonderful color slots, the slot-count
 * digits and the glitter of a fitting.
 *
 * The class is in ui/rucksack/BoxSutekiWeapon.hpp. */
#include "ui/rucksack/BoxSutekiWeapon.hpp"

#include <nitro/mi/memory.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxItemSuteki.hpp"
#include "ui/rucksack/BoxSuteki.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/suteki_background.hpp"
#include "ui/rucksack/suteki_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The tool's page and slot, its stack, the picture, the digits, the slots, the background and the
 * glitter. */
BoxSutekiWeapon::BoxSutekiWeapon(BoxSuteki *console)
{
    int i;

    tool_page = console->tool_page_get();
    tool_slot = console->tool_slot_get();
    this->console = console;
    for (i = 0; i < ARRAY_COUNT(fitted_digits); i++)
        fitted_digits[i] = 0;
    glitter_timer = 0;
    remove_slot = 0;
    remove_cell = 0;
    stack_read();
    picture = picture_create();
    fitted_digits_refresh();
    slots = BoxItemSuteki::array_create(this);
    background = new ("BoxSutekiWeapon.cpp(74)") SutekiBackground(this->console->gfx_table_get());
    this->console->detail_get()->set_tool_stack(&stack);
    glitter =
        cell_create_files_transfer("rom/effect/GLITTER.NCBR", "rom/effect/GLITTER.NCLR",
                                   "rom/effect/GLITTER.NCER", "rom/effect/GLITTER.NANR", 128, 160);
    glitter->draw_flags_set(CELL_SCREEN_SPACE);
    glitter->set_animation_speed(FX32_CONST(2));
    glitter->set_depth(17);
}

/* Writes the stack back. */
BoxSutekiWeapon::~BoxSutekiWeapon()
{
    release();
    stack_write();
}

/* Release the slots, digits, picture, background and glitter. */
void BoxSutekiWeapon::release()
{
    int i;
    Cell *object;
    if (slots != 0) {
        delete[] slots;
        slots = 0;
    }
    for (i = 0; i < ARRAY_COUNT(fitted_digits); i++) {
        object = fitted_digits[i];
        if (object != 0) {
            Cell::release(object, 0);
            fitted_digits[i] = 0;
        }
    }
    if (picture != 0) {
        CellSprite::destroy(picture);
        picture = 0;
    }
    if (background != 0) {
        delete background;
        background = 0;
    }
    if (glitter != 0) {
        Cell::release(glitter, 0);
        glitter = 0;
    }
}

/* Queue the digits, update the seven slots and run the glitter down. */
bool BoxSutekiWeapon::update()
{
    int i;
    WidgetList *const list = WidgetList::instance();

    list->add(fitted_digits[0]);
    if (fitted_digits[1] != 0)
        list->add(fitted_digits[1]);
    for (i = 0; i < SUTEKI_COLORS; i++)
        slots[i].update();
    if (glitter_timer != 0) {
        glitter_timer--;
        list->add(glitter);
    }
    return true;
}

/* Render the picture, the background and the seven slots. */
void BoxSutekiWeapon::render()
{
    int i;
    BillboardDrawList::instance()->submit(picture);
    background->submit();
    for (i = 0; i < SUTEKI_COLORS; i++) {
        slots[i].render();
    }
}

/* Fit one Wonderful from `cell` to the tool: count it, redraw the digits, glitter over its color
 * slot, use it up and update the detail panel. */
void BoxSutekiWeapon::fit_wonderful(ItemCell *cell)
{
    int item = cell->item_id_get();
    ItemStack *wonderful = cell->item_stack();
    BoxItemSuteki *slot;
    int x;
    int y;
    wonderful_add(&tool, wonderful, 1);
    fitted_digits_refresh();
    slot = &slots[item - ITEM_BLUE_WONDERFUL];
    slot->fitted_refresh();
    x = slot->slot_x();
    y = slot->slot_y();
    glitter->set_position(x, y + 8);
    glitter_timer = 22;
    SutekiCell::count_consume(cell);
    console->detail_clear();
    console->detail_get()->set_tool_stack(&stack);
}

/* Keep the slot whose Wonderful comes off and the rucksack cell it goes to, and ask
 * (MSG_CHARLIE_REMOVE_WONDERFUL_PROMPT); BoxSuteki's BOX_SUTEKI_REMOVE_PROMPT takes the answer. */
void BoxSutekiWeapon::remove_ask(BoxItemSuteki *slot, ItemCell *cell)
{
    remove_slot = slot;
    remove_cell = cell;
    console->state_set(BOX_SUTEKI_REMOVE_PROMPT);
    console->question_show(MSG_CHARLIE_REMOVE_WONDERFUL_PROMPT, MSG_BANK_CHARLIE);
}

/* "No": forget the pending removal. */
void BoxSutekiWeapon::remove_cancel()
{
    remove_slot = 0;
    remove_cell = 0;
}

/* "Yes": take one Wonderful of the pending slot off the tool, redraw the digits, give it back to
 * the rucksack cell, cap the water of the Watering Can when an Orange comes off (at 50 * (Oranges
 * left + 1); the case for 5 left never runs, as 5 is the most there can be before), glitter over
 * the slot and update the detail panel. */
void BoxSutekiWeapon::remove_apply()
{
    wonderful_add(&tool, remove_slot->item_stack(), -1);
    fitted_digits_refresh();
    remove_slot->fitted_refresh();
    /* The Wonderful comes back with the tool's averaged grade, not its own; the grade resets only
     * when the last one comes off. */
    SutekiCell::return_one(remove_cell, remove_slot->item_id_get(), tool.grade);
    if (fitted_count(&tool) == 0)
        MI_CpuFill8(tool.grade, 0, sizeof(tool.grade));
    if (stack.item_id == ITEM_WATERING_CAN && remove_slot->item_id_get() == ITEM_ORANGE_WONDERFUL) {
        unsigned int water_max = 0;
        switch (remove_slot->fitted_count()) {
        case 0:
            water_max = CAN_WATER_PER_ORANGE;
            break;
        case 1:
            water_max = 2 * CAN_WATER_PER_ORANGE;
            break;
        case 2:
            water_max = 3 * CAN_WATER_PER_ORANGE;
            break;
        case 3:
            water_max = 4 * CAN_WATER_PER_ORANGE;
            break;
        case 4:
            water_max = 5 * CAN_WATER_PER_ORANGE;
            break;
        case CAN_ORANGE_NO_DRAIN:
            water_max = 255;
            break;
        }
        tool.water = tool.water < water_max ? tool.water : water_max;
    }
    int x = remove_slot->slot_x();
    int y = remove_slot->slot_y();
    glitter->set_position(x, y + 8);
    glitter_timer = 22;
    remove_slot = 0;
    remove_cell = 0;
    console->detail_get()->set_tool_stack(&stack);
}

/* The tool pictures' resource names, one pair per picture index
 * (BoxSutekiWeapon::picture_index). */
static TileFiles sWeaponPictures[] = {
    {"suteki_sickle.NCBR", "suteki_sickle.NCLR"},
    {"suteki_hoe.NCBR", "suteki_hoe.NCLR"},
    {"suteki_axe.NCBR", "suteki_axe.NCLR"},
    {"suteki_hammer.NCBR", "suteki_hammer.NCLR"},
    {"suteki_watering_can.NCBR", "suteki_watering_can.NCLR"},
    {"suteki_brush.NCBR", "suteki_brush.NCLR"},
    {"suteki_milk_machine.NCBR", "suteki_milk_machine.NCLR"},
    {"suteki_hair_clip.NCBR", "suteki_hair_clip.NCLR"},
};

/* The tool's picture. */
CellSprite *BoxSutekiWeapon::picture_create()
{
    XbbTable *gfx_table = console->gfx_table_get();
    u8 index = picture_index(stack.item_id);
    const char *palette = sWeaponPictures[index].palette;
    NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
        gfx_table->data_by_name(sWeaponPictures[index].tiles));
    CellSprite *picture =
        sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 240, 120,
                                   sWeaponPictures[index].tiles, palette, 0, 0);
    picture->set_depth(5);
    return picture;
}

/* Read the tool's stack: the toolbar's (TOOL_PAGE_TOOLBAR) or the rucksack page's. */
void BoxSutekiWeapon::stack_read()
{
    ContainerKind container;
    u8 page;
    if (tool_page == TOOL_PAGE_TOOLBAR) {
        container = CONTAINER_TOOLBAR;
        page = 0;
    } else {
        container = CONTAINER_RUCKSACK;
        page = tool_page;
    }
    stack = *container_stack_read(container, page, tool_slot);
}

/* Write the tool's stack back. */
void BoxSutekiWeapon::stack_write()
{
    u8 page = tool_page;
    u8 slot = tool_slot;
    ContainerKind container;
    u8 container_page;
    if (page == TOOL_PAGE_TOOLBAR) {
        container = CONTAINER_TOOLBAR;
        container_page = 0;
    } else {
        container = CONTAINER_RUCKSACK;
        container_page = page;
    }
    container_stack_write(&stack, container, container_page, slot);
}

/* The slot-count digits: the Wonderfuls fitted, in one or two digits, red while no slot is free; a
 * single 0 when none is. */
void BoxSutekiWeapon::fitted_digits_refresh()
{
    u8 left = slots_left();
    unsigned int fitted = fitted_count(&tool);
    int i;
    bool full;
    u16 sequence;

    if (fitted != 0) {
        for (i = 0, full = left == 0; i < ARRAY_COUNT(fitted_digits); i++) {
            if (fitted != 0) {
                if (fitted_digits[i] == 0)
                    fitted_digits[i] = console_count_digit_sprite(5, digit_x(i), 146);
                fitted_digits[i]->sequence_set(full ? (u16)(fitted % 10 + COUNT_DIGIT_RED)
                                                    : (u16)(fitted % 10));
                fitted /= 10;
            } else if (fitted_digits[i] != 0) {
                Cell::release(fitted_digits[i], 0);
                fitted_digits[i] = 0;
            }
        }
    } else {
        if (fitted_digits[0] == 0)
            fitted_digits[0] = console_count_digit_sprite(5, digit_x(0), 146);
        if (left == 0)
            sequence = COUNT_DIGIT_RED;
        else
            sequence = 0;
        fitted_digits[0]->sequence_set(sequence);
        if (fitted_digits[1] != 0) {
            Cell::release(fitted_digits[1], 0);
            fitted_digits[1] = 0;
        }
    }
}

/* How many Wonderfuls of color `item_id` are fitted (ITEM_BLUE_WONDERFUL ..), else 0. */
int BoxSutekiWeapon::wonderful_count_get(int item_id)
{
    int result = 0;
    switch (item_id) {
    case ITEM_BLUE_WONDERFUL:
        result = tool.blue_count;
        break;
    case ITEM_GREEN_WONDERFUL:
        result = tool.green_count;
        break;
    case ITEM_RED_WONDERFUL:
        result = tool.red_count;
        break;
    case ITEM_YELLOW_WONDERFUL:
        result = tool.yellow_count;
        break;
    case ITEM_ORANGE_WONDERFUL:
        result = tool.orange_count;
        break;
    case ITEM_PURPLE_WONDERFUL:
        result = tool.purple_count;
        break;
    case ITEM_INDIGO_WONDERFUL:
        result = tool.indigo_count;
        break;
    }
    return result;
}

/* The free Wonderful slots: five per Indigo plus the tool's base slot count, less the
 * Wonderfuls fitted. */
u8 BoxSutekiWeapon::slots_left()
{
    int fitted = fitted_count(&tool);
    return (tool.indigo_count * WONDERFUL_SLOTS_PER_INDIGO + tool.slots - fitted) & 0xff;
}

/* Whether color `item_id` is under the tool's limit for it. */
bool BoxSutekiWeapon::is_below_limit(int item_id)
{
    return slots[item_id - ITEM_BLUE_WONDERFUL].is_below_limit();
}

int BoxSutekiWeapon::item_id_get()
{
    return stack.item_id;
}

BoxSuteki *BoxSutekiWeapon::console_get()
{
    return console;
}

ItemStack *BoxSutekiWeapon::stack_get()
{
    return &stack;
}

/* Count `count` Wonderfuls of `item`'s color and, when adding, blend its grade (quality, size,
 * freshness) into the tool's. */
void BoxSutekiWeapon::wonderful_add(SutekiToolStack *tool, ItemStack *item, int count)
{
    int fitted;
    fitted = fitted_count(tool);
    switch (item->item_id) {
    case ITEM_BLUE_WONDERFUL:
        tool->blue_count += count;
        break;
    case ITEM_GREEN_WONDERFUL:
        tool->green_count += count;
        break;
    case ITEM_RED_WONDERFUL:
        tool->red_count += count;
        break;
    case ITEM_YELLOW_WONDERFUL:
        tool->yellow_count += count;
        break;
    case ITEM_ORANGE_WONDERFUL:
        tool->orange_count += count;
        break;
    case ITEM_PURPLE_WONDERFUL:
        tool->purple_count += count;
        break;
    case ITEM_INDIGO_WONDERFUL:
        tool->indigo_count += count;
        break;
    default:
        break;
    }
    if (count <= 0)
        return;
    tool->grade[ITEM_GRADE_QUALITY] = item_grade_weighted_average(
        tool->grade[ITEM_GRADE_QUALITY], fitted, item->quality, count & 0xff);
    tool->grade[ITEM_GRADE_SIZE] =
        item_grade_weighted_average(tool->grade[ITEM_GRADE_SIZE], fitted, item->size, count & 0xff);
    tool->grade[ITEM_GRADE_FRESHNESS] = item_grade_weighted_average(
        tool->grade[ITEM_GRADE_FRESHNESS], fitted, item->freshness, count & 0xff);
}

/* The number of Wonderfuls fitted, all colors. */
int BoxSutekiWeapon::fitted_count(SutekiToolStack *tool)
{
    return (tool->red_count + tool->blue_count + tool->yellow_count + tool->orange_count +
            tool->indigo_count + tool->green_count + tool->purple_count) &
           0xff;
}

/* The picture index of tool item `id` (sWeaponPictures has no fishing-rod row: the brush,
 * milker and clipper shift down by one). */
u8 BoxSutekiWeapon::picture_index(int id)
{
    unsigned char value;
    value = id;
    switch (id) {
    case ITEM_SICKLE:
    case ITEM_HOE:
    case ITEM_AXE:
    case ITEM_HAMMER:
    case ITEM_WATERING_CAN:
    case ITEM_FISHING_ROD:
        break;
    case ITEM_BRUSH:
    case ITEM_MILKER:
    case ITEM_CLIPPER:
        value--;
        break;
    }
    return value;
}

/* The x of slot-count digit `index`. */
u8 BoxSutekiWeapon::digit_x(int index)
{
    return (240 - index * 8) & 0xff;
}
