/* game_stat_bank_get.cpp: which of the four stat banks keeps a stat, by its id. */
#include "game/game_state/game_stat_bank_get.hpp"

#include "common/game_stat_ids.hpp"

// --------------------
// FUNCTIONS
// --------------------

int game_stat_bank_get(int stat)
{
    if (stat >= 0 && stat < STAT_BANK_BYTES_FIRST)
        return STAT_BANK_BITS;
    if (stat >= STAT_BANK_BYTES_FIRST && stat < STAT_BANK_HALVES_FIRST)
        return STAT_BANK_BYTES;
    if (stat >= STAT_BANK_HALVES_FIRST && stat < STAT_BANK_WORDS_FIRST)
        return STAT_BANK_HALVES;
    if (stat >= STAT_BANK_WORDS_FIRST && stat < STAT_ID_COUNT)
        return STAT_BANK_WORDS;
    return -1;
}
