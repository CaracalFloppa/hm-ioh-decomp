/* text_window.cpp: the talk box's window, class TextWindow: its frame, its tail and the skip
 * arrow. */
#include "system/text/text_window.hpp"

#include "common/heap.h"
#include "common/types.h"

#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

// --------------------
// CONSTANTS
// --------------------

/* s_parts' rows. */
enum TextWindowPartRow {
    TEXT_WINDOW_PART_FRAME,
    TEXT_WINDOW_PART_SKIP,
    TEXT_WINDOW_PART_TAIL, /* on the left; the next row is the tail on the right */
};

// --------------------
// DATA
// --------------------

static const TextWindowPart s_parts[] = {
    /* TEXT_WINDOW_PART_FRAME */
    {"rom/mes/messe_window01.NCBR", "rom/mes/window.NCLR", "", "", 0, 0, 1},
    /* TEXT_WINDOW_PART_SKIP */
    {"rom/mes/messe_window_skip.NCBR", "rom/mes/messe_window_skip.NCLR",
     "rom/mes/messe_window_skip.NCER", "rom/mes/messe_window_skip.NANR", 0x72, 0x1D, 3},
    /* TEXT_WINDOW_PART_TAIL */
    {"rom/mes/messe_window00.NCBR", "rom/mes/window.NCLR", "", "", -0x10, 0x20, 2},
    {"rom/mes/messe_window00.NCBR", "rom/mes/window.NCLR", "", "", 0x10, 0x20, 2},
};

// --------------------
// FUNCTIONS
// --------------------

TextWindow::TextWindow(int x, int y) : frame(0), tail(0), skip(0), tail_side(-1), draw_flags(0)
{
    const TextWindowPart *parts = s_parts;

    frame = sprite_create_screen(
        parts[TEXT_WINDOW_PART_FRAME].tiles, parts[TEXT_WINDOW_PART_FRAME].palette,
        (s16)(parts[TEXT_WINDOW_PART_FRAME].x + x), (s16)(parts[TEXT_WINDOW_PART_FRAME].y + y), 0);
    frame->set_depth(parts[TEXT_WINDOW_PART_FRAME].z);
    tail = sprite_create_screen(
        parts[TEXT_WINDOW_PART_TAIL].tiles, parts[TEXT_WINDOW_PART_TAIL].palette,
        (s16)(parts[TEXT_WINDOW_PART_TAIL].x + x), (s16)(parts[TEXT_WINDOW_PART_TAIL].y + y), 0);
    tail->set_depth(parts[TEXT_WINDOW_PART_TAIL].z);
    skip = cell_create_files(
        parts[TEXT_WINDOW_PART_SKIP].tiles, parts[TEXT_WINDOW_PART_SKIP].palette,
        parts[TEXT_WINDOW_PART_SKIP].cells, parts[TEXT_WINDOW_PART_SKIP].anims,
        (s16)(parts[TEXT_WINDOW_PART_SKIP].x + x), (s16)(parts[TEXT_WINDOW_PART_SKIP].y + y));
    skip->set_depth(parts[TEXT_WINDOW_PART_SKIP].z);
    this->x = x;
    this->y = y;
    draw_flags |= TEXT_WINDOW_READY;
}

TextWindow::~TextWindow()
{
    release();
}

void TextWindow::release()
{
    if (draw_flags == 0)
        return;
    CellSprite::destroy(frame);
    CellSprite::destroy(tail);
    Cell::release(skip, 0);
    draw_flags = 0;
}

void TextWindow::draw()
{
    if ((draw_flags & TEXT_WINDOW_SHOW_FRAME) != 0)
        BillboardDrawList::instance()->submit(frame);
    if ((draw_flags & TEXT_WINDOW_SHOW_TAIL) != 0 && tail_side != -1)
        BillboardDrawList::instance()->submit(tail);
    if ((draw_flags & TEXT_WINDOW_SHOW_SKIP) != 0)
        WidgetList::instance()->add(skip);
}

void TextWindow::frame_visible(bool on)
{
    if (on)
        draw_flags |= TEXT_WINDOW_SHOW_FRAME;
    else
        draw_flags &= ~TEXT_WINDOW_SHOW_FRAME;
}

void TextWindow::tail_visible(bool on)
{
    if (on)
        draw_flags |= TEXT_WINDOW_SHOW_TAIL;
    else
        draw_flags &= ~TEXT_WINDOW_SHOW_TAIL;
}

void TextWindow::skip_arrow_visible_set(int on)
{
    if (on)
        draw_flags |= TEXT_WINDOW_SHOW_SKIP;
    else
        draw_flags &= ~TEXT_WINDOW_SHOW_SKIP;
}

void TextWindow::frame_depth_set(int z)
{
    frame->set_depth(z);
}

void TextWindow::tail_depth_set(int z)
{
    tail->set_depth(z);
}

void TextWindow::skip_depth_set(int z)
{
    skip->set_depth(z);
}

/* Each part's depth is its own plus `z`. */
void TextWindow::set_depth(int z)
{
    frame_depth_set((u8)(s_parts[TEXT_WINDOW_PART_FRAME].z + z));
    tail_depth_set((u8)(s_parts[TEXT_WINDOW_PART_TAIL].z + z));
    skip_depth_set((u8)(s_parts[TEXT_WINDOW_PART_SKIP].z + z));
}

void TextWindow::tail_side_set(int side)
{
    tail->rect.x = s_parts[side + TEXT_WINDOW_PART_TAIL].x + x;
    tail->rect.y = y + s_parts[side + TEXT_WINDOW_PART_TAIL].y;
    if (side == 0)
        tail->draw_flags_clear(CELL_SPRITE_FLIP_S);
    else
        tail->draw_flags_set(CELL_SPRITE_FLIP_S);
    this->tail_side = side;
}
