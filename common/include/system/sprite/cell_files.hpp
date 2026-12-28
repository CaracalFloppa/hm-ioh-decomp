/* cell_files.hpp: the file-name sets the cell sprites are made from (the XBB files' entry
 * names): a sprite's tiles (.NCBR), its palette (.NCLR), its cells (.NCER) and their animations
 * (.NANR), handed together to cell_create_data_animated and its kin. In a table of them each row is
 * one set. */
#ifndef IOH_CELL_FILES_H
#define IOH_CELL_FILES_H

/* The four files' order where a set is an array the code walks by index (names sprintf'd from a
 * stem and the suffixes "NCBR", "NCLR", "NCER", "NANR"; files copied in a loop): an array of
 * CELL_FILE_KIND_COUNT read as files[CELL_FILE_TILES] .. files[CELL_FILE_ANIMS]. */
enum CellFileKind {
    CELL_FILE_TILES,
    CELL_FILE_PALETTE,
    CELL_FILE_CELLS,
    CELL_FILE_ANIMS,
    CELL_FILE_KIND_COUNT,
};

/* An animated cell sprite's four files. */
struct CellFiles {
    const char *tiles;
    const char *palette;
    const char *cells;
    const char *anims;
};

/* A sprite's tiles and the palette they are drawn with. */
struct TileFiles {
    const char *tiles;
    const char *palette;
};

/* A sprite's cells and their animations (its tiles and palette loaded apart). */
struct CellAnimFiles {
    const char *cells;
    const char *anims;
};

/* CellTileFiles' order where a set is an array the code walks by index (its files copied in a loop:
 * CookButton, LanguageButton ...): an array of CELL_TILE_FILE_KIND_COUNT read as
 * files[CELL_TILE_FILE_TILES] .. files[CELL_TILE_FILE_ANIMS]. */
enum CellTileFileKind {
    CELL_TILE_FILE_TILES,
    CELL_TILE_FILE_CELLS,
    CELL_TILE_FILE_ANIMS,
    CELL_TILE_FILE_KIND_COUNT,
};

/* An animated cell sprite drawn with a palette loaded apart: its tiles, cells and animations. */
struct CellTileFiles {
    const char *tiles;
    const char *cells;
    const char *anims;
};

#endif /* IOH_CELL_FILES_H */
