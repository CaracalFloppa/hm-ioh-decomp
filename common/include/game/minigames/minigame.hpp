/* minigame.hpp: Minigame (src/game/minigames/minigame.cpp), the base of the three animal
 * minigames (NadenadeMinigame, CowMinigame, SheepMinigame). The current one is
 * Minigame::instance(). */
#ifndef IOH_MINIGAME_HPP
#define IOH_MINIGAME_HPP

#include "common/singleton.h"
#include "common/types.h"

#include "game/minigames/full_screen_sprite.hpp"

#include "system/objects/object_pool_list.hpp"

struct CachedFile;
struct MinigameScene; /* game/minigames/minigame_scene.hpp: the scene that runs the minigame */

/* A minigame: its object pools, one for each class of node, the file its pictures come from, its
 * background, a countdown in frames and a progress counter. The countdown's end or the progress
 * limit finishes it. */
class Minigame : public Singleton<Minigame>
{
  public:
    Minigame(MinigameScene *scene);
    virtual ~Minigame();
    /* Shows the next step's pools; after the last step, fades the scene out. The base's is
     * empty, defined in words_node.cpp. */
    virtual void next_step();
    virtual void pre_update();  /* empty */
    virtual void post_update(); /* empty */

    void update(); /* pre_update, the pools, post_update */
    void render(); /* the pools, then the picture */
    void vblank(); /* the pools' vblank pass */
    void finish();
    void advance_progress(int delta);   /* clamps to [0, progress_limit]; the limit finishes */
    void tick_countdown();              /* -1 never runs out; 0 finishes */
    void acquire_gfx(const char *path); /* a container file */
    void release_gfx();
    void set_countdown(int frames);
    void set_progress_limit(int limit); /* progress 0 of limit */
    bool is_at_limit() const
    {
        return progress >= progress_limit;
    }

    MinigameScene *scene;
    ObjectPoolList pool_list;    /* one pool for each class of node */
    CachedFile *gfx;             /* file_cache_acquire */
    FullScreenSprite background; /* the full-screen picture */
    u8 finished;
    u32 countdown; /* the frames left; (u32)-1 never runs out */
    u32 countdown_start;
    s32 progress;
    s32 progress_limit;
};

IOH_CHECK_OFFSET(Minigame, scene, 0x04);
IOH_CHECK_OFFSET(Minigame, pool_list, 0x08);
IOH_CHECK_OFFSET(Minigame, gfx, 0x14);
IOH_CHECK_OFFSET(Minigame, background, 0x18);
IOH_CHECK_OFFSET(Minigame, finished, 0x1C);
IOH_CHECK_OFFSET(Minigame, countdown, 0x20);
IOH_CHECK_OFFSET(Minigame, countdown_start, 0x24);
IOH_CHECK_OFFSET(Minigame, progress, 0x28);
IOH_CHECK_OFFSET(Minigame, progress_limit, 0x2C);
IOH_CHECK_SIZE(Minigame, 0x30);

#endif
