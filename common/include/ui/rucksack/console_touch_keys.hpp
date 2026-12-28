/* console_touch_keys.hpp: the touch-row keys of a box console's TouchManager (ConsoleBase's
 * touch_get). The key orders the rows: TouchManager::update tests them key by key, lowest first,
 * until one is touched, and find_row asks for the touched row of one key (a drag's drop target, the
 * arrow it is held on). */
#ifndef IOH_CONSOLE_TOUCH_KEYS_HPP
#define IOH_CONSOLE_TOUCH_KEYS_HPP

enum ConsoleTouchKey {
    CONSOLE_TOUCH_KEY_FRONT = 1, /* tested first: the dragged cell, a box's own buttons and slots */
    CONSOLE_TOUCH_KEY_SIDE_BUTTON, /* the rucksack's two side buttons (RuckButton) */
    CONSOLE_TOUCH_KEY_CELL,        /* the item cells of the pages */
    CONSOLE_TOUCH_KEY_ARROW,       /* a trunk's page arrows (ConsoleArrow) */
    CONSOLE_TOUCH_KEY_RETURN,      /* the return button (ConsoleReturnButtonDesc) */
    CONSOLE_TOUCH_KEY_BACKGROUND,  /* tested last: the whole screen (ConsoleBackground) */
};

#endif
