/* ShisanAnimalLabel.cpp: one row of the animal list on the animals page (assets book): the
 * animal's name, its species, mental, pregnancy, feed, stress and product icons, the heart and the
 * touch widget that selects it.
 */
#include "ui/assets_book/ShisanAnimalLabel.hpp"

#include <nnsys/g2d/fmt/g2d_Common_data.h>

#include "common/animal_types.hpp"
#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/sound_labels.hpp"

#include "game/animals/animal_record.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/item_helpers.hpp"

#include "system/filesystem/xbb_file.hpp"
#include "system/filesystem/XbbArcManager.hpp"
#include "system/input/touch_manager_row.hpp"
#include "system/input/TouchManager.hpp"
#include "system/sound/sound.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/sprite.hpp"
#include "system/text/Font.hpp"
#include "system/text/FontManager.hpp"
#include "system/text/FontNode.hpp"

#include "ui/assets_book/shisan_cursor.hpp"
#include "ui/assets_book/shisan_touch_keys.hpp"
#include "ui/assets_book/ShisanAnimal.hpp"
#include "ui/assets_book/ShisanAnimalList.hpp"
#include "ui/assets_book/ShisanAnimalMenu.hpp"

// --------------------
// TYPES
// --------------------

/* An icon file pair in the label's name tables. */
struct LabelIconNames {
    const char *tiles;
    const char *palette;
};

// --------------------
// DATA
// --------------------

/* The row's palette: the background, the heart, the stress bar and the product background. */
static const char *s_palette = "animal_01.NCLR";

// --------------------
// FUNCTIONS
// --------------------

ShisanAnimalLabel::ShisanAnimalLabel()
{
    int i;

    name_text = 0;
    timer = 0;
    cursor = 0;
    for (i = 0; i < ANIMAL_LABEL_SPRITES; i++) {
        sprites[i] = 0;
    }
    for (i = 0; i < ANIMAL_LABEL_ICON_DATA; i++) {
        icon_data[i] = 0;
    }
    visible = 1;
    has_heart = 0;
}

ShisanAnimalLabel::~ShisanAnimalLabel()
{
    int i;

    for (i = 0; i < ANIMAL_LABEL_SPRITES; i++) {
        if (sprites[i] != 0) {
            CellSprite::destroy(sprites[i]);
        }
    }
    for (i = 0; i < ANIMAL_LABEL_ICON_DATA; i++) {
        if (icon_data[i] != 0) {
            delete[] icon_data[i];
        }
    }
    if (name_text != 0) {
        name_text->deactivate();
    }
    touch_row->deactivate();
}

/* A press puts the cursor on this row. */
void ShisanAnimalLabel::press()
{
    if (timer != 0) {
        return;
    }
    if (!press_gate()) {
        return;
    }
    if (cursor != 0) {
        return;
    }
    sound_play(SEQ_TOUCH, SOUND_VOICE_SE);
    list->select_row(this);
}

/* Slide the row while its timer runs. */
bool ShisanAnimalLabel::update()
{
    int i;
    CellSprite *sprite;

    if (cursor != 0) {
        cursor->draw();
    }
    if (timer == 0) {
        return true;
    }
    top_y += velocity;
    for (i = 0; i < ANIMAL_LABEL_HEART; i++) {
        sprite = sprites[i];
        if (sprite != 0) {
            sprite->rect.y += velocity;
        }
    }
    if (has_heart) {
        sprites[ANIMAL_LABEL_HEART]->rect.y += velocity;
    }
    if (name_text != 0) {
        name_text->y_move(velocity);
    }
    if (cursor != 0) {
        cursor->y_set(top_y);
    }
    velocity += accel;
    timer--;
    if (timer == 0) {
        list->slide_end(slot);
        set_y((short)(top_y + 5));
    }
    return true;
}

/* Draw the row's sprites and the heart. */
void ShisanAnimalLabel::render()
{
    int i;
    BillboardDrawList *draw_list;

    if (visible == 0) {
        return;
    }
    draw_list = BillboardDrawList::instance();
    for (i = 0; i < ANIMAL_LABEL_HEART; i++) {
        if (sprites[i] != 0) {
            draw_list->submit(sprites[i]);
        }
    }
    if (!has_heart) {
        return;
    }
    draw_list->submit(sprites[ANIMAL_LABEL_HEART]);
}

/* The list's rows, one per animal of its tab, at most ANIMAL_LIST_ROWS. */
ShisanAnimalLabel *ShisanAnimalLabel::array_create(ShisanAnimalList *list)
{
    ShisanAnimalLabel *rows;
    u8 i;

    rows = new ("ShisanAnimalLabel.cpp(282)") ShisanAnimalLabel[list->row_count_get()];
    for (i = 0; i < list->row_count_get(); i++)
        rows[i].init(list, i);
    return rows;
}

/* The row background and the heart. */
static const char *s_row_tiles = "animal_01.NCBR";
static const char *s_heart_tiles = "animal_heart01.NCBR";

/* Row `slot` of `list`: its y, the background, the heart (sized when the animal
 * is shown) and the touch row. */
void ShisanAnimalLabel::init(ShisanAnimalList *list, int slot)
{
    XbbTable *gfx_table;

    this->list = list;
    this->slot = slot;
    top_y = row_y(this->slot);
    gfx_table = this->list->menu_get()->page_get()->gfx_table_get();
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_row_tiles));
        sprites[ANIMAL_LABEL_BACKGROUND] =
            sprite_create_screen_named(tiles, gfx_table->data_by_name(palette), 128,
                                       (short)(top_y + 32), s_row_tiles, palette, 0, 0);
        sprites[ANIMAL_LABEL_BACKGROUND]->set_depth(3);
    }
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(s_heart_tiles));
        sprites[ANIMAL_LABEL_HEART] = sprite_create_screen_named_sized(
            tiles, gfx_table->data_by_name(palette), 0, 0, 0, 8, s_heart_tiles, palette, 0, 0);
        sprites[ANIMAL_LABEL_HEART]->set_depth(4);
    }
    touch_row = this->list->menu_get()->page_get()->touch_get()->row_add(
        this, 10, (short)(top_y + 5), 204, 38, SHISAN_TOUCH_KEY_LABEL);
}

/* The species icons' palettes. */
static const char *s_cow_palette = "animal_icon_cow.NCLR";
static const char *s_sheep_palette = "animal_icon_sheep.NCLR";

/* Show animal `animal` (a GameState::animals index): its name, its hearts, then by its type the
 * species icon, the mental, pregnancy, product and stress icons, and the feed icon. */
void ShisanAnimalLabel::set_animal(int animal)
{
    AnimalRecord *record;
    XbbTable *gfx_table;
    int i;
    int friendship;
    int hearts;

    animal_index = animal;
    if (name_text != 0) {
        name_text->deactivate();
        name_text = 0;
    }
    for (i = 0; i < ANIMAL_LABEL_BACKGROUND; i++) {
        if (sprites[i] != 0) {
            CellSprite::destroy(sprites[i]);
            sprites[i] = 0;
        }
    }
    sprites[ANIMAL_LABEL_BACKGROUND]->rect.y = top_y + 32;
    record = &GameState::instance()->animals[animal_index];
    name_text = list->fonts_get()->add_text(record->name, 56, 0, 4, 1, FONT_MENU_YELLOW);
    name_text->y_set(top_y + 16);
    friendship = record->friendship_x10 / 10;
    if (friendship != 0) {
        has_heart = true;
        hearts = heart_count(friendship, 1000);
        sprites[ANIMAL_LABEL_HEART]->set_position((short)(hearts * 4 + 56), (short)(top_y + 28));
        sprites[ANIMAL_LABEL_HEART]->rect.w = (short)(hearts * 8);
        sprites[ANIMAL_LABEL_HEART]->draw_size_x = (short)(hearts * 8);
    } else {
        has_heart = false;
    }
    gfx_table = list->menu_get()->page_get()->gfx_table_get();
    switch (record->type) {
    case ANIMAL_CHICK:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_hen_s.NCBR", "animal_icon_hen_s.NCLR");
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        build_stress(gfx_table);
        break;
    case ANIMAL_CHICKEN:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_hen_l.NCBR", "animal_icon_hen_l.NCLR");
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        build_stress(gfx_table);
        break;
    case ANIMAL_CALF:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_cow_s.NCBR", s_cow_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        build_stress(gfx_table);
        break;
    case ANIMAL_COW:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_cow_l.NCBR", s_cow_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        if (record->is_pregnant(0)) {
            sprites[ANIMAL_LABEL_PREGNANCY] = build_pregnancy_icon(gfx_table, ANIMAL_COW);
        }
        if (record->condition != ANIMAL_SICK) {
            sprites[ANIMAL_LABEL_PRODUCT_BACKGROUND] = build_product_background(gfx_table);
            /* The milk icon shows once the milk is taken: update_product_ready sets the mark
             * each night and milking clears it. */
            if (record->marks[ANIMAL_MARK_PRODUCT_READY] == 0) {
                XbbArcManager *bank = list->menu_get()->page_get()->item_bank_get();
                NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
                    bank->segment(ITEM_MILK * ITEM_ICON_SEGMENTS));
                sprites[ANIMAL_LABEL_PRODUCT_ITEM] = item_icon_sprite_create(
                    ITEM_MILK, tiles, bank->segment(ITEM_MILK * ITEM_ICON_SEGMENTS + 1), 196,
                    (short)(top_y + 24), 0, 0);
                sprites[ANIMAL_LABEL_PRODUCT_ITEM]->set_depth(5);
            }
        }
        build_stress(gfx_table);
        break;
    case ANIMAL_COW_PREGNANT:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_cow_l.NCBR", s_cow_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        sprites[ANIMAL_LABEL_PREGNANCY] = build_pregnancy_icon(gfx_table, ANIMAL_COW_PREGNANT);
        build_stress(gfx_table);
        break;
    case ANIMAL_LAMB:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_sheep_s.NCBR", s_sheep_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        build_stress(gfx_table);
        break;
    case ANIMAL_SHEEP:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_sheep_l.NCBR", s_sheep_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        if (record->is_pregnant(0)) {
            sprites[ANIMAL_LABEL_PREGNANCY] = build_pregnancy_icon(gfx_table, ANIMAL_SHEEP);
        }
        if (record->condition != ANIMAL_SICK) {
            sprites[ANIMAL_LABEL_PRODUCT_BACKGROUND] = build_product_background(gfx_table);
        }
        build_stress(gfx_table);
        break;
    case ANIMAL_SHEEP_NAKED:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_sheep_naked.NCBR", s_sheep_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        build_stress(gfx_table);
        /* ANIMAL_COUNTER_WAIT_DAYS counts a shorn sheep's nights: the wool icon marks one shorn
         * today. */
        if (record->counters[ANIMAL_COUNTER_WAIT_DAYS] == 0) {
            sprites[ANIMAL_LABEL_PRODUCT_BACKGROUND] = build_product_background(gfx_table);
            XbbArcManager *bank = list->menu_get()->page_get()->item_bank_get();
            NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
                bank->segment(ITEM_WOOL * ITEM_ICON_SEGMENTS));
            sprites[ANIMAL_LABEL_PRODUCT_ITEM] = item_icon_sprite_create(
                ITEM_WOOL, tiles, bank->segment(ITEM_WOOL * ITEM_ICON_SEGMENTS + 1), 196,
                (short)(top_y + 24), 0, 0);
            sprites[ANIMAL_LABEL_PRODUCT_ITEM]->set_depth(5);
        }
        break;
    case ANIMAL_SHEEP_PREGNANT:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_sheep_l.NCBR", s_sheep_palette);
        sprites[ANIMAL_LABEL_MENTAL] = build_mental_icon(gfx_table);
        sprites[ANIMAL_LABEL_PREGNANCY] = build_pregnancy_icon(gfx_table, ANIMAL_SHEEP_PREGNANT);
        build_stress(gfx_table);
        break;
    case ANIMAL_DOG:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_dog.NCBR", "animal_icon_dog.NCLR");
        break;
    case ANIMAL_HORSE:
        sprites[ANIMAL_LABEL_SPECIES] =
            build_species_icon(gfx_table, "animal_icon_horse.NCBR", "animal_icon_horse.NCLR");
        break;
    }
    sprites[ANIMAL_LABEL_FEED] = build_feed_icon(record);
}

/* The pregnancy icon (animal_seed_cow / animal_seed_sheep) of animal type `type`. */
CellSprite *ShisanAnimalLabel::build_pregnancy_icon(XbbTable *gfx_table, unsigned int type)
{
    static LabelIconNames pregnancy_icons[] = {
        {"animal_seed_cow.NCBR", "animal_seed_cow.NCLR"},
        {"animal_seed_sheep.NCBR", "animal_seed_sheep.NCLR"},
    };
    int selection = -1;
    const char *palette;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette_data;
    CellSprite *sprite;

    switch (type) {
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
        selection = 0;
        break;
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_PREGNANT:
        selection = 1;
        break;
    }
    palette = pregnancy_icons[selection].palette;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(
        gfx_table->data_by_name(pregnancy_icons[selection].tiles));
    palette_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette));
    sprite = sprite_create_screen_named(tiles, palette_data, 20, (short)(top_y + 32),
                                        pregnancy_icons[selection].tiles, palette, 0, 0);
    sprite->set_depth(5);
    return sprite;
}

/* The species icon, from the files `tiles_name` and `palette_name`. */
CellSprite *ShisanAnimalLabel::build_species_icon(XbbTable *gfx_table, const char *tiles_name,
                                                  const char *palette_name)
{
    NNSG2dBinaryFileHeader *tiles =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(tiles_name));
    NNSG2dBinaryFileHeader *palette_data =
        static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette_name));
    int y = this->top_y;
    CellSprite *sprite = sprite_create_screen_named(tiles, palette_data, 40, (short)(y + 24),
                                                    tiles_name, palette_name, 0, 0);
    sprite->set_depth(5);
    return sprite;
}

/* The stress bar and, for a stressed animal other than the dog, its fill (a
 * tenth of the bar per ten points). */
void ShisanAnimalLabel::build_stress(XbbTable *gfx_table)
{
    AnimalRecord *record;
    int stress;
    int level;

    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_stress_bar.NCBR"));
        sprites[ANIMAL_LABEL_STRESS_BAR] = sprite_create_screen_named(
            tiles, gfx_table->data_by_name(palette), 112, (short)(top_y + 36),
            "animal_stress_bar.NCBR", palette, 0, 0);
        sprites[ANIMAL_LABEL_STRESS_BAR]->set_depth(4);
    }
    record = &GameState::instance()->animals[animal_index];
    /* Never the dog: set_animal builds no stress bar for the dog or the horse. */
    if (record->type == ANIMAL_DOG) {
        stress = 0;
    } else {
        stress = record->stress;
    }
    if (stress == 0) {
        return;
    }
    level = (stress - 1) / 10 + 1;
    {
        const char *palette = s_palette;
        NNSG2dBinaryFileHeader *tiles =
            static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("animal_stress.NCBR"));
        sprites[ANIMAL_LABEL_STRESS] = sprite_create_screen_named_sized(
            tiles, gfx_table->data_by_name(palette), (short)(level * 4 + 56), (short)(top_y + 36),
            (short)(level * 8), 8, "animal_stress.NCBR", palette, 0, 0);
        sprites[ANIMAL_LABEL_STRESS]->set_depth(5);
    }
}

/* The feed icon of `record`, if it has one. */
CellSprite *ShisanAnimalLabel::build_feed_icon(AnimalRecord *record)
{
    CellSprite *result;

    if (record->marks[ANIMAL_MARK_FED] == 0) {
        return 0;
    }
    result = 0;
    switch (record->type) {
    case ANIMAL_CHICK:
    case ANIMAL_CHICKEN:
        result = build_item_icon(ITEM_BIRD_FEED_2, 20);
        break;
    case ANIMAL_CALF:
    case ANIMAL_COW:
    case ANIMAL_COW_PREGNANT:
    case ANIMAL_LAMB:
    case ANIMAL_SHEEP:
    case ANIMAL_SHEEP_NAKED:
    case ANIMAL_SHEEP_PREGNANT:
        result = build_item_icon(ITEM_FODDER, 24);
        break;
    case ANIMAL_DOG:
    case ANIMAL_HORSE:
        return 0;
    default:
        break;
    }
    return result;
}

/* The icon of `item` from the page's item bank. */
CellSprite *ShisanAnimalLabel::build_item_icon(unsigned int item, int dy)
{
    XbbArcManager *bank;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette;
    CellSprite *sprite;

    bank = list->menu_get()->page_get()->item_bank_get();
    tiles = static_cast<NNSG2dBinaryFileHeader *>(bank->segment(item * ITEM_ICON_SEGMENTS));
    palette = static_cast<NNSG2dBinaryFileHeader *>(bank->segment(item * ITEM_ICON_SEGMENTS + 1));
    sprite = item_icon_sprite_create(item, tiles, palette, 168, (short)(top_y + dy), 0, 0);
    sprite->set_depth(4);
    return sprite;
}

/* The background behind the product icon. */
CellSprite *ShisanAnimalLabel::build_product_background(XbbTable *gfx_table)
{
    const char *palette;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette_data;
    int y;
    CellSprite *sprite;

    palette = s_palette;
    tiles = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name("animal_02.NCBR"));
    palette_data = static_cast<NNSG2dBinaryFileHeader *>(gfx_table->data_by_name(palette));
    y = this->top_y;
    sprite = sprite_create_screen_named(tiles, palette_data, 200, (short)(y + 24), "animal_02.NCBR",
                                        palette, 0, 0);
    sprite->set_depth(4);
    return sprite;
}

/* The mental state icon of the row's animal: health, anger or sick. */
CellSprite *ShisanAnimalLabel::build_mental_icon(XbbTable *gfx_table)
{
    unsigned char state = GameState::instance()->animals[animal_index].condition;
    CellSprite *sprite = 0;
    NNSG2dBinaryFileHeader *tiles;
    NNSG2dBinaryFileHeader *palette_data;
    int y;

    switch (state) {
    case ANIMAL_HEALTHY:
        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon_health.NCBR"));
        palette_data = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon.NCLR"));
        y = this->top_y;
        sprite = sprite_create_screen_named(tiles, palette_data, 20, (short)(y + 16),
                                            "animal_mentalicon_health.NCBR",
                                            "animal_mentalicon.NCLR", 0, 0);
        break;
    case ANIMAL_STRESSED:
        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon_anger.NCBR"));
        palette_data = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon.NCLR"));
        y = this->top_y;
        sprite = sprite_create_screen_named(tiles, palette_data, 20, (short)(y + 16),
                                            "animal_mentalicon_anger.NCBR",
                                            "animal_mentalicon.NCLR", 0, 0);
        break;
    case ANIMAL_SICK:
        tiles = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon_sick.NCBR"));
        palette_data = static_cast<NNSG2dBinaryFileHeader *>(
            gfx_table->data_by_name("animal_mentalicon.NCLR"));
        y = this->top_y;
        sprite = sprite_create_screen_named(tiles, palette_data, 20, (short)(y + 16),
                                            "animal_mentalicon_sick.NCBR", "animal_mentalicon.NCLR",
                                            0, 0);
        break;
    }
    sprite->set_depth(4);
    return sprite;
}

/* Slide up (velocity -15, accel +2, four frames). */
void ShisanAnimalLabel::slide_up_begin()
{
    velocity = -15;
    accel = 2;
    timer = 4;
}

/* Slide down (velocity +15, accel -2, four frames). */
void ShisanAnimalLabel::slide_down_begin()
{
    velocity = 15;
    accel = -2;
    timer = 4;
}

/* Place the row above the list. */
void ShisanAnimalLabel::y_above_set()
{
    top_y = row_y(-1);
}

/* Place the row below the three visible rows. */
void ShisanAnimalLabel::y_below_set()
{
    top_y = row_y(ANIMAL_LIST_ROWS - 1);
}

/* Put the cursor on this row and show its animal on `panel`. */
void ShisanAnimalLabel::cursor_show(ShisanCursor *cursor, SubAnimal *panel)
{
    panel->show_animal((s8)animal_index);
    this->cursor = cursor;
    cursor->y_set(top_y);
}

/* Take the cursor off. */
void ShisanAnimalLabel::cursor_clear()
{
    cursor = 0;
}

/* Show or hide the row and its touch rectangle. */
void ShisanAnimalLabel::visible_set(int visible)
{
    this->visible = visible;
    touch_row->enable_gated(this->visible);
}

/* The row's animal record index. */
u8 ShisanAnimalLabel::animal_index_get()
{
    return animal_index;
}

/* The y of row `index`. */
short ShisanAnimalLabel::row_y(int index)
{
    return (short)(index * ANIMAL_LABEL_ROW_HEIGHT + ANIMAL_LABEL_FIRST_Y);
}
