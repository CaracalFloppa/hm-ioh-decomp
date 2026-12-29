/* The SubSheep screen: the upper screen of the shearing minigame. It draws a pile of wool that
 * fills with the progress, ten notes on a staff that count the time, and the player's reaction
 * to the progress, a face and a speech bubble. */
#ifndef IOH_SUBSHEEP_HPP
#define IOH_SUBSHEEP_HPP

#include "common/map_ids.hpp"
#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/objects/object_node.hpp"
#include "system/sprite/sprite_types.hpp"

#include "ui/sprite_screen.hpp"
#include "ui/sub_screen_base.hpp"

/* The sheep's art (SubSheep::art): indoors or outdoors (up to MAP_RICE_FIELD_AREA), the boy's or
 * the girl's (STAT_PLAYER_IS_GIRL). */
enum SubSheepArt {
    SUB_SHEEP_INSIDE_M,
    SUB_SHEEP_INSIDE_W,
    SUB_SHEEP_OUTDOORS_M,
    SUB_SHEEP_OUTDOORS_W,
    SUB_SHEEP_ARTS,
};

#define SUB_SHEEP_WOOL_SPRITES 25 /* the pile of wool: one piece for each four points of progress */
#define SUB_SHEEP_TIME_NOTES 10   /* the notes: one for each tenth of the countdown */

/* SubSheep::streams: 0..24 never drawn, then the pile of wool, the notes, the speech bubble and
 * the word TIME. */
enum SubSheepStream {
    SUB_SHEEP_STREAM_WOOL = SUB_SHEEP_WOOL_SPRITES,
    SUB_SHEEP_STREAM_NOTES = SUB_SHEEP_STREAM_WOOL + SUB_SHEEP_WOOL_SPRITES,
    SUB_SHEEP_STREAM_REACTION = SUB_SHEEP_STREAM_NOTES + SUB_SHEEP_TIME_NOTES,
    SUB_SHEEP_STREAM_TIME,
    SUB_SHEEP_STREAMS,
};

/* The shearing minigame's upper screen: an object node with two more bases, a SubScreenBase and
 * a SpriteScreen. Its members are in src/game/minigames/SubSheep.cpp. */
struct SubSheep : ObjectNode, SubScreenBase, SpriteScreen {
    SubSheep(MapId map); /* on map `map` */
    virtual ~SubSheep();
    virtual bool update(); /* returns 1 */
    virtual void render();
    virtual void vblank();
    void stream_init();      /* load the sprite set, each stream's animation */
    void sprites_draw();     /* the wool, the notes, the speech bubble and TIME */
    void progress_update();  /* follow the minigame's progress */
    bool countdown_update(); /* follow its countdown; 0 until it runs */
    void reaction_update();  /* the player's face and the speech bubble */

    u8 *gfx;                              /* the screen's .bin, loaded whole */
    XbbTable *gfx_table;                  /* the .bin's XBB table */
    u32 art;                              /* SubSheepArt: the row of the art tables */
    ObjStream streams[SUB_SHEEP_STREAMS]; /* SubSheepStream */
    u8 reaction;                          /* the marks passed, 0..4 */
    u8 wool_count;                        /* the pieces of wool drawn (progress / 4) */
    u8 note_count;                        /* the notes drawn */
    bool time_flashing;                   /* TIME flashes: the last 300 frames */
    bool counting;                        /* the countdown runs: draw the speech bubble */
    u8 progress;                          /* the minigame's progress, low byte */
    u16 bg2_vofs;                         /* BG2VOFS_SUB */
    u16 bg2_hofs;                         /* BG2HOFS_SUB, scrolls by one each update */
};

IOH_CHECK_OFFSET(SubSheep, gfx, 0x20);
IOH_CHECK_OFFSET(SubSheep, gfx_table, 0x24);
IOH_CHECK_OFFSET(SubSheep, art, 0x28);
IOH_CHECK_OFFSET(SubSheep, streams, 0x2C);
IOH_CHECK_OFFSET(SubSheep, reaction, 0xDBC);
IOH_CHECK_OFFSET(SubSheep, counting, 0xDC0);
IOH_CHECK_OFFSET(SubSheep, bg2_vofs, 0xDC2);
IOH_CHECK_OFFSET(SubSheep, bg2_hofs, 0xDC4);
IOH_CHECK_SIZE(SubSheep, 0xDC8);

#endif
