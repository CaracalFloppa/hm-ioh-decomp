/* SubNameBirth.hpp: the SubNameBirth screen, the upper screen of the name and birthday entry
 * screens. InputScreen and InputBirthday allocate it from an object pool and construct it with a
 * SubNameBirthType. It draws the "event_up_normal" frame and the type's picture, and animates the
 * animals'. */
#ifndef IOH_SUBNAMEBIRTH_HPP
#define IOH_SUBNAMEBIRTH_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/text/SubFontManager.hpp"

#include "ui/sub_screen_base.hpp"

struct GameState;

/* The picture types (SubNameBirth's `type`), under the developers' names: the pictures' own files
 * rom/console/SubNameBirth_Hero.bin .. SubNameBirth_SheepL.bin (SubNameBirth.cpp's tables). */
enum SubNameBirthType {
    SUB_NAME_BIRTH_HERO = 0,
    SUB_NAME_BIRTH_HEROINE = 1,
    SUB_NAME_BIRTH_DOG = 2,
    SUB_NAME_BIRTH_HORSE = 3,
    SUB_NAME_BIRTH_COW_S = 4,
    SUB_NAME_BIRTH_COW_L = 5,
    SUB_NAME_BIRTH_HEN_S = 6,
    SUB_NAME_BIRTH_HEN_L = 7,
    SUB_NAME_BIRTH_SHEEP_S = 8,
    SUB_NAME_BIRTH_SHEEP_L = 9,
    SUB_NAME_BIRTH_TYPE_COUNT = 10,
};

/* The screen. An object node with two more bases: a SubScreenBase and a
 * SubFontManager. */
struct SubNameBirth : ObjectNode, SubScreenBase, SubFontManager {
    SubNameBirth(u8 type_arg, int name_entry);
    virtual ~SubNameBirth();
    virtual bool update();
    virtual void render(); /* empty */
    virtual void vblank();

    struct GameState *game_state; /* GameState::instance() */
    u32 unk_34;                   /* never read or written */
    u8 *frame_gfx;                /* the frame's .bin, freed once drawn */
    XbbTable *frame_gfx_table;    /* its XBB table, the same */
    u8 *picture_gfx;              /* the picture's .bin (one per type) */
    XbbTable *picture_gfx_table;  /* over picture_gfx */
    u8 type;                      /* enum SubNameBirthType */
    u8 anim_frame;                /* the animal's animation frame */
    u8 anim_timer;                /* updates it has been shown */
};

IOH_CHECK_OFFSET(SubNameBirth, game_state, 0x30);
IOH_CHECK_OFFSET(SubNameBirth, frame_gfx, 0x38);
IOH_CHECK_OFFSET(SubNameBirth, picture_gfx_table, 0x44);
IOH_CHECK_OFFSET(SubNameBirth, type, 0x48);
IOH_CHECK_OFFSET(SubNameBirth, anim_timer, 0x4A);
IOH_CHECK_SIZE(SubNameBirth, 0x4C);

#endif
