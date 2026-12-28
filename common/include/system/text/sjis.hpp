/* sjis.hpp: Shift-JIS, the encoding of the game's text (the font's 2-byte codes,
 * Font::text_token_size): the codes and lead-byte ranges the game's code writes or tests by
 * number. A code is its lead byte, then its trail byte. */
#ifndef IOH_SJIS_HPP
#define IOH_SJIS_HPP

#define SJIS_CHAR_BYTES 2                /* a 2-byte code's length */
#define SJIS_LEAD(code) ((code) >> 8)    /* a 2-byte code's first byte */
#define SJIS_TRAIL(code) ((code) & 0xFF) /* and its second */
#define SJIS_LEAD_BITS 0xFF00            /* a 2-byte code's lead byte, in place */

/* The lead bytes of JIS X 0208's rows (WifiGame::window_text_set tests for them, but its bytes are
 * signed and the test never holds). */
/* rows 1-8: symbols, digits, Latin, kana, Greek, Cyrillic, box drawing */
#define SJIS_LEAD_SYMBOLS_FIRST 0x81
#define SJIS_LEAD_SYMBOLS_LAST 0x84
#define SJIS_LEAD_KANJI1_FIRST                                                                     \
    0x89 /* level 1 kanji (but its first 94, lead 0x88), then level 2's first */
#define SJIS_LEAD_KANJI1_LAST 0x9F
#define SJIS_LEAD_KANJI2_FIRST 0xE0 /* the rest of level 2 */
#define SJIS_LEAD_KANJI2_LAST 0xEA
#define SJIS_LEAD_IBM_FIRST 0xED /* NEC's selection of the IBM extensions */
#define SJIS_LEAD_IBM_LAST 0xEE

#define SJIS_IDEOGRAPHIC_SPACE 0x8140 /* the full-width space */
#define SJIS_DIGIT_ZERO 0x824F        /* the full-width digits 0-9 follow it */
#define SJIS_QUESTION_MARK 0x8148     /* the full-width '?' */
#define SJIS_MINUS_TEXT "\x81\x7C"    /* the full-width minus, as a string */

/* The kana rows. Katakana run 0x8340-0x8396 with no code at trail byte 0x7F, hiragana 0x829F-0x82F1
 * with none missing: a katakana code before ミ's successor ム is its hiragana's plus 0xA1, from ム on
 * plus 0xA2. */
#define SJIS_HIRAGANA_SMALL_A 0x829F /* ぁ */
#define SJIS_HIRAGANA_U 0x82A4       /* う */
#define SJIS_HIRAGANA_MU 0x82DE      /* む */
#define SJIS_KATAKANA_SMALL_A 0x8340 /* ァ */
#define SJIS_KATAKANA_MU 0x8380      /* ム */
#define SJIS_KATAKANA_N 0x8393       /* ン */
#define SJIS_KATAKANA_VU 0x8394      /* ヴ: no hiragana of its own */

#endif /* IOH_SJIS_HPP */
