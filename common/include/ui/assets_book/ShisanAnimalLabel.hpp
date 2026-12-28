/* ShisanAnimalLabel.hpp: a row of the assets book's animal list. */
#ifndef IOH_SHISANANIMALLABEL_HPP
#define IOH_SHISANANIMALLABEL_HPP

#include "common/types.h"

#include "system/sprite/sprite_types.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/SubAnimal.hpp"
#include "ui/menu_widget.hpp"

struct ShisanAnimalList;
struct TouchManagerRow;
struct XbbTable;
struct AnimalRecord;

/* ShisanAnimalLabel::sprites: the status icons set_animal rebuilds (up to the background), then the
 * row's background and the heart bar init makes once. */
enum AnimalLabelSprite {
    ANIMAL_LABEL_SPECIES,
    ANIMAL_LABEL_MENTAL,
    ANIMAL_LABEL_PREGNANCY,
    ANIMAL_LABEL_FEED,
    ANIMAL_LABEL_STRESS,
    ANIMAL_LABEL_STRESS_BAR,
    ANIMAL_LABEL_PRODUCT_BACKGROUND,
    ANIMAL_LABEL_PRODUCT_ITEM,
    ANIMAL_LABEL_BACKGROUND,
    ANIMAL_LABEL_HEART,
    ANIMAL_LABEL_SPRITES
};
#define ANIMAL_LABEL_ICON_DATA 2
/* A row's y on the page (ShisanAnimalLabel::row_y): the first row's, and the step to the next. */
#define ANIMAL_LABEL_FIRST_Y 45
#define ANIMAL_LABEL_ROW_HEIGHT 48

/* A list row: a touch widget (MenuWidget, ui/menu_widget.hpp). The list builds one per animal of
 * its tab, at most ANIMAL_LIST_ROWS (ShisanAnimalLabel::array_create), and shows three at a
 * time. */
struct ShisanAnimalLabel : MenuWidget {
    ShisanAnimalLabel(); /* the array's new[] */
    virtual ~ShisanAnimalLabel();
    virtual bool update(); /* the slide */
    virtual void render();
    virtual void press(); /* put the cursor on this row */

    void init(ShisanAnimalList *list, int slot);
    void set_animal(int animal);
    CellSprite *build_pregnancy_icon(XbbTable *gfx_table, unsigned int type);
    CellSprite *build_species_icon(XbbTable *gfx_table, const char *tiles_name,
                                   const char *palette_name);
    void build_stress(XbbTable *gfx_table);
    CellSprite *build_feed_icon(AnimalRecord *record);
    CellSprite *build_item_icon(unsigned int item, int dy);
    CellSprite *build_product_background(XbbTable *gfx_table);
    CellSprite *build_mental_icon(XbbTable *gfx_table);
    void slide_up_begin();
    void slide_down_begin();
    void y_above_set();
    void y_below_set();
    void cursor_show(ShisanCursor *cursor, SubAnimal *panel);
    void cursor_clear();
    void visible_set(int visible);
    u8 animal_index_get();

    static short row_y(int index);

    /* The list's rows, one per animal of its tab, at most ANIMAL_LIST_ROWS (called by the list's
     * constructor). */
    static ShisanAnimalLabel *array_create(ShisanAnimalList *list);

    u8 visible;
    bool has_heart;  /* the record's friendship_x10 is 10 or more */
    u8 slot;         /* the row in the list */
    s8 velocity;     /* slide step per frame (-15/+15) */
    s8 accel;        /* +/-2 */
    u8 timer;        /* slide frames left (4) */
    u8 animal_index; /* GameState::animals index */
    s16 top_y;       /* row_y */
    FontNode *name_text;
    TouchManagerRow *touch_row;
    ShisanAnimalList *list;
    ShisanCursor *cursor;                      /* the list's cursor while this row has it */
    CellSprite *sprites[ANIMAL_LABEL_SPRITES]; /* by AnimalLabelSprite */
    u8 *icon_data[ANIMAL_LABEL_ICON_DATA];     /* never set; the destructor frees them */
};
IOH_CHECK_OFFSET(ShisanAnimalLabel, visible, 0x0E);
IOH_CHECK_OFFSET(ShisanAnimalLabel, has_heart, 0x0F);
IOH_CHECK_OFFSET(ShisanAnimalLabel, slot, 0x10);
IOH_CHECK_OFFSET(ShisanAnimalLabel, velocity, 0x11);
IOH_CHECK_OFFSET(ShisanAnimalLabel, accel, 0x12);
IOH_CHECK_OFFSET(ShisanAnimalLabel, timer, 0x13);
IOH_CHECK_OFFSET(ShisanAnimalLabel, animal_index, 0x14);
IOH_CHECK_OFFSET(ShisanAnimalLabel, top_y, 0x16);
IOH_CHECK_OFFSET(ShisanAnimalLabel, name_text, 0x18);
IOH_CHECK_OFFSET(ShisanAnimalLabel, touch_row, 0x1C);
IOH_CHECK_OFFSET(ShisanAnimalLabel, list, 0x20);
IOH_CHECK_OFFSET(ShisanAnimalLabel, cursor, 0x24);
IOH_CHECK_OFFSET(ShisanAnimalLabel, sprites, 0x28);
IOH_CHECK_OFFSET(ShisanAnimalLabel, icon_data, 0x50);
IOH_CHECK_SIZE(ShisanAnimalLabel, 0x58);

#endif
