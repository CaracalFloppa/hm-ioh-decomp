/* shisan_cursor.cpp: ShisanCursor, the assets book lists' cursor: the animated choice
 * cell of each list kind.
 *
 * The class is in ui/assets_book/shisan_cursor.hpp.
 */
#include "ui/assets_book/shisan_cursor.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

// --------------------
// DATA
// --------------------

static CellFiles s_cooking_files = {
    "cooking_choice.NCBR",
    "cooking_00.NCLR",
    "cooking_choice.NCER",
    "cooking_choice.NANR",
};

// --------------------
// FUNCTIONS
// --------------------

/* The cell of list kind `kind`, its four files looked up by name in the page's
 * gfx table. */
ShisanCursor::ShisanCursor(ShisanCursorKind kind, XbbTable *gfx_table)
{
    int z = 0;

    cell = 0;
    switch (kind) {
    case SHISAN_CURSOR_ANIMALS:
        y_offset = 16;
        cell = cell_create_data_animated(gfx_table->data_by_name("animal_choice.NCBR"),
                                         gfx_table->data_by_name("animal_choice.NCLR"),
                                         gfx_table->data_by_name("animal_choice.NCER"),
                                         gfx_table->data_by_name("animal_choice.NANR"),
                                         "animal_choice.NCBR", "animal_choice.NCLR",
                                         "animal_choice.NCER", "animal_choice.NANR", 128, y_offset);
        z = 6;
        break;
    case SHISAN_CURSOR_COOKING:
        y_offset = 32;
        cell = cell_create_data_animated(
            gfx_table->data_by_name(s_cooking_files.tiles),
            gfx_table->data_by_name(s_cooking_files.palette),
            gfx_table->data_by_name(s_cooking_files.cells),
            gfx_table->data_by_name(s_cooking_files.anims), s_cooking_files.tiles,
            s_cooking_files.palette, s_cooking_files.cells, s_cooking_files.anims, 128, y_offset);
        z = 4;
        break;
    case SHISAN_CURSOR_FISH:
        y_offset = 24;
        cell = cell_create_data_animated(
            gfx_table->data_by_name("fishing_choice.NCBR"),
            gfx_table->data_by_name("fishing_00.NCLR"),
            gfx_table->data_by_name("fishing_choice.NCER"),
            gfx_table->data_by_name("fishing_choice.NANR"), "fishing_choice.NCBR",
            "fishing_00.NCLR", "fishing_choice.NCER", "fishing_choice.NANR", 112, y_offset);
        z = 4;
        break;
    case SHISAN_CURSOR_INHABITANTS:
        y_offset = 16;
        cell = cell_create_data_animated(gfx_table->data_by_name("inhabitant_choice.NCBR"),
                                         gfx_table->data_by_name("inhabitant_01.NCLR"),
                                         gfx_table->data_by_name("inhabitant_choice.NCER"),
                                         gfx_table->data_by_name("inhabitant_choice.NANR"),
                                         "inhabitant_choice.NCBR", "inhabitant_01.NCLR",
                                         "inhabitant_choice.NCER", "inhabitant_choice.NANR", 127,
                                         y_offset);
        z = 5;
        break;
    case SHISAN_CURSOR_SHIPPING:
        y_offset = 24;
        cell = cell_create_data_animated(gfx_table->data_by_name("syukka_choice.NCBR"),
                                         gfx_table->data_by_name("syukka_choice.NCLR"),
                                         gfx_table->data_by_name("syukka_choice.NCER"),
                                         gfx_table->data_by_name("syukka_choice.NANR"),
                                         "syukka_choice.NCBR", "syukka_choice.NCLR",
                                         "syukka_choice.NCER", "syukka_choice.NANR", 112, y_offset);
        z = 4;
        break;
    }
    cell->sequence_set(0);
    cell->set_depth(z);
}

ShisanCursor::~ShisanCursor()
{
    Cell::release(cell, 1);
}

/* Queue the cell on the widget list. */
bool ShisanCursor::draw()
{
    WidgetList::instance()->add(cell);
    return true;
}

/* Move the cell to row y `y` plus the kind's offset. */
void ShisanCursor::y_set(short y)
{
    s16 value = y + y_offset;

    cell->y = value << FX32_SHIFT;
}

void ShisanCursor::sequence_set(u16 sequence)
{
    cell->sequence_set(sequence);
}
