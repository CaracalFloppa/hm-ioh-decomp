/* item_cell.cpp: the item cell of the item boxes, the base of the rucksack, storage, equipment,
 * Wonderful console and cook cells.
 *
 * The cell helpers between the virtual members are ItemCell's non-virtual members. The class is in
 * ui/rucksack/item_cell.hpp. */
#include "ui/rucksack/item_cell.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/item_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/items/item_containers.hpp"
#include "game/items/item_helpers.hpp"
#include "game/items/item_stack.hpp"

#include "system/filesystem/xbb_arc_entry.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"

// --------------------
// FUNCTIONS
// --------------------

ItemCell::ItemCell()
{
    int i;

    page = 0;
    press_timer = 0;
    touch_row = 0;
    hold_circle = 0;
    circle = 0;
    icon = 0;
    for (i = 0; i < ARRAY_COUNT(count_digits); i++)
        count_digits[i] = 0;
    for (i = 0; i < ARRAY_COUNT(icon_parts); i++)
        icon_parts[i] = 0;
    hold_state = ITEM_HOLD_NONE;
    enabled = 1;
    selected = 0;
    visible = 0;
}

ItemCell::~ItemCell()
{
    deactivate();
}

/* Queue the circle, the count digits and the hold circle for drawing. */
bool ItemCell::update()
{
    int i;

    deselect();
    WidgetList *list = WidgetList::instance();
    if (circle != 0)
        list->add(circle);
    for (i = 0; i < ARRAY_COUNT(count_digits); i++) {
        if (count_digits[i] != 0)
            list->add(count_digits[i]);
    }
    if (hold_circle != 0)
        list->add(hold_circle);
    return true;
}

/* The icon. */
void ItemCell::render()
{
    if (icon == 0)
        return;
    BillboardDrawList::instance()->submit(icon);
}

/* Touched. With a hold circle it is a tap; else the cell the console holds is dropped here
 * (none: the press timer starts). Held on the cell for more than five frames, it starts a drag
 * (ConsoleBase::drag_begin); outside() stops the count. */
void ItemCell::press()
{
    if (press_gate()) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        if (hold_circle != 0) {
            tap();
            return;
        }
        ItemCell *held = console->held_get();
        if (held == 0) {
            press_timer = 1;
            return;
        }
        held_drop(held);
        return;
    }
    if (press_timer == 0)
        return;
    if ((u8)++press_timer <= 5)
        return;
    press_timer = 0;
    console->drag_begin(this);
}

void ItemCell::outside()
{
    press_timer = 0;
}

/* Released after a press: the console holds this cell (a stack of more than
 * one: one of them). */
void ItemCell::not_touching()
{
    if (release_gate() && press_timer != 0) {
        if (stack.count > 1)
            console->hold_one(this);
        else
            console->hold_all(this, 1, 1);
    }
    press_timer = 0;
}

/* `other` (the held cell) dropped on this cell. One item picked up by a tap (ITEM_HOLD_ONE) goes to
 * an empty cell or joins the same item (below 99). A whole stack (ITEM_HOLD_ALL) goes to
 * held_stack_drop. */
void ItemCell::held_drop(ItemCell *other)
{
    switch (other->hold_state) {
    case ITEM_HOLD_ONE:
        if (!accepts(other->item_class_get())) {
            drop_refused();
            return;
        }
        if (item_class_get() == ITEM_CLASS_NONE) {
            take_one(other);
            contents_changed();
            return;
        }
        if (item_id_get() == other->item_id_get() && stack.count <= ITEM_STACK_MAX - 1) {
            stack_merge(other, 1);
            contents_changed();
            return;
        }
        drop_refused();
        return;
    case ITEM_HOLD_ALL:
        held_stack_drop(other);
        return;
    }
}

/* A whole held stack tapped onto this cell: both cells must take the other's item, then the same
 * item (not a tool or animal) is joined (stack_merge) and anything else swapped. A dragged stack
 * never comes here: DragBlock::drop swaps even onto the same item. */
void ItemCell::held_stack_drop(ItemCell *other)
{
    ItemClass item_class = item_class_get();

    if (!accepts(other->item_class_get()) || !other->accepts(item_class)) {
        drop_refused();
        return;
    }
    if (item_id_get() == other->item_id_get() && !item_class_is_single(item_class))
        stack_merge(other, 0);
    else
        swap_with(other);
    console->drop_held(0, 1);
    contents_changed();
}

/* The cell `index` of `page`. */
void ItemCell::bind_page(ConsolePage *page, int index)
{
    this->page = page;
    console = page->console_get();
    this->index = index;
    stack_read(&stack);
}

/* Shown: the circle, the icon and the count; a held cell gets its hold circle
 * back. */
void ItemCell::activate()
{
    visible = 1;
    Cell *circle = circle_create();
    this->circle = circle;
    if (circle != 0) {
        ItemCellDepth z = depth();
        this->circle->set_depth(z);
        circle_refresh();
    }
    icon_build();
    count_digits_refresh();
    if (hold_circle != 0) {
        if (hold_state == ITEM_HOLD_ONE)
            console->hold_one(this);
        else
            console->hold_all(this, 1, 1);
    }
    touch_row_create(CONSOLE_TOUCH_KEY_CELL);
}

/* Hidden: the circle, the icon, the digits and the touch row go. */
void ItemCell::deactivate()
{
    visible = 0;
    if (circle != 0) {
        Cell::release(circle, 0);
        circle = 0;
    }
    icon_release();
    count_digits_release();
    if (touch_row != 0) {
        touch_row->deactivate();
        touch_row = 0;
    }
}

/* `src`'s item moves to this cell, which takes its selection too. */
void ItemCell::move_from(ItemCell *src)
{
    stack = src->stack;
    hold_state = ITEM_HOLD_NONE;
    console = src->console;
    hold_circle = 0;
    u8 selected = this->selected;
    selected_set(src->selected);
    src->selected_set(selected);
    if (circle != 0) {
        circle_refresh();
        ItemCellDepth z = depth();
        circle->set_depth(z);
    }
    icon_build();
    count_digits_refresh();
    src->clear();
}

/* The two cells swap items (and the selection); the old icons go after both new
 * ones are made. */
void ItemCell::swap_with(ItemCell *other)
{
    XbbArcEntry *self_parts[2];
    XbbArcEntry *other_parts[2];
    CellSprite *self_icon;
    CellSprite *other_icon;
    int i;
    int j;

    stacks_swap(&stack, &other->stack);
    u8 self_selected = selected;
    u8 other_selected = other->selected;
    if (self_selected != 0 || other_selected != 0) {
        if (self_selected != 0) {
            selected_set(0);
            other->selected_set(1);
        } else {
            other->selected_set(0);
            selected_set(1);
        }
    }
    circle_refresh();
    count_digits_refresh();
    self_icon = icon;
    icon = 0;
    for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
        self_parts[i] = icon_parts[i];
        icon_parts[i] = 0;
    }
    icon_build();
    other->circle_refresh();
    other->count_digits_refresh();
    other_icon = other->icon;
    other->icon = 0;
    for (j = 0; j < ARRAY_COUNT(other->icon_parts); j++) {
        other_parts[j] = other->icon_parts[j];
        other->icon_parts[j] = 0;
    }
    other->icon_build();
    if (self_icon != 0) {
        for (i = 0; i < ARRAY_COUNT(self_parts); i++)
            self_parts[i]->release();
        CellSprite::destroy(self_icon);
    }
    if (other_icon != 0) {
        for (i = 0; i < ARRAY_COUNT(other_parts); i++)
            other_parts[i]->release();
        CellSprite::destroy(other_icon);
    }
}

void ItemCell::stacks_swap(ItemStack *first, ItemStack *second)
{
    ItemStack swapped = *first;
    *first = *second;
    *second = swapped;
}

/* One of `other`'s stack goes to this (empty) cell. */
void ItemCell::take_one(ItemCell *other)
{
    stack = other->stack;
    stack.count = 1;
    circle_refresh();
    icon_build();
    other->count_decrement();
}

/* Put one of `item` with the grade `grade` (quality, size, freshness) in the
 * cell's stack and refresh its icon. */
void ItemCell::stack_set_one(int item, u8 *grade)
{
    stack.quality = grade[ITEM_GRADE_QUALITY];
    stack.size = grade[ITEM_GRADE_SIZE];
    stack.freshness = grade[ITEM_GRADE_FRESHNESS];
    stack.item_id = item;
    stack.count = 1;
    circle_refresh();
    icon_build();
}

/* `src`'s whole stack goes to this cell. */
void ItemCell::take_all(ItemCell *src)
{
    stack = src->stack;
    circle_refresh();
    count_digits_refresh();
    icon_build();
    src->clear();
}

/* Held, one of the stack (ITEM_HOLD_ONE), under `circle`. */
void ItemCell::hold_one(Cell *circle)
{
    hold_circle = circle;
    hold_circle_position();
    hold_state = ITEM_HOLD_ONE;
    hold_circle->sequence_set(0);
    circle_refresh();
    count_digits_refresh();
}

/* Held, the whole stack (ITEM_HOLD_ALL), under `circle`. */
void ItemCell::hold_all(Cell *circle)
{
    hold_circle = circle;
    hold_circle_position();
    hold_state = ITEM_HOLD_ALL;
    hold_circle->sequence_set(1);
    circle_refresh();
    count_digits_refresh();
}

/* No longer held. */
void ItemCell::hold_end()
{
    hold_circle = 0;
    hold_state = ITEM_HOLD_NONE;
    circle_refresh();
    count_digits_refresh();
}

/* Switch a held stack between one and all (not for tools and animals). */
void ItemCell::hold_toggle()
{
    if (enabled == 0)
        return;
    if (item_class_is_single(item_class_get()))
        return;
    if (hold_state == ITEM_HOLD_ONE)
        console->hold_all(this, 1, 1);
    else if (stack.count >= 2)
        console->hold_one(this);
}

/* One fewer; the last one of a held cell is held whole. */
void ItemCell::count_decrement()
{
    stack.count--;
    count_digits_refresh();
    if (stack.count == 1 && hold_circle != 0)
        console->hold_all(this, 1, 1);
}

/* Empty the cell. */
void ItemCell::clear()
{
    stack.reset();
    circle_refresh();
    count_digits_release();
    icon_release();
    if (visible != 0 && hold_circle != 0)
        console->hold_all(this, 1, 1);
}

/* `count` of `other`'s stack (0: as many as fit) onto this cell's; a stacking
 * item mixes its grade (quality, size, freshness) by count. */
void ItemCell::stack_merge(ItemCell *other, int count)
{
    int have = stack.count;

    if (have == ITEM_STACK_MAX)
        return;
    if (count == 0) {
        count = other->stack.count;
        if (have + count > ITEM_STACK_MAX)
            count = (u8)(ITEM_STACK_MAX - have);
    }
    /* The averages round up: one item at most n points lower leaves a stack of n unchanged,
     * while any higher one raises it. */
    if (stack.is_graded()) {
        stack.quality =
            item_grade_weighted_average(stack.quality, stack.count, other->stack.quality, count);
        stack.size = item_grade_weighted_average(stack.size, stack.count, other->stack.size, count);
        stack.freshness = item_grade_weighted_average(stack.freshness, stack.count,
                                                      other->stack.freshness, count);
    }
    stack.count += count;
    count_digits_refresh();
    other->stack.count -= count;
    if (other->stack.count >= 1) {
        other->count_digits_refresh();
        if (other->stack.count == 1)
            console->hold_all(other, 1, 1);
    } else {
        other->clear();
    }
}

/* The count digits of a shown cell (none for one; 10 added to the digit cell
 * when the stack is held whole). */
void ItemCell::count_digits_refresh()
{
    if (visible == 0)
        return;
    int count = this->count();
    if ((u32)count <= 1) {
        count_digits_release();
        return;
    }
    ItemCellDepth base;
    int red_offset = 0;
    if (count_digits_are_red())
        red_offset = COUNT_DIGIT_RED;
    base = depth();
    if (count_digits[0] == 0)
        count_digits[0] = console_count_digit_sprite(base + 3, 0, 0);
    count_digits[0]->sequence_set((u16)(count % 10 + red_offset));
    if ((u32)count >= 10) {
        if (count_digits[1] == 0)
            count_digits[1] = console_count_digit_sprite(base + 3, 0, 0);
        count_digits[1]->sequence_set((u16)(count / 10 + red_offset));
    } else if (count_digits[1] != 0) {
        Cell::release(count_digits[1], 0);
        count_digits[1] = 0;
    }
    count_digits_layout();
}

/* The digits under the cell, centered; a count of 1 shows none. */
void ItemCell::count_digits_layout()
{
    if (visible == 0)
        return;
    u32 count = this->count();
    int x = slot_x();
    s16 y = slot_y() + 8;
    if (count >= 10) {
        count_digits[1]->set_position(x - 8, y);
        count_digits[0]->set_position(x, y);
    } else if (count >= 2) {
        count_digits[0]->set_position(x - 4, y);
    }
}

/* (re)build the icon sprite of a shown cell from its stack: the item's two files from the console's
 * item archive (segments id * 2 and id * 2 + 1), at the cell. Outdoors (game_state_map_is_indoor
 * false) ITEM_ALEXANDRITE draws with the next item's icon. */
void ItemCell::icon_build()
{
    if (visible == 0)
        return;
    icon_release();
    if (item_class_get() == ITEM_CLASS_NONE)
        return;
    XbbArcManager *item_gfx = console->item_gfx_get();
    int id = item_id_get();
    if (id == ITEM_ALEXANDRITE && !game_state_map_is_indoor())
        id++;
    int part = id * ITEM_ICON_SEGMENTS;
    icon_parts[0] = item_gfx->entry(part);
    icon_parts[1] = item_gfx->entry(part + 1);
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(icon_parts[0]->segment_get());
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(icon_parts[1]->segment_get());
    short x = slot_x();
    short y = slot_y();
    icon = item_icon_sprite_create(id, tiles, palette, x, y, 0, 1);
    icon->set_depth(depth() + 2);
}

/* The hold circle on the cell, one layer up. */
void ItemCell::hold_circle_position()
{
    if (hold_circle == 0)
        return;
    int x = slot_x();
    int y = slot_y();
    hold_circle->set_position(x, y);
    ItemCellDepth z = depth();
    hold_circle->set_depth(z + 1);
}

void ItemCell::count_digits_release()
{
    for (int i = 0; i < ARRAY_COUNT(count_digits); i++) {
        if (count_digits[i] != 0) {
            Cell::release(count_digits[i], 0);
            count_digits[i] = 0;
        }
    }
}

void ItemCell::icon_release()
{
    if (icon == 0)
        return;
    for (int i = 0; i < ARRAY_COUNT(icon_parts); i++) {
        icon_parts[i]->release();
        icon_parts[i] = 0;
    }
    CellSprite::destroy(icon);
    icon = 0;
}

/* The console's touch manager. */
TouchManager *ItemCell::touch_get()
{
    return console->touch_get();
}

/* True while the whole stack is held (ITEM_HOLD_ALL): it turns the count digits red. */
bool ItemCell::count_digits_are_red()
{
    return hold_state == ITEM_HOLD_ALL;
}

u8 ItemCell::index_get()
{
    return index;
}

void ItemCell::index_set(u8 index)
{
    this->index = index;
}

s16 ItemCell::item_id_get()
{
    return stack.item_id;
}

void ItemCell::enabled_set(int enabled)
{
    this->enabled = enabled;
}

u8 ItemCell::enabled_get()
{
    return enabled;
}

ItemStack *ItemCell::item_stack()
{
    return &stack;
}

/* The cell's stack: the same as item_stack(), for the slot cells (BoxItemSuteki, BoxItemCook). */
ItemStack *ItemCell::slot_stack()
{
    return &stack;
}

ItemClass ItemCell::item_class_get()
{
    return stack.item_class();
}

CellSprite *ItemCell::icon_get()
{
    return icon;
}

s8 ItemCell::hold_state_get()
{
    return hold_state;
}

/* The cell's size in pixels (drag_block.cpp centers the dragged cell on the touch with it). */
const u8 item_cell_size = 20;

/* The cell's touch row, centered on it. */
void ItemCell::touch_row_create(u16 key)
{
    TouchManager *touch = touch_get();
    int x = slot_x();
    int y = slot_y();
    touch_row = touch->row_add(this, (s16)(x - item_cell_size / 2), (s16)(y - item_cell_size / 2),
                               item_cell_size, item_cell_size, key);
}

ConsoleBase *ItemCell::console_get()
{
    return console;
}

void ItemCell::console_set(ConsoleBase *console)
{
    this->console = console;
}

u8 ItemCell::selected_get()
{
    return selected;
}

/* A change calls on_select(). */
void ItemCell::selected_set(u8 selected)
{
    if (this->selected == selected)
        return;
    this->selected = selected;
    on_select();
}

void ItemCell::on_select()
{
}

void ItemCell::deselect()
{
    selected_set(0);
}

ConsolePage *ItemCell::page_get()
{
    return page;
}

bool ItemCell::accepts(u8 item_class)
{
    return true;
}

ItemCellDepth ItemCell::depth()
{
    return ITEM_CELL_DEPTH;
}

void ItemCell::visible_set(bool visible)
{
    this->visible = visible;
}

Cell *ItemCell::circle_get()
{
    return circle;
}

void ItemCell::circle_set(Cell *circle)
{
    this->circle = circle;
}

u16 ItemCell::count()
{
    return stack.count;
}

void ItemCell::circle_refresh()
{
}

ItemStack *ItemCell::stack_read(ItemStack *stack)
{
    return stack;
}

Cell *ItemCell::circle_create()
{
    return 0;
}

void ItemCell::stack_write()
{
}

void ItemCell::drag_finish()
{
}

void ItemCell::tap()
{
}

void ItemCell::drop_refused()
{
}

void ItemCell::contents_changed()
{
}
