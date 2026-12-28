/* OpeningScreen.cpp: the storm picture of a new game's opening, one full-screen cell of
 * rom/console/Opening.bin. */
#include "system/filesystem/File.hpp"
#include "ui/title/OpeningScreen.hpp"

#include "common/heap.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/render/widget_list.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Load the file and its picture, in the middle of the screen. */
OpeningScreen::OpeningScreen()
{
    File file;

    gfx = (u8 *)file.load_all("rom/console/Opening.bin");
    gfx_table = new ("OpeningScreen.cpp(26)") XbbTable(gfx);
    cell = cell_create_data(gfx_table->data_by_name("tmp/op00_00.NCBR"),
                            gfx_table->data_by_name("tmp/op00_00.NCLR"),
                            gfx_table->data_by_name("tmp/op00_00.NCER"), "tmp/op00_00.NCBR",
                            "tmp/op00_00.NCLR", "tmp/op00_00.NCER", 128, 96);
}

/* The cell, the table and the file; delete returns the node to its pool (ObjectNode's operator
 * delete). */
OpeningScreen::~OpeningScreen()
{
    Cell::release(cell, 1);
    delete gfx_table;
    delete[] gfx;
}

/* Queue the cell; always 1. */
bool OpeningScreen::update()
{
    WidgetList::instance()->add(cell);
    return true;
}

void OpeningScreen::render()
{
}

void OpeningScreen::vblank()
{
}
