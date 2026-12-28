/* FontManager (FontManager.cpp): a ManageList of text labels (FontNode,
 * system/text/FontNode.hpp, made by add_text and add_number) that share one font renderer. The
 * assets book (ShisanMain.cpp), the cooking screen (Cook.cpp), the calendar (Calendar.cpp) and the
 * diary (Diary.cpp) each own one; draw_all draws it. */
#ifndef IOH_FONTMANAGER_HPP
#define IOH_FONTMANAGER_HPP

#include "common/types.h"

#include "system/objects/ManageList.hpp"
#include "system/text/Font.hpp"

struct FontNode;

struct FontManager : ManageList {
    FontManager();
    virtual ~FontManager();

    /* Add a text / number label in the font. */
    FontNode *add_text(const char *text, int x, u8 y, u16 z, u8 token_len, u8 color);
    FontNode *add_number(int value, int x, u8 y, u16 z, u8 token_len, u8 color);
    void draw_all();

    Font *font; /* the labels' font */
};
IOH_CHECK_OFFSET(FontManager, head, 0x04);
IOH_CHECK_OFFSET(FontManager, count, 0x0C);
IOH_CHECK_OFFSET(FontManager, font, 0x10);
IOH_CHECK_SIZE(FontManager, 0x14);

#endif
