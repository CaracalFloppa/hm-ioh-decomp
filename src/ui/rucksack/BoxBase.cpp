/* BoxBase.cpp: the base class of the item boxes.
 */
#include "system/filesystem/File.hpp"
#include "ui/rucksack/BoxBase.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/input/input.hpp"

#include "ui/rucksack/box_drag_cell.hpp"
#include "ui/rucksack/console_return_button.hpp"
#include "ui/rucksack/console_touch_keys.hpp"
#include "ui/rucksack/item_cell.hpp"
#include "ui/rucksack/storage_cell.hpp"

// --------------------
// DATA
// --------------------

/* The boxes' return button. */
static const ConsoleReturnButtonDesc sBoxReturnButton = {12, CONSOLE_TOUCH_KEY_RETURN, 224, 168};

// --------------------
// FUNCTIONS
// --------------------

/* `with_return` adds the return button. */
BoxBase::BoxBase(FieldScene *scene, ConsoleKind kind, int with_return) : ConsoleBase(scene, kind)
{
    gfx_table = 0;
    gfx = 0;
    if (with_return != 0) {
        return_button_create(this, &sBoxReturnButton);
    }
}

BoxBase::~BoxBase()
{
    if (gfx_table != 0) {
        delete[] gfx;
        delete gfx_table;
    }
}

/* The message, the keys, then ConsoleBase's update. */
bool BoxBase::update()
{
    message_run();
    handle_keys();
    ConsoleBase::update();
    return true;
}

/* Show choice message `message` (from message bank `bank`); the console waits for it. */
void BoxBase::question_show(int message, MessageBank bank)
{
    input_enabled_set(0);
    MsgTalk *text_box = text_box_get();
    text_box->show_message_choices(bank, message, MSG_MODE_TYPED, MSG_BANK_CHOICES, MSG_CHOICE_YES,
                                   MSG_CHOICE_NO, -1, -1);
    ready_set(0);
}

/* Keys for the held cell: A moves its item across, B drops it, R, L, X or Y toggle the hold. Not
 * while a drag runs. */
void BoxBase::handle_keys()
{
    ItemCell *held;
    unsigned short keys;

    held = held_get();
    if (held == 0) {
        return;
    }
    if (drag_get() != 0) {
        return;
    }
    keys = g_keys_pressed;
    if ((keys & PAD_BUTTON_A) != 0) {
        if (held_get()->item_id_get() == -1) {
            return;
        }
        held = held_get();
        static_cast<StorageCell *>(held)->held_move_across();
        return;
    }
    if ((keys & PAD_BUTTON_B) != 0) {
        drop_held(0, 1);
        return;
    }
    if ((keys & (PAD_BUTTON_R | PAD_BUTTON_L | PAD_BUTTON_X | PAD_BUTTON_Y)) == 0) {
        return;
    }
    held_get()->hold_toggle();
}

/* make_drag; the drag cell of `cell`'s item. */
ItemCell *BoxBase::make_drag(ItemCell *cell)
{
    return new ("BoxBase.cpp(123)") BoxDragCell(cell);
}

XbbTable *BoxBase::gfx_table_get()
{
    return gfx_table;
}

/* Load the console .bin at `path` (dropping the one loaded before) and build the table of its
 * files. */
void BoxBase::gfx_load(const char *path)
{
    if (gfx_table != 0) {
        delete[] gfx;
        delete gfx_table;
    }
    File file;
    file.open(path);
    gfx = new ("BoxBase.cpp(146)") u8[file.length()];
    file.read(file.length(), gfx);
    gfx_table = new ("BoxBase.cpp(149)") XbbTable(gfx);
}
