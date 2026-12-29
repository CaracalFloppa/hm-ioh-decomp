/* nadenade_minigame.cpp: the petting scene of world scene 2, NadenadeMinigame
 * (game/minigames/nadenade_minigame.hpp), and the effect placer the petted animal calls. */
#include "game/minigames/nadenade_minigame.hpp"

#include "common/language.hpp"

#include "game/animals/animal_record.hpp"
#include "game/minigames/end_button_node.hpp"
#include "game/minigames/hand_node.hpp"
#include "game/minigames/looping_effect_node.hpp"
#include "game/minigames/minigame_scene.hpp"
#include "game/minigames/nadenade_animal_node.hpp"
#include "game/minigames/nadenade_closing_node.hpp"
#include "game/minigames/words_node.hpp"

// --------------------
// CONSTANTS
// --------------------

/* What a pool does in a step: {updated, rendered though not updated}. */
#define POOL_OFF {0, 0}
#define POOL_LIVE {1, 0}

// --------------------
// DATA
// --------------------

/* The pools' node class and count. */
static const ObjectPoolShape s_pool_shapes[NADENADE_POOL_COUNT] = {
    /* NADENADE_POOL_WORDS */ {sizeof(WordsNode), 1},
    /* NADENADE_POOL_END */ {sizeof(WordsNode), 1},
    /* NADENADE_POOL_ANIMAL */ {sizeof(NadenadeAnimalNode), 1},
    /* NADENADE_POOL_HAND */ {sizeof(HandNode), 1},
    /* NADENADE_POOL_CLOSING */ {sizeof(NadenadeClosingNode), 1},
    /* NADENADE_POOL_ONPU */ {sizeof(OnpuNode), 3},
    /* NADENADE_POOL_HEARTS */ {sizeof(HeartNode), 5},
    /* NADENADE_POOL_KIRAKIRA */ {sizeof(KirakiraNode), 5},
    /* NADENADE_POOL_END_BUTTON */ {sizeof(EndButtonNode), 1},
};

/* Per step, each pool in NadenadePool's order: the words, the petting, "Finish", the closing
 * pose. */
static const bool s_pool_steps[NADENADE_STEP_COUNT][NADENADE_POOL_COUNT][2] = {
    {POOL_LIVE, POOL_OFF, POOL_LIVE, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF},
    {POOL_OFF, POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF, POOL_LIVE},
    {POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF, POOL_OFF},
    {POOL_OFF, POOL_OFF, POOL_LIVE, POOL_OFF, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_LIVE, POOL_OFF},
};

// --------------------
// FUNCTIONS
// --------------------

NadenadeMinigame::NadenadeMinigame(MinigameScene *scene) : Minigame(scene)
{
    step = 0;
    load_gfx();
    create_background();
    create_nodes();
    set_limits();
}

NadenadeMinigame::~NadenadeMinigame()
{
    release_background();
}

void NadenadeMinigame::next_step()
{
    if (step < NADENADE_STEP_COUNT) {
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

void nadenade_effect_show(int effect, VecFx32 *pos, fx32 scale)
{
    const NadenadePool pools[NADENADE_EFFECT_COUNT] = {
        /* NADENADE_EFFECT_ONPU */ NADENADE_POOL_ONPU,
        /* NADENADE_EFFECT_HEART */ NADENADE_POOL_HEARTS,
        /* NADENADE_EFFECT_KIRAKIRA */ NADENADE_POOL_KIRAKIRA,
    };
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[pools[effect]];
    entry.check();
    ObjectNode *head = (ObjectNode *)entry.pool->live_head;
    for (EffectNode *node = (EffectNode *)head->next; node != head;
         node = (EffectNode *)node->next) {
        if (!node->visible) {
            node->show();
            static_cast<LoopingEffectNode *>(node)->set_position(pos);
            static_cast<LoopingEffectNode *>(node)->set_scale(scale);
            return;
        }
    }
}

void NadenadeMinigame::load_gfx()
{
    static const char *const files[LANGUAGE_COUNT] = {
        /* LANGUAGE_ENGLISH */ "rom/console/MiniLowerNadenade_Eng.bin",
        /* LANGUAGE_FRENCH */ "rom/console/MiniLowerNadenade_Fre.bin",
        /* LANGUAGE_GERMAN */ "rom/console/MiniLowerNadenade_Ger.bin",
        /* LANGUAGE_ITALIAN */ "rom/console/MiniLowerNadenade_Ita.bin",
        /* LANGUAGE_SPANISH */ "rom/console/MiniLowerNadenade_Spa.bin",
    };
    acquire_gfx(files[LANGUAGE_ENGLISH]);
}

void NadenadeMinigame::create_nodes()
{
    pool_list.assign(s_pool_shapes, NADENADE_POOL_COUNT);
    WordsNode::create(NADENADE_POOL_WORDS, "WORDS_N.NCBR", "WORDS_N.NCER", "WORDS_N.NANR",
                      "WORDS_N.NCLR", 248);
    WordsNode::create(NADENADE_POOL_END, "END_N.NCBR", "END_N.NCER", "END_N.NANR", "END_N.NCLR",
                      168);
    int animal_type = nadenade_animal_type;
    NadenadeAnimalNode *model = new NadenadeAnimalNode(animal_type);
    new HandNode(model);
    new NadenadeClosingNode(model);
    const OnpuColor colors[] = {ONPU_PINK, ONPU_PINK, ONPU_PINK};
    for (u32 i = 0; i < (u32)s_pool_shapes[NADENADE_POOL_ONPU].block_count; i++)
        new OnpuNode(colors[i]);
    for (u32 i = 0; i < (u32)s_pool_shapes[NADENADE_POOL_HEARTS].block_count; i++)
        new HeartNode;
    for (u32 i = 0; i < (u32)s_pool_shapes[NADENADE_POOL_KIRAKIRA].block_count; i++)
        new KirakiraNode;
    new EndButtonNode;
    next_step();
}

void NadenadeMinigame::create_background()
{
    background.create("LOWER_NADENADE_00.NCBR", "LOWER_NADENADE_00.NCLR");
}

void NadenadeMinigame::release_background()
{
    background.release();
}

void NadenadeMinigame::set_limits()
{
    set_countdown(-1);
    set_progress_limit(nadenade_progress_limit());
}

void NadenadeMinigame::pre_update()
{
}

void NadenadeMinigame::post_update()
{
}
