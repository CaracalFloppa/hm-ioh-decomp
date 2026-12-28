/* console_sprites.cpp: the console's sprite and cell constructors: the background, the equipment
 * and under-title headers, the rucksack pages' background with its title, the count digits, the
 * page-skip arrow and the return button. Each takes its depth z and its position (x, y); the
 * language-dependent images come from per-function tables, one entry per language (Eng, Fre, Ger,
 * Ita, Spa), of which only the English one is read. */
#include "ui/rucksack/console_sprites.hpp"

#include "common/language.hpp"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* The console's background sprite (w x h) at (x, y), depth z. */
CellSprite *console_bg_sprite_create(int z, short x, short y, int w, int h)
{
    CellSprite *sprite = sprite_create_screen_sized("rom/pics/console/bin/bg00.NCBR",
                                                    "rom/pics/console/bin/bg00.NCLR", x, y, w, h,
                                                    CELL_SPRITE_SCROLL);
    sprite->set_z(z);
    sprite->scroll_s_step = -1;
    sprite->scroll_t_step = -1;
    return sprite;
}

/* The console's equipment title sprite at (x, y), depth z. */
CellSprite *console_equip_title_sprite_create(int z, short x, short y)
{
    static const char *const tiles[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/title_soubi_Eng.NCBR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/title_soubi_Fre.NCBR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/title_soubi_Ger.NCBR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/title_soubi_Ita.NCBR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/title_soubi_Spa.NCBR",
    };
    CellSprite *sprite = sprite_create_screen(tiles[LANGUAGE_ENGLISH],
                                              "rom/pics/console/bin/under_title00.NCLR", x, y, 0);
    sprite->set_depth(z);
    return sprite;
}

/* The console's under-title sprite at (x, y), depth z. */
CellSprite *console_under_title_sprite_create(int z, short x, short y)
{
    static const char *const tiles[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/under_title00_Eng.NCBR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/under_title00_Fre.NCBR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/under_title00_Ger.NCBR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/under_title00_Ita.NCBR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/under_title00_Spa.NCBR",
    };
    CellSprite *sprite = sprite_create_screen(tiles[LANGUAGE_ENGLISH],
                                              "rom/pics/console/bin/under_title00.NCLR", x, y, 0);
    sprite->set_depth(z);
    return sprite;
}

/* The rucksack pages' background with its title, "Rucksack", at (x, y), depth z. */
CellSprite *equip_rucksack_sprite_create(int z, short x, short y)
{
    static const char *const tiles[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/equip_rucksack00_Eng.NCBR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/equip_rucksack00_Fre.NCBR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/equip_rucksack00_Ger.NCBR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/equip_rucksack00_Ita.NCBR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/equip_rucksack00_Spa.NCBR",
    };
    CellSprite *sprite = sprite_create_screen(
        tiles[LANGUAGE_ENGLISH], "rom/pics/console/bin/equip_rucksack00.NCLR", x, y, 0);
    sprite->set_depth(z);
    return sprite;
}

/* The console's count digits at (x, y), depth z (count_01: the item cells' stack counts, the
 * Wonderful counts of the tool view). */
Cell *console_count_digit_sprite(int z, short x, short y)
{
    Cell *cell = cell_create_files(
        "rom/pics/console/bin/count_01.NCBR", "rom/pics/console/bin/count_01.NCLR",
        "rom/pics/console/bin/count_01.NCER", "rom/pics/console/bin/count_01.NANR", x, y);
    cell->set_depth(z);
    return cell;
}

/* The console's page-number digits at (x, y), depth z (count_00: 0..9 and the slash, animation 10;
 * the trunks' and the storage trunks' page counters). */
Cell *console_page_digit_sprite(int z, short x, short y)
{
    Cell *cell = cell_create_files(
        "rom/pics/console/bin/count_00.NCBR", "rom/pics/console/bin/count_00.NCLR",
        "rom/pics/console/bin/count_00.NCER", "rom/pics/console/bin/count_00.NANR", x, y);
    cell->set_depth(z);
    return cell;
}

/* The console's page-skip arrow at (x, y) with animation `sequence`, depth z. */
Cell *console_page_skip_sprite_create(int z, short x, short y, u16 sequence)
{
    Cell *cell = cell_create_files("rom/pics/console/bin/page_skip_tate.NCBR",
                                   "rom/pics/console/bin/page_skip_tate.NCLR",
                                   "rom/pics/console/bin/page_skip_tate.NCER",
                                   "rom/pics/console/bin/page_skip_tate.NANR", x, y);
    cell->sequence_set(sequence);
    cell->set_depth(z);
    return cell;
}

/* The console's return button at (x, y), depth z. */
Cell *console_return_button_sprite_create(int z, short x, short y)
{
    static const char *const tiles[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NCBR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NCBR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NCBR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NCBR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NCBR",
    };
    static const char *const cells[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NCER",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NCER",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NCER",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NCER",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NCER",
    };
    static const char *const anims[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/pics/console/bin/return_button_Eng.NANR",
        /* LANGUAGE_FRENCH */ "rom/pics/console/bin/return_button_Fre.NANR",
        /* LANGUAGE_GERMAN */ "rom/pics/console/bin/return_button_Ger.NANR",
        /* LANGUAGE_ITALIAN */ "rom/pics/console/bin/return_button_Ita.NANR",
        /* LANGUAGE_SPANISH */ "rom/pics/console/bin/return_button_Spa.NANR",
    };
    Cell *cell =
        cell_create_files(tiles[LANGUAGE_ENGLISH], "rom/pics/console/bin/return_button.NCLR",
                          cells[LANGUAGE_ENGLISH], anims[LANGUAGE_ENGLISH], x, y);
    cell->sequence_set(0);
    cell->set_depth(z);
    return cell;
}
