/* ConsoleBase.cpp: the base class of the menu consoles (the background, the return button, the two
 * trunks of item pages, the held and dragged item cells, the touch manager and the text box they
 * share).
 *
 * The class is in ui/rucksack/ConsoleBase.hpp.
 */
#include "ui/rucksack/ConsoleBase.hpp"

#include "common/heap.h"
#include "common/message_ids.hpp"
#include "common/types.h"

#include "game/field/Game.hpp"
#include "game/field/scene_request.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sprite/cell.hpp"
#include "system/text/MsgTalk.hpp"

#include "ui/rucksack/console_background.hpp"
#include "ui/rucksack/console_return_button.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"
#include "ui/rucksack/item_cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The base of BoxBase and of the rucksack console (Ruck). */
ConsoleBase::ConsoleBase(FieldScene *scene, ConsoleKind kind)
{
    this->scene = scene;
    this->kind = kind;
    ready = true;
    trunk = 0;
    partner_trunk = 0;
    return_button = 0;
    held = 0;
    drag = 0;
    touch = new ("ConsoleBase.cpp(43)") TouchManager;
    item_gfx = new ("ConsoleBase.cpp(46)") XbbArcManager("rom/pics/item/item.bin");
    text_box = new ("ConsoleBase.cpp(49)") MsgTalk;
    text_box->set_depth(21);
    hold_circle = cell_create_files(
        "rom/pics/console/bin/choice_circle.NCBR", "rom/pics/console/bin/choice_circle.NCLR",
        "rom/pics/console/bin/choice_circle.NCER", "rom/pics/console/bin/choice_circle.NANR", 0, 0);
    count_digit = console_count_digit_sprite(0, 0, 0);
    background = new ("ConsoleBase.cpp(64)") ConsoleBackground(this);
}

/* Delete the background, the return button, the drag, both trunks, the touch manager and the item
 * pictures, finish and delete the text box, release the two sprites and give the scene its toolbar
 * back. */
ConsoleBase::~ConsoleBase()
{
    delete background;
    delete return_button;
    if (drag != 0) {
        drag_end();
    }
    /* The trunks go before player_toolbar_rebuild: their pages write the cells and the selected
     * tool slot back to GameState, where player_toolbar_rebuild reads them. */
    delete trunk;
    delete partner_trunk;
    delete touch;
    delete item_gfx;
    text_box->finish();
    delete text_box;
    Cell::release(hold_circle, 0);
    Cell::release(count_digit, 0);
    scene->player_toolbar_rebuild();
    scene->player->menu_close_and_unlock();
}

/* Drop the item pictures no longer used, run the touch manager, update both trunks, the return
 * button and the drag; returns 1. */
bool ConsoleBase::update()
{
    item_gfx->remove_inactive();
    touch->update_gated();
    if (trunk != 0) {
        trunk->update();
    }
    if (partner_trunk != 0) {
        partner_trunk->update();
    }
    if (return_button != 0) {
        return_button->update();
    }
    if (drag != 0) {
        drag->update();
    }
    return true;
}

/* Render the background, both trunks and the drag. */
void ConsoleBase::render()
{
    background->render();
    if (trunk != 0) {
        trunk->render();
    }
    if (partner_trunk != 0) {
        partner_trunk->render();
    }
    if (drag == 0) {
        return;
    }
    drag->render();
}

/* Hold `cell` (detail_show() first), dropping the cell held before, and put the hold circle on
 * it. */
void ConsoleBase::hold_one(ItemCell *cell)
{
    detail_show(cell);
    if (held != 0) {
        held->hold_end();
    }
    held = cell;
    cell->hold_one(hold_circle);
}

/* As hold_one but the whole stack, with detail_show() only when `update_detail` is set; the rest is
 * skipped when `cell` is already held, unless `force`. */
void ConsoleBase::hold_all(ItemCell *cell, bool force, bool update_detail)
{
    if (update_detail) {
        detail_show(cell);
    }
    if (!force && cell == held) {
        return;
    }
    if (held != 0) {
        held->hold_end();
    }
    held = cell;
    cell->hold_all(hold_circle);
}

/* Drop the held cell (detail_clear() first when `update_detail` is set); refused while a message
 * shows unless `force`. Returns 1 when a cell was dropped. */
bool ConsoleBase::drop_held(bool force, bool update_detail)
{
    if (!ready && !force)
        return false;
    if (update_detail)
        detail_clear();
    if (held == 0)
        return false;
    held->hold_end();
    held = 0;
    return true;
}

/* Start a drag of `cell`. */
void ConsoleBase::drag_begin(ItemCell *cell)
{
    drag = make_drag(cell);
}

/* End the drag: release it, then delete it. */
void ConsoleBase::drag_end()
{
    drag->drag_finish();
    delete drag;
    drag = 0;
}

/* Run the text box; when its message is finished and message_done() agrees,
 * close it and make the console ready again. */
void ConsoleBase::message_run()
{
    if (text_box->is_finished()) {
        if (message_done()) {
            text_box->finish();
            input_enabled_set(1);
            ready = true;
        }
    }
    text_box->update();
}

/* Show MSG_BANK_FIELD message `id`; the console waits for it. */
void ConsoleBase::message_show(int id)
{
    input_enabled_set(0);
    text_box->show_message_typed_fast(MSG_BANK_FIELD, id);
    ready = false;
}

/* Leave when ready. */
void ConsoleBase::back()
{
    if (ready) {
        leave();
    }
}

/* Pass `enabled` to the touch manager, the drag and both trunks. */
void ConsoleBase::input_enabled_set(int enabled)
{
    touch->enabled_set(enabled);
    if (drag != 0) {
        drag->enabled_set(enabled);
    }
    if (trunk != 0) {
        trunk->cells_enabled_set(enabled);
    }
    if (partner_trunk != 0) {
        partner_trunk->cells_enabled_set(enabled);
    }
}

/* End the drag, delete both trunks, reset the touch manager and the item pictures, then re-register
 * the background and place the return button. */
void ConsoleBase::rebuild()
{
    if (drag != 0) {
        drag_end();
        drag = 0;
    }
    if (trunk != 0) {
        delete trunk;
        trunk = 0;
    }
    if (partner_trunk != 0) {
        delete partner_trunk;
        partner_trunk = 0;
    }
    touch->reset();
    item_gfx->reset();
    background->touch_register();
    return_button->touch_register();
}

/* Leave the console: to the HUD in the open field, or, when a scripted field mode runs, back to
 * the festival's or tutorial's title card, with the page and title it was opened with. */
void ConsoleBase::leave()
{
    input_enabled_set(0);
    if (scene->field_mode == FIELD_MODE_NONE) {
        SceneRequest::begin(SCENE_HUD, 1);
        return;
    }
    int page = SceneRequest::committed_page();
    int title = SceneRequest::committed_title();
    SceneRequest::submit(SCENE_SUB_EVENT, page, title, 1);
}

u8 ConsoleBase::kind_get()
{
    return kind;
}

ConsoleTrunk *ConsoleBase::trunk_get()
{
    return trunk;
}

/* Replace the trunk, deleting the old one. */
void ConsoleBase::trunk_set(ConsoleTrunk *trunk)
{
    if (this->trunk != 0) {
        delete this->trunk;
        this->trunk = 0;
    }
    this->trunk = trunk;
}

ConsoleTrunk *ConsoleBase::partner_trunk_get()
{
    return partner_trunk;
}

/* Replace the second trunk, deleting the old one. */
void ConsoleBase::partner_trunk_set(ConsoleTrunk *trunk)
{
    if (partner_trunk != 0) {
        delete partner_trunk;
        partner_trunk = 0;
    }
    partner_trunk = trunk;
}

bool ConsoleBase::message_done()
{
    return true;
}

bool ConsoleBase::ready_get()
{
    return ready;
}

void ConsoleBase::ready_set(bool ready)
{
    this->ready = ready;
}

FieldScene *ConsoleBase::scene_get()
{
    return scene;
}

TouchManager *ConsoleBase::touch_get()
{
    return touch;
}

XbbArcManager *ConsoleBase::item_gfx_get()
{
    return item_gfx;
}

ItemCell *ConsoleBase::held_get()
{
    return held;
}

ItemCell *ConsoleBase::drag_get()
{
    return drag;
}

MsgTalk *ConsoleBase::text_box_get()
{
    return text_box;
}

/* No drag. */
ItemCell *ConsoleBase::make_drag(ItemCell *cell)
{
    return 0;
}

/* Create the return button from the descriptor `desc`. */
void ConsoleBase::return_button_create(ConsoleBase *owner, const ConsoleReturnButtonDesc *desc)
{
    return_button = new ("ConsoleBase.cpp(511)") ConsoleReturnButton(owner, desc);
}
