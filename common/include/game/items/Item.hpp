/* An item shown in the field. */
#ifndef IOH_ITEM_HPP
#define IOH_ITEM_HPP

#include "common/types.h"

#include "game/field/field_object.hpp"
#include "game/items/item_stack.hpp"

#include "system/sprite/sprite_types.hpp"

struct FieldScene;
struct Ground;
struct ResourceBank;

/* Item::mode */
#define ITEM_MODE_IDLE 0
#define ITEM_MODE_FOLLOW 1
#define ITEM_MODE_THROWN 2
#define ITEM_MODE_RAISED 3

/* A throw (Item, and Player for a carried animal). It takes TOSS_FLIGHT_FRAMES to its goal, and
 * TOSS_LIFT is the upward speed that brings it back to its own height in that time. The first
 * frames are flown at once. */
#define TOSS_FLIGHT_FRAMES 15.0f
#define TOSS_GRAVITY 0.49f /* added to the falling speed each frame */
#define TOSS_LIFT 3.675f   /* TOSS_GRAVITY * TOSS_FLIGHT_FRAMES / 2 */
#define TOSS_HEAD_START_FRAMES 4

/* An item in the field. It lies where it was put, follows its carrier, or flies in an arc to a
 * destination. */
struct Item : FieldObject {
    Item(const ItemStack &source, VecFx32 *pos, struct FieldScene *scene, u8 variant, s8 delay,
         s8 life);
    ~Item() IOH_OVERRIDE;
    bool update() IOH_OVERRIDE;
    void render() IOH_OVERRIDE;
    bool touched() IOH_OVERRIDE;

    void load_picture(ResourceBank *bank, int item_id, int variant, VecFx32 *pos);
    void follow(FieldObject *carrier);
    void toss(VecFx32 *destination, int landed_life, u8 no_landing, u8 no_litter);
    void toss_onto(VecFx32 *destination, Ground *ground, int cell_index, ItemStack *stack,
                   u8 no_landing, u8 no_litter);
    void raise();
    bool land(int not_placed);
    void splash();
    void world_depth_set();

    ItemStack stack;
    struct FieldScene *scene;
    CellSprite *sprites[2]; /* by `variant`; only the Alexandrite has a second */
    u8 *buffers[2][2];      /* each picture's tiles and palette */
    FieldObject *carrier;
    s8 delay;       /* frames before it shows */
    s8 life;        /* frames left, 0 for good */
    s8 landed_life; /* its life after landing */
    u8 no_landing;  /* landing does nothing: no event, offering, penalty or splash */
    u8 no_litter;   /* no offering to the Harvest Goddess and no litter penalty */
    s8 variant;
    s32 mode;
    float velocity[3]; /* a frame; the second is downward */
    Ground *ground;    /* where a toss_onto puts the item; null for a plain toss */
    s32 cell_index;
    VecFx32 destination;
};
IOH_CHECK_OFFSET(Item, stack, 0x24);
IOH_CHECK_OFFSET(Item, scene, 0x30);
IOH_CHECK_OFFSET(Item, sprites, 0x34);
IOH_CHECK_OFFSET(Item, buffers, 0x3C);
IOH_CHECK_OFFSET(Item, carrier, 0x4C);
IOH_CHECK_OFFSET(Item, delay, 0x50);
IOH_CHECK_OFFSET(Item, variant, 0x55);
IOH_CHECK_OFFSET(Item, mode, 0x58);
IOH_CHECK_OFFSET(Item, velocity, 0x5C);
IOH_CHECK_OFFSET(Item, ground, 0x68);
IOH_CHECK_OFFSET(Item, destination, 0x70);
IOH_CHECK_SIZE(Item, 0x7C);

#endif
