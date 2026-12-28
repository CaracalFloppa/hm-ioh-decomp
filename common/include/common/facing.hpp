/* The 8-way facings (0..7, a step of 45 degrees): the actors' facing (FieldActor::facing), the
 * script's facing values, the ring of points the sheep runs between; and the player's four facing
 * quarters. */
#ifndef IOH_FACING_HPP
#define IOH_FACING_HPP

#define FACING_COUNT 8 /* the 8-way facings */
/* the 8-way facings over four straight directions (facing / 2: down, right, up, left) */
#define FACINGS_PER_DIRECTION 2
#define DIRECTION_COUNT (FACING_COUNT / FACINGS_PER_DIRECTION) /* the four straight directions */

/* The four straight directions (an 8-way facing / FACINGS_PER_DIRECTION; an angle / ANGLE_90). */
enum Direction {
    DIRECTION_DOWN,  /* +z: angle 0 */
    DIRECTION_RIGHT, /* +x: ANGLE_90 */
    DIRECTION_UP,    /* -z: ANGLE_180 */
    DIRECTION_LEFT,  /* -x: ANGLE_270 */
};

/* The 8-way facings by direction: FieldActor::vector_for_facing steps 0 along +z, 2 along +x, 4
 * along -z, 6 along -x (the odd ones on the diagonals between), and AnimalActorBase::facing_select
 * pairs the same facings with the FX_Atan2Idx(dz, dx) bearings 0x4000, 0, 0xC000, 0x8000. On screen
 * +z is down and +x right (FacingQuarter). */
enum Facing {
    FACING_DOWN, /* +z */
    FACING_DOWN_RIGHT,
    FACING_RIGHT, /* +x */
    FACING_UP_RIGHT,
    FACING_UP, /* -z */
    FACING_UP_LEFT,
    FACING_LEFT, /* -x */
    FACING_DOWN_LEFT,
};

/* The four facing quarters of an angle (Player::facing_quarter, facing_quarter_set: 0 is the +z
 * quarter, down the screen; a quarter turn less for each), the directions a tool's row of tiles
 * runs (PlayerToolSwing). */
enum FacingQuarter {
    FACING_QUARTER_DOWN,  /* +z: angle 0, the next grid row */
    FACING_QUARTER_LEFT,  /* -x: angle 0xC000 */
    FACING_QUARTER_UP,    /* -z: angle 0x8000 */
    FACING_QUARTER_RIGHT, /* +x: angle 0x4000, the next tile */
    FACING_QUARTER_COUNT,
};

/* Angles are NitroSDK's angle index (FX_SinIdx, FX_Atan2Idx): a full turn is 0x10000, so each 8-way
 * facing is an eighth of a turn (ANGLE_45). Named by their degrees. */
#define ANGLE_22_5 0x1000 /* half a facing: the rounding to the nearest 8-way facing */
#define ANGLE_45 0x2000
#define ANGLE_90 0x4000
#define ANGLE_135 0x6000
#define ANGLE_180 0x8000
#define ANGLE_225 0xA000
#define ANGLE_270 0xC000
#define ANGLE_315 0xE000

/* A facing turned around (field_actor_step.cpp's facing_opposite_table holds the same as data). */
static inline int facing_opposite(int facing)
{
    return (facing + FACING_COUNT / 2) & (FACING_COUNT - 1);
}

#endif
