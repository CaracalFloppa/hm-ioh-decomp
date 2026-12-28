/* ShisanBasePart.hpp: the base of the assets book pages. */
#ifndef IOH_SHISANBASEPART_HPP
#define IOH_SHISANBASEPART_HPP

#include "common/types.h"

struct FontManager;
struct ShisanMain;
struct ShisanReturnButton;
struct XbbTable;
struct TouchManager;

/* Base of every assets book page; each page supplies its own draw(). */
struct ShisanBasePart {
    ShisanBasePart(ShisanMain *screen, s32 page_arg, const char *path);
    virtual ~ShisanBasePart();
    virtual bool update(); /* the touch rows and the return button */
    virtual void draw() = 0;
    virtual void back(); /* the assets book's first page */
    s32 page_arg_get();
    ShisanMain *screen_get();
    XbbTable *gfx_table_get();
    TouchManager *touch_get();
    FontManager *fonts_get();         /* the assets book's fonts */
    void return_button_create(int z); /* the return button */

    s32 page_arg;       /* ShisanMain's page_arg: where the page opens (a tab, a list position) */
    ShisanMain *screen; /* the assets book */
    ShisanReturnButton *return_button; /* return_button_create */
    TouchManager *touch;               /* the page's touch rows */
    XbbTable *gfx_table;               /* over `gfx` */
    char *gfx;                         /* the page's .bin, loaded whole */
};
IOH_CHECK_OFFSET(ShisanBasePart, page_arg, 0x04);
IOH_CHECK_OFFSET(ShisanBasePart, screen, 0x08);
IOH_CHECK_OFFSET(ShisanBasePart, return_button, 0x0C);
IOH_CHECK_OFFSET(ShisanBasePart, touch, 0x10);
IOH_CHECK_OFFSET(ShisanBasePart, gfx_table, 0x14);
IOH_CHECK_OFFSET(ShisanBasePart, gfx, 0x18);
IOH_CHECK_SIZE(ShisanBasePart, 0x1C);

#endif
