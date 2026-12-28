/* Staffroll.cpp: the credits screen: the scrolling rows of staff names over the title logo on the
 * sub screen.
 *
 * The class is in ui/title/Staffroll.hpp.
 */
#include "ui/title/Staffroll.hpp"

#include <string.h>
#include <nitro/gx/gx.h>
#include <nitro/gx/gx_bgcnt.h>
#include <nitro/gx/gx_load.h>
#include <nitro/gx/g2.h>
#include <nitro/mi/memory.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/object_manager.hpp"

#include "system/filesystem/File.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/text/Font.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/Msg.hpp"

// --------------------
// CONSTANTS
// --------------------

#define STAFFROLL_LINE_SIZE 64 /* row_spawn's copy of a credits line */
/* The frames a closing line holds at its place before it scrolls on. */
#define STAFFROLL_CLOSING_HOLD 200
/* The updates between two lines, besides the one that spawns a line. */
#define STAFFROLL_SPAWN_WAIT 16
/* Where the closing lines stop: the first one's y, and each next one's below it. */
#define STAFFROLL_CLOSING_TOP 32
#define STAFFROLL_CLOSING_PITCH 17
/* A glyph line (Font: 16 high): a row is dropped once wholly above the screen. */
#define STAFFROLL_LINE_HEIGHT 16
/* The first BG palettes, which the logo's screen (title_up_rogo.knsc) uses; a few of its tiles use
 * palette 5. Color 0 is green in the palette file, and the constructor makes it black in these. */
#define STAFFROLL_LOGO_PALETTES 4

// --------------------
// DATA
// --------------------

/* The console .bin of each language (only the first is read). */
static const char *const staffroll_gfx_paths[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/console/Title_Eng.bin",
    /* LANGUAGE_FRENCH */ "rom/console/Title_Fre.bin",
    /* LANGUAGE_GERMAN */ "rom/console/Title_Ger.bin",
    /* LANGUAGE_ITALIAN */ "rom/console/Title_Ita.bin",
    /* LANGUAGE_SPANISH */ "rom/console/Title_Spa.bin",
};

// --------------------
// FUNCTIONS
// --------------------

/* Clear the rows, load the title logo onto the sub screen's BG0 and show BG0
 * and BG1 there. */
Staffroll::Staffroll()
{
    static const u16 bg_palette_entry0_color = 0;
    u8 *gfx;
    XbbTable *gfx_table;
    int i;
    u16 *palette;

    spawn_countdown = 0;
    next_line = 0;
    progress_flags = 0;
    closing_line_index = 0;
    MI_CpuFill8(rows, 0, sizeof(rows));
    File file;
    gfx = (u8 *)file.load_all(staffroll_gfx_paths[LANGUAGE_ENGLISH]);
    gfx_table = new ("Staffroll.cpp(78)") XbbTable(gfx);
    gx_planes_enable_and_bg_scroll_reset(0);
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG0Priority(1);
    GXS_LoadBG0Char(gfx_table->data_by_name("title_up_rogo.kncg"), 0,
                    gfx_table->size_by_name("title_up_rogo.kncg"));
    GXS_LoadBG0Scr(gfx_table->data_by_name("title_up_rogo.knsc"), 0,
                   gfx_table->size_by_name("title_up_rogo.knsc"));
    GXS_LoadBGPltt(gfx_table->data_by_name("title_up_rogo.kncl"), 0,
                   gfx_table->size_by_name("title_up_rogo.kncl"));
    palette = (u16 *)HW_DB_BG_PLTT;
    for (i = 0; i < STAFFROLL_LOGO_PALETTES; i++, palette += sizeof(GXBGPltt16) / sizeof(*palette))
        MIi_CpuCopy16(&bg_palette_entry0_color, palette, 2);
    delete gfx_table;
    delete gfx;
}

/* Drop the rows and reset the sub screen's blending, planes, windows and
 * BG0/BG1 offsets; delete returns the node to its pool. */
Staffroll::~Staffroll()
{
    rows_release_all();
    G2S_BlendNone();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
}

/* Drop all the rows. */
void Staffroll::rows_release_all()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++)
        row_drop(i);
}

/* Spawn a row every STAFFROLL_SPAWN_WAIT + 1 updates until the text has ended, and move the
 * rows. */
bool Staffroll::update()
{
    if (progress_flags & STAFFROLL_DONE)
        return true;
    if (!(progress_flags & STAFFROLL_TEXT_ENDED)) {
        if (spawn_countdown > 0)
            spawn_countdown--;
        else {
            row_spawn();
            spawn_countdown = STAFFROLL_SPAWN_WAIT;
        }
    }
    rows_animate();
    finish_if_empty();
    return true;
}

void Staffroll::render()
{
}

/* Whether the credits have finished. */
bool Staffroll::is_done()
{
    return (progress_flags & STAFFROLL_DONE);
}

/* A block of POOL_STAFFROLL. */
void *Staffroll::operator new(size_t size)
{
    return ObjectNode::operator new(size, g_object_manager.pool[POOL_STAFFROLL]);
}

/* Format the next line of MSG_BANK_STAFF_ROLL, stop spawning at the text's end marker, skip
 * blank lines, and otherwise put the line's text on a free row (each line of the closing gets its
 * own height to stop at). */
void Staffroll::row_spawn()
{
    char line[STAFFROLL_LINE_SIZE] = {0};
    /* With every row in use, row_free_index returns 0 and the line overwrites row 0 without
     * releasing its text. The shipped credits never fill the rows. */
    int index = row_free_index();

    MessageManager::instance()->copy_text(MSG_BANK_STAFF_ROLL, next_line, line, sizeof(line));
    if (strcmp(line, ":End") == 0) {
        if (progress_flags & STAFFROLL_CLOSING) {
            progress_flags |= STAFFROLL_TEXT_ENDED;
            return;
        }
        next_line = STAFFROLL_CLOSING_FIRST_LINE;
        closing_line_index = 0;
        progress_flags |= STAFFROLL_CLOSING;
        return;
    }
    if (strcmp(line, "-") != 0) {
        rows[index].text = MessageManager::instance()->create_text(line, 0, 212, MSG_MODE_INSTANT,
                                                                   FONT_BLACKBACK_WHITE, 1);
        rows[index].present = true;
        if (!(progress_flags & STAFFROLL_CLOSING)) {
            rows[index].stops = 0;
        } else {
            rows[index].stops = 1;
            rows[index].target_y =
                closing_line_index * STAFFROLL_CLOSING_PITCH + STAFFROLL_CLOSING_TOP;
            rows[index].hold_frames = STAFFROLL_CLOSING_HOLD;
            closing_line_index++;
        }
    }
    next_line++;
}

/* Scroll every row up by one until it reaches its line, hold it there for its
 * wait, and drop it once it leaves the top. */
void Staffroll::rows_animate()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++) {
        if (!rows[i].present)
            continue;
        if (rows[i].stops != 0 && rows[i].text->anchor_y_get() <= rows[i].target_y) {
            if (rows[i].hold_frames <= 0) {
                rows[i].stops = 0;
            } else {
                rows[i].hold_frames--;
            }
        } else {
            rows[i].text->move_relative(0, -1);
        }
        if (rows[i].text->anchor_y_get() <= -STAFFROLL_LINE_HEIGHT)
            row_drop(i);
    }
}

/* The last free row, or 0 when every row is in use. */
int Staffroll::row_free_index()
{
    int index = 0;
    int i;

    for (i = 0; i < ARRAY_COUNT(rows); i++)
        if (!rows[i].present)
            index = i;
    return index;
}

/* Release a row's text (its object node's release byte) and free the row. */
void Staffroll::row_drop(int index)
{
    if (!rows[index].present)
        return;
    rows[index].text->release = 1;
    rows[index].text = 0;
    rows[index].stops = 0;
    rows[index].present = false;
}

/* Once the text has closed, finish when every row is empty. */
void Staffroll::finish_if_empty()
{
    bool empty = true;
    int i;

    if (!(progress_flags & STAFFROLL_TEXT_ENDED))
        return;
    for (i = 0; i < ARRAY_COUNT(rows); i++) {
        if (rows[i].present) {
            empty = false;
            break;
        }
    }
    if (empty)
        progress_flags |= STAFFROLL_DONE;
}
