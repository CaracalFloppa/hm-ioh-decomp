/* cow_minigame.cpp: the milking scene of world scene 2, CowMinigame
 * (game/minigames/cow_minigame.hpp), and the GOOD / BAD icon placers. */
#include "game/minigames/cow_minigame.hpp"

#include "common/language.hpp"

#include "game/game_state/game_state.hpp"
#include "game/minigames/cow_music_node.hpp"
#include "game/minigames/icon_node.hpp"
#include "game/minigames/milk_bottle_row.hpp"
#include "game/minigames/milking_machine_node.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/minigames/paw_button_node.hpp"
#include "game/minigames/SubCow.hpp"
#include "game/minigames/words_node.hpp"
#include "game/minigames/words_paw_node.hpp"

// --------------------
// CONSTANTS
// --------------------

/* MilkBottleRow already ticks the countdown under the words of the first step, where the button
 * is not live: the words' 120 frames leave 898 of these to play. */
#define COW_COUNTDOWN_FRAMES 1018

/* What a pool does in a step: {updated, rendered though not updated}. */
#define POOL_OFF {0, 0}
#define POOL_LIVE {1, 0}
#define POOL_DRAWN {0, 1}

// --------------------
// DATA
// --------------------

/* Per step, each pool in CowPool's order: the words, the milking, "Finish". */
static const bool s_pool_steps[COW_STEP_COUNT][COW_POOL_COUNT][2] = {
    {POOL_LIVE, POOL_LIVE, POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_DRAWN, POOL_LIVE, POOL_OFF,
     POOL_OFF, POOL_LIVE},
    {POOL_OFF, POOL_OFF, POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE,
     POOL_LIVE},
    {POOL_OFF, POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE,
     POOL_LIVE, POOL_LIVE},
};

/* The pools' node class and count. */
static const ObjectPoolShape s_pool_shapes[COW_POOL_COUNT] = {
    /* COW_POOL_WORDS */ {sizeof(WordsNode), 1},
    /* COW_POOL_WORDS_PAW */ {sizeof(WordsPawNode), 1},
    /* COW_POOL_END */ {sizeof(WordsNode), 1},
    /* COW_POOL_MILKING_MACHINE */ {sizeof(MilkingMachineNode), 1},
    /* COW_POOL_BOTTLE_ROW */ {sizeof(MilkBottleRow), 1},
    /* COW_POOL_PAW_BUTTON */ {sizeof(PawButtonNode), 1},
    /* COW_POOL_COW_MUSIC */ {sizeof(CowMusicNode), 1},
    /* COW_POOL_GOOD_ICONS */ {sizeof(GoodIconNode), 16},
    /* COW_POOL_BAD_ICONS */ {sizeof(BadIconNode), 16},
    /* COW_POOL_SUB_COW */ {sizeof(SubCow), 1},
};

// --------------------
// FUNCTIONS
// --------------------

CowMinigame::CowMinigame(MinigameScene *scene) : Minigame(scene)
{
    step = 0;
    load_gfx();
    place_camera();
    create_background();
    create_nodes();
    set_limits();
}

CowMinigame::~CowMinigame()
{
    release_background();
}

void CowMinigame::next_step()
{
    if (step < COW_STEP_COUNT) {
        for (u32 i = 0; i < ARRAY_COUNT(s_pool_steps[step]); i++) {
            bool updated = s_pool_steps[step][i][0];
            bool rendered = s_pool_steps[step][i][1];
            if (updated) {
                ObjectPoolEntry &entry = pool_list.pools[i];
                entry.update_enabled = true;
                entry.render_enabled = true;
            } else {
                ObjectPoolEntry &entry = pool_list.pools[i];
                entry.update_enabled = false;
                entry.render_enabled = rendered;
            }
        }
        step++;
        return;
    }
    scene->fade_out();
}

void CowMinigame::show_good_icon(int x, int y)
{
    show_icon(COW_POOL_GOOD_ICONS, x, y);
}

void CowMinigame::show_bad_icon(int x, int y)
{
    show_icon(COW_POOL_BAD_ICONS, x, y);
}

void CowMinigame::load_gfx()
{
    static const char *const files[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/MiniLowerCow_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/MiniLowerCow_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/MiniLowerCow_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/MiniLowerCow_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/MiniLowerCow_Spa.bin",
    };
    acquire_gfx(files[LANGUAGE_ENGLISH]);
}

void CowMinigame::place_camera()
{
    VecFx32 pos = {0, FX32_CONST(1.5), FX32_CONST(10)};
    VecFx32 target = {0, FX32_CONST(1.5), 0};
    scene->camera.set_position(&pos);
    scene->camera.set_target(&target);
}

void CowMinigame::create_background()
{
    background.create("LOWER_COW_00.NCBR", "LOWER_COW_00.NCLR");
}

void CowMinigame::release_background()
{
    background.release();
}

void CowMinigame::create_nodes()
{
    pool_list.assign(s_pool_shapes, COW_POOL_COUNT);
    WordsNode *words = WordsNode::create(COW_POOL_WORDS, "WORDS_C.NCBR", "WORDS_C.NCER",
                                         "WORDS_C.NANR", "WORDS_C.NCLR", 224);
    new WordsPawNode(words);
    WordsNode::create(COW_POOL_END, "END_C.NCBR", "END_C.NCER", "END_C.NANR", "END_C.NCLR", 168);
    new MilkingMachineNode;
    MilkBottleRow *row = new MilkBottleRow;
    new PawButtonNode(row);
    new CowMusicNode(row);
    for (u32 i = 0; i < (u32)s_pool_shapes[COW_POOL_GOOD_ICONS].block_count; i++)
        new GoodIconNode;
    for (u32 i = 0; i < (u32)s_pool_shapes[COW_POOL_BAD_ICONS].block_count; i++)
        new BadIconNode;
    next_step();
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_SUB_COW];
    entry.check();
    new (entry.pool) SubCow(GameState::instance()->current_map);
}

void CowMinigame::set_limits()
{
    set_countdown(COW_COUNTDOWN_FRAMES);
    set_progress_limit(MilkBottleRow::progress_limit());
}

void CowMinigame::pre_update()
{
}

void CowMinigame::post_update()
{
}

/* Shows a hidden icon of `pool` at (x, y). */
void CowMinigame::show_icon(CowPool pool, int x, int y)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pool];
    entry.check();
    ObjectNode *head = (ObjectNode *)entry.pool->live_head;
    for (EffectNode *node = (EffectNode *)head->next; node != head;
         node = (EffectNode *)node->next) {
        if (!node->visible) {
            node->show();
            static_cast<IconNode *>(node)->place(x, y);
            return;
        }
    }
}
