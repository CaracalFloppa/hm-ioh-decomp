/* sheep_minigame.cpp: SheepMinigame, the shearing minigame, and the two functions the sheep
 * shows its effects with. */
#include "game/minigames/sheep_minigame.hpp"

#include "common/language.hpp"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/minigames/kemuri_node.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/minigames/sheep_node.hpp"
#include "game/minigames/sheep_wool_node.hpp"
#include "game/minigames/SubSheep.hpp"
#include "game/minigames/words_node.hpp"

// --------------------
// CONSTANTS
// --------------------

#define SHEEP_COUNTDOWN_FRAMES (30 * FRAMES_PER_SECOND)

// --------------------
// DATA
// --------------------

/* Per step, whether each pool, in SheepPool's order, updates and renders: the words, the
 * shearing, "Finish". */
static const bool s_pool_steps[SHEEP_STEP_COUNT][SHEEP_POOL_COUNT] = {
    {1, 0, 0, 0, 0, 1},
    {0, 0, 1, 1, 1, 1},
    {0, 1, 1, 1, 1, 1},
};

/* The pools' node class and count. */
static const ObjectPoolShape s_pool_shapes[SHEEP_POOL_COUNT] = {
    /* SHEEP_POOL_WORDS */ {sizeof(WordsNode), 1},
    /* SHEEP_POOL_END */ {sizeof(WordsNode), 1},
    /* SHEEP_POOL_SHEEP */ {sizeof(SheepNode), 1},
    /* SHEEP_POOL_WOOL */ {sizeof(SheepWoolNode), 32},
    /* SHEEP_POOL_KEMURI */ {sizeof(KemuriNode), 8},
    /* SHEEP_POOL_SUB_SHEEP */ {sizeof(SubSheep), 1},
};

// --------------------
// FUNCTIONS
// --------------------

SheepMinigame::SheepMinigame(MinigameScene *scene) : Minigame(scene)
{
    step = 0;
    load_gfx();
    place_camera();
    create_background();
    create_nodes();
    set_limits();
}

SheepMinigame::~SheepMinigame()
{
    release_background();
}

void SheepMinigame::next_step()
{
    if (step < SHEEP_STEP_COUNT) {
        for (u32 i = 0; i < ARRAY_COUNT(s_pool_steps[step]); i++) {
            if (s_pool_steps[step][i]) {
                ObjectPoolEntry &entry = pool_list.pools[i];
                entry.update_enabled = true;
                entry.render_enabled = true;
            } else {
                ObjectPoolEntry &entry = pool_list.pools[i];
                entry.update_enabled = false;
                entry.render_enabled = false;
            }
        }
        step++;
        return;
    }
    scene->fade_out();
}

/* Shows up to five still-hidden tufts of wool at the sheep. */
void sheep_wool_effects_show(const VecFx32 *pos)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_WOOL];
    entry.check();
    u32 count = 0;
    ObjectPool *pool = entry.pool;
    SheepWoolNode *node = (SheepWoolNode *)pool->live_head;
    while ((node = (SheepWoolNode *)node->next) != pool->live_head && count < 5) {
        if (!node->visible) {
            node->show();
            node->set_position(pos);
            count++;
        }
    }
}

/* Shows one still-hidden puff of smoke at the sheep. */
void sheep_kemuri_effect_show(const VecFx32 *pos)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_KEMURI];
    entry.check();
    ObjectNode *head = (ObjectNode *)entry.pool->live_head;
    for (KemuriNode *node = (KemuriNode *)head->next; node != head;
         node = (KemuriNode *)node->next) {
        if (!node->visible) {
            node->show();
            node->set_position(pos);
            return;
        }
    }
}

void SheepMinigame::load_gfx()
{
    static const char *const files[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/MiniLowerSheep_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/MiniLowerSheep_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/MiniLowerSheep_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/MiniLowerSheep_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/MiniLowerSheep_Spa.bin",
    };
    acquire_gfx(files[LANGUAGE_ENGLISH]);
}

void SheepMinigame::place_camera()
{
    VecFx32 pos = {0, FX32_CONST(10), FX32_CONST(10)};
    VecFx32 target = {0, 0, 0};
    scene->camera.set_position(&pos);
    scene->camera.set_target(&target);
}

void SheepMinigame::create_background()
{
    background.create("BG.NCBR", "BG.NCLR");
}

void SheepMinigame::release_background()
{
    background.release();
}

void SheepMinigame::create_nodes()
{
    pool_list.assign(s_pool_shapes, SHEEP_POOL_COUNT);
    WordsNode::create(SHEEP_POOL_WORDS, "WORDS_S.NCBR", "WORDS_S.NCER", "WORDS_S.NANR",
                      "WORDS_S.NCLR", 232);
    WordsNode::create(SHEEP_POOL_END, "END_S.NCBR", "END_S.NCER", "END_S.NANR", "END_S.NCLR", 168);
    new SheepNode;
    for (u32 i = 0; i < (u32)s_pool_shapes[SHEEP_POOL_WOOL].block_count; i++)
        new SheepWoolNode;
    for (u32 i = 0; i < (u32)s_pool_shapes[SHEEP_POOL_KEMURI].block_count; i++)
        new KemuriNode;
    next_step();
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[SHEEP_POOL_SUB_SHEEP];
    entry.check();
    new (entry.pool) SubSheep(GameState::instance()->current_map);
}

void SheepMinigame::set_limits()
{
    set_countdown(SHEEP_COUNTDOWN_FRAMES);
    set_progress_limit(sheep_progress_limit());
}

void SheepMinigame::pre_update()
{
}

void SheepMinigame::post_update()
{
}
