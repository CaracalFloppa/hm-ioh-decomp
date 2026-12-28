/* FontManager.cpp: the FontManager class (constructor, destructors, the label adders, the draw
 * pass).
 *
 * The class is in system/text/FontManager.hpp. */
#include "system/text/FontManager.hpp"

#include "common/heap.h"

#include "system/text/FontNode.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* An empty list and its font renderer. */
FontManager::FontManager()
{
    font = new ("FontManager.cpp(19)") Font;
}

/* The renderer, then the list: the labels still call the deleted renderer's glyph_release, which
 * reads nothing of it. */
FontManager::~FontManager()
{
    delete font;
}

/* Add a text label in the font. */
FontNode *FontManager::add_text(const char *text, int x, u8 y, u16 z, u8 token_len, u8 color)
{
    FontNode *label = new ("FontManager.cpp(45)") FontNode(font, text, x, y, z, token_len, color);

    insert(label);
    return label;
}

/* Add a number label in the font. */
FontNode *FontManager::add_number(int value, int x, u8 y, u16 z, u8 token_len, u8 color)
{
    FontNode *label = new ("FontManager.cpp(64)") FontNode(font, value, x, y, z, token_len, color);

    insert(label);
    return label;
}

/* Draw every active label of the manager (each node's draw, the glyphs), then drop the inactive
 * ones. The screens call it at the end of their draw pass (Calendar, Cook, ShisanMain, the diary).
 */
void FontManager::draw_all()
{
    ManageListNode *node = head_get()->next_get();

    while (node->key_get() < MANAGE_LIST_TAIL_KEY) {
        if (node->active_get())
            node->draw();
        node = node->next_get();
    }
    remove_inactive();
}
