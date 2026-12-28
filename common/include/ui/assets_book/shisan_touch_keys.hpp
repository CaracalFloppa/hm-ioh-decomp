/* shisan_touch_keys.hpp: the touch-row keys of the assets book's pages (their TouchManager). The
 * key orders the rows: TouchManager::update tests them key by key, lowest first, until one is
 * touched. */
#ifndef IOH_SHISAN_TOUCH_KEYS_HPP
#define IOH_SHISAN_TOUCH_KEYS_HPP

enum ShisanTouchKey {
    /* tested first: the tabs, the arrows, the icons, the cards, the return button */
    SHISAN_TOUCH_KEY_BUTTON = 1,
    SHISAN_TOUCH_KEY_LABEL,      /* a list's rows (ShisanAnimalLabel, ShisanCookLabel ...) */
    SHISAN_TOUCH_KEY_ANIMAL_TAB, /* the animal menu's tabs, after its rows */
};

#endif
