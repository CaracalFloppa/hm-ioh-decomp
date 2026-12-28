/* minigame.cpp: Minigame, the base of the three animal minigames. */
#include "game/minigames/minigame.hpp"

#include "system/filesystem/file_cache.hpp"

// --------------------
// DATA
// --------------------

/* The file defines the Singleton instance pointer, so it holds Minigame's. */
template <class T> T *Singleton<T>::s_instance;

// --------------------
// FUNCTIONS
// --------------------

Minigame::Minigame(MinigameScene *scene)
    : scene(scene), gfx(0), finished(0), countdown(0), countdown_start(0), progress(0),
      progress_limit(0)
{
}

Minigame::~Minigame()
{
    pool_list.clear();
    release_gfx();
}

void Minigame::update()
{
    pre_update();
    pool_list.update();
    post_update();
}

void Minigame::post_update()
{
}

void Minigame::pre_update()
{
}

void Minigame::render()
{
    pool_list.render();
    background.submit();
}

void Minigame::vblank()
{
    pool_list.vblank();
}

void Minigame::finish()
{
    finished = 1;
}

void Minigame::advance_progress(int delta)
{
    progress += delta;
    progress = progress <= 0 ? 0 : progress;
    if (!is_at_limit())
        return;
    progress = progress_limit;
    finish();
}

void Minigame::tick_countdown()
{
    if (countdown != 0 && countdown != (u32)-1)
        countdown--;
    if (countdown == 0)
        finish();
}

void Minigame::acquire_gfx(const char *path)
{
    release_gfx();
    gfx = file_cache_acquire(path);
}

void Minigame::release_gfx()
{
    if (gfx != 0)
        file_cache_release(&gfx);
}

void Minigame::set_countdown(int frames)
{
    countdown_start = frames;
    countdown = frames;
}

void Minigame::set_progress_limit(int limit)
{
    progress = 0;
    progress_limit = limit;
}
