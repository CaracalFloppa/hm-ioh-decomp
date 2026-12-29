/* ConsoleTrunk.hpp: a console's trunk of item pages. */
#ifndef IOH_CONSOLETRUNK_HPP
#define IOH_CONSOLETRUNK_HPP

#include "common/types.h"

struct ConsoleArrow;
struct ConsoleArrowPlace;
struct ConsoleBase;
struct ConsolePage;
struct ItemCell;
struct TouchManager;

/* Where a trunk stands on the screen (ConsoleTrunk::position). */
enum ConsoleTrunkPosition {
    CONSOLE_TRUNK_UPPER,
    CONSOLE_TRUNK_LOWER,
};

/* ConsoleTrunk: a trunk holds a console's pages and the two page-skip arrows (ConsoleArrow.cpp).
 * update() and render() run the shown page's update() and render(). The box trunks (BoxTrunkRuck,
 * BoxTrunkCook, BoxTrunkEquip, BoxTrunkStorage) derive from it. */
struct ConsoleTrunk {
    ConsoleTrunk(ConsoleBase *console, ConsoleTrunkPosition position);
    virtual ~ConsoleTrunk();
    virtual void turn(int direction); /* a ConsoleArrowDirection */
    virtual bool accepts(int item_class);
    virtual bool update();
    virtual void render();

    ItemCell *find_cell_by_item_id(int item_id, int first);
    bool find_advance(u8 *page_index, u8 *cell_index);
    void arrows_create(int z, int y);
    ItemCell *first_empty_cell();
    void cells_enabled_set(int enabled);
    void page_select(int index);
    void page_array_resize(int delta);
    void page_append(ConsolePage *added);
    void page_array_create(int count);
    void arrows_alloc(const ConsoleArrowPlace *place, TouchManager *touch);
    u8 page_count_get();
    u8 position_get(); /* a ConsoleTrunkPosition */
    ConsolePage *page_get(int index);
    u8 page_index_get();
    ConsoleBase *console_get();

    u8 position;    /* ctor arg */
    u8 page_index;  /* the shown page */
    u8 page_count;  /* page_array_create */
    u8 pages_added; /* page_append */
    u8 find_page;   /* find_cell_by_item_id's cursor */
    u8 find_cell;
    ConsoleArrow *arrows; /* 2, ConsoleArrow::array_create (new[]) */
    ConsolePage **pages;  /* page_count entries */
    ConsoleBase *console; /* ctor arg */
};

IOH_CHECK_OFFSET(ConsoleTrunk, position, 0x04);
IOH_CHECK_OFFSET(ConsoleTrunk, page_index, 0x05);
IOH_CHECK_OFFSET(ConsoleTrunk, page_count, 0x06);
IOH_CHECK_OFFSET(ConsoleTrunk, pages_added, 0x07);
IOH_CHECK_OFFSET(ConsoleTrunk, arrows, 0x0C);
IOH_CHECK_OFFSET(ConsoleTrunk, pages, 0x10);
IOH_CHECK_OFFSET(ConsoleTrunk, console, 0x14);
IOH_CHECK_SIZE(ConsoleTrunk, 0x18);

#endif
