/* ShisanInhabitant.hpp: the inhabitant page of the assets book. The list is in
 * ui/assets_book/ShisanInhabitantList.hpp. */
#ifndef IOH_SHISANINHABITANT_HPP
#define IOH_SHISANINHABITANT_HPP

#include "common/types.h"

#include "ui/assets_book/ShisanBasePart.hpp"

struct Cell;
struct CellSprite;
struct ShisanInhabitantList;
struct ShisanInhabitantBackground;
struct SubInhabitant;

/* The inhabitant page of the assets book. */
struct ShisanInhabitant : ShisanBasePart {
    ShisanInhabitant(ShisanMain *screen, s32 page_arg);
    virtual ~ShisanInhabitant();
    virtual bool update();
    virtual void draw();
    void build_sprites(); /* the hearts and the NEW icon, which nothing draws */
    SubInhabitant *panel_get();

    ShisanInhabitantBackground *background;
    ShisanInhabitantList *list;
    SubInhabitant *panel;  /* the inhabitant panel */
    CellSprite *hearts[2]; /* never drawn */
    Cell *new_icon;        /* the same */
};

IOH_CHECK_OFFSET(ShisanInhabitant, background, 0x1C);
IOH_CHECK_OFFSET(ShisanInhabitant, list, 0x20);
IOH_CHECK_OFFSET(ShisanInhabitant, panel, 0x24);
IOH_CHECK_OFFSET(ShisanInhabitant, hearts, 0x28);
IOH_CHECK_OFFSET(ShisanInhabitant, new_icon, 0x30);
IOH_CHECK_SIZE(ShisanInhabitant, 0x34);

#endif
