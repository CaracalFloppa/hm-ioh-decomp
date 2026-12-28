/* The game's five text languages, in the order of every per-language table: the console texts
 * (rom/console/X_Eng.bin ... X_Spa.bin), the databases (ItemDataBaseU.bin ... ItemDataBaseS.bin),
 * the captions and their per-language offsets. The game reads the LANGUAGE_ENGLISH row everywhere
 * except on the title's language-select page (LanguageLabel, LanguageWindow), which shows each
 * language's row. */
#ifndef IOH_LANGUAGE_HPP
#define IOH_LANGUAGE_HPP

enum Language {
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN,
    LANGUAGE_SPANISH,
    LANGUAGE_COUNT
};

#endif
