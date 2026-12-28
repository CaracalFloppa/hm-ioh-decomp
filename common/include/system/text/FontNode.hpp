/* FontNode (FontNode.cpp): a text label, a string or a number drawn as glyph sprites through a
 * Font. FontManager (FontManager.hpp) keeps its labels in its ManageList (FontManager::add_text
 * makes a string label, add_number a number label); the node key is the glyphs' depth. */
#ifndef IOH_FONTNODE_HPP
#define IOH_FONTNODE_HPP

#include "common/types.h"

#include "system/objects/ManageList.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/Font.hpp"

/* A label; deactivate and update are ManageListNode's. */
struct FontNode : ManageListNode {
    FontNode(Font *font, const char *text, int x, u8 y, u16 z, u8 token_len,
             u8 color); /* a string label */
    FontNode(Font *font, int value, int x, u8 y, u16 z, u8 token_len,
             u8 color); /* a number label */
    virtual ~FontNode();
    virtual void draw(); /* the glyphs */

    void init(Font *font, int x, int y, u16 z, u8 token_len, u8 color);
    void y_set(s16 y);
    void y_move(s16 delta);
    void visible_set(int visible);

    u8 x; /* the first character's, or a number's ones digit's (a number grows to the left) */
    u8 y;
    u8 token_len; /* bytes a glyph token takes (1 or 2) */
    u8 color;
    u8 length;          /* the string's bytes, or the number's digits */
    u8 visible;         /* set by the init; visible_set */
    BOOL is_number;     /* 0 for a string label, 1 for a number */
    CellSprite *glyphs; /* length / token_len, or length, of them */
    Font *font;
    union {
        char *text; /* a heap copy of the string */
        int number; /* what a number label draws (is_number) */
    };
};
IOH_CHECK_OFFSET(FontNode, x, 0x10);
IOH_CHECK_OFFSET(FontNode, length, 0x14);
IOH_CHECK_OFFSET(FontNode, is_number, 0x18);
IOH_CHECK_OFFSET(FontNode, glyphs, 0x1C);
IOH_CHECK_OFFSET(FontNode, font, 0x20);
IOH_CHECK_OFFSET(FontNode, text, 0x24);
IOH_CHECK_SIZE(FontNode, 0x28);

#endif
