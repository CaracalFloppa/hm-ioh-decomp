/* cow_music_node.hpp: the classes of src/game/minigames/cow_music_node.cpp. */
#ifndef IOH_COW_MUSIC_NODE_HPP
#define IOH_COW_MUSIC_NODE_HPP

#include "common/types.h"

#include "game/minigames/model_anm_wrapper.hpp"
#include "game/minigames/model_node.hpp"

#include "system/objects/object_node.hpp"

struct CowMusicNode;
class MilkBottleRow;

/* CowMusicPart: one animation of the dancing cow, a ModelAnmWrapper with its owner and two
 * update hooks. */
struct CowMusicPart {
    CowMusicPart(CowMusicNode *owner);
    virtual ~CowMusicPart();
    virtual void update()
    {
    }
    virtual void post_update()
    {
    }
    void free(); /* detaches the animation */
    ModelAnmWrapper *anm();

    ModelAnmWrapper wrapper;
    CowMusicNode *owner;
};
IOH_CHECK_OFFSET(CowMusicPart, wrapper, 0x04);
IOH_CHECK_OFFSET(CowMusicPart, owner, 0x24);
IOH_CHECK_SIZE(CowMusicPart, 0x28);

/* CowMusicAnim: the cow's body animation, one of five (stop, s, m, l, and kanjyo, "emotion") chosen
 * by the bottle row's speed stage; a change waits for the running loop to end. */
struct CowMusicAnim : CowMusicPart {
    CowMusicAnim(CowMusicNode *owner);
    virtual ~CowMusicAnim();
    void load(ModelNode *model); /* binds the five animations to slot 0 */
    virtual void update();       /* queues the speed stage's animation */
    virtual void post_update();  /* plays the queued one once this ends */
    void queue(int next);
    void play(int next); /* looped */

    int index;
    int queued; /* the animation to play once the current one ends, -1 none */
};
IOH_CHECK_OFFSET(CowMusicAnim, index, 0x28);
IOH_CHECK_OFFSET(CowMusicAnim, queued, 0x2C);
IOH_CHECK_SIZE(CowMusicAnim, 0x30);

/* CowMusicFanim: the cow's texture animation, its frame following the body animation. */
struct CowMusicFanim : CowMusicPart {
    CowMusicFanim(CowMusicNode *owner);
    virtual ~CowMusicFanim();
    void load(ModelNode *model); /* slot 3, stopped at frame 0 */
    virtual void update();
    virtual void post_update(); /* empty */
};
IOH_CHECK_SIZE(CowMusicFanim, 0x28);

/* CowMusicNode: the cow that turns and dances to the music (COW_music), with a body
 * animation of its own for each speed stage of the bottle row. */
struct CowMusicNode : ObjectNode {
    CowMusicNode(MilkBottleRow *row);
    virtual ~CowMusicNode();
    virtual bool update();
    virtual void render(); /* the model's */
    static void *operator new(size_t size);
    void load_model();
    void free_model();
    void update_parts();
    void post_update_parts();
    MilkBottleRow *row_get();

    ModelNode model;
    CowMusicAnim anim;
    CowMusicFanim fanim;
    MilkBottleRow *row; /* the minigame's bottle row */
};
IOH_CHECK_OFFSET(CowMusicNode, model, 0x14);
IOH_CHECK_OFFSET(CowMusicNode, anim, 0x30);
IOH_CHECK_OFFSET(CowMusicNode, fanim, 0x60);
IOH_CHECK_OFFSET(CowMusicNode, row, 0x88);
IOH_CHECK_SIZE(CowMusicNode, 0x8C);

#endif
