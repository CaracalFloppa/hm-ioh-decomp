/* Diary.cpp: the Save/Load screen (the diary): its slot records, the slot rows and labels, the
 * Yes/No choice, the save job, the message flow and the exits to the title, the world or the
 * field's HUD. */
#include "system/filesystem/File.hpp"
#include "ui/diary/Diary.hpp"

#include <nitro/mi/memory.h>

#include "common/event_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/message_ids.hpp"

#include "game/field/Game.hpp"
#include "game/field/scene_request.hpp"
#include "game/game_state/game_state.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/TouchManager.hpp"
#include "system/save/save_data.hpp"
#include "system/scene/scene_manager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/brightness_fade.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/FontManager.hpp"

#include "ui/diary/diary_message_row.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Build the screen: its pictures' table, the cells, the touch rows, the text box, the background,
 * the summary panel and the two slot records, then the mode's first state. */
DiaryScreen::DiaryScreen(FieldScene *owner, u8 mode)
{
    static const char *const console_paths[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/Diary_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/Diary_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/Diary_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/Diary_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/Diary_Spa.bin",
    };
    static TileFiles window_files = {"diary_00.NCBR", "diary_00.NCLR"};
    int i;

    this->mode = mode;
    this->owner = owner;
    labels = 0;
    open_label = 0;
    return_button = 0;
    yes_no = 0;
    message_row = 0;
    slot = -1;

    {
        File file;
        gfx = (u8 *)file.load_all(console_paths[LANGUAGE_ENGLISH]);
        gfx_table = new ("Diary.cpp(124)") XbbTable(gfx);
    }

    cells_build();
    touch = new ("Diary.cpp(131)") TouchManager;
    fonts = new ("Diary.cpp(134)") FontManager;

    text_box = new ("Diary.cpp(137)") MsgTalk;
    text_box->set_depth(6);

    background = sprite_create_screen_named_sized(
        gfx_table->data_by_name(window_files.tiles), gfx_table->data_by_name(window_files.palette),
        128, 96, 256, 192, window_files.tiles, window_files.palette, CELL_SPRITE_SCROLL, 0);
    background->set_depth(0);
    background->scroll_t_step = -1;

    sub_diary = new (g_object_manager.pool[POOL_SUB_DIARY]) SubDiary;

    for (i = 0; i < SAVE_SLOT_COUNT; i++)
        slots[i] = slot_header_load(i);

    switch (this->mode) {
    case DIARY_SAVE_OR_LOAD:
        question_show(text_box);
        steps[0] = &DiaryScreen::text_wait;
        steps[1] = &DiaryScreen::question_answer;
        break;
    case DIARY_NEW_GAME_FILE:
        action = DIARY_ACTION_SAVE;
        slot_rows_build();
        break;
    case DIARY_LOAD:
        action = DIARY_ACTION_LOAD;
        slot_rows_build();
        break;
    }
}

/* The slot records, the cells and every child object; delete returns the node to its pool. */
DiaryScreen::~DiaryScreen()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(slots); i++)
        if (slots[i] != 0)
            delete slots[i];
    for (i = 0; i < ARRAY_COUNT(cells); i++)
        Cell::release(cells[i], 1);
    slot_rows_release();
    slot_close();
    delete sub_diary;
    CellSprite::destroy(background);
    delete fonts;
    delete touch;
    text_box->finish();
    delete text_box;
    delete gfx_table;
    delete[] gfx;
    game_clock_paused = 0;
}

/* The state callback steps[0]; its result is the update's. */
bool DiaryScreen::update()
{
    return (this->*steps[0])();
}

/* State: tick the text and stay. */
bool DiaryScreen::text_wait()
{
    text_update();
    return true;
}

/* When the text has finished, run the text-done handler steps[1] and finish the text box if it
 * asks; then tick the text box. */
void DiaryScreen::text_update()
{
    if (text_box->is_finished()) {
        bool done = false;

        if (steps[1]) {
            if ((this->*steps[1])())
                done = true;
        }
        if (done)
            text_box->finish();
    }
    text_box->update();
}

/* State: the Yes/No choice of the open label; Yes goes on by mode, No closes the label and shows
 * the slot rows again or, when the question was about saving, the opening question. */
bool DiaryScreen::yes_no_update()
{
    text_update();
    if (yes_no == 0) {
        if (open_label != 0)
            open_label->update();
        return true;
    }
    touch->update_gated();
    if (yes_no[0].tapped_get() == true) {
        text_box->finish();
        delete[] yes_no;
        yes_no = 0;
        touch->enabled_set(0);
        switch (mode) {
        case DIARY_SAVE_OR_LOAD:
        case DIARY_LOAD:
            if (action == DIARY_ACTION_SAVE) {
                saving_message_show();
            } else {
                message_show(text_box, MSG_DIARY_LOADING);
                steps[1] = &DiaryScreen::slot_load;
            }
            break;
        case DIARY_NEW_GAME_FILE:
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
            brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
            GameState::instance()->save_slot_set(slot);
            steps[0] = &DiaryScreen::exit_to_new_game;
            return true;
        }
    } else if (yes_no[1].tapped_get() == true) {
        text_box->finish();
        slot_close();
        switch (mode) {
        case DIARY_SAVE_OR_LOAD:
            if (action != DIARY_ACTION_SAVE)
                break;
            question_show(text_box);
            sub_diary->clear();
            steps[0] = &DiaryScreen::text_wait;
            steps[1] = &DiaryScreen::question_answer;
            return true;
        case DIARY_NEW_GAME_FILE:
        case DIARY_LOAD:
            break;
        }
        slot_rows_build();
        sub_diary->clear();
        return true;
    }
    yes_no_list_add();
    return true;
}

/* Put the Yes/No buttons and the open label on the widget list (their update). */
void DiaryScreen::yes_no_list_add()
{
    int i;

    if (yes_no != 0) {
        for (i = 0; i < DIARY_BUTTON_COUNT; i++)
            yes_no[i].update();
    }
    if (open_label != 0)
        open_label->update();
}

/* State: tick the text and queue the Yes/No choice and the open label. Nothing here moves on:
 * after MSG_DIARY_SAVE_FAILED or MSG_DIARY_LOAD_FAILED, whose text-done handler is callback_none,
 * the screen keeps the message until the game is reset. */
bool DiaryScreen::message_shown()
{
    text_update();
    yes_no_list_add();
    return true;
}

/* State: the slot rows; a chosen row opens its label and the Yes/No choice (in the new-game mode an
 * empty one is taken at once). */
bool DiaryScreen::slot_rows_update()
{
    signed char i;
    int msg;

    text_update();
    touch->update_gated();
    if (return_button->tapped_get() == true) {
        switch (mode) {
        case DIARY_SAVE_OR_LOAD:
            slot_rows_release();
            sub_diary->clear();
            question_show(text_box);
            steps[0] = &DiaryScreen::text_wait;
            steps[1] = &DiaryScreen::question_answer;
            break;
        case DIARY_NEW_GAME_FILE:
        case DIARY_LOAD:
            touch->enabled_set(0);
            slot_rows_list_add();
            brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 4, 1);
            brightness_fade_start(BRIGHTNESS_FADE_TO_WHITE, 4, 0);
            steps[0] = &DiaryScreen::exit_to_title;
        }
        return true;
    }
    for (i = 0; i < ARRAY_COUNT(slots); i++) {
        if (labels[i].chosen_get() != true)
            continue;
        slot = i;
        msg = 0;
        switch (mode) {
        case DIARY_SAVE_OR_LOAD:
        case DIARY_LOAD:
            msg = MSG_DIARY_LOAD_THIS_GAME;
            break;
        case DIARY_NEW_GAME_FILE:
            if (!labels[i].is_saved()) {
                touch->enabled_set(0);
                slot_rows_list_add();
                GameState::instance()->save_slot_set(slot);
                brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
                brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
                steps[0] = &DiaryScreen::exit_to_new_game;
                return true;
            }
            msg = MSG_DIARY_USE_THIS_FILE;
            break;
        }
        slot_rows_release();
        open_label = new ("Diary.cpp(470)") DiaryLabel(this, i, slots[i]);
        yes_no = DiaryButton::array_create(this);
        text_box->show_message_instant(MSG_BANK_DIARY, msg);
        steps[0] = &DiaryScreen::yes_no_update;
        steps[1] = &DiaryScreen::callback_none;
        return true;
    }
    slot_rows_list_add();
    return true;
}

/* Put the slot rows on the widget list: the two labels, the message row and the return button. */
void DiaryScreen::slot_rows_list_add()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(slots); i++)
        labels[i].update();
    message_row->update();
    return_button->update();
}

/* State: step the save job, with "Saving..." in the text box; a card error shows
 * MSG_DIARY_SAVE_FAILED, the end rereads the slot records and shows the saved slot's label and
 * MSG_DIARY_SAVED. The job gets DIARY_SAVE_FRAMES - 1 steps. */
bool DiaryScreen::save_update()
{
    static const char *saving_text[] = {"Saving", "Saving.", "Saving..", "Saving..."};
    static int saving_dots;
    GameState *game_state;
    int i;

    text_update();
    save_frames++;
    if (save_frames < DIARY_SAVE_FRAMES) {
        switch (save_job_update()) {
        case SAVE_JOB_RESULT_RUNNING:
            if (open_label != 0)
                open_label->update();
            saving_dots = save_frames / DIARY_SAVING_DOT_FRAMES % ARRAY_COUNT(saving_text);
            text_box->show_string(saving_text[saving_dots]);
            return true;
        case SAVE_JOB_RESULT_CARD_ERROR:
            text_box->finish();
            message_show(text_box, MSG_DIARY_SAVE_FAILED);
            steps[0] = &DiaryScreen::message_shown;
            return true;
        /* BUG: both records are replaced without deleting the old ones (the branch below for no
         * open label deletes first), so every finished save leaks two slot records of heap until
         * the game restarts. */
        case SAVE_JOB_RESULT_WRITTEN:
            for (i = 0; i < ARRAY_COUNT(slots); i++)
                slots[i] = slot_header_load(i);
            break;
        }
    }
    game_state = GameState::instance();
    if (game_state->is_new_game())
        game_state->continued_raise();
    if (open_label != 0) {
        open_label->refresh_date();
    } else {
        if (slots[game_state->save_slot_get()] != 0)
            delete slots[game_state->save_slot_get()];
        slots[game_state->save_slot_get()] = slot_header_load(game_state->save_slot_get());
        open_label = new ("Diary.cpp(578)")
            DiaryLabel(this, game_state->save_slot_get(), slots[game_state->save_slot_get()]);
        open_label->refresh_date();
    }
    text_box->finish();
    /* BUG: a save that takes longer than ten seconds freezes the game on "Saving..". The job is
     * given up at step DIARY_SAVE_FRAMES while a page is still being written; the text of
     * MSG_DIARY_SAVED is then read from the card, and that read waits forever for the backup lock,
     * which only the next save_backup_poll would release. A save normally takes six seconds, so
     * only a card that needs more than about 40 ms for each 256 bytes meets it. Switching the
     * console off at once can leave the slot's main page half written: "Data is corrupted". */
    message_show(text_box, MSG_DIARY_SAVED);
    open_label->update();
    steps[0] = &DiaryScreen::message_shown;
    steps[1] = &DiaryScreen::question_return;
    return true;
}

/* State: give the player the toolbar back, close the field menu and request the HUD on the upper
 * screen, then stay. */
bool DiaryScreen::field_return_request()
{
    owner->player_toolbar_rebuild();
    owner->player->menu_close_and_unlock();
    SceneRequest::begin(SCENE_HUD, 1);
    return true;
}

/* State: after the fades, to the title with the music stopped. */
bool DiaryScreen::exit_to_title()
{
    slot_rows_list_add();
    if (brightness_fade_active(1) || brightness_fade_active(0))
        return true;
    owner->exit_to(WORLD_SCENE_TITLE);
    sound_stop_sequence(1, SOUND_VOICE_BGM);
    return true;
}

/* State: after the fades, a new game's file chosen: the field starts with EVENT_WALK_THIS_WAY, the
 * new game's opening scene: the ship's passenger log, which asks for the gender, name and birthday,
 * then the shipwreck, then the question for the ranch's name. */
bool DiaryScreen::exit_to_new_game()
{
    if (open_label != 0)
        yes_no_list_add();
    else
        slot_rows_list_add();

    if (brightness_fade_active(1) || brightness_fade_active(0))
        return true;

    owner->start_event(EVENT_WALK_THIS_WAY, 0, 0, 0, 0, 0, 0, 0);
    return false;
}

/* State: after the fades, back to the world (WORLD_SCENE_FIELD_ENTRY, which requests the field). */
bool DiaryScreen::exit_to_world()
{
    yes_no_list_add();
    if (brightness_fade_active(1) || brightness_fade_active(0))
        return true;
    owner->exit_to(WORLD_SCENE_FIELD_ENTRY);
    return true;
}

/* The texts and the background. */
void DiaryScreen::render()
{
    fonts->draw_all();
    BillboardDrawList::instance()->submit(background);
}

/* Text-done handler of the opening question: save to the current slot (with its label and choice; a
 * new game's first save starts at once, without them), pick a slot, or close. */
bool DiaryScreen::question_answer()
{
    GameState *game_state = GameState::instance();
    int index;

    switch (text_box->choice_cursor_get()) {
    case DIARY_CHOICE_SAVE:
        action = DIARY_ACTION_SAVE;
        text_box->finish();
        game_state = GameState::instance();
        if (game_state->is_new_game()) {
            saving_message_show();
            return false;
        }
        touch->enabled_set(1);
        index = game_state->save_slot_get();
        if (slots[index] == 0)
            slots[game_state->save_slot_get()] = slot_header_load(game_state->save_slot_get());
        index = game_state->save_slot_get();
        if (slots[index] == 0) {
            message_show(text_box, MSG_DIARY_LOAD_FAILED);
            touch->enabled_set(0);
            steps[0] = &DiaryScreen::text_wait;
            steps[1] = &DiaryScreen::callback_none;
            return false;
        }
        open_label = new ("Diary.cpp(723)")
            DiaryLabel(this, game_state->save_slot_get(), slots[game_state->save_slot_get()]);
        yes_no = DiaryButton::array_create(this);
        text_box->show_message_instant(MSG_BANK_DIARY, MSG_DIARY_OVERWRITE);
        steps[0] = &DiaryScreen::yes_no_update;
        steps[1] = &DiaryScreen::callback_none;
        return false;
    case DIARY_CHOICE_LOAD:
        action = DIARY_ACTION_LOAD;
        text_box->finish();
        slot_rows_build();
        return false;
    case DIARY_CHOICE_GO_BACK:
        steps[0] = &DiaryScreen::field_return_request;
        break;
    }
    return true;
}

/* Text-done handler of the saving message: start the save job on the game's slot. */
bool DiaryScreen::save_start()
{
    save_frames = 0;
    save_job_start(GameState::instance()->save_slot_get());
    steps[0] = &DiaryScreen::save_update;
    steps[1] = &DiaryScreen::callback_none;
    return false;
}

/* Text-done handler: close the label and go back to the question. */
bool DiaryScreen::question_return()
{
    slot_close();
    sub_diary->clear();
    text_box->finish();
    question_show(text_box);
    steps[0] = &DiaryScreen::text_wait;
    steps[1] = &DiaryScreen::question_answer;
    return false;
}

/* Text-done handler of the load: load the slot. When only its Wi-Fi page is corrupted, write a
 * fresh page and go on; anything else shows MSG_DIARY_LOAD_FAILED. */
bool DiaryScreen::slot_load()
{
    text_box->finish();
    if (slot_load_request(slot)) {
        message_show(text_box, MSG_DIARY_LOADED);
        steps[1] = &DiaryScreen::exit_to_world_start;
    } else if (save_job.wifi_page_corrupt == true) {
        if (save_wifi_page_init(slot)) {
            message_show(text_box, MSG_DIARY_LOADED);
            steps[1] = &DiaryScreen::exit_to_world_start;
        } else {
            message_show(text_box, MSG_DIARY_LOAD_FAILED);
            steps[0] = &DiaryScreen::message_shown;
            steps[1] = &DiaryScreen::callback_none;
        }
    } else {
        message_show(text_box, MSG_DIARY_LOAD_FAILED);
        steps[0] = &DiaryScreen::message_shown;
        steps[1] = &DiaryScreen::callback_none;
    }
    return false;
}

/* Text-done handler: fade both screens to black, then the next state. */
bool DiaryScreen::exit_to_world_start()
{
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 1);
    brightness_fade_start(BRIGHTNESS_FADE_TO_BLACK, 4, 0);
    steps[0] = &DiaryScreen::exit_to_world;
    return true;
}

/* Build the slot rows: the two records (a failed read shows MSG_DIARY_LOAD_FAILED), the label
 * pair, the return button and the message row. */
bool DiaryScreen::slot_rows_build()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(slots); i++) {
        if (slots[i] == 0)
            slots[i] = slot_header_load(i);
        if (slots[i] == 0) {
            message_show(text_box, MSG_DIARY_LOAD_FAILED);
            touch->enabled_set(0);
            steps[0] = &DiaryScreen::text_wait;
            steps[1] = &DiaryScreen::callback_none;
            return false;
        }
    }
    labels = DiaryLabel::array_create(this, &slots[0]);
    return_button = new ("Diary.cpp(880)") DiaryReturnButton(this);
    message_row = new ("Diary.cpp(883)") DiaryMessageRow(this);
    steps[0] = &DiaryScreen::slot_rows_update;
    touch->enabled_set(1);
    return true;
}

/* Destroy the slot rows: the label pair, the return button and the message row. */
void DiaryScreen::slot_rows_release()
{
    if (labels != 0) {
        delete[] labels;
        labels = 0;
    }
    if (return_button != 0) {
        delete return_button;
        return_button = 0;
    }
    if (message_row != 0) {
        delete message_row;
        message_row = 0;
    }
}

/* Destroy the Yes/No choice and the open label. */
void DiaryScreen::slot_close()
{
    if (yes_no != 0) {
        delete[] yes_no;
        yes_no = 0;
    }
    if (open_label != 0) {
        delete open_label;
        open_label = 0;
    }
}

/* The four cells, the first (the cursor) at depth 3. */
void DiaryScreen::cells_build()
{
    static CellFiles cell_files[] = {
        {"diary_choice.NCBR", "diary_choice.NCLR", "diary_choice.NCER", "diary_choice.NANR"},
        {"diary_01.NCBR", "diary_01.NCLR", "diary_01.NCER", "diary_01.NANR"},
        {"diary_chara.NCBR", "diary_chara.NCLR", "diary_chara.NCER", "diary_chara.NANR"},
        {"diary_messe.NCBR", "diary_messe.NCLR", "diary_messe.NCER", "diary_messe.NANR"},
    };
    int i;

    for (i = 0; i < ARRAY_COUNT(cell_files); i++) {
        cells[i] = cell_create_data_animated(gfx_table->data_by_name(cell_files[i].tiles),
                                             gfx_table->data_by_name(cell_files[i].palette),
                                             gfx_table->data_by_name(cell_files[i].cells),
                                             gfx_table->data_by_name(cell_files[i].anims),
                                             cell_files[i].tiles, cell_files[i].palette,
                                             cell_files[i].cells, cell_files[i].anims, 0, 0);
    }
    cells[0]->set_depth(3);
}

/* Text-done handler that does nothing. */
bool DiaryScreen::callback_none()
{
    return false;
}

/* The saving message (MSG_DIARY_SAVING); when its text is done the save starts (save_start). */
void DiaryScreen::saving_message_show()
{
    message_show(text_box, MSG_DIARY_SAVING);
    steps[0] = &DiaryScreen::message_shown;
    steps[1] = &DiaryScreen::save_start;
}

/* The fonts. */
FontManager *DiaryScreen::fonts_get()
{
    return fonts;
}

/* The table of pictures. */
XbbTable *DiaryScreen::gfx_table_get()
{
    return gfx_table;
}

TouchManager *DiaryScreen::touch_get()
{
    return touch;
}

/* Allocate a slot record and load the save slot's header into it (save_slot_record_read): a card
 * error gives 0, an empty slot a cleared record, an occupied one the data if it checks; anything
 * else is cleared and marked SAVE_SLOT_CORRUPTED. */
SaveSlotRecord *DiaryScreen::slot_header_load(int index)
{
    SaveSlotRecord *record = new ("Diary.cpp(1044)") SaveSlotRecord;

    switch (save_slot_record_read(index, record, sizeof(SaveSlotRecord))) {
    case SAVE_LOAD_OK:
        if (slot_record_check(record))
            return record;
        break;
    case SAVE_LOAD_BAD_TAG:
        MI_CpuFill8(record, 0, sizeof(SaveSlotRecord));
        return record;
    case SAVE_LOAD_CARD_ERROR:
        delete record;
        return 0;
    case SAVE_LOAD_BAD_CHECKSUM:
        break;
    }
    MI_CpuFill8(record, 0, sizeof(SaveSlotRecord));
    record->status = SAVE_SLOT_CORRUPTED;
    return record;
}

/* A slot record is valid when its own check passes and its sub-diary summary checks
 * too. */
bool DiaryScreen::slot_record_check(SaveSlotRecord *record)
{
    if (DiaryLabel::slot_record_is_valid(record)) {
        if (SubDiary::summary_check(&record->summary))
            return true;
    }
    return false;
}

/* The screen's mode (DiaryMode). */
u8 DiaryScreen::mode_get()
{
    return mode;
}

/* Clear the cursor cell of the slot label that is not `label` (the first one unless it is `label`),
 * and return the cursor cell. */
Cell *DiaryScreen::cursor_take(DiaryLabel *label)
{
    DiaryLabel *cursor = labels;

    if (cursor == label)
        cursor++;
    cursor->clear_cursor();
    return cells[0];
}

/* The upper screen the diary draws on. */
SubDiary *DiaryScreen::sub_diary_get()
{
    return sub_diary;
}

/* Show a DiaryMessageId in the talk text box. */
void DiaryScreen::message_show(MsgTalk *text_box, DiaryMessageId id)
{
    text_box->show_message_typed_fast(MSG_BANK_DIARY, id);
}

/* Ask the opening question: save, load or go back. */
void DiaryScreen::question_show(MsgTalk *text_box)
{
    text_box->show_message_choices(MSG_BANK_DIARY, MSG_DIARY_SAVE_OR_LOAD, MSG_MODE_TYPED,
                                   MSG_BANK_DIARY, MSG_DIARY_SAVE, MSG_DIARY_LOAD,
                                   MSG_DIARY_GO_BACK, -1);
}

/* Load slot `slot` (save_slot_load): a slot that does not read gives 0; a loaded one raises the
 * game state's `continued` flag when it is clear; then the game state records the slot and 1 is
 * returned. */
bool DiaryScreen::slot_load_request(int slot)
{
    GameState *game_state = GameState::instance();

    switch (save_slot_load(slot)) {
    case SAVE_LOAD_OK:
        if (game_state->is_new_game())
            game_state->continued_raise();
        break;
    case SAVE_LOAD_CARD_ERROR:
    case SAVE_LOAD_BAD_CHECKSUM:
    case SAVE_LOAD_BAD_TAG:
        return false;
    }
    game_state->save_slot_set(slot);
    return true;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_0216bd10;
