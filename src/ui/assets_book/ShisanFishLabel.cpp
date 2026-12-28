/* ShisanFishLabel.cpp: one row of the fish list on the fish page (assets book): the fish's name,
 * its catch count, its item icon once caught and the touch widget that selects it, sliding one row
 * per scroll step.
 */
#include "ui/assets_book/ShisanFishLabel.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/heap.h"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/fishing/FishDataBase.hpp"
#include "game/game_state/game_state.hpp"

#include "system/filesystem/xbb_arc_entry.hpp"
#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/touch_manager_row.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanFishList.hpp"
#include "ui/assets_book/SubFishing.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanFishLabel::ShisanFishLabel()
{
    int i;
    int j;
    int k;
    visible = 1;
    timer = 0;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        backgrounds[i] = 0;
    }
    for (j = 0; j < ARRAY_COUNT(texts); j++) {
        texts[j] = 0;
    }
    for (k = 0; k < ARRAY_COUNT(icon_parts); k++) {
        icon_parts[k] = 0;
    }
    background = 0;
    icon = 0;
    cursor = 0;
    fish = -1;
}

ShisanFishLabel::~ShisanFishLabel()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        if (backgrounds[i] != 0) {
            CellSprite::destroy(backgrounds[i]);
        }
    }
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
        }
    }
    if (icon != 0) {
        CellSprite::destroy(icon);
        for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
            icon_parts[i]->release();
        }
    }
    touch_row->deactivate();
}

/* A press on a resting row without the cursor shows its fish. */
void ShisanFishLabel::press()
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

/* Draw the cursor and, while a slide runs, move the row's backgrounds, icon, texts and
 * cursor one step; the last step tells the list and moves the touch row. */
bool ShisanFishLabel::update()
{
    int i;
    CellSprite *sprite;
    if (cursor != 0) {
        cursor->draw();
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        sprite = backgrounds[i];
        if (sprite != 0) {
            sprite->rect.y += velocity;
        }
    }
    if (icon != 0) {
        icon->rect.y += velocity;
    }
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->y_move(velocity);
        }
    }
    if (cursor != 0) {
        cursor->y_set(top_y);
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
        set_y((s16)(top_y + 5));
    }
    return true;
}

/* Render a visible row's background and its icon. */
void ShisanFishLabel::render()
{
    BillboardDrawList *draw_list = BillboardDrawList::instance();
    if (visible == 0) {
        return;
    }
    draw_list->submit(background);
    if (icon == 0) {
        return;
    }
    draw_list->submit(icon);
}

/* The four rows of `list`. */
ShisanFishLabel *ShisanFishLabel::array_create(ShisanFishList *list)
{
    unsigned char i;
    ShisanFishLabel *rows = new ("ShisanFishLabel.cpp(241)") ShisanFishLabel[FISH_LIST_ROWS];
    for (i = 0; i < FISH_LIST_ROWS; i++) {
        rows[i].init(list, i);
    }
    return rows;
}

/* The row backgrounds' tiles and palettes: [0] a caught fish, [1] an uncaught one. */
static const char *s_tiles[] = {"fishing_plate00.NCBR", "fishing_plate01.NCBR"};
static const char *s_palettes[] = {"fishing_00.NCLR", "fishing_02.NCLR"};

/* Place row `slot`, build both backgrounds and add its touch row to the list's
 * touch manager. */
void ShisanFishLabel::init(ShisanFishList *list, int slot)
{
    XbbTable *gfx_table;
    int i;
    const char *palette_name;
    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->gfx_table_get();
    for (i = 0; i < ARRAY_COUNT(s_tiles); i++) {
        palette_name = s_palettes[i];
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_tiles[i]));
        backgrounds[i] =
            sprite_create_screen_named(tiles, gfx_table->data_by_name(palette_name), 128,
                                       (s16)(top_y + 32), s_tiles[i], palette_name, 0, 1);
        backgrounds[i]->set_depth(2);
    }
    touch_row = this->list->touch_get()->row_add(this, 10, (s16)(top_y + 5), 204, 38,
                                                 SHISAN_TOUCH_KEY_LABEL);
}

/* Show fish `fish`: an uncaught fish gets the plain background; a caught one
 * its name, its catch count and its item icon. */
void ShisanFishLabel::set_fish(int fish)
{
    GameState *game_state;
    FishDataBase *database;
    FontManager *fonts;
    XbbArcManager *bank;
    CellSprite *old_icon;
    XbbArcEntry *old_parts[2];
    int catches;
    int item;
    int i;
    this->fish = fish;
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
            texts[i] = 0;
        }
    }
    game_state = GameState::instance();
    catches = game_state->fish_catches_get(this->fish);
    if (catches == 0) {
        if (icon != 0) {
            CellSprite::destroy(icon);
            icon = 0;
            for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
                icon_parts[i]->release();
                icon_parts[i] = 0;
            }
        }
        background = backgrounds[1];
        background->rect.y = top_y + 32;
        return;
    }
    background = backgrounds[0];
    background->rect.y = top_y + 32;
    fonts = list->fonts_get();
    database = FishDataBase::instance();
    texts[0] = fonts->add_text(database->species_name(this->fish), 56, 0, 3, 1, FONT_MENU_WHITE);
    texts[0]->y_set(top_y + 16);
    {
        s16 y = top_y + 32;
        texts[1] = fonts->add_number(catches, 176, 0, 3, 1, FONT_MENU_WHITE);
        texts[1]->y_set(y);
    }
    old_icon = 0;
    if (icon != 0) {
        old_icon = icon;
        for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
            old_parts[i] = icon_parts[i];
        }
    }
    bank = list->item_bank_get();
    item = database->species_item_id(this->fish, game_state->fish_best_size_get(this->fish));
    icon_parts[0] = bank->entry(item * ITEM_ICON_SEGMENTS);
    icon_parts[1] = bank->entry(item * ITEM_ICON_SEGMENTS + 1);
    icon = item_icon_sprite_create(item, icon_parts[0]->segment_get(), icon_parts[1]->segment_get(),
                                   40, (s16)(top_y + 24), 0, 1);
    icon->set_depth(3);
    if (old_icon == 0) {
        return;
    }
    CellSprite::destroy(old_icon);
    for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
        old_parts[i]->release();
    }
}

/* Slide up one row (four frames). */
void ShisanFishLabel::slide_up_begin()
{
    velocity = -15;
    accel = 2;
    timer = 4;
}

/* Slide down one row (four frames). */
void ShisanFishLabel::slide_down_begin()
{
    velocity = 15;
    accel = -2;
    timer = 4;
}

/* Put the row above the first visible one. */
void ShisanFishLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Put the row below the last visible one. */
void ShisanFishLabel::y_below_set()
{
    top_y = row_y(FISH_LIST_VISIBLE);
}

/* Give the row the cursor and show its fish on the fishing panel (-1 for an
 * uncaught fish). */
void ShisanFishLabel::cursor_show(ShisanCursor *cursor, SubFishing *panel)
{
    this->cursor = cursor;
    cursor->y_set(top_y);
    if (icon != 0) {
        panel->show_fish(fish);
    } else {
        panel->show_fish(-1);
    }
}

/* The row loses the cursor. */
void ShisanFishLabel::cursor_clear()
{
    cursor = 0;
}

/* Show or hide the row and its touch row. */
void ShisanFishLabel::visible_set(u8 visible)
{
    this->visible = visible;
    touch_row->enable_gated(this->visible);
}

/* The position of row `index`. */
short ShisanFishLabel::row_y(int index)
{
    return index * FISH_LABEL_ROW_HEIGHT + FISH_LABEL_FIRST_Y;
}
