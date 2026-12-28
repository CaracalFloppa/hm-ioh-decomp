/* effect_manager.cpp: the effect manager. The class is EffectManager
 * (system/render/effect_manager.hpp), a Singleton<EffectManager>; spawn is the entry the field code
 * calls. */
#include "system/render/effect_manager.hpp"

#include <stdio.h>

#include "common/effect_ids.hpp"
#include "common/heap.h"
#include "common/language.hpp"
#include "common/object_manager.hpp"

#include "system/filesystem/File.hpp"
#include "system/render/Effect.hpp"
#include "system/sprite/cell.hpp"
#include "system/sprite/cell_files.hpp"

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

/* The language suffixes of the files that have one (only [0] is used: the US build). */
static const char *language_suffix[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "_U",
    /* LANGUAGE_FRENCH */ "_Fre",
    /* LANGUAGE_GERMAN */ "_Ger",
    /* LANGUAGE_ITALIAN */ "_Ita",
    /* LANGUAGE_SPANISH */ "_Spa",
};

/* The cell file name of each effect id from EFFECT_MENTALICON on. */
static const char *effect_names[EFFECT_COUNT - EFFECT_MENTALICON] = {
    /* EFFECT_MENTALICON */ "MENTALICON",
    /* EFFECT_GLITTER */ "GLITTER",
    /* EFFECT_GLITTER_SUTEKI_S */ "GLITTER_SUTEKI_S",
    /* EFFECT_GLITTER_SUTEKI_L */ "GLITTER_SUTEKI_L",
    /* EFFECT_HAIR_CLIP */ "HAIR_CLIP",
    /* EFFECT_SMOKE */ "SMOKE",
    /* EFFECT_BREAK_BIG_STONE */ "BREAK_BIG_STONE",
    /* EFFECT_BREAK_BRANCH */ "BREAK_BRANCH",
    /* EFFECT_BREAK_GOLD_MATERIAL */ "BREAK_GOLD_MATERIAL",
    /* EFFECT_BREAK_ORE_STONE */ "BREAK_ORE_STONE",
    /* EFFECT_BREAK_ROCK */ "BREAK_ROCK",
    /* EFFECT_BREAK_STONE */ "BREAK_STONE",
    /* EFFECT_BREAK_STONE_MATERIAL */ "BREAK_STONE_MATERIAL",
    /* EFFECT_BREAK_STUMP_L */ "BREAK_STUMP_L",
    /* EFFECT_BREAK_STUMP_M */ "BREAK_STUMP_M",
    /* EFFECT_BREAK_TIMBER_MATERIAL */ "BREAK_TIMBER_MATERIAL",
    /* EFFECT_BREAK_TREE_L */ "BREAK_TREE_L",
    /* EFFECT_BREAK_TREE_M */ "BREAK_TREE_M",
    /* EFFECT_BROKEN_TIMBER_MATERIAL_BREAK */ "BROKEN_TIMBER_MATERIAL_BREAK",
    /* EFFECT_FIREWORK_RED_S */ "FIREWORK_RED_S",
    /* EFFECT_FIREWORK_RED_L */ "FIREWORK_RED_L",
    /* EFFECT_FIREWORK_BLUE_S */ "FIREWORK_BLUE_S",
    /* EFFECT_FIREWORK_BLUE_L */ "FIREWORK_BLUE_L",
    /* EFFECT_FIREWORK_GREEN_S */ "FIREWORK_GREEN_S",
    /* EFFECT_FIREWORK_GREEN_L */ "FIREWORK_GREEN_L",
    /* EFFECT_IN */ "IN",
    /* EFFECT_STEAM_S */ "STEAM_S",
    /* EFFECT_STEAM_L */ "STEAM_L",
    /* EFFECT_FLYING_STONE */ "FLYING_STONE",
    /* EFFECT_WATER_EDGE_WALK_FRONT */ "WATER_EDGE_WALK_FRONT",
    /* EFFECT_WATER_EDGE_WALK_BACK */ "WATER_EDGE_WALK_BACK",
    /* EFFECT_WATER_EDGE_WALK_RIGHT */ "WATER_EDGE_WALK_RIGHT",
    /* EFFECT_WATER_EDGE_WALK_RIGHT_135 */ "WATER_EDGE_WALK_RIGHT_135",
    /* EFFECT_WATER_EDGE_WALK_LEFT */ "WATER_EDGE_WALK_LEFT",
    /* EFFECT_WATER_EDGE_WALK_LEFT_45 */ "WATER_EDGE_WALK_LEFT_45",
    /* EFFECT_WATER_EDGE_STOP_FRONT */ "WATER_EDGE_STOP_FRONT",
    /* EFFECT_WATER_EDGE_STOP_LEFT */ "WATER_EDGE_STOP_LEFT",
    /* EFFECT_WATER_EDGE_STOP_RIGHT */ "WATER_EDGE_STOP_RIGHT",
    /* EFFECT_WATER_EDGE_RUN_FRONT */ "WATER_EDGE_RUN_FRONT",
    /* EFFECT_WATER_EDGE_RUN_BACK */ "WATER_EDGE_RUN_BACK",
    /* EFFECT_WATER_EDGE_RUN_RIGHT */ "WATER_EDGE_RUN_RIGHT",
    /* EFFECT_WATER_EDGE_RUN_RIGHT_135 */ "WATER_EDGE_RUN_RIGHT_135",
    /* EFFECT_WATER_EDGE_RUN_LEFT */ "WATER_EDGE_RUN_LEFT",
    /* EFFECT_WATER_EDGE_RUN_LEFT_45 */ "WATER_EDGE_RUN_LEFT_45",
    /* EFFECT_PLAYER_M_TOOL_1E */ "player_m_tool_1e",
    /* EFFECT_PLAYER_M_TOOL_2E */ "player_m_tool_2e",
    /* EFFECT_PLAYER_W_TOOL_1E_1 */ "player_w_tool_1e",
    /* EFFECT_PLAYER_W_TOOL_2E_1 */ "player_w_tool_2e",
    /* EFFECT_G_AXE_ACCUMULATE_2E */ "g_axe_accumulate_2e",
    /* EFFECT_G_AXE_SWING_E */ "g_axe_swing_e",
    /* EFFECT_G_BRUSH_ACCUMULATE_2E */ "g_brush_accumulate_2e",
    /* EFFECT_G_HAIR_CLIP_ACCUMULATE_2E */ "g_hair_clip_accumulate_2e",
    /* EFFECT_G_HAMMER_ACCUMULATE_2E */ "g_hammer_accumulate_2e",
    /* EFFECT_G_HAMMER_SWING_E */ "g_hammer_swing_e",
    /* EFFECT_G_HOE_ACCUMULATE_2E */ "g_hoe_accumulate_2e",
    /* EFFECT_G_HOE_SWING_E */ "g_hoe_swing_e",
    /* EFFECT_G_SICKLE_ACCUMULATE_2E */ "g_sickle_accumulate_2e",
    /* EFFECT_G_SICKLE_SWING_E */ "g_sickle_swing_e",
    /* EFFECT_G_USE_ANIMAL_DRUG_E */ "g_use_animal_drug_e",
    /* EFFECT_G_USE_BELL_E */ "g_use_bell_e",
    /* EFFECT_G_USE_CATTLE_SEED_E */ "g_use_cattle_seed_e",
    /* EFFECT_G_USE_SEED_E */ "g_use_seed_e",
    /* EFFECT_G_USE_SEEP_SEED_E */ "g_use_seep_seed_e",
    /* EFFECT_G_WATERING_CAN_ACCUMULATE_2E */ "g_watering_can_accumulate_2e",
    /* EFFECT_G_WATERING_CAN_SWING_E */ "g_watering_can_swing_e",
    /* EFFECT_PLAYER_W_TOOL_1E_2 */ "player_w_tool_1e",
    /* EFFECT_PLAYER_W_TOOL_2E_2 */ "player_w_tool_2e",
    /* EFFECT_SICKLE_SWING_GLASS */ "SICKLE_SWING_GLASS",
    /* EFFECT_G_MILK_ACCUMULATE_2E */ "g_milk_accumulate_2e",
    /* EFFECT_WATER_EDGE */ "WATER_EDGE",
    /* EFFECT_SPRAY */ "SPRAY",
    /* EFFECT_SUNAKEMURI */ "SUNAKEMURI",
};

// --------------------
// FUNCTIONS
// --------------------

EffectManager::EffectManager() : mentalicon(0), water_edge(0), spray(0), sunakemuri(0)
{
}

EffectManager::~EffectManager()
{
    release_all_effects();
}

/* The MENTALICON cell (language-suffixed files). */
void EffectManager::create_mentalicon()
{
    char anims_path[32];
    char cells_path[32];
    char palette_path[32];
    char tiles_path[32];

    sprintf(tiles_path, "rom/effect/%s%s.NCBR", effect_names[EFFECT_MENTALICON - EFFECT_MENTALICON],
            language_suffix[LANGUAGE_ENGLISH]);
    sprintf(palette_path, "rom/effect/%s.NCLR",
            effect_names[EFFECT_MENTALICON - EFFECT_MENTALICON]);
    sprintf(cells_path, "rom/effect/%s%s.NCER", effect_names[EFFECT_MENTALICON - EFFECT_MENTALICON],
            language_suffix[LANGUAGE_ENGLISH]);
    sprintf(anims_path, "rom/effect/%s%s.NANR", effect_names[EFFECT_MENTALICON - EFFECT_MENTALICON],
            language_suffix[LANGUAGE_ENGLISH]);
    mentalicon = cell_create_files(tiles_path, palette_path, cells_path, anims_path, 0, 0);
    mentalicon->draw_flags_set(CELL_HIDDEN);
}

void EffectManager::release_all_effects()
{
    ObjectPool *pool = g_object_manager.pool[POOL_EFFECT];

    if (pool != 0)
        pool->release_all();
    if (mentalicon == 0)
        return;
    Cell::release(mentalicon, 0);
    mentalicon = 0;
}

void EffectManager::retire_effects()
{
    ObjectPool *pool = g_object_manager.pool[POOL_EFFECT];
    ObjectNode *node;

    if (pool == 0)
        return;
    for (node = pool->live_head->next; node != pool->live_head; node = node->next) {
        if (static_cast<Effect *>(node)->is_owned() == 0)
            node->release = 1;
    }
}

bool EffectManager::is_alive(Effect *effect)
{
    ObjectPool *pool = g_object_manager.pool[POOL_EFFECT];
    ObjectNode *node;

    if (pool == 0)
        return false;
    if (effect == 0)
        return false;
    node = pool->live_head->next;
    while (node != pool->live_head) {
        if (effect == node) {
            if (effect->is_alive())
                return true;
        }
        node = node->next;
    }
    return false;
}

/* Spawn effect `id` at (x, y, z). The break effects (EFFECT_BREAK_BIG_STONE ..
 * EFFECT_BROKEN_TIMBER_MATERIAL_BREAK) need a free block in the effect pool. */
Effect *EffectManager::spawn(unsigned int id, int x, int y, int z, int cell_z,
                             unsigned char endless, int warmup, unsigned short sequence)
{
    Effect *effect;

    if (id - EFFECT_BREAK_BIG_STONE <=
        EFFECT_BROKEN_TIMBER_MATERIAL_BREAK - EFFECT_BREAK_BIG_STONE) {
        if (g_object_manager.pool[POOL_EFFECT]->blocks_free == 0)
            return 0;
    }
    /* Only the break effects test for room: for any other id, when the effect pool is full, build's
     * `new` returns 0, and build and this line use that null pointer. */
    effect = build(id, 0, 0, cell_z, endless, warmup, sequence);
    effect->get_cell()->set_world_position(x, y, z);
    return effect;
}

/* Ids below EFFECT_GLITTER (MENTALICON's) and the three water effects clone a template cell; every
 * other id builds its four file names (the tool picture's palette from EFFECT_G_AXE_ACCUMULATE_2E
 * on) and loads them. The index == 0 branch (MENTALICON's files, with the language suffix) never
 * runs: id EFFECT_MENTALICON takes the template. */
Effect *EffectManager::build(int id, short x, short y, int cell_z, u8 endless, int warmup,
                             u16 sequence)
{
    int index;
    Effect *result;

    if (id < EFFECT_GLITTER) {
        /* The id is the template's sequence: `sequence` is not used for the MENTALICON ids. */
        result = new Effect(*(CellImage *)mentalicon, id, x, y, id, endless, warmup);
    } else if (id == EFFECT_WATER_EDGE) {
        result = new Effect(*(CellImage *)water_edge, id, x, y, 1, endless, warmup);
        result->get_cell()->draw_flags_set(CELL_WATER_EDGE);
    } else if (id == EFFECT_SPRAY) {
        result = new Effect(*(CellImage *)spray, id, x, y, 0, endless, warmup);
    } else if (id == EFFECT_SUNAKEMURI) {
        result = new Effect(*(CellImage *)sunakemuri, id, x, y, 0, endless, warmup);
    } else {
        char name[CELL_FILE_KIND_COUNT][0x40];

        index = id - EFFECT_MENTALICON;
        if (index == 0) {
            sprintf(name[CELL_FILE_TILES], "rom/effect/%s%s.NCBR", effect_names[index],
                    language_suffix[LANGUAGE_ENGLISH]);
            if (id < EFFECT_G_AXE_ACCUMULATE_2E) {
                sprintf(name[CELL_FILE_PALETTE], "rom/effect/%s%s.NCLR", effect_names[index],
                        language_suffix[LANGUAGE_ENGLISH]);
            } else {
                sprintf(name[CELL_FILE_PALETTE], "rom/effect/%s.NCLR", tool_palette_name(id));
            }
            sprintf(name[CELL_FILE_CELLS], "rom/effect/%s%s.NCER", effect_names[index],
                    language_suffix[LANGUAGE_ENGLISH]);
            sprintf(name[CELL_FILE_ANIMS], "rom/effect/%s%s.NANR", effect_names[index],
                    language_suffix[LANGUAGE_ENGLISH]);
        } else {
            sprintf(name[CELL_FILE_TILES], "rom/effect/%s.NCBR", effect_names[index]);
            if (id < EFFECT_G_AXE_ACCUMULATE_2E) {
                sprintf(name[CELL_FILE_PALETTE], "rom/effect/%s.NCLR", effect_names[index]);
            } else {
                sprintf(name[CELL_FILE_PALETTE], "rom/effect/%s.NCLR", tool_palette_name(id));
            }
            sprintf(name[CELL_FILE_CELLS], "rom/effect/%s.NCER", effect_names[index]);
            sprintf(name[CELL_FILE_ANIMS], "rom/effect/%s.NANR", effect_names[index]);
        }
        result = new Effect(name[CELL_FILE_TILES], name[CELL_FILE_PALETTE], name[CELL_FILE_CELLS],
                            name[CELL_FILE_ANIMS], id, x, y, sequence, endless, warmup,
                            CELL_ALPHA_OPAQUE);
    }

    result->get_cell()->set_depth(cell_z);
    if (!is_screen_space(id)) {
        result->get_cell()->draw_flags_clear(CELL_SCREEN_SPACE);
    } else {
        result->get_cell()->draw_flags_set(CELL_SCREEN_SPACE);
    }
    return result;
}

/* tool_palette_name's pictures (the tool effects' shared cells and palette, by the effect). */
enum ToolPicture {
    TOOL_PICTURE_AXE,
    TOOL_PICTURE_BRUSH,
    TOOL_PICTURE_HAIR_CLIP, /* the Clipper */
    TOOL_PICTURE_HAMMER,
    TOOL_PICTURE_HOE,
    TOOL_PICTURE_SICKLE,
    TOOL_PICTURE_ANIMAL_DRUG, /* Animal Medicine */
    TOOL_PICTURE_BELL,
    TOOL_PICTURE_CATTLE_SEED, /* Cow Miracle Potion */
    TOOL_PICTURE_SEED,
    TOOL_PICTURE_SEEP_SEED, /* Sheep Miracle Potion */
    TOOL_PICTURE_WATERING_CAN,
    TOOL_PICTURE_PLAYER_W_TOOL_1E,
    TOOL_PICTURE_PLAYER_W_TOOL_2E,
    TOOL_PICTURE_SICKLE_SWING_GLASS,
    TOOL_PICTURE_MILK,
    TOOL_PICTURES
};

const char *EffectManager::tool_palette_name(int id)
{
    const char *pictures[TOOL_PICTURES] = {
        /* TOOL_PICTURE_AXE */ "g_axe_e",
        /* TOOL_PICTURE_BRUSH */ "g_brush_e",
        /* TOOL_PICTURE_HAIR_CLIP */ "g_use_hair_clip_e",
        /* TOOL_PICTURE_HAMMER */ "g_hammer_e",
        /* TOOL_PICTURE_HOE */ "g_hoe_e",
        /* TOOL_PICTURE_SICKLE */ "g_sickle_e",
        /* TOOL_PICTURE_ANIMAL_DRUG */ "g_use_animal_drug_e",
        /* TOOL_PICTURE_BELL */ "g_use_bell_e",
        /* TOOL_PICTURE_CATTLE_SEED */ "g_use_cattle_seed_e",
        /* TOOL_PICTURE_SEED */ "g_use_seed_e",
        /* TOOL_PICTURE_SEEP_SEED */ "g_use_seep_seed_e",
        /* TOOL_PICTURE_WATERING_CAN */ "g_watering_can_e",
        /* TOOL_PICTURE_PLAYER_W_TOOL_1E */ "player_w_tool_1e",
        /* TOOL_PICTURE_PLAYER_W_TOOL_2E */ "player_w_tool_2e",
        /* TOOL_PICTURE_SICKLE_SWING_GLASS */ "SICKLE_SWING_GLASS",
        /* TOOL_PICTURE_MILK */ "g_milk_machine",
    };
    int picture = TOOL_PICTURE_AXE;

    switch (id) {
    case EFFECT_G_AXE_ACCUMULATE_2E:
    case EFFECT_G_AXE_SWING_E:
        picture = TOOL_PICTURE_AXE;
        break;
    case EFFECT_G_BRUSH_ACCUMULATE_2E:
        picture = TOOL_PICTURE_BRUSH;
        break;
    case EFFECT_G_HAIR_CLIP_ACCUMULATE_2E:
        picture = TOOL_PICTURE_HAIR_CLIP;
        break;
    case EFFECT_G_HAMMER_ACCUMULATE_2E:
    case EFFECT_G_HAMMER_SWING_E:
        picture = TOOL_PICTURE_HAMMER;
        break;
    case EFFECT_G_HOE_ACCUMULATE_2E:
    case EFFECT_G_HOE_SWING_E:
        picture = TOOL_PICTURE_HOE;
        break;
    case EFFECT_G_SICKLE_ACCUMULATE_2E:
    case EFFECT_G_SICKLE_SWING_E:
        picture = TOOL_PICTURE_SICKLE;
        break;
    case EFFECT_G_USE_ANIMAL_DRUG_E:
        picture = TOOL_PICTURE_ANIMAL_DRUG;
        break;
    case EFFECT_G_USE_BELL_E:
        picture = TOOL_PICTURE_BELL;
        break;
    case EFFECT_G_USE_CATTLE_SEED_E:
        picture = TOOL_PICTURE_CATTLE_SEED;
        break;
    case EFFECT_G_USE_SEED_E:
        picture = TOOL_PICTURE_SEED;
        break;
    case EFFECT_G_USE_SEEP_SEED_E:
        picture = TOOL_PICTURE_SEEP_SEED;
        break;
    case EFFECT_G_WATERING_CAN_ACCUMULATE_2E:
    case EFFECT_G_WATERING_CAN_SWING_E:
        picture = TOOL_PICTURE_WATERING_CAN;
        break;
    case EFFECT_PLAYER_W_TOOL_1E_2:
        picture = TOOL_PICTURE_PLAYER_W_TOOL_1E;
        break;
    case EFFECT_PLAYER_W_TOOL_2E_2:
        picture = TOOL_PICTURE_PLAYER_W_TOOL_2E;
        break;
    case EFFECT_SICKLE_SWING_GLASS:
        picture = TOOL_PICTURE_SICKLE_SWING_GLASS;
        break;
    case EFFECT_G_MILK_ACCUMULATE_2E:
        picture = TOOL_PICTURE_MILK;
        break;
    default:
        break;
    }
    return pictures[picture];
}

/* The WATER_EDGE, SPRAY and SUNAKEMURI cells. */
void EffectManager::create_water_effects()
{
    char anims_path[32];
    char cells_path[32];
    char palette_path[32];
    char tiles_path[32];

    sprintf(tiles_path, "rom/effect/%s.NCBR", effect_names[EFFECT_WATER_EDGE - EFFECT_MENTALICON]);
    sprintf(palette_path, "rom/effect/%s.NCLR",
            effect_names[EFFECT_WATER_EDGE - EFFECT_MENTALICON]);
    sprintf(cells_path, "rom/effect/%s.NCER", effect_names[EFFECT_WATER_EDGE - EFFECT_MENTALICON]);
    sprintf(anims_path, "rom/effect/%s.NANR", effect_names[EFFECT_WATER_EDGE - EFFECT_MENTALICON]);
    water_edge = cell_create_files(tiles_path, palette_path, cells_path, anims_path, 0, 0);
    water_edge->draw_flags_set(CELL_HIDDEN);
    sprintf(tiles_path, "rom/effect/%s.NCBR", effect_names[EFFECT_SPRAY - EFFECT_MENTALICON]);
    sprintf(palette_path, "rom/effect/%s.NCLR", effect_names[EFFECT_SPRAY - EFFECT_MENTALICON]);
    sprintf(cells_path, "rom/effect/%s.NCER", effect_names[EFFECT_SPRAY - EFFECT_MENTALICON]);
    sprintf(anims_path, "rom/effect/%s.NANR", effect_names[EFFECT_SPRAY - EFFECT_MENTALICON]);
    spray = cell_create_files(tiles_path, palette_path, cells_path, anims_path, 0, 0);
    spray->draw_flags_set(CELL_HIDDEN);
    sprintf(tiles_path, "rom/effect/%s.NCBR", effect_names[EFFECT_SUNAKEMURI - EFFECT_MENTALICON]);
    sprintf(palette_path, "rom/effect/%s.NCLR",
            effect_names[EFFECT_SUNAKEMURI - EFFECT_MENTALICON]);
    sprintf(cells_path, "rom/effect/%s.NCER", effect_names[EFFECT_SUNAKEMURI - EFFECT_MENTALICON]);
    sprintf(anims_path, "rom/effect/%s.NANR", effect_names[EFFECT_SUNAKEMURI - EFFECT_MENTALICON]);
    sunakemuri = cell_create_files(tiles_path, palette_path, cells_path, anims_path, 0, 0);
    sunakemuri->draw_flags_set(CELL_HIDDEN);
}

void EffectManager::release_water_effects()
{
    if (g_object_manager.pool[POOL_EFFECT] != 0)
        g_object_manager.pool[POOL_EFFECT]->release_all();
    if (water_edge != 0) {
        Cell::release(water_edge, 0);
        water_edge = 0;
    }
    if (spray != 0) {
        Cell::release(spray, 0);
        spray = 0;
    }
    if (sunakemuri != 0) {
        Cell::release(sunakemuri, 0);
        sunakemuri = 0;
    }
}

bool EffectManager::is_screen_space(int id)
{
    bool result = false;
    if ((id >= EFFECT_MENTALICON_00 && id <= EFFECT_MENTALICON_0B) ||
        (id >= EFFECT_MENTALICON_22 && id <= EFFECT_MENTALICON_26) ||
        id == EFFECT_GLITTER_SUTEKI_S || id == EFFECT_GLITTER_SUTEKI_L ||
        id == EFFECT_PLAYER_M_TOOL_1E || id == EFFECT_PLAYER_W_TOOL_1E_1 || id == EFFECT_IN ||
        id == EFFECT_G_AXE_ACCUMULATE_2E || id == EFFECT_G_BRUSH_ACCUMULATE_2E ||
        id == EFFECT_G_HAIR_CLIP_ACCUMULATE_2E || id == EFFECT_G_HAMMER_ACCUMULATE_2E ||
        id == EFFECT_G_HOE_ACCUMULATE_2E || id == EFFECT_G_SICKLE_ACCUMULATE_2E ||
        id == EFFECT_G_WATERING_CAN_ACCUMULATE_2E || id == EFFECT_G_MILK_ACCUMULATE_2E ||
        id == EFFECT_MENTALICON)
        result = true;
    return result;
}

/* A member that uses a File and that nothing calls; what it read is not known. */
void EffectManager::unk_file_reader()
{
    File file;
}
