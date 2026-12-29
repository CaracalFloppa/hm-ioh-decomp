/* nadenade_animal_node.hpp: the classes of src/game/minigames/nadenade_animal_node.cpp. */
#ifndef IOH_NADENADE_ANIMAL_NODE_HPP
#define IOH_NADENADE_ANIMAL_NODE_HPP

#include <nnsys/g3d/sbc.h>

#include "common/fx.hpp"
#include "common/types.h"

#include "game/minigames/model_anm_wrapper.hpp"
#include "game/minigames/model_node.hpp"

#include "system/objects/object_node.hpp"

/* NadenadeAnimalPart: one animation of the petted animal, a ModelAnmWrapper bound to the model
 * with two update hooks. */
struct NadenadeAnimalPart {
    NadenadeAnimalPart();
    virtual ~NadenadeAnimalPart();
    void free();                /* detaches the animation */
    virtual void update();      /* empty */
    virtual void post_update(); /* empty */
    ModelAnmWrapper *anm();

    ModelAnmWrapper wrapper;
};
IOH_CHECK_OFFSET(NadenadeAnimalPart, wrapper, 0x04);
IOH_CHECK_SIZE(NadenadeAnimalPart, 0x24);

/* The body animations, in the files' order. */
enum NadenadeBodyAnim {
    NADENADE_BODY_STOP,
    NADENADE_BODY_SIT,
    NADENADE_BODY_CRY,
    NADENADE_BODY_CLOSING, /* the closing pose's own, for the highest progress */
};

/* NadenadeAnimalBody: the animal's four body animations: stop, sit down, cry, and the closing
 * pose's own (the chick and the chicken flap, most of the others show an emotion, "kanjyo" in the
 * file names; the dog's and the horse's second and third differ too: drooping ears, shivering,
 * looking round). Each is an optional intro channel (2 * anim, played once) and a loop channel (2 *
 * anim + 1); a change waits for the running animation to end. */
struct NadenadeAnimalBody : NadenadeAnimalPart {
    NadenadeAnimalBody();
    virtual ~NadenadeAnimalBody();
    void load(ModelNode *model, int animal_type); /* an intro and a loop for each */
    virtual void update();                        /* empty */
    virtual void post_update();                   /* the queued animation, or the loop */
    void queue(int next);                         /* a NadenadeBodyAnim, or -1 for none */
    void set_anim(int next);                      /* its intro if it has one */
    void play(int with_intro);
    int channel(int index, int with_intro);
    u8 has_intro(int index);

    int anim;
    int queued;  /* the animation post_update switches to, -1 none */
    u8 unk_2C;   /* the constructor clears it; nothing reads it */
    u8 intro[4]; /* the animation has an intro channel */
};
IOH_CHECK_OFFSET(NadenadeAnimalBody, anim, 0x24);
IOH_CHECK_OFFSET(NadenadeAnimalBody, queued, 0x28);
IOH_CHECK_OFFSET(NadenadeAnimalBody, intro, 0x2D);
IOH_CHECK_SIZE(NadenadeAnimalBody, 0x34);

/* NadenadeAnimalFanim: the texture animation (fanim.nsbta), stopped at one of five frames. */
struct NadenadeAnimalFanim : NadenadeAnimalPart {
    NadenadeAnimalFanim();
    virtual ~NadenadeAnimalFanim();
    void load(ModelNode *model, int animal_type); /* slot 3 */
    void set_frame(int index);
};
IOH_CHECK_SIZE(NadenadeAnimalFanim, 0x24);

/* The cheeks' looks: frame 10 of cheek.nsbma, the blush, or frame 0. */
enum NadenadeCheek { NADENADE_CHEEK_BLUSH, NADENADE_CHEEK_PLAIN };

/* NadenadeAnimalCheek: the cheek material animation (cheek.nsbma), looping; it holds while the
 * frame passes `hold`. */
struct NadenadeAnimalCheek : NadenadeAnimalPart {
    NadenadeAnimalCheek();
    virtual ~NadenadeAnimalCheek();
    void load(ModelNode *model, int animal_type); /* slot 2 */
    virtual void update();
    virtual void post_update(); /* empty */
    void set_state(NadenadeCheek cheek);

    s32 hold; /* fx32 */
};
IOH_CHECK_OFFSET(NadenadeAnimalCheek, hold, 0x24);
IOH_CHECK_SIZE(NadenadeAnimalCheek, 0x28);

/* The petted animal's model (NadenadeAnimalNode::model_of of its AnimalType), by its directory
 * under rom/mdls/NADENADE/: the pregnant cow and sheep use the grown ones', the shorn sheep
 * SHEEP_a. */
enum NadenadeModel {
    NADENADE_MODEL_CHICK,
    NADENADE_MODEL_CHICKEN,
    NADENADE_MODEL_CALF,
    NADENADE_MODEL_COW,
    NADENADE_MODEL_LAMB,
    NADENADE_MODEL_SHEEP,
    NADENADE_MODEL_SHEEP_NAKED,
    NADENADE_MODEL_DOG,
    NADENADE_MODEL_HORSE,
    NADENADE_MODEL_COUNT,
};

/* NadenadeAnimalNode's poses (set_pose): the one that follows the progress while the hand pets
 * it, the idle poses after three and six seconds without a stroke (HandNode::update_idle), and
 * the closing pose with its ring of effects (NadenadeClosingNode). */
enum NadenadePose {
    NADENADE_POSE_PETTED,
    NADENADE_POSE_IDLE,
    NADENADE_POSE_IDLE_LONG,
    NADENADE_POSE_CLOSING,
};

#define NADENADE_PROGRESS_STAGES                                                                   \
    7                           /* NadenadeAnimalNode::progress_stage's thresholds (s_stage_ends) */
#define NADENADE_RING_POINTS 10 /* the closing ring's points */
#define NADENADE_BODY_ANIMS 4   /* a model's body animations (NadenadeAnimalNode::anim_path) */
#define NADENADE_FACE_FRAMES 5  /* fanim.nsbta's frames (NadenadeAnimalFanim::set_frame) */

/* NadenadeAnimalNode: the petted animal (rom/mdls/NADENADE/): a model with its body, face and
 * cheek animations, posed by the progress; a render callback keeps the point of the screen where
 * its head is, the hotspot the hand strokes. */
struct NadenadeAnimalNode : ObjectNode {
    NadenadeAnimalNode(int animal_type);
    virtual ~NadenadeAnimalNode();
    virtual bool update();
    virtual void render();                  /* the model's */
    static void *operator new(size_t size); /* a block of NADENADE_POOL_ANIMAL */
    int progress_stage(); /* hand_node.cpp: the first threshold the progress has not passed */
    void set_pose(NadenadePose next);
    void load();
    void free_parts();
    void place_camera();
    void load_model();
    void update_parts();
    void post_update_parts();
    void update_petted(); /* the face and the cheeks by the progress */
    void setup_petted();
    void setup_idle();
    void setup_idle_long();
    void setup_closing(); /* the closing pose and sprites */
    void set_hotspot(int x, int y);
    void watch_head();
    static void head_callback(NNSG3dRS *render_state); /* the head node's render callback */
    static int node_index(NNSG3dRS *render_state, const char *name); /* model_node_index again */

    /* The tables by AnimalType: its model, that model's camera, closing camera and ring of
     * effects, and its files. */
    static const VecFx32 *camera_position(int animal_type);
    static const VecFx32 *closing_camera_position(int animal_type);
    static const VecFx32 *camera_target(int animal_type);
    static const VecFx32 *ring_center(int animal_type);
    static fx32 ring_radius(int animal_type);
    static fx32 ring_scale(int animal_type);
    static void model_path(char *path, int animal_type);
    static void anim_path(char *path, int animal_type, int anim, bool intro);
    static void fanim_path(char *path, int animal_type);
    static void cheek_path(char *path, int animal_type);
    static int model_of(int animal_type);
    static void model_dir(char *path, int animal_type);

    ModelNode model;
    NadenadeAnimalBody body;
    NadenadeAnimalFanim fanim;
    NadenadeAnimalCheek cheek;
    int animal_type; /* an AnimalType (model_of gives its directory and tables) */
    int hotspot_x;   /* the head on the screen */
    int hotspot_y;
    NadenadePose pose;
    u16 turn; /* the model's turn per frame */
};
IOH_CHECK_OFFSET(NadenadeAnimalNode, model, 0x14);
IOH_CHECK_OFFSET(NadenadeAnimalNode, body, 0x30);
IOH_CHECK_OFFSET(NadenadeAnimalNode, fanim, 0x64);
IOH_CHECK_OFFSET(NadenadeAnimalNode, cheek, 0x88);
IOH_CHECK_OFFSET(NadenadeAnimalNode, animal_type, 0xB0);
IOH_CHECK_OFFSET(NadenadeAnimalNode, hotspot_x, 0xB4);
IOH_CHECK_OFFSET(NadenadeAnimalNode, pose, 0xBC);
IOH_CHECK_OFFSET(NadenadeAnimalNode, turn, 0xC0);
IOH_CHECK_SIZE(NadenadeAnimalNode, 0xC4);

#endif
