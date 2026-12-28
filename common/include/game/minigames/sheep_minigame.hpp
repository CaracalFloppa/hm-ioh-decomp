/* sheep_minigame.hpp: SheepMinigame (src/game/minigames/sheep_minigame.cpp), the shearing
 * minigame. */
#ifndef IOH_SHEEP_MINIGAME_HPP
#define IOH_SHEEP_MINIGAME_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/minigames/minigame.hpp"

/* SheepMinigame's pools (ObjectPoolList::pools), one per node class (each class's operator new
 * takes a block of its own); create_nodes builds them from s_pool_shapes. */
enum SheepPool {
    SHEEP_POOL_WORDS,     /* "Touch the running sheep!" (WordsNode, WORDS_S) */
    SHEEP_POOL_END,       /* "Finish" (WordsNode, END_S) */
    SHEEP_POOL_SHEEP,     /* SheepNode */
    SHEEP_POOL_WOOL,      /* the sheep's wool tufts (SheepWoolNode) */
    SHEEP_POOL_KEMURI,    /* the KEMURI puffs (KemuriNode) */
    SHEEP_POOL_SUB_SHEEP, /* the SubSheep screen */
    SHEEP_POOL_COUNT,
};

#define SHEEP_STEP_COUNT 3 /* next_step's steps (s_pool_steps' rows) */

/* SheepMinigame: the shearing minigame, which MinigameScene::create_minigame builds for
 * ANIMAL_MINIGAME_SHEARING. Its pictures are MiniLowerSheep's. next_step goes through three
 * steps, the words, the shearing and the words at the end, then fades the scene out. */
class SheepMinigame : public Minigame
{
  public:
    SheepMinigame(MinigameScene *scene);
    virtual ~SheepMinigame();
    virtual void next_step();
    virtual void pre_update();  /* empty */
    virtual void post_update(); /* empty */

    void load_gfx();          /* the language's pictures */
    void place_camera();      /* the scene's camera: its position and target */
    void create_background(); /* the picture */
    void release_background();
    void create_nodes(); /* the pools and their nodes */
    void set_limits();   /* the countdown, the sheep's progress limit */

    /* 0..3: next_step's next row of s_pool_steps; the step on show is the one before it */
    u32 step;
};

IOH_CHECK_OFFSET(SheepMinigame, step, 0x30);
IOH_CHECK_SIZE(SheepMinigame, 0x34);

/* The sheep's effects: they show hidden nodes of the minigame's pools at `pos`. */
void sheep_wool_effects_show(const VecFx32 *pos);  /* up to five wool tufts (SHEEP_POOL_WOOL) */
void sheep_kemuri_effect_show(const VecFx32 *pos); /* one KEMURI puff (SHEEP_POOL_KEMURI) */

#endif
