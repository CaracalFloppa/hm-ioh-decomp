/* The SubCow screen: the upper screen of the milking minigame, laid out like SubSheep
 * (game/minigames/SubSheep.hpp): ten notes on a staff that count the time and the player's
 * reaction to the progress, a face and a speech bubble. */
#ifndef IOH_SUBCOW_HPP
#define IOH_SUBCOW_HPP

#include "common/map_ids.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

/* SubCow::art: the art's row, by the map (I inside the barn, O outdoors, the outdoor areas up to
 * MAP_RICE_FIELD_AREA) and the player (M Mark, W Chelsea: STAT_PLAYER_IS_GIRL). */
enum SubCowArt {
    SUB_COW_INSIDE_M,
    SUB_COW_INSIDE_W,
    SUB_COW_OUTDOORS_M,
    SUB_COW_OUTDOORS_W,
    SUB_COW_ARTS,
};

#define SUB_COW_TIME_NOTES 10 /* the notes: one for each tenth of the countdown */

/* SubCow::streams: the speech bubble, the word TIME, then the notes. */
enum SubCowStream {
    SUB_COW_STREAM_REACTION,
    SUB_COW_STREAM_TIME,
    SUB_COW_STREAM_NOTES,
    SUB_COW_STREAMS = SUB_COW_STREAM_NOTES + SUB_COW_TIME_NOTES,
};

/* The milking minigame's upper screen: an object node with two more bases, a SubScreenBase and a
 * SpriteScreen. Its members are in src/game/minigames/SubCow.cpp. */
struct SubCow : ObjectNode, SubScreenBase, SpriteScreen {
    SubCow(MapId map); /* on map `map` */
    virtual ~SubCow();
    virtual bool update(); /* returns 1 */
    virtual void render();
    virtual void vblank();
    void stream_init();      /* load the sprite set, each stream's animation */
    void sprites_draw();     /* the notes, the speech bubble and TIME */
    void progress_update();  /* follow the minigame's progress */
    bool countdown_update(); /* follow its countdown; 0 until it runs */
    void reaction_update();  /* the player's face and the speech bubble */

    u8 *gfx;                            /* the screen's .bin, loaded whole */
    XbbTable *gfx_table;                /* the .bin's XBB table */
    u32 art;                            /* SubCowArt: the art tables' row */
    ObjStream streams[SUB_COW_STREAMS]; /* SubCowStream */
    u8 progress;                        /* the minigame's progress, low byte */
    u8 reaction;                        /* the marks passed, 0..4 (it also steps back) */
    u8 note_count;                      /* the notes drawn */
    bool time_flashing;                 /* TIME flashes: the last 300 frames */
    bool counting;                      /* the countdown runs: draw the speech bubble */
    u16 bg3_vofs;                       /* BG3VOFS_SUB */
    u16 bg3_hofs;                       /* BG3HOFS_SUB, scrolls by one each update */
};

IOH_CHECK_OFFSET(SubCow, gfx, 0x20);
IOH_CHECK_OFFSET(SubCow, gfx_table, 0x24);
IOH_CHECK_OFFSET(SubCow, art, 0x28);
IOH_CHECK_OFFSET(SubCow, streams, 0x2C);
IOH_CHECK_OFFSET(SubCow, progress, 0x2CC);
IOH_CHECK_OFFSET(SubCow, counting, 0x2D0);
IOH_CHECK_OFFSET(SubCow, bg3_vofs, 0x2D2);
IOH_CHECK_OFFSET(SubCow, bg3_hofs, 0x2D4);
IOH_CHECK_SIZE(SubCow, 0x2D8);

#endif
