/* nadenade_minigame.hpp: the petting minigame of src/game/minigames/nadenade_minigame.cpp. */
#ifndef IOH_NADENADE_MINIGAME_HPP
#define IOH_NADENADE_MINIGAME_HPP

#include "common/fx.hpp"
#include "common/types.h"

#include "game/minigames/minigame.hpp"

/* NadenadeMinigame's pools (ObjectPoolList::pools), one per node class (each class's operator new
 * takes a block of its own); create_nodes builds them from s_pool_shapes. */
enum NadenadePool {
    NADENADE_POOL_WORDS,      /* "Pet the animal!" (WordsNode, WORDS_N) */
    NADENADE_POOL_END,        /* "Finish" (WordsNode, END_N) */
    NADENADE_POOL_ANIMAL,     /* the petted animal (NadenadeAnimalNode) */
    NADENADE_POOL_HAND,       /* the petting hand (HandNode) */
    NADENADE_POOL_CLOSING,    /* the closing pose (NadenadeClosingNode) */
    NADENADE_POOL_ONPU,       /* OnpuNode */
    NADENADE_POOL_HEARTS,     /* HeartNode */
    NADENADE_POOL_KIRAKIRA,   /* KirakiraNode */
    NADENADE_POOL_END_BUTTON, /* EndButtonNode */
    NADENADE_POOL_COUNT,
};

#define NADENADE_STEP_COUNT 4 /* next_step's steps (s_pool_steps' rows) */

/* The petted animal's effects (nadenade_effect_show), placed on the closing pose's ring. */
enum NadenadeEffect {
    NADENADE_EFFECT_ONPU,
    NADENADE_EFFECT_HEART,
    NADENADE_EFFECT_KIRAKIRA,
    NADENADE_EFFECT_COUNT,
};

/* NadenadeMinigame: the petting minigame (nadenade is petting), which
 * MinigameScene::create_minigame builds for ANIMAL_MINIGAME_PETTING. Its pictures are
 * MiniLowerNadenade's, its background LOWER_NADENADE_00. next_step goes through four steps, the
 * words, the petting, the words at the end and the closing pose, then fades the scene out. */
class NadenadeMinigame : public Minigame
{
  public:
    NadenadeMinigame(MinigameScene *scene);
    virtual ~NadenadeMinigame();
    virtual void next_step();
    virtual void pre_update();  /* empty */
    virtual void post_update(); /* empty */

    void load_gfx();          /* the language's pictures */
    void create_nodes();      /* the pools and their nodes */
    void create_background(); /* the picture */
    void release_background();
    void set_limits(); /* no countdown; the petted animal's progress limit */

    /* 0..4: next_step's next row of s_pool_steps; the step on show is the one before it */
    u32 step;
};

IOH_CHECK_OFFSET(NadenadeMinigame, step, 0x30);
IOH_CHECK_SIZE(NadenadeMinigame, 0x34);

/* Shows a hidden node of `effect` (a NadenadeEffect) at `pos`, at `scale`. */
void nadenade_effect_show(int effect, VecFx32 *pos, fx32 scale);

#endif
