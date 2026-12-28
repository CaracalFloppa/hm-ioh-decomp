/* SubAnimal.hpp: the SubAnimal screen, the animal panel on the upper screen that the animals
 * page owns (ShisanAnimal.cpp makes and deletes it). */
#ifndef IOH_SUB_ANIMAL_HPP
#define IOH_SUB_ANIMAL_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

struct GameState;

/* SubAnimal's icon streams (icon_streams_load: animal_<name>_icon), the one render draws. */
enum SubAnimalIcon {
    SUB_ANIMAL_ICON_COW,
    SUB_ANIMAL_ICON_HEN,
    SUB_ANIMAL_ICON_PET, /* the dog and the horse */
    SUB_ANIMAL_ICON_SHEEP,
    SUB_ANIMAL_ICON_COUNT,
};

/* An icon stream's sequences: a farm animal's by age, the pets' by kind. */
enum SubAnimalSequence {
    SUB_ANIMAL_SEQUENCE_YOUNG = 0,
    SUB_ANIMAL_SEQUENCE_GROWN = 1,
    SUB_ANIMAL_SEQUENCE_NAKED = 2, /* a sheep without its wool */
    SUB_ANIMAL_SEQUENCE_DOG = 0,
    SUB_ANIMAL_SEQUENCE_HORSE = 1,
};

/* The animal panel. An object node with three more bases: a SubScreenBase, a SpriteScreen and a
 * SubFontManager. */
struct SubAnimal : ObjectNode, SubScreenBase, SpriteScreen, SubFontManager {
    SubAnimal(); /* ShisanAnimal's pool slot */
    virtual ~SubAnimal();
    virtual bool update(); /* returns 1 */
    virtual void render();
    virtual void vblank();
    /* Show animal `animal` (its name, stats and art; -1 none); ShisanAnimalLabel::cursor_show calls
     * it. */
    void show_animal(int animal);
    void icon_streams_load(); /* the cow, hen, pet and sheep icon streams (the constructor) */
    void icon_draw();         /* the selected icon stream at (64, 32) (render) */

    struct GameState *game_state;
    u8 *gfx;             /* the panel's .bin, loaded whole */
    XbbTable *gfx_table; /* the .bin's gfx table */
    s8 icon_kind;        /* the SubAnimalIcon render draws, -1 none */
    s8 icon_sequence;    /* its SubAnimalSequence, -1 none */
    ObjStream streams[SUB_ANIMAL_ICON_COUNT];
    /* the object index of animal_num_w_0.knsc, the digits draw_number starts at */
    u16 white_digits;
};

IOH_CHECK_OFFSET(SubAnimal, game_state, 0x34);
IOH_CHECK_OFFSET(SubAnimal, gfx, 0x38);
IOH_CHECK_OFFSET(SubAnimal, gfx_table, 0x3C);
IOH_CHECK_OFFSET(SubAnimal, icon_kind, 0x40);
IOH_CHECK_OFFSET(SubAnimal, streams, 0x44);
IOH_CHECK_OFFSET(SubAnimal, white_digits, 0x124);
IOH_CHECK_SIZE(SubAnimal, 0x128);

#endif
