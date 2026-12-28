/* hand_node.hpp: the class of src/game/minigames/hand_node.cpp. */
#ifndef IOH_HAND_NODE_HPP
#define IOH_HAND_NODE_HPP

#include "common/types.h"

#include "game/calendar/game_clock.hpp"
#include "game/minigames/cell_sprite_handles.hpp"
#include "game/minigames/nadenade_animal_node.hpp"

#include "system/objects/object_node.hpp"

/* The progress that finishes the petting minigame (s_stage_ends' last). Without a stroke
 * (update_idle) the animal takes its idle pose after NADENADE_IDLE_FRAMES, its long idle pose
 * after NADENADE_IDLE_LONG_FRAMES, then loses NADENADE_IDLE_DRAIN each second. */
#define NADENADE_PROGRESS_LIMIT 10000
#define NADENADE_STROKE_RADIUS 48 /* pixels from the animal's head within which a stroke counts */
#define NADENADE_IDLE_FRAMES (3 * FRAMES_PER_SECOND)
#define NADENADE_IDLE_LONG_FRAMES (6 * FRAMES_PER_SECOND)
#define NADENADE_IDLE_DRAIN (-400)

/* HandNode: the petting hand (HAND) that follows the stylus: stroking near the
 * animal's head advances the minigame's progress and ends the animal's idle pose. */
struct HandNode : ObjectNode {
    HandNode(NadenadeAnimalNode *model);
    virtual ~HandNode();
    virtual bool update();
    virtual void render();                  /* the hand while touching */
    static void *operator new(size_t size); /* a block of NADENADE_POOL_HAND */
    void create_sprite();                   /* the hand sprite */
    void release_sprite();
    void track_touch();            /* touching = stylus held; the hand follows it */
    void measure_stroke();         /* the length of a stroke near the animal's head */
    void add_stroke(int distance); /* pixels, added to the progress; 1 or less does not count */
    void update_idle();            /* the animal's pose by the frames without a stroke */
    void update_hook();            /* empty */

    SpriteHandle hand;
    NadenadeAnimalNode *model;
    int last_x; /* the stylus at the previous frame */
    int last_y;
    int idle_frames; /* frames since the last counted stroke */
    bool touching;
    bool near_head; /* the stylus is within NADENADE_STROKE_RADIUS of the animal's head */
};
IOH_CHECK_OFFSET(HandNode, hand, 0x14);
IOH_CHECK_OFFSET(HandNode, model, 0x18);
IOH_CHECK_OFFSET(HandNode, last_x, 0x1C);
IOH_CHECK_OFFSET(HandNode, idle_frames, 0x24);
IOH_CHECK_OFFSET(HandNode, touching, 0x28);
IOH_CHECK_OFFSET(HandNode, near_head, 0x29);
IOH_CHECK_SIZE(HandNode, 0x2C);

/* The minigame's progress limit, in the same file as NadenadeAnimalNode::progress_stage. */
int nadenade_progress_limit(void); /* NADENADE_PROGRESS_LIMIT */

#endif
