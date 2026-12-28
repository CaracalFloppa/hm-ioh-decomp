/* text_tables.cpp: two text tables of the menus. Non-ASCII letters are the font's codes: 0xA2
 * u-umlaut, 0xA3 e-acute, 0xC1 n-tilde. */
#include "system/text/text_tables.hpp"

// --------------------
// DATA
// --------------------

/* English, French, German, Italian, Spanish. */
const char *season_name_table[] = {
    "Spring",  "Summer",      "Fall",      "Winter", "Printemps", "Et\xA3",    "Automne",
    "Hiver",   "Fr\xA2hling", "Sommer",    "Herbst", "Winter",    "Primavera", "Estate",
    "Autunno", "Inverno",     "Primavera", "Verano", "Oto\xC1o",  "Invierno",
};

/* "0" .. "9". */
const char *digit_text_tokens[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
