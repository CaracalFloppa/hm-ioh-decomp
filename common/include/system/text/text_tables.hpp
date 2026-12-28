/* Two text tables of the menus: the season names and the digits. */
#ifndef IOH_TEXT_TABLES_HPP
#define IOH_TEXT_TABLES_HPP

/* The ten digit glyph strings, "0" .. "9" (the font's text tokens for a number). */
extern const char *digit_text_tokens[10];

/* The season names, by language * 4 + season; the languages are English, French, German, Italian
 * and Spanish. The game reads the English four only. */
extern const char *season_name_table[20];

#endif
