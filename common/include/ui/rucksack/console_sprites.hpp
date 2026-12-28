/* console_sprites.hpp: the console's sprite and cell constructors, free functions. */
#ifndef IOH_CONSOLE_SPRITES_HPP
#define IOH_CONSOLE_SPRITES_HPP

#include "common/types.h"

struct Cell;
struct CellSprite;

/* The count digits' animations (console_count_digit_sprite, count_01): 0..9 the digits,
 * COUNT_DIGIT_RED + 0..9 the same in red (a stack held whole, a tool with no Wonderful slot
 * free). */
#define COUNT_DIGIT_RED 10
/* The page digits' animations (console_page_digit_sprite, count_00): 0..9 the digits, then the
 * slash. */
#define PAGE_DIGIT_SEQ_SLASH 10

CellSprite *console_bg_sprite_create(int z, short x, short y, int w, int h);
Cell *console_page_digit_sprite(int z, short x, short y);
Cell *console_count_digit_sprite(int z, short x, short y);
/* The page-skip arrow's animation sequences (console_page_skip_sprite_create's `sequence`,
 * page_skip_tate): the up arrow, then the down one, each followed by its pressed look. */
enum PageSkipSequence {
    PAGE_SKIP_UP,
    PAGE_SKIP_UP_PRESSED,
    PAGE_SKIP_DOWN,
    PAGE_SKIP_DOWN_PRESSED,
};

/* how long a pressed arrow keeps its pressed look (ConsoleArrow, ShisanArrow, CookArrow) */
#define PAGE_SKIP_PRESSED_FRAMES 3

Cell *console_page_skip_sprite_create(int z, short x, short y, u16 sequence);
Cell *console_return_button_sprite_create(int z, short x, short y);
CellSprite *console_equip_title_sprite_create(int z, short x, short y);
CellSprite *console_under_title_sprite_create(int z, short x, short y);
CellSprite *equip_rucksack_sprite_create(int z, short x, short y);

#endif
