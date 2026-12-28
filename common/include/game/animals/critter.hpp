/* The field critters: the ambient butterflies, cicadas, fireflies, dragonflies and frogs,
 * AnimalActorBase actors, each driving one AnimalBehavior as BEHAVIOR_IDLE. Their
 * sprites are BUTTERFLY.xbb .. FROG.xbb. AnimalManager::spawn_critters places them by season,
 * time of day and weather (animal_manager.cpp's critter_rules). */
#ifndef IOH_CRITTER_HPP
#define IOH_CRITTER_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/animals/animal_behavior.hpp"

/* The butterfly flies in random directions. It can also fly to a target point, but nothing sets
 * one. */
class ButterflyBehavior : public AnimalBehavior
{
  public:
    ButterflyBehavior(AnimalActorBase *owner);
    virtual ~ButterflyBehavior();
    virtual void start();
    virtual void update();
    virtual void stop();

    void target_clear();
    void last_position_store(); /* last = the owner's position */
    bool at_target();
    bool target_behind();

    VecFx32 *target;       /* the point it walks to (x, z compared), 0 = none */
    VecFx32 last_position; /* the owner's position at the last snapshot */
};
IOH_CHECK_OFFSET(ButterflyBehavior, target, 0x08);
IOH_CHECK_OFFSET(ButterflyBehavior, last_position, 0x0C);
IOH_CHECK_SIZE(ButterflyBehavior, 0x18);

class Butterfly : public AnimalActorBase
{
  public:
    Butterfly(int x, int z);
    virtual ~Butterfly();

    ButterflyBehavior behavior;
};
IOH_CHECK_OFFSET(Butterfly, behavior, 0xD8);
IOH_CHECK_SIZE(Butterfly, 0xF0);

/* The cicada's behavior: holds the owner's pose and plays STRM_CICADA (a
 * cicada's call, 120 frames apart) through AnimalManager::critter_sound_play. */
class CicadaBehavior : public AnimalBehavior
{
  public:
    CicadaBehavior(AnimalActorBase *owner);
    virtual ~CicadaBehavior();
    virtual void start(); /* the pose held */
    virtual void update();
    virtual void stop();
};
IOH_CHECK_SIZE(CicadaBehavior, 0x08);

class Cicada : public AnimalActorBase
{
  public:
    Cicada(int x, int z); /* lifted by the field map's type */
    virtual ~Cicada();

    CicadaBehavior behavior;
};
IOH_CHECK_OFFSET(Cicada, behavior, 0xD8);
IOH_CHECK_SIZE(Cicada, 0xE0);

/* A random range of seconds, rand_range(min, max). */
struct SecondsRange {
    s32 min;
    s32 max;
};

/* FireflyBehavior::fly_step, a frame: how far the weaving goes on (an angle), and what the speed
 * loses once the flight's time is up (fx32). */
#define FIREFLY_SWAY_PHASE_STEP 0x200
#define FIREFLY_SPEED_DECAY 0x29

/* The firefly flies a weaving line round `heading`, slower and slower once its time is up, then
 * rests. */
class FireflyBehavior : public AnimalBehavior
{
  public:
    FireflyBehavior(AnimalActorBase *owner);
    virtual ~FireflyBehavior();
    virtual void start();
    virtual void update();
    virtual void stop();

    void fly_step();
    void rest_step();

    static const SecondsRange flight_times[3]; /* by variant */
    static const SecondsRange rest_times[3];   /* by variant */

    s32 timer;      /* frames left of the flight or the rest */
    s32 heading;    /* the direction it flies in, an angle */
    s32 sway_phase; /* where in its weaving it is, an angle */
    s32 speed;      /* the step a frame (fx32) */
    s32 variant;    /* 0..2: its color, flight times and rest times */
};
IOH_CHECK_OFFSET(FireflyBehavior, timer, 0x08);
IOH_CHECK_OFFSET(FireflyBehavior, heading, 0x0C);
IOH_CHECK_OFFSET(FireflyBehavior, sway_phase, 0x10);
IOH_CHECK_OFFSET(FireflyBehavior, speed, 0x14);
IOH_CHECK_OFFSET(FireflyBehavior, variant, 0x18);
IOH_CHECK_SIZE(FireflyBehavior, 0x1C);

class Firefly : public AnimalActorBase
{
  public:
    Firefly(int x, int z);
    virtual ~Firefly();

    FireflyBehavior behavior;
};
IOH_CHECK_OFFSET(Firefly, behavior, 0xD8);
IOH_CHECK_SIZE(Firefly, 0xF4);

/* The dragonfly's behavior: by turns it flies in a random direction and hangs still, 1-2 seconds
 * each. */
class DragonflyBehavior : public AnimalBehavior
{
  public:
    DragonflyBehavior(AnimalActorBase *owner);
    virtual ~DragonflyBehavior();
    virtual void start();
    virtual void update();
    virtual void stop();
};
IOH_CHECK_SIZE(DragonflyBehavior, 0x08);

class Dragonfly : public AnimalActorBase
{
  public:
    Dragonfly(int red, int x, int z); /* ANIMAL_DRAGONFLY, or with `red` ANIMAL_DRAGONFLY_RED */
    virtual ~Dragonfly();

    DragonflyBehavior behavior;
};
IOH_CHECK_OFFSET(Dragonfly, behavior, 0xD8);
IOH_CHECK_SIZE(Dragonfly, 0xE0);

/* The frog's behavior: by turns it hops in a random direction and sits still, 3-5 seconds
 * each. */
class FrogBehavior : public AnimalBehavior
{
  public:
    FrogBehavior(AnimalActorBase *owner);
    virtual ~FrogBehavior();
    virtual void start();
    virtual void update();
    virtual void stop();
};
IOH_CHECK_SIZE(FrogBehavior, 0x08);

class Frog : public AnimalActorBase
{
  public:
    Frog(int x, int z);
    virtual ~Frog();

    FrogBehavior behavior;
};
IOH_CHECK_OFFSET(Frog, behavior, 0xD8);
IOH_CHECK_SIZE(Frog, 0xE0);

#endif
