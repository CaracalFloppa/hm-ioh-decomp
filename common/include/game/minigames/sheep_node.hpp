/* sheep_node.hpp: the class of src/game/minigames/sheep_node.cpp. */
#ifndef IOH_SHEEP_NODE_HPP
#define IOH_SHEEP_NODE_HPP

#include <nnsys/g3d/sbc.h>

#include "common/fx.hpp"
#include "common/types.h"

#include "game/minigames/model_anm_wrapper.hpp"
#include "game/minigames/model_node.hpp"

#include "system/objects/object_node.hpp"

/* SheepNode: the sheep of the shearing minigame. It runs between random opposite points of an
 * 8-direction ring. Each touch shears one piece of wool off (up to SHEEP_WOOL_PIECES): wool
 * tufts fly off, the piece goes, and the run speeds up with the count sheared, its face changing
 * for the last stage (fanim); a puff of smoke marks each loop of the run animation. The model's
 * render callbacks record its body position (the touch hotspot) and hide the first `sheared`
 * wool pieces. */
struct SheepNode : ObjectNode {
    SheepNode();
    virtual ~SheepNode();
    virtual bool update();
    virtual void render(); /* the model's */
    static void *operator new(size_t size);
    static const fx32 start_xz; /* x and z far off the screen, until pick_run */
    void load_model();
    void free_model();
    void update_play();  /* the touch and the countdown */
    void move();         /* a step; at the target a new run, or, finished, no sheep */
    void update_model(); /* run speed, wool, smoke */
    void touch_update(); /* shearing */
    void pick_run();     /* a new start and target */
    bool target_passed();
    bool at_target();
    VecFx32 direction_to_target(); /* normalized */
    bool shear();                  /* false at the limit */
    bool can_shear();              /* fewer than SHEEP_WOOL_PIECES sheared */
    u32 sheared_count();
    void register_callbacks(); /* the model's render init */

    ModelNode model;
    ModelAnmWrapper run;   /* SHEEP_wool_run.nsbca, slot 0 */
    ModelAnmWrapper fanim; /* fanim.nsbta (the face), slot 3 */
    VecFx32 pos;
    VecFx32 direction; /* unit direction; move() scales it by the run speed */
    VecFx32 target;
    VecFx32 hotspot;    /* the body's position, recorded while rendering */
    u32 sheared;        /* wool pieces cut off so far */
    s32 shear_cooldown; /* frames until the next touch counts */
};
IOH_CHECK_OFFSET(SheepNode, model, 0x14);
IOH_CHECK_OFFSET(SheepNode, run, 0x30);
IOH_CHECK_OFFSET(SheepNode, fanim, 0x50);
IOH_CHECK_OFFSET(SheepNode, pos, 0x70);
IOH_CHECK_OFFSET(SheepNode, direction, 0x7C);
IOH_CHECK_OFFSET(SheepNode, target, 0x88);
IOH_CHECK_OFFSET(SheepNode, hotspot, 0x94);
IOH_CHECK_OFFSET(SheepNode, sheared, 0xA0);
IOH_CHECK_OFFSET(SheepNode, shear_cooldown, 0xA4);
IOH_CHECK_SIZE(SheepNode, 0xA8);

#define SHEEP_WOOL_PIECES 25 /* the pieces of wool a sheep has to shear (Wool_1 .. Wool_25) */
#define SHEEP_PIECE_POINTS 4 /* the progress a piece brings */
#define SHEEP_PROGRESS_LIMIT (SHEEP_WOOL_PIECES * SHEEP_PIECE_POINTS)
#define SHEEP_SHEAR_COOLDOWN 15 /* frames after a cut in which touches do not count */
#define SHEEP_TOUCH_RADIUS 24   /* pixels from the body within which a touch cuts */

/* sheep_shear_stage's stages: the run speeds up as the wool comes off. */
enum SheepShearStage {
    SHEEP_SHEAR_EARLY,  /* up to SHEEP_SHEAR_EARLY_MAX pieces sheared */
    SHEEP_SHEAR_MIDDLE, /* up to SHEEP_SHEAR_MIDDLE_MAX */
    SHEEP_SHEAR_LATE,
    SHEEP_SHEAR_STAGE_COUNT,
};
#define SHEEP_SHEAR_EARLY_MAX 10
#define SHEEP_SHEAR_MIDDLE_MAX 20

/* The file's free functions: the tables by the count sheared, the ring of points it runs between,
 * the progress limit and the model's render callbacks (they take the G3 render state). */
int sheep_run_speed(int sheared); /* the run speed */
int sheep_run_frame_step(int sheared);
int sheep_fanim_frame(int sheared);
int sheep_shear_stage(unsigned int sheared); /* a SheepShearStage */
void sheep_ring_points_init(void);
void sheep_ring_points_pick(VecFx32 *start, VecFx32 *target);
int sheep_progress_limit(void); /* SHEEP_PROGRESS_LIMIT */
void sheep_render_callbacks_set(NNSG3dRS *render_state);
void sheep_hotspot_capture(NNSG3dRS *render_state);
void sheep_sheared_wool_hide(NNSG3dRS *render_state);

#endif
