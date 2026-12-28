/* ShisanInhabitantLabel.cpp: one row of the inhabitants page (assets book): the inhabitant's
 * name, portrait icon and its frame, heart icon and "new" icon, and the touch widget that selects
 * it.
 *
 * The class is in ui/assets_book/ShisanInhabitantLabel.hpp, its base in ui/menu_widget.hpp. */
#include "ui/assets_book/ShisanInhabitantLabel.hpp"

#include <nitro/mi/memory.h>
#include <string.h>
#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/npc_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_helpers.hpp"
#include "game/npcs/npc_model.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/touch_manager_row.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanBasePart.hpp"
#include "ui/assets_book/ShisanInhabitant.hpp"
#include "ui/assets_book/ShisanInhabitantList.hpp"
#include "ui/assets_book/SubInhabitant.hpp"

// --------------------
// DATA
// --------------------

/* The row frames' and the hearts' palette. */
static const char *s_palette = "inhabitant_00.NCLR";

// --------------------
// FUNCTIONS
// --------------------

ShisanInhabitantLabel::ShisanInhabitantLabel()
{
    int i;

    visible = 1;
    cursor = 0;
    timer = 0;
    for (i = 0; i < ARRAY_COUNT(icon_buffers); i++) {
        icon_buffers[i] = 0;
    }
    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        sprites[i] = 0;
    }
    name_text = 0;
    new_icon = 0;
    state_frame = 0;
    inhabitant = NPC_NONE;
}

ShisanInhabitantLabel::~ShisanInhabitantLabel()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(sprites); i++) {
        if (sprites[i] != 0) {
            CellSprite::destroy(sprites[i]);
        }
    }
    for (i = 0; i < ARRAY_COUNT(icon_buffers); i++) {
        if (icon_buffers[i] != 0) {
            delete[] icon_buffers[i];
        }
    }
    if (name_text != 0) {
        name_text->deactivate();
    }
    if (new_icon != 0) {
        Cell::release(new_icon, 1);
    }
    touch_row->deactivate();
}

/* On a press while the row is still, click and make it the list's selected row. */
void ShisanInhabitantLabel::press()
{
    if (timer != 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    if (cursor != 0) {
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    list->select_row(this);
}

/* Draw the cursor and the "new" icon and, while a slide runs, move the row's frame,
 * sprites, icon, text and cursor one step; the last step tells the list and moves the
 * touch row. */
bool ShisanInhabitantLabel::update()
{
    if (cursor != 0) {
        cursor->draw();
    }
    if (new_icon != 0) {
        WidgetList::instance()->add(new_icon);
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    state_frame->rect.y += velocity;
    if (sprites[INHABITANT_SPRITE_ICON] != 0) {
        sprites[INHABITANT_SPRITE_ICON]->rect.y += velocity;
        sprites[INHABITANT_SPRITE_ICON_FRAME]->rect.y += velocity;
    }
    if (sprites[INHABITANT_SPRITE_HEARTS] != 0) {
        sprites[INHABITANT_SPRITE_HEARTS]->rect.y += velocity;
    }
    if (new_icon != 0) {
        new_icon->y = ((new_icon->y >> FX32_SHIFT) + velocity) << FX32_SHIFT;
    }
    if (name_text != 0) {
        name_text->y_move(velocity);
    }
    if (cursor != 0) {
        cursor->y_set(top_y);
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
        set_y((s16)(top_y + 3));
    }
    return true;
}

/* When visible, submit the portrait icon, its frame, the heart icon and the
 * state frame to the billboard draw list. */
void ShisanInhabitantLabel::render()
{
    BillboardDrawList *draw_list;

    if (visible == 0) {
        return;
    }
    draw_list = BillboardDrawList::instance();
    if (sprites[INHABITANT_SPRITE_ICON] != 0) {
        draw_list->submit(sprites[INHABITANT_SPRITE_ICON]);
        draw_list->submit(sprites[INHABITANT_SPRITE_ICON_FRAME]);
    }
    if (sprites[INHABITANT_SPRITE_HEARTS] != 0) {
        draw_list->submit(sprites[INHABITANT_SPRITE_HEARTS]);
    }
    draw_list->submit(state_frame);
}

/* The list's ring of rows. */
ShisanInhabitantLabel *ShisanInhabitantLabel::array_create(ShisanInhabitantList *list)
{
    unsigned char i;
    ShisanInhabitantLabel *rows =
        new ("ShisanInhabitantLabel.cpp(270)") ShisanInhabitantLabel[INHABITANT_LIST_ROWS];

    for (i = 0; i < INHABITANT_LIST_ROWS; i++) {
        rows[i].init(list, i);
    }
    return rows;
}

/* Row `slot` of `list`: the three state frames (not come, present, away) and
 * the icon frame, and the touch row. */
void ShisanInhabitantLabel::init(ShisanInhabitantList *list, u8 slot)
{
    static const char *frame_tiles[INHABITANT_STATE_FRAMES] = {
        "inhabitant_frame00.NCBR", "inhabitant_frame01.NCBR", "inhabitant_frame02.NCBR"};
    XbbTable *gfx_table;
    int i;

    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->page_get()->gfx_table_get();
    static const char *frame_palettes[INHABITANT_STATE_FRAMES] = {
        "inhabitant_frame00.NCLR", s_palette, "inhabitant_frame02.NCLR"};
    static const char *icon_frame_tiles = "inhabitant_frame03.NCBR";
    for (i = INHABITANT_SPRITE_FRAME_NOT_COME; i < ARRAY_COUNT(sprites); i++) {
        const char *palette = frame_palettes[i - INHABITANT_SPRITE_FRAME_NOT_COME];
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name(frame_tiles[i - INHABITANT_SPRITE_FRAME_NOT_COME]));
        sprites[i] = sprite_create_screen_named(
            tiles, gfx_table->data_by_name(palette), 128, (s16)(top_y + 16),
            frame_tiles[i - INHABITANT_SPRITE_FRAME_NOT_COME], palette, 0, 0);
        sprites[i]->set_depth(2);
    }
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(icon_frame_tiles));
        sprites[INHABITANT_SPRITE_ICON_FRAME] = sprite_create_screen_named(
            tiles, gfx_table->data_by_name(palette), 32, 0, icon_frame_tiles, palette, 0, 0);
        sprites[INHABITANT_SPRITE_ICON_FRAME]->set_depth(3);
    }
    touch_row = this->list->touch_get()->row_add(this, 23, (s16)(top_y + 3), 198, 26,
                                                 SHISAN_TOUCH_KEY_LABEL);
}

/* Show inhabitant `npc` (NPC_OTHER_PROTAGONIST / NPC_CHILD, inhabitant_resolve): drop the old
 * row contents, then pick the state frame for the InhabitantState and, once the inhabitant has
 * come, build the name, portrait icon, heart icon and "new" icon. */
void ShisanInhabitantLabel::set_inhabitant(int npc)
{
    int i;
    int state;
    short frame_y;
    CellSprite *sprite;

    inhabitant = (unsigned char)inhabitant_resolve(npc);
    if (name_text != 0) {
        name_text->deactivate();
        name_text = 0;
    }
    if (sprites[INHABITANT_SPRITE_HEARTS] != 0) {
        CellSprite::destroy(sprites[INHABITANT_SPRITE_HEARTS]);
        sprites[INHABITANT_SPRITE_HEARTS] = 0;
    }
    if (new_icon != 0) {
        Cell::release(new_icon, 1);
        new_icon = 0;
    }
    if (sprites[INHABITANT_SPRITE_ICON] != 0) {
        CellSprite::destroy(sprites[INHABITANT_SPRITE_ICON]);
        sprites[INHABITANT_SPRITE_ICON] = 0;
        for (i = 0; i < ARRAY_COUNT(icon_buffers); i++) {
            delete[] icon_buffers[i];
            icon_buffers[i] = 0;
        }
    }
    frame_y = (short)(top_y + 16);
    state = GameState::instance()->inhabitant_state_get(inhabitant);
    switch (state) {
    case INHABITANT_NOT_COME:
        sprite = sprites[INHABITANT_SPRITE_FRAME_NOT_COME];
        state_frame = sprite;
        sprite->rect.y = frame_y;
        set_width(198);
        return;
    case INHABITANT_AWAY:
        sprite = sprites[INHABITANT_SPRITE_FRAME_AWAY];
        state_frame = sprite;
        sprite->rect.y = frame_y;
        set_width(198);
        name_build();
        icon_build();
        heart_build();
        new_icon = new_icon_create();
        return;
    case INHABITANT_PRESENT:
        sprite = sprites[INHABITANT_SPRITE_FRAME_PRESENT];
        state_frame = sprite;
        sprite->rect.y = frame_y;
        set_width(133);
        name_build();
        icon_build();
        heart_build();
        new_icon = new_icon_create();
        return;
    }
}

/* The "new" icon of an inhabitant whose row the cursor has not been on yet; none while the
 * inhabitant's days on the island are 0, and from INHABITANT_NEW_ICON_DAYS on the icon is off
 * for good. */
Cell *ShisanInhabitantLabel::new_icon_create()
{
    static const char *tiles_name = "inhabitant_new_icon.NCBR";
    static const char *palette_name = "inhabitant_01.NCLR";
    static const char *cells_name = "inhabitant_new_icon.NCER";
    static const char *anim_name = "inhabitant_new_icon.NANR";
    GameState *game_state;
    int days;
    XbbTable *gfx_table;
    NNSG2dBinaryFileHeader *tiles, *palette, *cells, *anims;
    const char *raw;
    Cell *sprite;

    game_state = GameState::instance();
    if (game_state->inhabitant_new_icon_off(inhabitant))
        return 0;
    days = game_state->inhabitant_days_on_island_get(inhabitant);
    if (days == 0)
        return 0;
    /* Equality is enough: inhabitant_days_on_island_inc stops at INHABITANT_ISLAND_DAYS_MAX, the
     * same number, so the count waits here until the list is next opened. */
    if (days == INHABITANT_NEW_ICON_DAYS) {
        game_state->inhabitant_new_icon_clear(inhabitant);
        return 0;
    }

    gfx_table = list->page_get()->gfx_table_get();
    raw = anim_name;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(tiles_name));
    palette = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_name));
    cells = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(cells_name));
    anims = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(raw));
    sprite = cell_create_data_animated(tiles, palette, cells, anims, tiles_name, palette_name,
                                       cells_name, raw, 12, (short)(top_y + 16));
    sprite->set_depth(2);
    return sprite;
}

/* The heart row, heart_count of the inhabitant's friendship (a byte from NPC_NOE on), 8 pixels a
 * heart, none at 0 friendship points. heart01 for the player's marriage candidates
 * (NPC_JULIA..NPC_WITCH_PRINCESS for a boy, NPC_MARK and NPC_VAUGHN..NPC_PIERRE for a girl) and for
 * Chelsea whatever the player's sex (her test skips STAT_PLAYER_IS_GIRL); heart02 for everyone
 * else. */
void ShisanInhabitantLabel::heart_build()
{
    static const char *heart_tiles[INHABITANT_HEART_STYLES] = {"inhabitant_heart01.NCBR",
                                                               "inhabitant_heart02.NCBR"};
    GameState *game_state;
    int friendship;
    int hearts;
    XbbTable *gfx_table;
    const char *palette;
    NNSG2dBinaryFileHeader *tiles;

    game_state = GameState::instance();
    friendship = game_state->inhabitant_friendship_get(inhabitant);
    if (friendship == 0) {
        sprites[INHABITANT_SPRITE_HEARTS] = 0;
        return;
    }
    gfx_table = list->page_get()->gfx_table_get();
    if (inhabitant < NPC_NOE)
        hearts = heart_count(friendship, 0xffff);
    else
        hearts = heart_count(friendship, 0xff);

    /* NPC_CHELSEA needs no STAT_PLAYER_IS_GIRL test: she reaches a row only as
     * NPC_OTHER_PROTAGONIST for a boy player, whose candidate she is. */
    if ((game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0 && inhabitant >= NPC_JULIA &&
         inhabitant <= NPC_WITCH_PRINCESS) ||
        inhabitant == NPC_CHELSEA ||
        (game_state->stat_get(STAT_PLAYER_IS_GIRL) != 0 &&
         (inhabitant == NPC_MARK || (inhabitant >= NPC_VAUGHN && inhabitant <= NPC_PIERRE)))) {
        palette = s_palette;
        tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(heart_tiles[0]));
        sprites[INHABITANT_SPRITE_HEARTS] = sprite_create_screen_named_sized(
            tiles, gfx_table->data_by_name(palette), (short)(hearts * 4 + 56), (short)(top_y + 24),
            (short)(hearts * 8), 8, heart_tiles[0], palette, 0, 1);
    } else {
        palette = s_palette;
        tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(heart_tiles[1]));
        sprites[INHABITANT_SPRITE_HEARTS] = sprite_create_screen_named_sized(
            tiles, gfx_table->data_by_name(palette), (short)(hearts * 4 + 56), (short)(top_y + 24),
            (short)(hearts * 8), 8, heart_tiles[1], palette, 0, 1);
    }
    sprites[INHABITANT_SPRITE_HEARTS]->set_depth(3);
}

/* The inhabitant's name text from the list page, at the row position + 12. */
void ShisanInhabitantLabel::name_build()
{
    FontManager *fonts = list->page_get()->fonts_get();
    const char *name = npc_name_format(inhabitant);

    name_text = fonts->add_text(name, 56, 0, 3, 1, FONT_MENU_YELLOW);
    name_text->y_set((short)(top_y + 12));
}

/* The portrait icon: the inhabitant's two-digit icon pair inhabitant_icon_NN.NCBR/.NCLR, copied out
 * of the list's table, as a sprite on the icon frame. NN is the NpcId less 1 in hexadecimal; from
 * NPC_NOE on there is no icon. */
void ShisanInhabitantLabel::icon_build()
{
    static char *tiles_name = "inhabitant_icon_00.NCBR";
    static char *palette_name = "inhabitant_icon_00.NCLR";
    static const s8 digits[HEX_DIGITS] = {'0', '1', '2', '3', '4', '5', '6', '7',
                                          '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};
    XbbTable *gfx_table;
    int file_number;
    s8 high;
    s8 low;
    u32 size;

    if (inhabitant >= NPC_NOE)
        return;

    gfx_table = list->page_get()->gfx_table_get();
    static const int prefix = strlen("inhabitant_icon_");
    file_number = inhabitant - 1;
    high = (file_number >> 4) + '0';
    low = digits[file_number & (HEX_DIGITS - 1)];
    tiles_name[prefix] = high;
    palette_name[prefix] = high;
    (tiles_name + prefix)[1] = low;
    (palette_name + prefix)[1] = low;

    size = gfx_table->size_by_name(tiles_name);
    icon_buffers[0] = new ("ShisanInhabitantLabel.cpp(628)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name(tiles_name), icon_buffers[0], size);
    size = gfx_table->size_by_name(palette_name);
    icon_buffers[1] = new ("ShisanInhabitantLabel.cpp(633)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name(palette_name), icon_buffers[1], size);

    sprites[INHABITANT_SPRITE_ICON] = sprite_create_screen_named(
        icon_buffers[0], icon_buffers[1], 37, (s16)(top_y + 10), tiles_name, palette_name, 0, 1);
    sprites[INHABITANT_SPRITE_ICON]->set_depth(6);
    sprites[INHABITANT_SPRITE_ICON_FRAME]->rect.y = top_y + 16;
}

/* Slide up one row in four frames. */
void ShisanInhabitantLabel::slide_up_begin()
{
    velocity = -12;
    accel = 2;
    timer = 4;
}

/* Slide down one row in four frames. */
void ShisanInhabitantLabel::slide_down_begin()
{
    velocity = 12;
    accel = -2;
    timer = 4;
}

/* Move to the slot above the first row. */
void ShisanInhabitantLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Move to the slot below the last row. */
void ShisanInhabitantLabel::y_below_set()
{
    top_y = row_y(INHABITANT_LIST_VISIBLE);
}

/* Take the list's cursor, show it at the row and set its look by the record
 * state; a "new" icon is dropped, and off for good. */
void ShisanInhabitantLabel::cursor_show(ShisanCursor *list_cursor)
{
    GameState *game_state;
    SubInhabitant *panel;
    int state;

    cursor = list_cursor;
    list_cursor->y_set(top_y);
    game_state = GameState::instance();
    panel = static_cast<ShisanInhabitant *>(list->page_get())->panel_get();
    state = game_state->inhabitant_state_get(inhabitant);
    switch (state) {
    case INHABITANT_NOT_COME:
        cursor->sequence_set(0);
        panel->message_show(NPC_NONE);
        break;
    case INHABITANT_AWAY:
        cursor->sequence_set(0);
        panel->message_show(inhabitant);
        break;
    case INHABITANT_PRESENT:
        cursor->sequence_set(1);
        panel->message_show(inhabitant);
        break;
    }
    /* A scroll that pushes the cursor off a leaving row binds it here on the neighbor, which
     * loses its "new" icon untapped. */
    if (new_icon != 0) {
        Cell::release(new_icon, 1);
        new_icon = 0;
        game_state->inhabitant_new_icon_clear(inhabitant);
    }
}

/* Drop the cursor. */
void ShisanInhabitantLabel::cursor_clear()
{
    cursor = 0;
}

/* Show or hide the row and its touch row. */
void ShisanInhabitantLabel::visible_set(u8 visible)
{
    this->visible = visible;
    touch_row->enable_gated(this->visible);
}

/* The inhabitant record of inhabitant `npc`: NPC_OTHER_PROTAGONIST and NPC_CHILD pick theirs
 * by STAT_PLAYER_IS_GIRL and STAT_CHILD_IS_GIRL, every other id is its own record. */
int ShisanInhabitantLabel::inhabitant_resolve(int npc)
{
    GameState *game_state = GameState::instance();
    switch (npc) {
    case NPC_OTHER_PROTAGONIST:
        return game_state->stat_get(STAT_PLAYER_IS_GIRL) == 0 ? NPC_CHELSEA : NPC_MARK;
    case NPC_CHILD:
        return game_state->stat_get(STAT_CHILD_IS_GIRL) == 0 ? NPC_CHILD_A : NPC_CHILD_B;
    }
    return npc;
}

/* The y of row `index`. */
short ShisanInhabitantLabel::row_y(int index)
{
    return index * INHABITANT_LABEL_ROW_HEIGHT + INHABITANT_LABEL_FIRST_Y;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_021a7298;
