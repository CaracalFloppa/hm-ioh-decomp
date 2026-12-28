/* MsgSelect.cpp: the talk box's list of choices, class MsgSelect. */
#include "system/text/MsgSelect.hpp"

#include <nitro/mi/memory.h>
#include <stdlib.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"

#include "system/input/input.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// DATA
// --------------------

/* The item window's tiles (wide when an item's text is long) and its palette
 * (normal, red). */
static const char *s_window_cells[] = {
    "rom/mes/Choice_window00.NCBR",
    "rom/mes/Choice_window01.NCBR",
};
static const char *s_window_palettes[] = {
    "rom/mes/Choice_window.NCLR",
    "rom/mes/Choice_window_red.NCLR",
};

// --------------------
// FUNCTIONS
// --------------------

MsgSelect::MsgSelect()
{
    items = new ("MsgSelect.cpp(77)") MsgSelectItem[MSG_SELECT_ITEMS];
    count = 0;
    depth = 0;
    select_flags = 0;
}

MsgSelect::~MsgSelect()
{
    delete[] items;
}

void MsgSelect::reset()
{
    count = 0;
    select_flags = 0;
}

void MsgSelect::clear_items()
{
    int i;

    for (i = 0; i < count; i++) {
        MsgSelectItem *item = &items[i];
        item->msg->release = 1;
        delete[] item->text;
        CellSprite::destroy(item->frame);
        item->msg = 0;
        item->frame = 0;
        item->text = 0;
        item->shown = 0;
        item->pressed = 0;
    }
    count = 0;
    select_flags = 0;
}

void MsgSelect::run()
{
    if (select_flags == 0)
        return;
    if ((select_flags & MSG_SELECT_LAID_OUT) == 0)
        return;
    if ((select_flags & MSG_SELECT_FINISHED) == 0)
        state_dispatch();
    sprites_draw();
}

void MsgSelect::append(const char *text, int len)
{
    items[count].text = new ("MsgSelect.cpp(153)") char[len + 1];
    MI_CpuCopy8(text, items[count].text, len);
    items[count].text[len] = 0;
    items[count].msg =
        MessageManager::instance()->create_text(text, 0, 0, MSG_MODE_INSTANT, FONT_BLUE, 1);
    items[count].msg->set_depth(depth);
    items[count].msg->set_visible(0);
    count += 1;
}

void MsgSelect::layout(int x, int y, int max)
{
    int i;
    int stride;
    MsgSelectItem *item;
    int pos;
    int offset;

    wide = 0;
    for (i = 0; i < count; i++) {
        item = &items[i];
        if (item->msg->glyph_count_get() > MSG_SELECT_WIDE_GLYPHS) {
            wide = 1;
            break;
        }
    }

    stride = ((max - count) << 1) + MSG_SELECT_ROW_PITCH;
    pos = y - (stride >> 1) * (count - 1);

    for (i = 0; i < count; i++) {
        item = &items[i];
        frame_create(item, wide, 0, 0, depth, 0);
        offset = MSG_SELECT_SLIDE_FROM + i * MSG_SELECT_SLIDE_STAGGER;
        item_place(item, (i % 2) == 0 ? x - offset : x + offset, pos);
        item->shown = 0;
        item->pressed = 0;
        pos += stride;
    }

    this->x = x;
    this->y = y;
    select_flags |= MSG_SELECT_LAID_OUT;
    state = MSG_SELECT_OPEN;
}

bool MsgSelect::is_finished()
{
    return (select_flags & MSG_SELECT_FINISHED);
}

int MsgSelect::cursor_get()
{
    return cursor;
}

void MsgSelect::set_depth(u8 z)
{
    this->depth = z;
}

int MsgSelect::item_x_get(int index)
{
    return items[index].x;
}

void MsgSelect::frame_create(MsgSelectItem *item, int wide, int x, int y, int z, u8 red)
{
    item->frame =
        sprite_create_screen(s_window_cells[wide], s_window_palettes[red], (s16)x, (s16)y, 0);
    item->frame->set_depth(z);
}

/* Moves an item's window sprite to (x, y). */
void MsgSelect::frame_set_pos(CellSprite *frame, int x, int y)
{
    frame->rect.x = x;
    frame->rect.y = y;
}

/* Centers the item's text on (x, y) and moves its window there. */
void MsgSelect::item_place(MsgSelectItem *item, int x, int y)
{
    int width = item->msg->text_width();

    item->msg->set_position((x - (width >> 1)) - 4, y - 8);
    frame_set_pos(item->frame, x, y);
    item->x = x;
    item->y = y;
}

/* Whether (x, y) is inside the item's window: within half its height less 4
 * pixels and half its width (a quarter of the cell's width for the narrow window). */
bool MsgSelect::item_hit_test(MsgSelectItem *item, int x, int y)
{
    CellSpriteXY half = {0, 0};
    bool hit = false;

    if (wide == 0) {
        half.x = item->frame->rect.w >> 2;
        half.y = (item->frame->rect.h - 8) >> 1;
    } else {
        half.x = item->frame->rect.w >> 1;
        half.y = (item->frame->rect.h - 8) >> 1;
    }

    if (labs(item->x - x) <= half.x && labs(item->y - y) <= half.y)
        hit = true;
    return hit;
}

/* Queues every item's window sprite for drawing. */
void MsgSelect::sprites_draw()
{
    int i;

    for (i = 0; i < count; i++) {
        MsgSelectItem *item = &items[i];
        CellSprite *frame = item->frame;

        if (frame != 0)
            BillboardDrawList::instance()->submit(frame);
    }
}

/* Runs the current state. */
void MsgSelect::state_dispatch()
{
    switch (state) {
    case MSG_SELECT_OPEN:
        open();
        break;
    case MSG_SELECT_TOUCH:
        touch_update();
        break;
    case MSG_SELECT_FINISH:
        finish();
        break;
    }
}

/* MSG_SELECT_OPEN: the items slide in toward x, each with a sound as it comes on screen; all there:
 * MSG_SELECT_TOUCH. */
void MsgSelect::open()
{
    MsgSelectItem *item;
    bool settled = true;
    int i = 0;

    while (i < count) {
        int delta;

        item = &items[i];
        delta = x - item->x;
        if (delta != 0) {
            if (delta > 0) {
                item_place(item, item->x + MSG_SELECT_SLIDE_SPEED, item->y);
                if (item->x > x)
                    item_place(item, x, item->y);
            } else {
                item_place(item, item->x - MSG_SELECT_SLIDE_SPEED, item->y);
                if (item->x < x)
                    item_place(item, x, item->y);
            }
            settled = false;
        }
        /* no farther than half a screen past the screen's edge */
        if (item->shown == 0 && item->x > -(GX_LCD_SIZE_X / 2) &&
            item->x < GX_LCD_SIZE_X + GX_LCD_SIZE_X / 2) {
            sound_play(SEQ_WINDOW_OPEN, SOUND_VOICE_SE);
            item->shown = 1;
        }
        item->msg->set_visible(1);
        i++;
    }
    if (settled)
        state = MSG_SELECT_TOUCH;
}

/* MSG_SELECT_TOUCH: a touch on an item presses it, an item the touch leaves is let go, and the
 * release on a pressed item chooses it (MSG_SELECT_FINISH). The touch point is moved 2 pixels up
 * for each item above the middle one and 2 down for each below it, though the items stand where
 * they are drawn. The reason is not known. */
void MsgSelect::touch_update()
{
    int half = count >> 1;
    MsgSelectItem *item;
    int i;
    int j;
    int k;

    if ((g_touch_flags & TOUCH_PRESSED) != 0) {
        for (i = 0; i < count; i++) {
            item = &items[i];
            if (item_hit_test(item, g_touch_x, g_touch_y - (half - i) * 2)) {
                cursor = i;
                sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
                item->pressed = 1;
                item_select(item, 1);
                break;
            }
        }
    }
    for (j = 0; j < count; j++) {
        item = &items[j];
        if (!item_hit_test(item, g_touch_x, g_touch_y - (half - j) * 2) && item->pressed != 0) {
            item_select(item, 0);
            item->pressed = 0;
        }
    }
    /* On the release frame g_touch_x / g_touch_y still hold the last touched point, so the loop
     * above keeps the item pressed and the release chooses it. */
    if ((g_touch_flags & TOUCH_RELEASED) != 0) {
        for (k = 0; k < count; k++) {
            item = &items[k];
            if (item->pressed != 0) {
                cursor = k;
                timer = 0;
                state = MSG_SELECT_FINISH;
            }
        }
    }
}

/* MSG_SELECT_FINISH: after MSG_SELECT_FINISH_FRAMES the menu is finished (MSG_SELECT_FINISHED). */
void MsgSelect::finish()
{
    if (timer > MSG_SELECT_FINISH_FRAMES)
        select_flags |= MSG_SELECT_FINISHED;
    else
        timer++;
}

/* Redraws an item pressed (red window and text) or not. */
void MsgSelect::item_select(MsgSelectItem *item, int selected)
{
    if (item != 0) {
        item->msg->release = 1;
        item->msg->set_visible(0);
        CellSprite::destroy(item->frame);
    }
    item->msg = MessageManager::instance()->create_text(item->text, 0, 0, MSG_MODE_INSTANT,
                                                        selected ? FONT_RED : FONT_BLUE, 1);
    item->msg->set_depth(depth);
    frame_create(item, wide, 0, 0, depth, selected);
    item_place(item, item->x, item->y);
}
