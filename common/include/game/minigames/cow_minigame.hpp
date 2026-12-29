/* cow_minigame.hpp: the milking minigame of src/game/minigames/cow_minigame.cpp. */
#ifndef IOH_COW_MINIGAME_HPP
#define IOH_COW_MINIGAME_HPP

#include "common/types.h"

#include "game/minigames/minigame.hpp"

/* CowMinigame's pools (ObjectPoolList::pools), one per node class (each class's operator new takes
 * a block of its own); create_nodes builds them from s_pool_shapes. */
enum CowPool {
    COW_POOL_WORDS,           /* "Touch paw when boxes flash!" (WordsNode, WORDS_C) */
    COW_POOL_WORDS_PAW,       /* the paw beside them (WordsPawNode) */
    COW_POOL_END,             /* "Finish" (WordsNode, END_C) */
    COW_POOL_MILKING_MACHINE, /* MilkingMachineNode */
    COW_POOL_BOTTLE_ROW,      /* the milk bottles (MilkBottleRow) */
    COW_POOL_PAW_BUTTON,      /* the button that takes a bottle (PawButtonNode) */
    COW_POOL_COW_MUSIC,       /* CowMusicNode */
    COW_POOL_GOOD_ICONS,      /* GoodIconNode */
    COW_POOL_BAD_ICONS,       /* BadIconNode */
    COW_POOL_SUB_COW,         /* the SubCow screen */
    COW_POOL_COUNT,
};

#define COW_STEP_COUNT 3 /* next_step's steps (s_pool_steps' rows) */

/* CowMinigame: the milking minigame, which MinigameScene::create_minigame builds for
 * ANIMAL_MINIGAME_MILKING. Its pictures are MiniLowerCow's, its background LOWER_COW_00.
 * next_step goes through three steps, the words, the play and the words at the end, then
 * fades the scene out. */
class CowMinigame : public Minigame
{
  public:
    CowMinigame(MinigameScene *scene);
    virtual ~CowMinigame();
    virtual void next_step();
    virtual void pre_update();  /* empty */
    virtual void post_update(); /* empty */

    void load_gfx();          /* the language's pictures */
    void place_camera();      /* the scene's camera: its position and target */
    void create_background(); /* the picture */
    void release_background();
    void create_nodes(); /* the pools and their nodes */
    void set_limits();   /* the countdown, the bottle row's progress limit */

    /* The bottle row's icons (milk_bottle_row.cpp calls them): show a hidden GOOD or BAD icon at
     * (x, y). */
    static void show_good_icon(int x, int y);          /* COW_POOL_GOOD_ICONS */
    static void show_bad_icon(int x, int y);           /* COW_POOL_BAD_ICONS */
    static void show_icon(CowPool pool, int x, int y); /* a hidden icon of `pool` */

    /* 0..3: next_step's next row of s_pool_steps; the step on show is the one before it */
    u32 step;
};

IOH_CHECK_OFFSET(CowMinigame, step, 0x30);
IOH_CHECK_SIZE(CowMinigame, 0x34);

#endif
