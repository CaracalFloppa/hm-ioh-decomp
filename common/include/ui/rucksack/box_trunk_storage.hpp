/* box_trunk_storage.hpp: the trunk of a storage piece or of the Quality Improver. */
#ifndef IOH_BOX_TRUNK_STORAGE_HPP
#define IOH_BOX_TRUNK_STORAGE_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/rucksack/ConsoleBase.hpp"
#include "ui/rucksack/ConsoleTrunk.hpp"

struct BoxPage;
struct Cell;
struct CellSprite;

/* BoxTrunkStorage::page_digits's cells: "12/15" (console_page_digit_sprite's digits and slash). */
enum StoragePageDigit {
    PAGE_DIGIT_PAGE_TENS,
    PAGE_DIGIT_PAGE_ONES,
    PAGE_DIGIT_SLASH,
    PAGE_DIGIT_COUNT_TENS,
    PAGE_DIGIT_COUNT_ONES,
    PAGE_DIGIT_CELLS,
};

/* BoxTrunkStorage: the trunk of a storage piece or of the Quality Improver (BoxTool), a
 * ConsoleTrunk that keeps ConsoleTrunk's turn(). It holds (level + 1) * 3 BoxPages, the background,
 * the box's picture, the title sprite and the five page-counter cells ("12/15"). */
struct BoxTrunkStorage : ConsoleTrunk {
    BoxTrunkStorage(ConsoleBase *console, StorageUpgrade level, int material);
    virtual ~BoxTrunkStorage();
    virtual bool accepts(int item_class);
    virtual bool update();
    virtual void render();

    void box_message_show(unsigned int id); /* the console's message for `id` */
    void page_digits_create();

    static int box_message_id(unsigned int id, u8 kind);
    /* `kind` is a ConsoleKind. */
    static char *title_name(int kind);
    static const char *box_picture_name(int kind, int material, CellFileKind file);
    static u16 board_sequence(int kind);
    static int page_digit_x(int index, int count);

    BoxPage *box_pages; /* page_count_get() of them, BoxPage::array_create */
    Cell *board;        /* the background, tbox_board: sequence board_sequence(kind) */
    Cell *box_picture;  /* box_picture_name(kind, material, ...) */
    CellSprite *title;  /* title_name(kind) */
    Cell *page_digits[PAGE_DIGIT_CELLS];
};

IOH_CHECK_OFFSET(BoxTrunkStorage, box_pages, 0x18);
IOH_CHECK_OFFSET(BoxTrunkStorage, board, 0x1C);
IOH_CHECK_OFFSET(BoxTrunkStorage, box_picture, 0x20);
IOH_CHECK_OFFSET(BoxTrunkStorage, title, 0x24);
IOH_CHECK_OFFSET(BoxTrunkStorage, page_digits, 0x28);
IOH_CHECK_SIZE(BoxTrunkStorage, 0x3C);

#endif
