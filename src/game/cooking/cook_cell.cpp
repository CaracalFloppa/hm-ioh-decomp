/* cook_cell.cpp: the cook console's page cell, the base of the rucksack, equipment and refrigerator
 * pages' cells: tapped, it goes to the slot of its item (or the first free one) and gets a check
 * sprite.
 *
 * The class is in game/cooking/cook_cell.hpp. */
#include "game/cooking/cook_cell.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/message_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/cooking/BoxCook.hpp"
#include "game/cooking/BoxItemCook.hpp"
#include "game/cooking/cook_pane.hpp"
#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/xbb_table.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/BoxBase.hpp"

// --------------------
// FUNCTIONS
// --------------------

CookCell::CookCell()
{
    slot = 0;
    check_sprite = 0;
}

CookCell::~CookCell()
{
    if (check_sprite != 0)
        CellSprite::destroy(check_sprite);
}

/* The check sprite over the cell, then the cell. */
void CookCell::render()
{
    if (check_sprite != 0)
        BillboardDrawList::instance()->submit(check_sprite);
    ItemCell::render();
}

/* Tapped. Only food and goods go in; anything else is "not an ingredient". A checked cell leaves
 * its slot, unless the recipe needs its item: then it stays and the panel shows it.
 * Otherwise it goes to the slot where the recipe shows its item, else to a slot that holds a cell
 * of the same item (that cell leaves), else to the first free slot, if one is left. */
void CookCell::press()
{
    BoxCook *console;
    ItemClass item_class;
    int item_id;
    CookPane *pane;

    if (!press_gate())
        return;
    console = static_cast<BoxCook *>(console_get());
    item_class = item_stack()->item_class();
    if (item_class != ITEM_CLASS_FOOD && item_class != ITEM_CLASS_GOODS) {
        sound_play(SEQ_WARNING, SOUND_VOICE_SE);
        console->detail_clear();
        console->message_show(MSG_FIELD_COOK_NOT_AN_INGREDIENT);
        return;
    }
    item_id = item_id_get();
    pane = console->pane_get();
    if (check_sprite != 0) {
        if (slot->remove())
            return;
        console->detail_show(this);
        return;
    }
    if (pane->has_recipe_item(item_id)) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        pane->recipe_cell_swap(this);
        return;
    }
    if (pane->has_held_item(item_id)) {
        sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
        pane->held_cell_swap(this);
        return;
    }
    if (!pane->has_room()) {
        console->detail_clear();
        console->message_show(MSG_FIELD_COOK_RECIPE_FULL);
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    pane->cell_put(this);
}

void CookCell::outside()
{
}

void CookCell::not_touching()
{
}

/* Out of its slot: the console drops it, and the check sprite goes. */
void CookCell::detach()
{
    console_get()->detail_clear();
    CellSprite::destroy(check_sprite);
    check_sprite = 0;
    slot = 0;
}

/* Into `slot`; an unchecked cell gets the check sprite over it, two layers up, and the console
 * holds it. */
void CookCell::attach(BoxItemCook *slot)
{
    static TileFiles files = {"cook02_check.NCBR", "cook02_00.NCLR"};

    this->slot = slot;
    if (check_sprite != 0)
        return;
    XbbTable *gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();
    NNSG2dBinaryFileHeader *cells =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files.tiles));
    NNSG2dBinaryFileHeader *palette =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(files.palette));
    short x = slot_x();
    short y = slot_y();
    check_sprite =
        sprite_create_screen_named(cells, palette, x, y, files.tiles, files.palette, 0, 0);
    check_sprite->set_depth(depth() + 2);
    console_get()->detail_show(this);
}
