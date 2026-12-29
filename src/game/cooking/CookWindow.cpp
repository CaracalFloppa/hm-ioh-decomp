/* CookWindow.cpp: the cooking screen's make-count window: the recipe name, the count with its
 * arrows and the make/cancel buttons, then the cooking result messages, driven by a step member
 * pointer while the text box waits.
 *
 * The class is in game/cooking/CookWindow.hpp.
 */

#include "game/cooking/CookWindow.hpp"

#include <nitro/gx/gx.h>
#include <nitro/mi/memory.h>
#include <string.h>

#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"
#include "common/types.h"

#include "game/cooking/cook_restores.hpp"
#include "game/cooking/CookArrow.hpp"
#include "game/cooking/CookButton.hpp"
#include "game/cooking/CookUtil.hpp"
#include "game/cooking/SubRecipe.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/items/item_stack.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/input/TouchManager.hpp"
#include "system/render/widget_list.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/fade_overlay.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"
#include "system/text/MessageManager.hpp"
#include "system/text/MsgTalk.hpp"

// --------------------
// CONSTANTS
// --------------------

#define COOK_WAIT_UPDATES 60   /* COOK_WINDOW_WAIT: two seconds, at 30 updates a second */
#define COOK_RANCHER_POINTS 10 /* once per cooking, however many dishes */
#define COOK_NEW_RECIPE_RANCHER_POINTS 40 /* and a recipe recorded for the first time */
/* the black tint's alpha (of 31) over the screen behind the window that asks how many to make */
#define COOK_WINDOW_DIM_ALPHA 12

// --------------------
// DATA
// --------------------

/* The window cell's four files. */
static const char *window_files[COOK_WINDOW_FILES] = {
    /* CELL_FILE_TILES */ "cook01_00.NCBR",
    /* CELL_FILE_PALETTE */ "cook01_00.NCLR",
    /* CELL_FILE_CELLS */ "cook01_00.NCER",
    /* CELL_FILE_ANIMS */ "cook01_00.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* Heap copies of the window cell's files and the choice palette from `gfx_table`, the window cell,
 * the touch manager, the buttons, the arrows (none when only one can be made), the recipe name
 * centered, the title and the count; the screen dims behind it. */
CookWindow::CookWindow(CookIngredient *pot, int recipe, XbbTable *gfx_table, FontManager *fonts,
                       MsgTalk *text_box, int from_console, SubRecipe *recipe_panel)
{
    int i;
    int size;
    const char *name;
    char title[32];
    /* The choice palette, copied for the cook buttons. */
    static const char *palette_file = "cook01_choice.NCLR";

    this->recipe_panel = recipe_panel;
    this->from_console = from_console;
    this->recipe = recipe;
    this->text_box = text_box;
    this->gfx_table = gfx_table;
    this->fonts = fonts;
    this->pot = pot;
    max_count = CookIngredient::pot_max_make_count(pot);
    count = 1;
    state = COOK_WINDOW_COUNT;
    step = 0;
    for (i = 0; i < COOK_WINDOW_FILES; i++) {
        size = this->gfx_table->size_by_name(window_files[i]);
        files[i] = new ("CookWindow.cpp(116)") u8[size];
        MI_CpuCopy8(gfx_table->data_by_name(window_files[i]), files[i], size);
    }
    cell = cell_create_data_animated(
        files[CELL_FILE_TILES], files[CELL_FILE_PALETTE], files[CELL_FILE_CELLS],
        files[CELL_FILE_ANIMS], window_files[CELL_FILE_TILES], window_files[CELL_FILE_PALETTE],
        window_files[CELL_FILE_CELLS], window_files[CELL_FILE_ANIMS], 128, 96);
    cell->set_depth(35);
    size = gfx_table->size_by_name(palette_file);
    choice_palette = new ("CookWindow.cpp(129)") u8[size];
    MI_CpuCopy8(gfx_table->data_by_name(palette_file), choice_palette, size);
    touch = new ("CookWindow.cpp(135)") TouchManager;
    buttons = CookButton::array_create(this);
    if (max_count != 1) {
        arrow_count = max_count >= COOK_COUNT_TENS ? COOK_ARROWS : COOK_ARROWS_ONES;
        arrows = CookArrow::array_create(this, arrow_count);
    } else {
        arrow_count = 0;
        arrows = 0;
    }
    name = (ItemDataBase::instance())->record(recipe)->name;
    texts[COOK_TEXT_RECIPE] =
        this->fonts->add_text(name, name_x(name), 60, 36, 1, FONT_MENU_YELLOW);
    MessageManager::instance()->copy_text(MSG_BANK_LABELS, MSG_LABEL_MAKE_HOW_MANY, title,
                                          sizeof(title));
    texts[COOK_TEXT_TITLE] = this->fonts->add_text(title, 16, 96, 36, 1, FONT_BLUE02);
    texts[COOK_TEXT_ONES] = this->fonts->add_number(1, 206, 96, 36, 1, FONT_MENU_WHITE);
    texts[COOK_TEXT_TENS] = 0;
    FadeOverlay &fade = *FadeOverlay::instance();
    fade.show_tint(0, 0, 0, COOK_WINDOW_DIM_ALPHA);
    fade.set_depth(34);
}

CookWindow::~CookWindow()
{
    release();
}

/* Release the texts, the arrows and buttons, the touch manager, the file copies
 * and the window cell. */
void CookWindow::release()
{
    int i;

    for (i = 0; i < COOK_TEXTS; i++) {
        if (texts[i] != 0) {
            texts[i]->deactivate();
            texts[i] = 0;
        }
    }
    if (arrows != 0) {
        delete[] arrows;
        arrows = 0;
    }
    if (buttons != 0) {
        delete[] buttons;
        buttons = 0;
    }
    if (touch != 0) {
        delete touch;
        touch = 0;
    }
    if (choice_palette != 0) {
        delete[] choice_palette;
        choice_palette = 0;
    }
    if (cell != 0) {
        Cell::release(cell, 0);
        cell = 0;
    }
    for (i = 0; i < COOK_WINDOW_FILES; i++) {
        if (files[i] != 0) {
            delete[] files[i];
            files[i] = 0;
        }
    }
    FadeOverlay::instance()->stop_fade();
}

/* Run the state machine; while the count is shown, the touch manager, the
 * window and its buttons and arrows. */
bool CookWindow::update()
{
    int i;
    int j;

    state_update();
    if (touch == 0) {
        return true;
    }
    touch->update();
    WidgetList::instance()->add(cell);
    for (i = 0; i < COOK_BUTTONS; i++) {
        buttons[i].update();
    }
    for (j = 0; j < arrow_count; j++) {
        arrows[j].update();
    }
    return true;
}

/* Run the state: wait for the fades to black, cook (the jingle, the count's widgets released,
 * the dish made), wait two seconds and fade back in, say what was made, then run the steps as
 * the text box finishes each message. */
void CookWindow::state_update()
{
    switch (state) {
    case COOK_WINDOW_COOK:
        sound_stream_start(STRM_COOKING, PLAYER_STRM01);
        release();
        timer = COOK_WAIT_UPDATES;
        state = COOK_WINDOW_WAIT;
        dish_make_and_show();
        return;
    case COOK_WINDOW_WAIT:
        if (--timer != 0) {
            return;
        }
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_FROM_BLACK, 4, 0);
        state = COOK_WINDOW_MADE;
        return;
    case COOK_WINDOW_MADE:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        text_box->slot_set_from_string(0, (ItemDataBase::instance())->record(recipe)->name);
        text_box->slot_set_int_font(1, count);
        message_show(text_box, MSG_FIELD_COOK_MADE);
        step = &CookWindow::dish_result_apply;
        state = COOK_WINDOW_MESSAGES;
        return;
    case COOK_WINDOW_FADE_OUT:
        if (brightness_fade_active(1)) {
            return;
        }
        if (brightness_fade_active(0)) {
            return;
        }
        state = COOK_WINDOW_COOK;
        return;
    case COOK_WINDOW_MESSAGES:
        if (text_box->is_finished()) {
            if (step != 0 && (this->*step)() != 0) {
                text_box->finish();
            }
        }
        text_box->update();
        return;
    case COOK_WINDOW_DONE:
        return;
    case COOK_WINDOW_CANCELLED:
        return;
    }
}

/* Compare the Stamina and Fullness the dish restores with the recorded recipe's (when the pot is
 * the console's and the dish did not fail), make the dish, record it as the recipe's best when it
 * beats it and show it in the recipe panel. */
void CookWindow::dish_make_and_show()
{
    short recorded_stamina, recorded_fullness, pot_stamina, pot_fullness;
    ItemStack *dish;

    if (recipe != ITEM_FAILED_DISH && from_console == 1) {
        recorded_stamina = 0;
        recorded_fullness = 0;
        pot_stamina = 0;
        pot_fullness = 0;
        /* BUG: the result line (MSG_FIELD_COOK_COMPARED) says the dish is compared with the
         * basic recipe, but recorded_* are the written-down recipe's sums, extras included: with
         * Salad + Turnip written down, a plain Salad reads as less of both. */
        cook_restore_sums(&recorded_stamina, &recorded_fullness, &pot_stamina, &pot_fullness, pot,
                          recipe);
        if (pot_stamina > recorded_stamina) {
            restore_compare[0] = -1;
        } else if (pot_stamina == recorded_stamina) {
            restore_compare[0] = 0;
        } else {
            restore_compare[0] = 1;
        }
        if (pot_fullness > recorded_fullness) {
            restore_compare[1] = -1;
        } else if (pot_fullness == recorded_fullness) {
            restore_compare[1] = 0;
        } else {
            restore_compare[1] = 1;
        }
    }
    dish = CookIngredient::dish_make(pot, recipe, count);
    CookIngredient::recipe_best_set(dish);
    recipe_panel->set_item_stack(dish);
}

/* Count the dish in the stats; a failed dish or a window not from the console ends here; a new
 * recipe is recorded, then steps_end; a known one shows the comparison, then offer_overwrite. */
bool CookWindow::dish_result_apply()
{
    GameState *game;
    RecordsObject *records;

    game = GameState::instance();
    /* Once per batch: N dishes add COOK_RANCHER_POINTS once and count as one dish in
     * STAT_DISHES_COOKED_SEASON and the records. */
    game->stat_add_clamped(STAT_RANCHER_POINTS, COOK_RANCHER_POINTS);
    game->stat_add_clamped(STAT_DISHES_COOKED_SEASON, 1);
    records = RecordsObject::instance();
    records->master_chef_add(1);
    if (recipe == ITEM_FAILED_DISH) {
        records->lousy_chef_add(1);
    }
    if (recipe == ITEM_FAILED_DISH || from_console == 0) {
        state = COOK_WINDOW_DONE;
        return true;
    }
    text_box->finish();
    if (!game->recipe_recorded_get(recipe)) {
        game->stat_add_clamped(STAT_RANCHER_POINTS, COOK_NEW_RECIPE_RANCHER_POINTS);
        game->recipe_recorded_set(recipe, true);
        CookIngredient::recipe_journal_record(pot, recipe);
        message_show(text_box, MSG_FIELD_COOK_WRITE_RECIPE);
        step = &CookWindow::steps_end;
        return false;
    }
    text_box->slot_set_from_id(0, MSG_BANK_FIELD, restore_compare[0] + MSG_FIELD_COOK_EQUAL);
    text_box->slot_set_from_id(1, MSG_BANK_FIELD, restore_compare[1] + MSG_FIELD_COOK_EQUAL);
    message_show(text_box, MSG_FIELD_COOK_COMPARED);
    step = &CookWindow::offer_overwrite;
    return false;
}

/* Ask whether to overwrite the recorded recipe, then overwrite_choice. */
bool CookWindow::offer_overwrite()
{
    text_box->finish();
    text_box->show_message_choices(MSG_BANK_FIELD, MSG_FIELD_COOK_OVERWRITE_PROMPT, MSG_MODE_TYPED,
                                   MSG_BANK_CHOICES, MSG_CHOICE_YES, MSG_CHOICE_NO, -1, -1);
    step = &CookWindow::overwrite_choice;
    return false;
}

/* Yes records the recipe, no keeps the old one; then steps_end. */
bool CookWindow::overwrite_choice()
{
    int choice = text_box->choice_cursor_get();

    text_box->finish();
    switch (choice) {
    case CHOICE_PICKED_YES:
        CookIngredient::recipe_journal_record(pot, recipe);
        message_show(text_box, MSG_FIELD_COOK_OVERWRITE);
        break;
    case CHOICE_PICKED_NO:
        message_show(text_box, MSG_FIELD_COOK_KEEP_RECIPE);
        break;
    }
    step = &CookWindow::steps_end;
    return false;
}

bool CookWindow::steps_end()
{
    state = COOK_WINDOW_DONE;
    return true;
}

/* Arrow `arrow` (CookArrowId) steps the count by one or by ten, wrapping between 1 and
 * max_count, and redraws its digits. */
void CookWindow::count_step(int arrow)
{
    switch (arrow) {
    case COOK_ARROW_UP:
        count++;
        if (count > max_count) {
            count = 1;
        }
        break;
    case COOK_ARROW_DOWN:
        /* BUG: the wrap assumes max_count is at least 1. A pot stack of 0 (the storage screens'
         * duplication, Player::held_item_sync_from_toolbar) makes max_count 0, and the arrows are
         * still built (only a most of 1 hides them): DOWN goes from 1 to 0, and again from 0 to
         * 65535 on the u16 count. Make then takes the whole of each ingredient stack and
         * dish_make stores 65535 dishes, as many as the rucksack and the toolbar hold; the rest
         * are lost. Without the arrows, Make at 1 still makes one dish and clears the stack of 0;
         * after one DOWN, Make at 0 stores the dish as a stack of 0 of its own. */
        count--;
        if (count == 0) {
            count = max_count;
        }
        break;
    case COOK_ARROW_UP_10:
        if (count == max_count) {
            count = 1;
        } else {
            int next = count + COOK_COUNT_TENS;
            if (next >= max_count) {
                count = max_count;
            } else {
                count = next;
            }
        }
        break;
    case COOK_ARROW_DOWN_10:
        if (count == 1) {
            count = max_count;
        } else if (count <= COOK_COUNT_TENS + 1) {
            count = 1;
        } else {
            count -= COOK_COUNT_TENS;
        }
        break;
    default:
        break;
    }

    texts[COOK_TEXT_ONES]->deactivate();
    if (texts[COOK_TEXT_TENS] != 0) {
        texts[COOK_TEXT_TENS]->deactivate();
        texts[COOK_TEXT_TENS] = 0;
    }

    texts[COOK_TEXT_ONES] = fonts->add_number(count % 10, 206, 96, 36, 1, FONT_MENU_WHITE);
    if (count >= COOK_COUNT_TENS) {
        texts[COOK_TEXT_TENS] = fonts->add_number(count / 10, 188, 96, 36, 1, FONT_MENU_WHITE);
    }
}

/* Button `button` was released on: stop the touch input; make fades out and cooks, cancel
 * closes. */
void CookWindow::choose(int button)
{
    touch->enabled_set(0);
    switch (button) {
    case COOK_BUTTON_MAKE:
        sound_play(SEQ_DECIDE, SOUND_VOICE_SE);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
        brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
        state = COOK_WINDOW_FADE_OUT;
        break;
    case COOK_BUTTON_CANCEL:
        sound_play(SEQ_CANCEL, SOUND_VOICE_SE);
        state = COOK_WINDOW_CANCELLED;
        break;
    }
}

/* The table of pictures. */
XbbTable *CookWindow::gfx_table_get()
{
    return gfx_table;
}

TouchManager *CookWindow::touch_get()
{
    return touch;
}

/* The choice palette copy. */
u8 *CookWindow::choice_palette_get(int unused)
{
    return choice_palette;
}

u8 CookWindow::state_get()
{
    return state;
}

/* The x that centers `name` (8 pixels a character). */
int CookWindow::name_x(const char *name)
{
    return (GX_LCD_SIZE_X / 2 - ((strlen(name) >> 1) << 3)) & 0xff;
}

/* Show message `message` of MSG_BANK_FIELD in the text box. */
void CookWindow::message_show(MsgTalk *box, FieldMessageId message)
{
    box->show_message_typed_fast(MSG_BANK_FIELD, message);
}
