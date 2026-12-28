/* ShisanSyukkaLabel.cpp: one row of the shipping list on the shipping page (assets book): the
 * shipped item's name, count and icon and the touch widget that selects it, sliding one row per
 * scroll step.
 *
 * The class is in ui/assets_book/ShisanSyukkaLabel.hpp.
 */
#include "ui/assets_book/ShisanSyukkaLabel.hpp"

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"
#include "common/sound_labels.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_helpers.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/filesystem/xbb_arc_entry.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_syukka_list.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"

// --------------------
// FUNCTIONS
// --------------------

ShisanSyukkaLabel::ShisanSyukkaLabel()
{
    int i;
    list = 0;
    for (i = 0; i < ARRAY_COUNT(texts); i++) {
        texts[i] = 0;
    }
    icon = 0;
    for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
        icon_parts[i] = 0;
    }
}

ShisanSyukkaLabel::~ShisanSyukkaLabel()
{
    int i;
    for (i = 0; i < ARRAY_COUNT(backgrounds); i++) {
        CellSprite::destroy(backgrounds[i]);
    }
    icon_release();
}

/* Draw the cursor and, while a slide runs, move the row's background, texts, icon and
 * cursor one step; the last step tells the list and moves the touch row. */
bool ShisanSyukkaLabel::update()
{
    int i;
    if (cursor != 0) {
        cursor->draw();
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    background->rect.y += velocity;
    if (texts[SHIPPED_TEXT_NAME] != 0) {
        for (i = 0; i < ARRAY_COUNT(texts); i++) {
            texts[i]->y_move(velocity);
        }
    }
    if (icon != 0) {
        icon->rect.y += velocity;
    }
    if (cursor != 0) {
        cursor->y_set(top_y);
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
        set_y((s16)(top_y + 7));
    }
    return true;
}

/* Render a visible row's background and its icon. */
void ShisanSyukkaLabel::render()
{
    BillboardDrawList *draw_list;
    if (visible == 0) {
        return;
    }
    draw_list = BillboardDrawList::instance();
    draw_list->submit(background);
    if (icon == 0) {
        return;
    }
    draw_list->submit(icon);
}

/* A press on a visible row without the cursor gives it the cursor. */
void ShisanSyukkaLabel::press()
{
    if (visible == 0) {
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

/* The four rows. */
ShisanSyukkaLabel *ShisanSyukkaLabel::array_create(XbbTable *gfx_table, TouchManager *touch,
                                                   FontManager *fonts)
{
    unsigned char i;
    ShisanSyukkaLabel *rows =
        new ("ShisanSyukkaLabel.cpp(219)") ShisanSyukkaLabel[SYUKKA_LIST_ROWS];
    for (i = 0; i < SYUKKA_LIST_ROWS; i++) {
        rows[i].init(gfx_table, touch, fonts, i);
    }
    return rows;
}

/* The row's slot, backgrounds, touch row and fixed text. */
void ShisanSyukkaLabel::init(XbbTable *gfx_table, TouchManager *touch, FontManager *fonts, u8 slot)
{
    /* The rows' backgrounds by slot parity, their palette, the background of an item never shipped,
     * and the row's fixed caption (SHIPPED_TEXT_CAPTION) in the five languages. */
    static const char *s_backgrounds[] = {"syukka_01.NCBR", "syukka_02.NCBR"};
    static const char *s_background_palette = "syukka_00.NCLR";
    static TileFiles s_unshipped_background = {"syukka_03.NCBR", "syukka_03.NCLR"};
    static const char *s_shipped[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "Shipped:",
        /* LANGUAGE_FRENCH */ "Envois",
        /* LANGUAGE_GERMAN */ "Menge",
        /* LANGUAGE_ITALIAN */ "Spediz",
        /* LANGUAGE_SPANISH */ "Env\xbeo",
    };

    this->slot = slot;
    backgrounds[0] =
        sprite_create_screen_named(gfx_table->data_by_name(s_backgrounds[this->slot & 1]),
                                   gfx_table->data_by_name(s_background_palette), 128, 0,
                                   s_backgrounds[this->slot & 1], s_background_palette, 0, 1);
    backgrounds[0]->set_depth(2);
    backgrounds[1] = sprite_create_screen_named(
        gfx_table->data_by_name(s_unshipped_background.tiles),
        gfx_table->data_by_name(s_unshipped_background.palette), 128, 0,
        s_unshipped_background.tiles, s_unshipped_background.palette, 0, 1);
    backgrounds[1]->set_depth(2);
    background = backgrounds[0];
    touch->row_add(this, 11, 0, 208, 34, SHISAN_TOUCH_KEY_LABEL);
    texts[SHIPPED_TEXT_CAPTION] =
        fonts->add_text(s_shipped[LANGUAGE_ENGLISH], 43, 0, 3, 1, FONT_MENU_YELLOW);
}

/* Show item `item`: one never shipped gets the plain background; a shipped one
 * its name, its count and its item icon. */
void ShisanSyukkaLabel::set_item(s16 item)
{
    FontManager *fonts;
    CellSprite *old_icon;
    XbbArcManager *bank;
    XbbArcEntry *old_parts[2];
    int count;
    int i;
    int id;
    this->item = item;
    count = GameState::instance()->shipping_count_get(this->item);
    for (i = 0; i < SHIPPED_TEXT_CAPTION; i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
            texts[i] = 0;
        }
    }
    texts[SHIPPED_TEXT_CAPTION]->visible_set(0);
    if (count == 0) {
        icon_release();
        background = backgrounds[1];
        background->rect.y = top_y + 32;
        return;
    }
    background = backgrounds[0];
    background->rect.y = top_y + 32;
    fonts = list->fonts_get();
    texts[SHIPPED_TEXT_NAME] = fonts->add_text((ItemDataBase::instance())->record(this->item)->name,
                                               43, 0, 3, 1, FONT_MENU_YELLOW);
    texts[SHIPPED_TEXT_NAME]->y_set(top_y + 16);
    texts[SHIPPED_TEXT_AMOUNT] = fonts->add_number(count, 179, 0, 3, 1, FONT_MENU_YELLOW);
    texts[SHIPPED_TEXT_CAPTION]->visible_set(1);
    {
        s16 y = top_y + 32;
        for (i = 1; i < ARRAY_COUNT(texts); i++) {
            texts[i]->y_set(y);
        }
    }
    old_icon = 0;
    if (icon != 0) {
        old_icon = icon;
        for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
            old_parts[i] = icon_parts[i];
        }
    }
    bank = list->item_bank_get();
    id = this->item;
    if (id == ITEM_ALEXANDRITE &&
        !game_state_map_is_indoor()) { /* outdoors it shows ITEM_ALEXANDRITE_2's icon */
        id++;
    }
    icon_parts[0] = bank->entry(id * ITEM_ICON_SEGMENTS);
    icon_parts[1] = bank->entry(id * ITEM_ICON_SEGMENTS + 1);
    icon = item_icon_sprite_create(id, icon_parts[0]->segment_get(), icon_parts[1]->segment_get(),
                                   28, (s16)(top_y + 24), 0, 1);
    icon->set_depth(5);
    if (old_icon == 0) {
        return;
    }
    CellSprite::destroy(old_icon);
    for (i = 0; i < ARRAY_COUNT(old_parts); i++) {
        old_parts[i]->release();
        old_parts[i] = 0;
    }
}

/* Put the row below the last visible one. */
void ShisanSyukkaLabel::y_below_set()
{
    top_y = row_y(SYUKKA_LIST_VISIBLE);
}

/* Put the row above the first visible one. */
void ShisanSyukkaLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Slide up one row (four frames). */
void ShisanSyukkaLabel::slide_up_begin()
{
    velocity = -15;
    accel = 2;
    timer = 4;
}

/* Slide down one row (four frames). */
void ShisanSyukkaLabel::slide_down_begin()
{
    velocity = 15;
    accel = -2;
    timer = 4;
}

/* The row loses the cursor. */
void ShisanSyukkaLabel::cursor_clear()
{
    cursor = 0;
}

/* Give the row the cursor and show its item in the panel (-1 for an item never
 * shipped). */
void ShisanSyukkaLabel::cursor_show(ShisanCursor *cursor, SubItemDetail *panel)
{
    this->cursor = cursor;
    cursor->y_set(top_y);
    /* texts[SHIPPED_TEXT_NAME] doubles as the shipped flag: set_item leaves it 0 for an item
     * never shipped. */
    if (texts[SHIPPED_TEXT_NAME] != 0) {
        panel->build_shipped_item(item);
    } else {
        panel->build_shipped_item(-1);
    }
}

/* Show or hide the row. */
void ShisanSyukkaLabel::visible_set(int visible)
{
    this->visible = visible;
}

/* Back to rest at the row's slot for `list`: visible, no slide, no cursor, no
 * item texts, the fixed text hidden. */
void ShisanSyukkaLabel::reset(ShisanSyukkaList *list)
{
    int i;
    visible = 1;
    timer = 0;
    this->list = list;
    cursor = 0;
    top_y = row_y(slot);
    set_y((s16)(top_y + 7));
    for (i = 0; i < SHIPPED_TEXT_CAPTION; i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
            texts[i] = 0;
        }
    }
    texts[SHIPPED_TEXT_CAPTION]->visible_set(0);
}

/* Release the item icon and its parts. */
void ShisanSyukkaLabel::icon_release()
{
    int i;
    if (icon == 0) {
        return;
    }
    CellSprite::destroy(icon);
    icon = 0;
    for (i = 0; i < ARRAY_COUNT(icon_parts); i++) {
        icon_parts[i]->release();
        icon_parts[i] = 0;
    }
}

/* The position of row `index`. */
short ShisanSyukkaLabel::row_y(int index)
{
    return index * SYUKKA_LABEL_ROW_HEIGHT + SYUKKA_LABEL_FIRST_Y;
}
