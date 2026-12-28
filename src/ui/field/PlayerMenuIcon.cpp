/* PlayerMenuIcon.cpp: the field menu's icon bar: the touch-region base MenuRegion, the tab
 * FieldMenuTab, the four row buttons FieldMenuRowButton and the bar PlayerMenuIcon that owns them
 * (ui/field/PlayerMenuIcon.hpp).
 *
 * The player (PlayerUser.cpp) calls the bar's members.
 */
#include "system/filesystem/File.hpp"
#include "ui/field/PlayerMenuIcon.hpp"

#include <nnsys/g2d/g2d_CellAnimation.h>
#include <nnsys/g2d/load/g2d_NAN_load.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>
#include <stdio.h>

#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/field/Game.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/cell_files.hpp"

// --------------------
// CONSTANTS
// --------------------

/* A fixed-point coordinate (fx32) rounded from a float pixel position. */
#define TO_FX(v) ((int)((v) > 0.0f ? (0.5f + 4096.0f * (v)) : (4096.0f * (v) - 0.5f)))

/* The touch point in fixed point, rounded through float. */
#define TOUCH_FX(v)                                                                                \
    ((v) != 0 ? (0.5f + (float)((v) << FX32_SHIFT)) : ((float)((v) << FX32_SHIFT) - 0.5f))

#define TOUCH_INSIDE()                                                                             \
    do {                                                                                           \
        fx32 y = (fx32)TOUCH_FX(g_touch_y);                                                        \
        fx32 x = (fx32)TOUCH_FX(g_touch_x);                                                        \
        return rect.left < x && x < rect.right && rect.top < y && y < rect.bottom;                 \
    } while (0)

/* Where the tab and the rows stand when in, in the right-handed layout (0 in the left-handed
 * one), how far they slide to leave the screen, and how fast (pixels, and pixels a frame). */
#define TAB_LEFT 216
#define TAB_SLIDE 39.0f
#define TAB_SLIDE_SPEED 8.0f
#define ROW_LEFT 152
#define ROW_SLIDE 104.0f
#define ROW_SLIDE_SPEED 25.0f

/* FieldMenuTab's frames (menu_icon00's animation sequences) by its pressed and active state, the
 * right-handed side's; the left-handed side's four follow them. */
enum FieldMenuTabFrame {
    TAB_FRAME_IDLE,
    TAB_FRAME_PRESSED,
    TAB_FRAME_ACTIVE,
    TAB_FRAME_ACTIVE_PRESSED,
    TAB_FRAMES_LEFT_HANDED,
};

/* menu_icon01's frames: the button and its pressed overlay, right- then left-handed. */
enum FieldMenuRowFrame {
    ROW_FRAME_BUTTON,
    ROW_FRAME_PRESSED,
    ROW_FRAME_BUTTON_LEFT_HANDED,
    ROW_FRAME_PRESSED_LEFT_HANDED,
};

// --------------------
// FUNCTIONS
// --------------------

/* Whether the player holds an item (the game state's held-item stack is not empty). */
static inline bool holding_item()
{
    return !GameState::instance()->held_item.is_empty();
}

/* Not pressed, the rectangle object cleared, the size given. */
MenuRegion::MenuRegion(int width, int height) : pressed(0)
{
    this->width = width;
    this->height = height;
}

void MenuRegion::set_rect(int left, int top)
{
    int bottom = top + height;
    int width = this->width;

    rect.left = left;
    rect.top = top;
    rect.right = left + width;
    rect.bottom = bottom;
}

void MenuRegion::set_left(int left)
{
    rect.left = left;
    rect.right = left + width;
}

/* The touch went down inside the rectangle this frame. */
bool MenuRegion::press_check()
{
    if (g_touch_flags & TOUCH_PRESSED) {
        TOUCH_INSIDE();
    }
    return false;
}

/* The touch is held inside. */
bool MenuRegion::hold_check()
{
    if (g_touch_flags & TOUCH_DOWN) {
        TOUCH_INSIDE();
    }
    return false;
}

/* The touch was released inside. */
bool MenuRegion::release_check()
{
    if (g_touch_flags & TOUCH_RELEASED) {
        TOUCH_INSIDE();
    }
    return false;
}

/* Place a cell, set its animation sequence and alpha and submit it. */
void MenuRegion::place_cell(Cell *cell, int x, int y, u16 sequence, u8 alpha)
{
    cell->x = x;
    cell->y = y;
    cell->alpha = alpha;
    NNS_G2dSetCellAnimationSequence(cell->cell_animation,
                                    NNS_G2dGetAnimSequenceByIdx(cell->anim_bank, sequence));
    cell->draw_flags_set(CELL_ONSCREEN_ONLY);
    WidgetList::instance()->add(cell);
}

/* Pressed is set (with SEQ_TOUCH) when the touch goes down inside and cleared on
 * release or when the held touch leaves. */
void MenuRegion::button_update()
{
    if (press_check()) {
        pressed = 1;
        play_sound(SEQ_TOUCH);
    } else if (release_check()) {
        pressed = 0;
    }
    if (pressed != 0) {
        if (!hold_check())
            pressed = 0;
    }
}

void MenuRegion::play_sound(int id)
{
    sound_play(id, SOUND_VOICE_SE);
}

/* The tab cell from the menu's pictures, then placed at the screen's left or right edge. */
FieldMenuTab::FieldMenuTab(const u8 *gfx) : MenuRegion(FX32_CONST(40), FX32_CONST(24))
{
    unsigned int right;
    int x;

    active = 0;
    state = MENU_REGION_IN;
    build_cell(gfx);
    right = GameState::instance()->is_right_handed() != 0;
    if (right == 1) {
        slide = 0;
        x = TAB_LEFT;
    } else {
        x = 0;
        slide = 0;
    }
    set_rect(TO_FX((float)x + slide), FX32_CONST(165));
}

FieldMenuTab::~FieldMenuTab()
{
    Cell::release(cell, 1);
}

/* The tab cell "menu_icon00.<suffix>" from the menu's pictures. */
void FieldMenuTab::build_cell(const u8 *gfx)
{
    static const char *suffixes[CELL_FILE_KIND_COUNT] = {
        /* CELL_FILE_TILES */ "NCBR",
        /* CELL_FILE_PALETTE */ "NCLR",
        /* CELL_FILE_CELLS */ "NCER",
        /* CELL_FILE_ANIMS */ "NANR",
    };
    char files[CELL_FILE_KIND_COUNT][0x20];
    NNSG2dBinaryFileHeader *tiles, *palette, *cells, *anims;
    int i;

    XbbTable handle(gfx);

    for (i = 0; i < ARRAY_COUNT(suffixes); i++)
        sprintf(files[i], "%s.%s", "menu_icon00", suffixes[i]);
    tiles = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_TILES]));
    palette = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_PALETTE]));
    cells = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_CELLS]));
    anims = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_ANIMS]));
    cell = cell_create_data_animated(tiles, palette, cells, anims, files[CELL_FILE_TILES],
                                     files[CELL_FILE_PALETTE], files[CELL_FILE_CELLS],
                                     files[CELL_FILE_ANIMS], 0, 0);
    cell->set_depth(4);
}

/* Draw the tab (its FieldMenuTabFrame by pressed and active and the side), then slide it a step
 * in or out. */
void FieldMenuTab::update()
{
    int flip;
    u16 base;
    u16 index;

    flip = GameState::instance()->is_right_handed() ? 1 : 0;
    base = (u16)((flip == 1) ? 0 : TAB_FRAMES_LEFT_HANDED);
    if (pressed != 0) {
        index = (u16)((active == 0) ? TAB_FRAME_PRESSED : TAB_FRAME_ACTIVE_PRESSED);
    } else {
        index = (u16)((active == 0) ? TAB_FRAME_IDLE : TAB_FRAME_ACTIVE);
    }
    index = (u16)(index + base);
    place_cell(cell, rect.left, rect.top, index, CELL_ALPHA_OPAQUE);

    if (delay == 0) {
        if (state == MENU_REGION_SLIDING_IN) {
            flip = GameState::instance()->is_right_handed() ? 1 : 0;
            if (flip == 1) {
                slide -= TAB_SLIDE_SPEED;
                if (slide <= 0.0f) {
                    slide = 0.0f;
                    state = MENU_REGION_IN;
                }
                set_left(TO_FX((float)TAB_LEFT + slide));
                return;
            } else {
                slide += TAB_SLIDE_SPEED;
                if (0.0f <= slide) {
                    slide = 0.0f;
                    state = MENU_REGION_IN;
                }
                set_left(TO_FX(slide));
                return;
            }
        }

        if (state == MENU_REGION_SLIDING_OUT) {
            flip = GameState::instance()->is_right_handed() ? 1 : 0;
            if (flip == 1) {
                slide += TAB_SLIDE_SPEED;
                if (TAB_SLIDE <= slide) {
                    slide = TAB_SLIDE;
                    state = MENU_REGION_OUT;
                }
                set_left(TO_FX((float)TAB_LEFT + slide));
                return;
            } else {
                slide -= TAB_SLIDE_SPEED;
                if (slide <= -TAB_SLIDE) {
                    slide = -TAB_SLIDE;
                    state = MENU_REGION_OUT;
                }
                set_left(TO_FX(slide));
                return;
            }
        }
    } else {
        delay--;
        return;
    }
}

/* Snap the tab out past the right or the left edge. */
void FieldMenuTab::set_side(int right)
{
    int x;

    if (right != 0) {
        slide = TAB_SLIDE;
        x = TO_FX((float)TAB_LEFT + slide);
        set_left(x);
    } else {
        slide = -TAB_SLIDE;
        x = TO_FX(slide);
        set_left(x);
    }
}

/* Start sliding in from out, after `delay` frames, with the window sound. */
void FieldMenuTab::slide_in(s8 delay)
{
    if (state != MENU_REGION_OUT)
        return;
    state = MENU_REGION_SLIDING_IN;
    this->delay = delay;
    play_sound(SEQ_WINDOW_OPEN);
}

/* Start sliding out from in, after `delay` frames. */
void FieldMenuTab::slide_out(s8 delay)
{
    if (state == MENU_REGION_IN) {
        state = MENU_REGION_SLIDING_OUT;
        this->delay = delay;
    }
}

/* No longer active; release the game state's menu lock. */
void FieldMenuTab::deactivate()
{
    active = 0;
    GameState::instance()->menu_lock = 0;
}

/* Row `index`'s cells, 40 px apart from y 7, out at the left or right edge. */
FieldMenuRowButton::FieldMenuRowButton(int index, const u8 *gfx)
    : MenuRegion(FX32_CONST(104), FX32_CONST(32))
{
    unsigned int right;
    float base;
    int x;
    int row_y;
    int y;

    this->index = index;
    state = MENU_REGION_OUT;
    build_cells(gfx);
    right = GameState::instance()->is_right_handed() != 0;
    if (right == 1) {
        slide = ROW_SLIDE;
        x = ROW_LEFT;
    } else {
        slide = -ROW_SLIDE;
        x = 0;
    }
    row_y = index * 40 + 7;
    if (row_y > 0)
        base = 0.5f + (float)(row_y << FX32_SHIFT);
    else
        base = (float)(row_y << FX32_SHIFT) - 0.5f;
    x = TO_FX((float)x + slide);
    y = (int)base;
    set_rect(x, y);
}

FieldMenuRowButton::~FieldMenuRowButton()
{
    unsigned int i;

    for (i = 0; i < ROW_CELL_COUNT; i++)
        Cell::release(cells[i], 1);
}

/* The four cells "menu_icon0<n>.<suffix>", n from file_numbers by FieldMenuRowCell. */
void FieldMenuRowButton::build_cells(const u8 *gfx)
{
    static const char *suffixes[CELL_FILE_KIND_COUNT] = {
        /* CELL_FILE_TILES */ "NCBR",
        /* CELL_FILE_PALETTE */ "NCLR",
        /* CELL_FILE_CELLS */ "NCER",
        /* CELL_FILE_ANIMS */ "NANR",
    };
    static const char file_numbers[] = {1, 1, 2, 3};
    char files[CELL_FILE_KIND_COUNT][0x20];
    Cell *child;
    NNSG2dBinaryFileHeader *tiles, *palette, *cells_data, *anims;
    int i;
    unsigned int j;

    XbbTable handle(gfx);

    for (j = 0; j < ROW_CELL_COUNT; j++) {
        for (i = 0; i < ARRAY_COUNT(suffixes); i++)
            sprintf(files[i], "menu_icon0%d.%s", file_numbers[j], suffixes[i]);
        tiles = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_TILES]));
        palette =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_PALETTE]));
        cells_data =
            static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_CELLS]));
        anims = static_cast<NNSG2dBinaryFileHeader *>(handle.data_by_name(files[CELL_FILE_ANIMS]));
        child = cell_create_data_animated(tiles, palette, cells_data, anims, files[CELL_FILE_TILES],
                                          files[CELL_FILE_PALETTE], files[CELL_FILE_CELLS],
                                          files[CELL_FILE_ANIMS], 0, 0);
        cells[j] = child;
        child->set_depth(j + 4);
    }
}

/* Draw the row's cells, then slide it a step in or out. */
void FieldMenuRowButton::update()
{
    /* The label cell's x in the right-hand layout, per language and row. */
    static const int label_x[LANGUAGE_COUNT][PLAYER_MENU_ROW_COUNT] = {
        /* LANGUAGE_ENGLISH */ {FX32_CONST(67), FX32_CONST(45), FX32_CONST(59), FX32_CONST(41)},
        /* LANGUAGE_FRENCH */ {FX32_CONST(56), FX32_CONST(74), FX32_CONST(66), FX32_CONST(41)},
        /* LANGUAGE_GERMAN */ {FX32_CONST(50), FX32_CONST(44), FX32_CONST(52), FX32_CONST(41)},
        /* LANGUAGE_ITALIAN */ {FX32_CONST(64), FX32_CONST(65), FX32_CONST(55), FX32_CONST(29)},
        /* LANGUAGE_SPANISH */ {FX32_CONST(65), FX32_CONST(55), FX32_CONST(58), FX32_CONST(35)},
    };
    int flip;
    u16 seq;
    int x;
    int row_offset;

    flip = GameState::instance()->is_right_handed() ? 1 : 0;
    seq = (u16)((flip == 1) ? ROW_FRAME_BUTTON : ROW_FRAME_BUTTON_LEFT_HANDED);
    place_cell(cells[ROW_CELL_BUTTON], rect.left, rect.top, seq, CELL_ALPHA_OPAQUE);

    if (pressed != 0) {
        flip = GameState::instance()->is_right_handed() ? 1 : 0;
        seq = (u16)((flip == 1) ? ROW_FRAME_PRESSED : ROW_FRAME_PRESSED_LEFT_HANDED);
        place_cell(cells[ROW_CELL_PRESSED], rect.left, rect.top, seq, CELL_ALPHA_OPAQUE);
    }

    if ((GameState::instance()->is_right_handed() ? 1 : 0) == 1) {
        row_offset = label_x[LANGUAGE_ENGLISH][index];
        x = row_offset + rect.left;
    } else {
        x = rect.left + FX32_CONST(8);
    }
    seq = (u16)index;
    if (index == PLAYER_MENU_ROW_SIDE) {
        if ((GameState::instance()->is_right_handed() ? 1 : 0) != 1)
            seq = (u16)(seq + 1);
    }
    place_cell(cells[ROW_CELL_LABEL], x, rect.top + FX32_CONST(8), seq, CELL_ALPHA_OPAQUE);

    if (index <= PLAYER_MENU_ROW_ASSETS) {
        flip = GameState::instance()->is_right_handed() ? 1 : 0;
        if (flip == 1)
            x = rect.left + FX32_CONST(7);
        else
            x = rect.left + FX32_CONST(72);
        place_cell(cells[ROW_CELL_ICON], x, rect.top, (u16)index, CELL_ALPHA_OPAQUE);
    }

    if (delay == 0) {
        if (state == MENU_REGION_SLIDING_IN) {
            flip = GameState::instance()->is_right_handed() ? 1 : 0;
            if (flip == 1) {
                slide -= ROW_SLIDE_SPEED;
                if (slide <= 0.0f) {
                    slide = 0.0f;
                    state = MENU_REGION_IN;
                }
                set_left(TO_FX((float)ROW_LEFT + slide));
                return;
            }
            slide += ROW_SLIDE_SPEED;
            if (0.0f <= slide) {
                slide = 0.0f;
                state = MENU_REGION_IN;
            }
            set_left(TO_FX(slide));
            return;
        }

        if (state != MENU_REGION_SLIDING_OUT)
            return;

        flip = GameState::instance()->is_right_handed() ? 1 : 0;
        if (flip == 1) {
            slide += ROW_SLIDE_SPEED;
            if (ROW_SLIDE <= slide) {
                /* source-ok: the clamp keeps the current value instead of ROW_SLIDE, so the row
                 * stops at 125 px. That is off the screen too, and the slide back in still takes
                 * five frames. */
                slide = slide;
                state = MENU_REGION_OUT;
            }
            set_left(TO_FX((float)ROW_LEFT + slide));
            return;
        }
        slide -= ROW_SLIDE_SPEED;
        if (slide <= -ROW_SLIDE) {
            slide = -ROW_SLIDE;
            state = MENU_REGION_OUT;
        }
        set_left(TO_FX(slide));
    } else {
        delay--;
        return;
    }
}

/* Snap the row out past the right or the left edge. */
void FieldMenuRowButton::set_side(int right)
{
    int x;

    if (right != 0) {
        slide = ROW_SLIDE;
        x = TO_FX((float)ROW_LEFT + slide);
        set_left(x);
    } else {
        slide = -ROW_SLIDE;
        x = TO_FX(slide);
        set_left(x);
    }
}

void FieldMenuRowButton::slide_in(s8 delay)
{
    if (state == MENU_REGION_OUT) {
        state = MENU_REGION_SLIDING_IN;
        this->delay = delay;
    }
}

void FieldMenuRowButton::slide_out(s8 delay)
{
    if (state == MENU_REGION_IN) {
        state = MENU_REGION_SLIDING_OUT;
        this->delay = delay;
    }
}

/* Out at once, at the side the UI orientation gives. */
void FieldMenuRowButton::snap_out()
{
    int x;

    state = MENU_REGION_OUT;
    if ((GameState::instance()->is_right_handed() ? 1 : 0) == 1) {
        slide = ROW_SLIDE;
        x = TO_FX((float)ROW_LEFT + slide);
        set_left(x);
    } else {
        slide = -ROW_SLIDE;
        x = TO_FX(slide);
        set_left(x);
    }
}

/* The menu's pictures, the tab and the four rows. */
PlayerMenuIcon::PlayerMenuIcon(FieldScene *scene, PlayerUser *player)
{
    unsigned int i;

    state = PLAYER_MENU_IDLE;
    this->scene = scene;
    this->player = player;
    busy = 0;
    load_gfx();
    tab = new ("PlayerMenuIcon.cpp(554)") FieldMenuTab(gfx);
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++)
        rows[i] = new ("PlayerMenuIcon.cpp(557)") FieldMenuRowButton((s8)i, gfx);
}

/* Delete the tab and rows, free the pictures, and release the menu lock through the deleted tab. */
PlayerMenuIcon::~PlayerMenuIcon()
{
    unsigned int i;

    delete tab;
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++)
        delete rows[i];
    release_gfx();
    /* BUG: the tab is deleted before it is deactivated, so deactivate writes its active flag
     * into freed heap: harmless while only frees run in between, but an allocation added before
     * it gets that block corrupted. */
    tab->deactivate();
}

/* Read the menu's .bin of pictures whole into the heap. */
void PlayerMenuIcon::load_gfx()
{
    /* The .bin per language. */
    static const char *const paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/menu_icon/menu_icon_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/pics/menu_icon/menu_icon_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/pics/menu_icon/menu_icon_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/pics/menu_icon/menu_icon_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/pics/menu_icon/menu_icon_Spa.bin",
    };
    File file;

    file.open(paths[LANGUAGE_ENGLISH]);
    gfx = new ("PlayerMenuIcon.cpp(598)") u8[file.length()];
    file.read(file.length(), gfx);
    file.close();
}

void PlayerMenuIcon::release_gfx()
{
    delete[] gfx;
}

/* Track the button presses, then the menu's open state and the side-change animation. */
void PlayerMenuIcon::update()
{
    static const s8 open_delays[PLAYER_MENU_ROW_COUNT] = {
        /* PLAYER_MENU_ROW_DIARY */ 0,
        /* PLAYER_MENU_ROW_RUCKSACK */ 2,
        /* PLAYER_MENU_ROW_ASSETS */ 4,
        /* PLAYER_MENU_ROW_SIDE */ 6,
    };
    static const s8 close_delays[PLAYER_MENU_ROW_COUNT] = {
        /* PLAYER_MENU_ROW_DIARY */ 6,
        /* PLAYER_MENU_ROW_RUCKSACK */ 4,
        /* PLAYER_MENU_ROW_ASSETS */ 2,
        /* PLAYER_MENU_ROW_SIDE */ 0,
    };
    static const s8 flip_close_delays[PLAYER_MENU_ROW_COUNT] = {
        /* PLAYER_MENU_ROW_DIARY */ 8,
        /* PLAYER_MENU_ROW_RUCKSACK */ 6,
        /* PLAYER_MENU_ROW_ASSETS */ 4,
        /* PLAYER_MENU_ROW_SIDE */ 2,
    };
    static const s8 flip_open_delays[PLAYER_MENU_ROW_COUNT] = {
        /* PLAYER_MENU_ROW_DIARY */ 8,
        /* PLAYER_MENU_ROW_RUCKSACK */ 6,
        /* PLAYER_MENU_ROW_ASSETS */ 4,
        /* PLAYER_MENU_ROW_SIDE */ 2,
    };
    bool tab_pressed;
    unsigned int i;

    tab_pressed = tab->pressed == 1;
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++)
        row_pressed[i] = rows[i]->pressed == 1;
    if (!rows[0]->sliding() && !rows[PLAYER_MENU_ROW_COUNT - 1]->sliding()) {
        tab->button_update();
        for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++) {
            if (busy == 0)
                rows[i]->button_update();
        }
    }

    switch (state) {
    case PLAYER_MENU_IDLE: {
        if (rows[0]->sliding() || rows[PLAYER_MENU_ROW_COUNT - 1]->sliding())
            return;
        if (!tab_pressed)
            return;
        if (!tab->release_check())
            return;
        if (tab->active == 0) {
            for (int j = 0; j < PLAYER_MENU_ROW_COUNT; j++) {
                tab->active = 1;
                rows[j]->slide_in(open_delays[j]);
            }
            GameState::instance()->menu_lock = 1;
        } else {
            for (int j = 0; j < PLAYER_MENU_ROW_COUNT; j++) {
                tab->active = 0;
                rows[j]->slide_out(close_delays[j]);
            }
            GameState::instance()->menu_lock = 0;
        }
        play_sound(SEQ_DECIDE);
        return;
    }
    case PLAYER_MENU_FLIP_OUT: {
        int j;

        tab->slide_out(0);
        for (j = 0; j < PLAYER_MENU_ROW_COUNT; j++)
            rows[j]->slide_out(flip_close_delays[j]);
        state = PLAYER_MENU_FLIP_IN;
        return;
    }
    case PLAYER_MENU_FLIP_IN: {
        s8 flip;
        int left;
        bool right;
        int j;

        if (rows[0]->sliding() || rows[PLAYER_MENU_ROW_COUNT - 1]->sliding())
            return;
        flip = (GameState::instance()->is_right_handed() ? 1 : 0) ^ 1;
        GameState::instance()->right_handed_set(flip != 0);
        left = flip == 0;
        right = left == 0;
        tab->set_side(right);
        tab->slide_in(0);
        for (j = 0; j < PLAYER_MENU_ROW_COUNT; j++) {
            rows[j]->set_side(right);
            rows[j]->slide_in(flip_open_delays[j]);
        }
        state = PLAYER_MENU_FLIP_SETTLE;
        return;
    }
    case PLAYER_MENU_FLIP_SETTLE:
        if (!rows[0]->sliding() && !rows[PLAYER_MENU_ROW_COUNT - 1]->sliding()) {
            busy = 0;
            state = PLAYER_MENU_IDLE;
        }
        return;
    }
}

void PlayerMenuIcon::animate()
{
    unsigned int i;

    tab->update();
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++)
        rows[i]->update();
}

/* The row released this frame (-1 for none, or while busy or sliding). The diary row only buzzes
 * (SEQ_WARNING) while the scene is in a scripted mode, and starts
 * MSG_FIELD_NO_DIARY_WHILE_CARRYING while an item is held. */
int PlayerMenuIcon::touched_row()
{
    int result;
    int i;

    if (busy != 0 || rows[0]->sliding() || rows[PLAYER_MENU_ROW_COUNT - 1]->sliding())
        return -1;
    result = -1;
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++) {
        if (row_pressed[i] != 0 && rows[i]->release_check()) {
            if (i == PLAYER_MENU_ROW_DIARY && scene->field_mode != FIELD_MODE_NONE) {
                play_sound(SEQ_WARNING);
            } else if (i == PLAYER_MENU_ROW_DIARY && holding_item()) {
                player->message_queue(MSG_FIELD_NO_DIARY_WHILE_CARRYING);
            } else {
                busy = 1;
                play_sound(SEQ_DECIDE);
                result = i;
            }
        }
    }
    return result;
}

/* Close at once: not busy, the lock released, the rows out; the accessories' effects are worked out
 * again. */
void PlayerMenuIcon::close()
{
    unsigned int i;

    busy = 0;
    tab->deactivate();
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++)
        rows[i]->snap_out();
    player->accessory_effects_recompute();
}

void PlayerMenuIcon::play_sound(int id)
{
    sound_play(id, SOUND_VOICE_SE);
}

/* The bar holds the touch: the tab is open or pressed, or a row slides. */
bool PlayerMenuIcon::is_active()
{
    unsigned int i;

    if (tab->active == 1)
        return true;
    if (tab->active == 0 && tab->pressed == 1)
        return true;
    for (i = 0; i < PLAYER_MENU_ROW_COUNT; i++) {
        if (rows[i]->sliding())
            return true;
    }
    return false;
}
