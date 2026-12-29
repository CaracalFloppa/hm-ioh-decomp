/* Diary.hpp: DiaryScreen (Diary.cpp), the diary: the screen that saves and loads the game and,
 * for a new game, picks the save file. */
#ifndef IOH_DIARY_H
#define IOH_DIARY_H

#include "common/message_ids.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/input/TouchManager.hpp"
#include "system/objects/object_node.hpp"
#include "system/save/save_data.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/MsgTalk.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/diary/diary_return_button.hpp"
#include "ui/diary/DiaryButton.hpp"
#include "ui/diary/DiaryLabel.hpp"
#include "ui/diary/SubDiary.hpp"

/* Both count DiaryScreen::save_update's steps, one a frame (1/30 s). */
#define DIARY_SAVE_FRAMES 300      /* a save job still running at this step is given up */
#define DIARY_SAVING_DOT_FRAMES 20 /* the "Saving..." text grows a dot every this many steps */

struct DiaryScreen;
struct DiaryReturnButton;
/* A screen-state callback is a pointer to a DiaryScreen member function. */
typedef bool (DiaryScreen::*DiaryCallback)();

struct FontManager; /* system/text/FontManager.hpp; a pointer is enough here. */

struct DiaryMessageRow; /* ui/diary/diary_message_row.hpp */

/* DiaryScreen's mode, one for each of the scene requests SCENE_DIARY .. SCENE_DIARY_LOAD. */
enum DiaryMode {
    /* the field's diary: save or load (MSG_DIARY_SAVE_OR_LOAD) */
    DIARY_SAVE_OR_LOAD,
    /* a new game's file (MSG_DIARY_WHICH_FILE): an empty slot is taken at once, a used one asks
     * whether to use it and overwrite its game at the next save (MSG_DIARY_USE_THIS_FILE); the slot
     * goes to GameState::save_slot_set and the screen closes to the field; Back exits to the
     * title */
    DIARY_NEW_GAME_FILE,
    /* pick a game to load (MSG_DIARY_SELECT_GAME_TO_LOAD; an empty slot buzzes SEQ_WARNING); Back
     * exits to the title */
    DIARY_LOAD
};

/* The field diary's question (DiaryScreen::question_show, MSG_DIARY_SAVE_OR_LOAD): its choices in
 * order. */
enum DiaryChoice {
    DIARY_CHOICE_SAVE,
    DIARY_CHOICE_LOAD,
    DIARY_CHOICE_GO_BACK,
};

/* What a picked slot is for (DiaryScreen::action): a new game's file is one to save into. */
enum DiaryAction {
    DIARY_ACTION_SAVE,
    DIARY_ACTION_LOAD,
};

/* The Save/Load screen, an ObjectNode that keeps ObjectNode's vblank. update runs the state
 * callback steps[0]; a state changes the screen's state by storing other member functions in
 * steps. */
struct DiaryScreen : ObjectNode {
    DiaryScreen(struct FieldScene *owner, u8 mode);
    virtual ~DiaryScreen();
    virtual bool update(); /* the state callback steps[0] */
    virtual void render(); /* the texts and the background */
    bool text_wait();      /* state: tick the text */
    void text_update();
    bool yes_no_update();
    void yes_no_list_add(); /* the Yes/No buttons and the open label */
    bool message_shown();
    bool slot_rows_update();
    void slot_rows_list_add(); /* the labels, message row and return button */
    bool save_update();        /* state: the save job, "Saving..." */
    bool field_return_request();
    bool exit_to_title();
    bool exit_to_new_game();
    bool exit_to_world();
    bool question_answer();
    bool save_start(); /* start the save job */
    bool question_return();
    bool slot_load();
    bool exit_to_world_start();
    bool slot_rows_build();
    void slot_rows_release();
    void slot_close();
    void cells_build();
    bool callback_none();
    void saving_message_show();
    FontManager *fonts_get();
    XbbTable *gfx_table_get();
    TouchManager *touch_get();
    SaveSlotRecord *slot_header_load(int index);
    u8 mode_get();
    /* Clear the cursor of the slot label that is not `label`; the cursor cell. */
    Cell *cursor_take(DiaryLabel *label);
    SubDiary *sub_diary_get();
    /* The slot record's own check and its sub-diary summary's (TitleMain calls it too). */
    static bool slot_record_check(SaveSlotRecord *record);
    static void message_show(MsgTalk *text_box, DiaryMessageId id); /* typed out */
    static void question_show(MsgTalk *text_box); /* the opening question: Save, Load or Go back */
    /* Load slot `slot`; 0 when it does not read, else the slot is recorded in the game state. */
    static bool slot_load_request(int slot);

    u8 mode;                /* DiaryMode */
    u8 action;              /* a DiaryAction */
    s8 slot;                /* the chosen slot, -1 none */
    u16 save_frames;        /* the frames the save job has run */
    DiaryLabel *open_label; /* the chosen slot's label, over the Yes/No buttons */
    DiaryLabel *labels;     /* the two slots' labels */
    struct DiaryReturnButton *return_button;
    DiaryButton *yes_no;          /* the Yes and the No button */
    DiaryMessageRow *message_row; /* the mode's message above the slots */
    u8 *gfx;                      /* the screen's .bin of pictures */
    XbbTable *gfx_table;
    TouchManager *touch;
    FontManager *fonts;
    MsgTalk *text_box;
    struct FieldScene *owner;
    SaveSlotRecord *slots[SAVE_SLOT_COUNT];
    CellSprite *background; /* the screen's background picture, drawn as a billboard */
    Cell *cells[4];         /* cells_build's four; [0] is the cursor (cursor_take) */
    DiaryCallback steps[2]; /* [0] state tick, [1] text-done handler */
    SubDiary *sub_diary;    /* the upper screen (ui/diary/SubDiary.hpp) */
};

IOH_CHECK_OFFSET(DiaryScreen, release, 0x10);
IOH_CHECK_OFFSET(DiaryScreen, mode, 0x11);
IOH_CHECK_OFFSET(DiaryScreen, action, 0x12);
IOH_CHECK_OFFSET(DiaryScreen, slot, 0x13);
IOH_CHECK_OFFSET(DiaryScreen, save_frames, 0x14);
IOH_CHECK_OFFSET(DiaryScreen, open_label, 0x18);
IOH_CHECK_OFFSET(DiaryScreen, labels, 0x1C);
IOH_CHECK_OFFSET(DiaryScreen, return_button, 0x20);
IOH_CHECK_OFFSET(DiaryScreen, yes_no, 0x24);
IOH_CHECK_OFFSET(DiaryScreen, message_row, 0x28);
IOH_CHECK_OFFSET(DiaryScreen, gfx, 0x2C);
IOH_CHECK_OFFSET(DiaryScreen, gfx_table, 0x30);
IOH_CHECK_OFFSET(DiaryScreen, touch, 0x34);
IOH_CHECK_OFFSET(DiaryScreen, fonts, 0x38);
IOH_CHECK_OFFSET(DiaryScreen, text_box, 0x3C);
IOH_CHECK_OFFSET(DiaryScreen, owner, 0x40);
IOH_CHECK_OFFSET(DiaryScreen, slots, 0x44);
IOH_CHECK_OFFSET(DiaryScreen, background, 0x4C);
IOH_CHECK_OFFSET(DiaryScreen, cells, 0x50);
IOH_CHECK_OFFSET(DiaryScreen, steps, 0x60);
IOH_CHECK_OFFSET(DiaryScreen, sub_diary, 0x70);
IOH_CHECK_SIZE(DiaryScreen, 0x74);

#endif
