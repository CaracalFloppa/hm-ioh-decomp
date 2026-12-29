/* The cells of one motion file, for the actors of the field. */
#ifndef IOH_MOTION_HPP
#define IOH_MOTION_HPP

#include "common/heap_array.hpp"
#include "common/types.h"

#include "system/sprite/cell.hpp"

struct CachedFile;
struct XbbTable;

/* A cell's files in a motion archive: MOTION_FILES_PER_CELL each; the palettes come after the
 * last cell. */
enum MotionCellFile {
    MOTION_FILE_PALETTE = -1,
    MOTION_FILE_TILES,
    MOTION_FILE_CELLS,
    MOTION_FILE_ANIMS,
    MOTION_FILES_PER_CELL
};

/* The cells of one motion file, one of them shown. */
class MotionCellSet
{
  public:
    MotionCellSet();
    virtual ~MotionCellSet();

    void create(const char *name, int count, int palette, int shown, int sequence);
    void create_from_array(const char *name, int count, const int *palettes, int shown,
                           int sequence);
    void release();
    void cell_submit();
    void cell_sequence_set(int index, int sequence);
    void cells_create(XbbTable *table);
    void cells_tiles_load(XbbTable *table);
    void cells_anims_load(XbbTable *table);
    void cells_palette_load(XbbTable *table, int position, int palette);
    void cells_animation_create();
    void *cell_data(XbbTable *table, int index, MotionCellFile file);
    int cell_file_index(XbbTable *unused, int index, MotionCellFile file);
    u32 cell_count();

    int facing_count(int index) const /* how many facings the cell is drawn in */
    {
        return cells[index]->anim_bank->numSequences;
    }

    CachedFile *container;
    HeapArray<Cell *> cells;
    Cell *cell;    /* the shown cell */
    int shown;     /* its index */
    int vram_cell; /* the index of the largest cell: its VRAM block holds whichever cell is shown */
};

IOH_CHECK_OFFSET(MotionCellSet, cells, 0x08);
IOH_CHECK_OFFSET(MotionCellSet, cell, 0x14);
IOH_CHECK_OFFSET(MotionCellSet, vram_cell, 0x1C);
IOH_CHECK_SIZE(MotionCellSet, 0x20);

#endif
