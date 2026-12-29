/* box_trunk_storage.cpp: a storage box's trunk (the four boxes and the Quality Improver):
 * BoxTrunkStorage, a ConsoleTrunk of BoxPages with the background, the box's picture, its title and
 * the page counter. The class is in ui/rucksack/box_trunk_storage.hpp. */
#include "ui/rucksack/box_trunk_storage.hpp"

#include <string.h>

#include "common/language.hpp"
#include "common/message_ids.hpp"

#include "game/items/item_containers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite.hpp"

#include "ui/rucksack/BoxBase.hpp"
#include "ui/rucksack/BoxPage.hpp"
#include "ui/rucksack/console_kind.hpp"
#include "ui/rucksack/console_sprites.hpp"
#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsolePage.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The order of the storage boxes' own texts of a box message (MSG_FIELD_NO_ROOM_IN_BOX,
 * MSG_FIELD_NOT_FOR_BOX): box_message_id's offset from the first. */
enum BoxMessageText {
    BOX_TEXT_TOOL_BOX,
    BOX_TEXT_CABINET,
    BOX_TEXT_REFRIGERATOR,
    BOX_TEXT_BEAUTY_BOX,
};

/* title_name's file digits: under_title0<kind + 1> for the four storage boxes, under_title07 for
 * the Quality Improver (under_title06 is the Wonderful console's tool view:
 * suteki_background.cpp). */
#define BOX_TITLE_FIRST_DIGIT '1'
#define QUALITY_IMPROVER_TITLE_DIGIT '7'

// --------------------
// FUNCTIONS
// --------------------

/* Constructor; BoxTool makes it. */
BoxTrunkStorage::BoxTrunkStorage(ConsoleBase *console, StorageUpgrade level, int material)
    : ConsoleTrunk(console, CONSOLE_TRUNK_LOWER)
{
    static CellFiles board_files = {
        "tbox_board.NCBR",
        "tbox_board.NCLR",
        "tbox_board.NCER",
        "tbox_board.NANR",
    };
    u8 count;
    int i;
    int kind;
    XbbTable *gfx_table;

    count = storage_page_count(level);
    page_array_create(count);
    box_pages = BoxPage::array_create(this, count);
    for (i = 0; i < count; i++)
        page_append(&box_pages[i]);
    page_get(0)->cells_activate();

    kind = console_get()->kind_get();
    gfx_table = static_cast<BoxBase *>(console_get())->gfx_table_get();

    board = cell_create_data_animated(
        gfx_table->data_by_name(board_files.tiles), gfx_table->data_by_name(board_files.palette),
        gfx_table->data_by_name(board_files.cells), gfx_table->data_by_name(board_files.anims),
        board_files.tiles, board_files.palette, board_files.cells, board_files.anims, 128, 96);
    board->set_depth(9);
    board->sequence_set(board_sequence(kind));

    box_picture = cell_create_data_animated(
        gfx_table->data_by_name(box_picture_name(kind, material, CELL_FILE_TILES)),
        gfx_table->data_by_name(box_picture_name(kind, material, CELL_FILE_PALETTE)),
        gfx_table->data_by_name(box_picture_name(kind, material, CELL_FILE_CELLS)),
        gfx_table->data_by_name(box_picture_name(kind, material, CELL_FILE_ANIMS)),
        box_picture_name(kind, material, CELL_FILE_TILES),
        box_picture_name(kind, material, CELL_FILE_PALETTE),
        box_picture_name(kind, material, CELL_FILE_CELLS),
        box_picture_name(kind, material, CELL_FILE_ANIMS), 128, 96);
    box_picture->set_depth(10);

    title = sprite_create_screen(title_name(kind), "rom/pics/console/bin/under_title00.NCLR", 64,
                                 176, 0);
    title->set_depth(11);
    arrows_create(13, 128);
    page_digits_create();
}

BoxTrunkStorage::~BoxTrunkStorage()
{
    int i;

    for (i = 0; i < ARRAY_COUNT(page_digits); i++)
        Cell::release(page_digits[i], 0);
    delete[] box_pages;
    CellSprite::destroy(title);
    Cell::release(board, 1);
    Cell::release(box_picture, 1);
}

/* Draw the page counter, the background and the box's picture, then the shown page. */
bool BoxTrunkStorage::update()
{
    int number;
    WidgetList *list;

    list = WidgetList::instance();
    number = page_index_get() + 1;
    if (number / 10 != 0) {
        page_digits[PAGE_DIGIT_PAGE_TENS]->sequence_set(number / 10);
        list->add(page_digits[PAGE_DIGIT_PAGE_TENS]);
    }
    page_digits[PAGE_DIGIT_PAGE_ONES]->sequence_set(number % 10);
    list->add(page_digits[PAGE_DIGIT_PAGE_ONES]);
    list->add(page_digits[PAGE_DIGIT_SLASH]);
    list->add(page_digits[PAGE_DIGIT_COUNT_ONES]);
    number = page_count_get();
    if (number / 10 != 0)
        list->add(page_digits[PAGE_DIGIT_COUNT_TENS]);
    list->add(board);
    list->add(box_picture);
    ConsoleTrunk::update();
    return true;
}

/* The title, then the shown page. */
void BoxTrunkStorage::render()
{
    BillboardDrawList::instance()->submit(title);
    ConsoleTrunk::render();
}

/* Open the console's message for `id`; the two messages that name the storage box have one text
 * per box kind, and each of the four messages here has a text of its own for the Quality
 * Improver. */
void BoxTrunkStorage::box_message_show(unsigned int id)
{
    ConsoleBase *console = console_get();
    int kind = console->kind_get();

    switch (id) {
    case MSG_FIELD_NOT_FOR_BOX:
        if (kind == CONSOLE_KIND_QUALITY_IMPROVER)
            id = MSG_FIELD_NOT_FOR_IMPROVER;
        else
            id = box_message_id(id, kind);
        break;
    case MSG_FIELD_NO_ROOM_IN_BOX:
        if (kind == CONSOLE_KIND_QUALITY_IMPROVER)
            id = MSG_FIELD_IMPROVER_SLOTS_FULL;
        else
            id = box_message_id(id, kind);
        break;
    case MSG_FIELD_NO_ROOM_IN_RUCKSACK:
        if (kind == CONSOLE_KIND_QUALITY_IMPROVER)
            id = MSG_FIELD_IMPROVER_RUCKSACK_FULL;
        break;
    case MSG_FIELD_CANNOT_PUT_HERE:
        if (kind == CONSOLE_KIND_QUALITY_IMPROVER)
            id = MSG_FIELD_IMPROVER_CANNOT_MOVE;
        break;
    }
    console->message_show(id);
}

/* The page counter's five cells: page tens, page ones, the slash, count tens,
 * count ones. */
void BoxTrunkStorage::page_digits_create()
{
    int count;
    u8 i;

    count = page_count_get();
    for (i = 0; i < ARRAY_COUNT(page_digits); i++)
        page_digits[i] = console_page_digit_sprite(13, page_digit_x(i, count), 176);
    page_digits[PAGE_DIGIT_PAGE_TENS]->sequence_set(0);
    page_digits[PAGE_DIGIT_PAGE_ONES]->sequence_set(1);
    page_digits[PAGE_DIGIT_SLASH]->sequence_set(PAGE_DIGIT_SEQ_SLASH);
    page_digits[PAGE_DIGIT_COUNT_TENS]->sequence_set(count / 10);
    page_digits[PAGE_DIGIT_COUNT_ONES]->sequence_set(count % 10);
}

/* Whether an item of class `item_class` (ItemClass) goes in this box (an empty
 * stack always). */
bool BoxTrunkStorage::accepts(int item_class)
{
    bool result;

    if (item_class == ITEM_CLASS_NONE)
        return true;
    result = false;
    switch (console_get()->kind_get()) {
    case CONSOLE_KIND_TOOL_BOX:
        if (item_class == ITEM_CLASS_TOOL || item_class == ITEM_CLASS_SUPPLY)
            result = true;
        break;
    case CONSOLE_KIND_REFRIGERATOR:
        if (item_class == ITEM_CLASS_FOOD)
            result = true;
        break;
    case CONSOLE_KIND_CABINET:
        if (item_class == ITEM_CLASS_GOODS)
            result = true;
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        if (item_class == ITEM_CLASS_ACCESSORY)
            result = true;
        break;
    case CONSOLE_KIND_QUALITY_IMPROVER:
        result = item_class_is_graded(item_class);
        break;
    }
    return result;
}

/* Message `id`'s text for box kind `kind` (0-3). */
int BoxTrunkStorage::box_message_id(unsigned int id, u8 kind)
{
    int offset = 0;

    switch (kind) {
    case CONSOLE_KIND_TOOL_BOX:
        break;
    case CONSOLE_KIND_REFRIGERATOR:
        offset += BOX_TEXT_REFRIGERATOR;
        break;
    case CONSOLE_KIND_CABINET:
        offset += BOX_TEXT_CABINET;
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        offset += BOX_TEXT_BEAUTY_BOX;
    }
    return id + offset;
}

/* The title's tiles for box kind `kind`: under_title0<n>, n = kind + 1 (7 for the Quality
 * Improver). */
char *BoxTrunkStorage::title_name(int kind)
{
    static char *const names[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/under_title00_Eng.NCBR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/under_title00_Fre.NCBR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/under_title00_Ger.NCBR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/under_title00_Ita.NCBR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/under_title00_Spa.NCBR",
    };
    static char *name = names[LANGUAGE_ENGLISH];

    /* Writes the digit into the shared path string itself: the returned name holds only until
     * the next call. */
    name[strlen("rom/pics/console/bin/under_title0")] = kind == CONSOLE_KIND_QUALITY_IMPROVER
                                                            ? QUALITY_IMPROVER_TITLE_DIGIT
                                                            : (char)(BOX_TITLE_FIRST_DIGIT + kind);
    return name;
}

/* File `file` (a CellFileKind) of the box's picture: the Quality Improver's, else the storage
 * box's by its StorageMaterial (wood, stone, gold, sage). */
const char *BoxTrunkStorage::box_picture_name(int kind, int material, CellFileKind file)
{
    static const char *quality_improver[CELL_FILE_KIND_COUNT] = {
        /* CELL_FILE_TILES */ "tbox_quality_up.NCBR",
        /* CELL_FILE_PALETTE */ "tbox_quality_up.NCLR",
        /* CELL_FILE_CELLS */ "tbox_quality_up.NCER",
        /* CELL_FILE_ANIMS */ "tbox_quality_up.NANR",
    };
    static const char *boxes[][CELL_FILE_KIND_COUNT] = {
        {"tbox_wood.NCBR", "tbox_wood.NCLR", "tbox_wood.NCER", "tbox_wood.NANR"},
        {"tbox_stone.NCBR", "tbox_stone.NCLR", "tbox_stone.NCER", "tbox_stone.NANR"},
        {"tbox_gold.NCBR", "tbox_gold.NCLR", "tbox_gold.NCER", "tbox_gold.NANR"},
        {"tbox_sage.NCBR", "tbox_sage.NCLR", "tbox_sage.NCER", "tbox_sage.NANR"},
    };
    const char **names;

    if (kind == CONSOLE_KIND_QUALITY_IMPROVER)
        names = quality_improver;
    else
        names = boxes[material];
    return names[file];
}

/* The background's sequence (tbox_board) for console kind `kind`: the storage consoles have their
 * own, the others the tool box's. */
u16 BoxTrunkStorage::board_sequence(int kind)
{
    u16 value;

    value = 0;
    switch (kind) {
    case CONSOLE_KIND_REFRIGERATOR:
        value = CONSOLE_KIND_REFRIGERATOR;
        break;
    case CONSOLE_KIND_CABINET:
        value = CONSOLE_KIND_CABINET;
        break;
    case CONSOLE_KIND_BEAUTY_BOX:
        value = CONSOLE_KIND_BEAUTY_BOX;
        break;
    case CONSOLE_KIND_QUALITY_IMPROVER:
        value = CONSOLE_KIND_QUALITY_IMPROVER;
        break;
    }
    return value;
}

/* The x of page counter cell `index` (a StoragePageDigit): 8 apart from 128, all
 * but the slash 4 to the left while the box has fewer than 10 pages (`count`). */
int BoxTrunkStorage::page_digit_x(int index, int count)
{
    int x = index * 8 + 128;

    if (count < 10 && index != PAGE_DIGIT_SLASH) {
        x -= 4;
    }
    return x;
}
