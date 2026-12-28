/* A character's model and name by npc id: its model name (npc_model_name_get), its cell set count
 * (npc_cell_set_count_get), its display name (npc_name_format) and, for the player's two tool
 * models (NPC_PLAYER_M_TOOL, NPC_PLAYER_W_TOOL), the cell set of each cell (npc_cell_set_ids_get).
 * The two children take model name and count from their growth stage (STAT_CHILD_STAGE): the
 * tables' last entries hold them. */
#include "game/npcs/npc_model.hpp"

#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/message_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/game_state/game_state.hpp"

#include "system/text/MessageManager.hpp"

// --------------------
// CONSTANTS
// --------------------

/* The first entry of each child's three growth stages in the tables below. */
enum {
    CHILD_A_STAGES = NPC_ID_COUNT,
    CHILD_B_STAGES = CHILD_A_STAGES + 3,
};

// --------------------
// DATA
// --------------------

/* The model name of each character id, then the children's by growth stage. */
static const char *npc_model_name_table[] = {
    /* NPC_PLAYER */ "PLAYER",
    /* NPC_MARK */ "player_m",
    /* NPC_CHELSEA */ "player_w",
    /* NPC_VAUGHN */ "VALUTS",
    /* NPC_ELLIOT */ "ERIK",
    /* NPC_DENNY */ "DANNY",
    /* NPC_SHEA */ "SIBA",
    /* NPC_PIERRE */ "PIERRE",
    /* NPC_JULIA */ "JULIA",
    /* NPC_NATALIE */ "NATALIE",
    /* NPC_LANNA */ "LILY",
    /* NPC_SABRINA */ "CEFFIENA",
    /* NPC_WITCH_PRINCESS */ "WITCH",
    /* NPC_CHILD_A */ "CHILD_A",
    /* NPC_CHILD_B */ "CHILD_B",
    /* NPC_KAREN */ "KALLEN",
    /* NPC_POPURI */ "POPULI",
    /* NPC_DR_TRENT */ "DOCTOR",
    /* NPC_CLIFF */ "CLIFF",
    /* NPC_CHEN */ "CHEN",
    /* NPC_CHARLIE */ "CHARLIE",
    /* NPC_FELICIA */ "FEALENA",
    /* NPC_TARO */ "TARO",
    /* NPC_GANNON */ "GOLAN",
    /* NPC_ELIZA */ "ELISA",
    /* NPC_NATHAN */ "ROVEN",
    /* NPC_ALISA */ "ARIELA",
    /* NPC_MIRABELLE */ "MASELL",
    /* NPC_REGIS */ "DARSHAN",
    /* NPC_WADA */ "WADA",
    /* NPC_HARVEST_GODDESS */ "GODDESS",
    /* NPC_NOE */ "KORO",
    /* NPC_NEIL */ "KORO",
    /* NPC_EARL */ "KORO",
    /* NPC_ROCK */ "KORO",
    /* NPC_BEN */ "KORO",
    /* NPC_KALEN */ "KORO",
    /* NPC_MANFRED */ "KORO",
    /* NPC_KIPP */ "RANCHER",
    /* NPC_BUCK */ "RANCHER",
    /* NPC_WAYNE */ "RANCHER",
    /* NPC_ELISON */ "RANCHER",
    /* NPC_FRED */ "RANCHER",
    /* NPC_KEVIN */ "RANCHER",
    /* NPC_GRAHAM */ "RANCHER",
    /* NPC_MEGAN */ "AGRICULTURE",
    /* NPC_TINA */ "AGRICULTURE",
    /* NPC_RAQUEL */ "AGRICULTURE",
    /* NPC_SACHI */ "AGRICULTURE",
    /* NPC_AMY */ "AGRICULTURE",
    /* NPC_TESS */ "AGRICULTURE",
    /* NPC_REBECCA */ "AGRICULTURE",
    /* NPC_KALEB */ "FISHERY",
    /* NPC_SHANE */ "FISHERY",
    /* NPC_TYLER */ "FISHERY",
    /* NPC_YOSHI */ "FISHERY",
    /* NPC_IKU */ "FISHERY",
    /* NPC_KENT */ "FISHERY",
    /* NPC_HARVEY */ "FISHERY",
    /* NPC_BRENT */ "MINE",
    /* NPC_GAIL */ "MINE",
    /* NPC_NIMA */ "MINE",
    /* NPC_JOSHUA */ "MINE",
    /* NPC_DOMINIC */ "MINE",
    /* NPC_ROB */ "MINE",
    /* NPC_JAMES */ "MINE",
    /* NPC_MARISA */ "YOUNGWOMAN",
    /* NPC_VANESSA */ "YOUNGWOMAN",
    /* NPC_ROBIN */ "YOUNGWOMAN",
    /* NPC_HAZEL */ "YOUNGWOMAN",
    /* NPC_TONYA */ "YOUNGWOMAN",
    /* NPC_TERESA */ "YOUNGWOMAN",
    /* NPC_AIYLEE */ "YOUNGWOMAN",
    /* NPC_LUKE */ "MIDDLEAGE",
    /* NPC_TAKA */ "MIDDLEAGE",
    /* NPC_LLOYD */ "MIDDLEAGE",
    /* NPC_DANIEL */ "MIDDLEAGE",
    /* NPC_LOGAN */ "MIDDLEAGE",
    /* NPC_JAKE */ "MIDDLEAGE",
    /* NPC_HIRO */ "MIDDLEAGE",
    /* NPC_SEAN */ "OLDMAN",
    /* NPC_LANCE */ "OLDMAN",
    /* NPC_GERALD */ "OLDMAN",
    /* NPC_JON */ "OLDMAN",
    /* NPC_KNOX */ "OLDMAN",
    /* NPC_PHILIP */ "OLDMAN",
    /* NPC_BLAIR */ "OLDMAN",
    /* NPC_MADELYNN */ "OLDWOMAN",
    /* NPC_NICOLE */ "OLDWOMAN",
    /* NPC_MOIRA */ "OLDWOMAN",
    /* NPC_ANABELLE */ "OLDWOMAN",
    /* NPC_WINONA */ "OLDWOMAN",
    /* NPC_THELMA */ "OLDWOMAN",
    /* NPC_BEA */ "OLDWOMAN",
    /* NPC_EMMA */ "BABY",
    /* NPC_KELLY */ "BABY",
    /* NPC_ROSS */ "BABY",
    /* NPC_JEAN */ "BABY",
    /* NPC_RITA */ "BABY",
    /* NPC_DARIA */ "BABY",
    /* NPC_BROOK */ "BABY",
    /* NPC_HORSE */ "HORSE",
    /* NPC_PLAYER_M */ "PLAYER_M",
    /* NPC_PLAYER_M_RUN */ "PLAYER_M_RUN",
    /* NPC_PLAYER_M_TOOL */ "PLAYER_M_TOOL",
    /* NPC_PLAYER_M_RAISE */ "PLAYER_M_RAISE",
    /* NPC_PLAYER_W */ "PLAYER_W",
    /* NPC_PLAYER_W_RUN */ "PLAYER_W_RUN",
    /* NPC_PLAYER_W_TOOL */ "PLAYER_W_TOOL",
    /* NPC_PLAYER_W_RAISE */ "PLAYER_W_RAISE",
    /* NPC_PLAYER_W_DANCE */ "PLAYER_W_DANCE",
    /* NPC_FALSE_VAUGHN */ "FALSE_VALUTS",
    /* NPC_FALSE_ELLIOT */ "FALSE_ERIK",
    /* NPC_FALSE_DENNY */ "FALSE_DANNY",
    /* NPC_FALSE_SHEA */ "FALSE_SIBA",
    /* NPC_FALSE_PIERRE */ "FALSE_PIERRE",
    /* NPC_FALSE_PIERRE2 */ "FALSE_PIERRE2",
    /* NPC_FALSE_JULIA */ "FALSE_JULIA",
    /* NPC_FALSE_JULIA2 */ "FALSE_JULIA2",
    /* NPC_FALSE_NATALIE */ "FALSE_NATALIE",
    /* NPC_FALSE_NATALIE2 */ "FALSE_NATALIE2",
    /* NPC_FALSE_LANNA */ "FALSE_LILY",
    /* NPC_FALSE_LANNA2 */ "FALSE_LILY2",
    /* NPC_FALSE_SABRINA */ "FALSE_CEFFIENA",
    /* NPC_FALSE_SABRINA2 */ "FALSE_CEFFIENA2",
    /* NPC_FALSE_WITCH_PRINCESS */ "FALSE_WITCH",
    /* NPC_MARK_STAND */ "MARK_STAND",
    /* NPC_CHELSEA_STAND */ "CHELSEA_STAND",
    /* NPC_VAUGHN_STAND */ "VALUTS_STAND",
    /* NPC_ELLIOT_STAND */ "ERIK_STAND",
    /* NPC_DENNY_STAND */ "DANNY_STAND",
    /* NPC_SHEA_STAND */ "SIBA_STAND",
    /* NPC_PIERRE_STAND */ "PIERRE_STAND",
    /* NPC_JULIA_STAND */ "JULIA_STAND",
    /* NPC_NATALIE_STAND */ "NATALIE_STAND",
    /* NPC_LANNA_STAND */ "LILY_STAND",
    /* NPC_SABRINA_STAND */ "CEFFIENA_STAND",
    /* NPC_WITCH_PRINCESS_STAND */ "WITCH_STAND",
    /* NPC_CHILD_A_LV3_STAND */ "CHILD_A_LV3_STAND",
    /* NPC_CHILD_B_LV3_STAND */ "CHILD_B_LV3_STAND",
    /* NPC_KAREN_STAND */ "KALLEN_STAND",
    /* NPC_POPURI_STAND */ "POPULI_STAND",
    /* NPC_DR_TRENT_STAND */ "DOCTOR_STAND",
    /* NPC_CLIFF_STAND */ "CLIFF_STAND",
    /* NPC_CHEN_STAND */ "CHEN_STAND",
    /* NPC_CHARLIE_STAND */ "CHARLIE_STAND",
    /* NPC_FELICIA_STAND */ "FEALENA_STAND",
    /* NPC_TARO_STAND */ "TARO_STAND",
    /* NPC_GANNON_STAND */ "GOLAN_STAND",
    /* NPC_ELIZA_STAND */ "ELISA_STAND",
    /* NPC_NATHAN_STAND */ "ROVEN_STAND",
    /* NPC_ALISA_STAND */ "ARIELA_STAND",
    /* NPC_MIRABELLE_STAND */ "MASELL_STAND",
    /* NPC_REGIS_STAND */ "DARSHAN_STAND",
    /* NPC_WADA_STAND */ "WADA_STAND",
    /* NPC_HARVEST_GODDESS_STAND */ "GODDESS_STAND",
    /* child A, baby */ "CHILD_A_lv1",
    /* child A, toddler */ "CHILD_A_lv2",
    /* child A, child */ "CHILD_A_lv3",
    /* child B, baby */ "CHILD_B_lv1",
    /* child B, toddler */ "CHILD_B_lv2",
    /* child B, child */ "CHILD_B_lv3",
};

/* The cell set of each cell of the player-with-tool models PLAYER_W_TOOL and PLAYER_M_TOOL,
 * npc_cell_set_ids_get's: FieldActor's cellset_create_from_array reads one per cell. */
static const int player_w_tool_cell_sets[] = {
    0, 0, 0, 0, 1, 2, 3,
};
static const int player_m_tool_cell_sets[] = {
    0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7,
};

/* The number of cell sets of each character id's model, then the children's by growth stage. */
static const int npc_cell_set_counts[] = {
    /* NPC_PLAYER */ 0,
    /* NPC_MARK */ 4,
    /* NPC_CHELSEA */ 4,
    /* NPC_VAUGHN */ 3,
    /* NPC_ELLIOT */ 3,
    /* NPC_DENNY */ 3,
    /* NPC_SHEA */ 3,
    /* NPC_PIERRE */ 3,
    /* NPC_JULIA */ 3,
    /* NPC_NATALIE */ 3,
    /* NPC_LANNA */ 3,
    /* NPC_SABRINA */ 3,
    /* NPC_WITCH_PRINCESS */ 3,
    /* NPC_CHILD_A */ 0,
    /* NPC_CHILD_B */ 0,
    /* NPC_KAREN */ 2,
    /* NPC_POPURI */ 2,
    /* NPC_DR_TRENT */ 2,
    /* NPC_CLIFF */ 2,
    /* NPC_CHEN */ 2,
    /* NPC_CHARLIE */ 2,
    /* NPC_FELICIA */ 2,
    /* NPC_TARO */ 2,
    /* NPC_GANNON */ 2,
    /* NPC_ELIZA */ 2,
    /* NPC_NATHAN */ 2,
    /* NPC_ALISA */ 2,
    /* NPC_MIRABELLE */ 2,
    /* NPC_REGIS */ 2,
    /* NPC_WADA */ 2,
    /* NPC_HARVEST_GODDESS */ 2,
    /* NPC_NOE */ 2,
    /* NPC_NEIL */ 2,
    /* NPC_EARL */ 2,
    /* NPC_ROCK */ 2,
    /* NPC_BEN */ 2,
    /* NPC_KALEN */ 2,
    /* NPC_MANFRED */ 2,
    /* NPC_KIPP */ 2,
    /* NPC_BUCK */ 2,
    /* NPC_WAYNE */ 2,
    /* NPC_ELISON */ 2,
    /* NPC_FRED */ 2,
    /* NPC_KEVIN */ 2,
    /* NPC_GRAHAM */ 2,
    /* NPC_MEGAN */ 2,
    /* NPC_TINA */ 2,
    /* NPC_RAQUEL */ 2,
    /* NPC_SACHI */ 2,
    /* NPC_AMY */ 2,
    /* NPC_TESS */ 2,
    /* NPC_REBECCA */ 2,
    /* NPC_KALEB */ 2,
    /* NPC_SHANE */ 2,
    /* NPC_TYLER */ 2,
    /* NPC_YOSHI */ 2,
    /* NPC_IKU */ 2,
    /* NPC_KENT */ 2,
    /* NPC_HARVEY */ 2,
    /* NPC_BRENT */ 2,
    /* NPC_GAIL */ 2,
    /* NPC_NIMA */ 2,
    /* NPC_JOSHUA */ 2,
    /* NPC_DOMINIC */ 2,
    /* NPC_ROB */ 2,
    /* NPC_JAMES */ 2,
    /* NPC_MARISA */ 2,
    /* NPC_VANESSA */ 2,
    /* NPC_ROBIN */ 2,
    /* NPC_HAZEL */ 2,
    /* NPC_TONYA */ 2,
    /* NPC_TERESA */ 2,
    /* NPC_AIYLEE */ 2,
    /* NPC_LUKE */ 2,
    /* NPC_TAKA */ 2,
    /* NPC_LLOYD */ 2,
    /* NPC_DANIEL */ 2,
    /* NPC_LOGAN */ 2,
    /* NPC_JAKE */ 2,
    /* NPC_HIRO */ 2,
    /* NPC_SEAN */ 2,
    /* NPC_LANCE */ 2,
    /* NPC_GERALD */ 2,
    /* NPC_JON */ 2,
    /* NPC_KNOX */ 2,
    /* NPC_PHILIP */ 2,
    /* NPC_BLAIR */ 2,
    /* NPC_MADELYNN */ 2,
    /* NPC_NICOLE */ 2,
    /* NPC_MOIRA */ 2,
    /* NPC_ANABELLE */ 2,
    /* NPC_WINONA */ 2,
    /* NPC_THELMA */ 2,
    /* NPC_BEA */ 2,
    /* NPC_EMMA */ 2,
    /* NPC_KELLY */ 2,
    /* NPC_ROSS */ 2,
    /* NPC_JEAN */ 2,
    /* NPC_RITA */ 2,
    /* NPC_DARIA */ 2,
    /* NPC_BROOK */ 2,
    /* NPC_HORSE */ 0,
    /* NPC_PLAYER_M */ 4,
    /* NPC_PLAYER_M_RUN */ 9,
    /* NPC_PLAYER_M_TOOL */ 11,
    /* NPC_PLAYER_M_RAISE */ 10,
    /* NPC_PLAYER_W */ 4,
    /* NPC_PLAYER_W_RUN */ 9,
    /* NPC_PLAYER_W_TOOL */ 7,
    /* NPC_PLAYER_W_RAISE */ 10,
    /* NPC_PLAYER_W_DANCE */ 9,
    /* NPC_FALSE_VAUGHN */ 3,
    /* NPC_FALSE_ELLIOT */ 3,
    /* NPC_FALSE_DENNY */ 3,
    /* NPC_FALSE_SHEA */ 3,
    /* NPC_FALSE_PIERRE */ 3,
    /* NPC_FALSE_PIERRE2 */ 3,
    /* NPC_FALSE_JULIA */ 3,
    /* NPC_FALSE_JULIA2 */ 5,
    /* NPC_FALSE_NATALIE */ 3,
    /* NPC_FALSE_NATALIE2 */ 5,
    /* NPC_FALSE_LANNA */ 5,
    /* NPC_FALSE_LANNA2 */ 5,
    /* NPC_FALSE_SABRINA */ 3,
    /* NPC_FALSE_SABRINA2 */ 5,
    /* NPC_FALSE_WITCH_PRINCESS */ 3,
    /* NPC_MARK_STAND */ 1,
    /* NPC_CHELSEA_STAND */ 1,
    /* NPC_VAUGHN_STAND */ 1,
    /* NPC_ELLIOT_STAND */ 1,
    /* NPC_DENNY_STAND */ 1,
    /* NPC_SHEA_STAND */ 1,
    /* NPC_PIERRE_STAND */ 1,
    /* NPC_JULIA_STAND */ 1,
    /* NPC_NATALIE_STAND */ 1,
    /* NPC_LANNA_STAND */ 1,
    /* NPC_SABRINA_STAND */ 1,
    /* NPC_WITCH_PRINCESS_STAND */ 1,
    /* NPC_CHILD_A_LV3_STAND */ 1,
    /* NPC_CHILD_B_LV3_STAND */ 1,
    /* NPC_KAREN_STAND */ 1,
    /* NPC_POPURI_STAND */ 1,
    /* NPC_DR_TRENT_STAND */ 1,
    /* NPC_CLIFF_STAND */ 1,
    /* NPC_CHEN_STAND */ 1,
    /* NPC_CHARLIE_STAND */ 1,
    /* NPC_FELICIA_STAND */ 1,
    /* NPC_TARO_STAND */ 1,
    /* NPC_GANNON_STAND */ 1,
    /* NPC_ELIZA_STAND */ 1,
    /* NPC_NATHAN_STAND */ 1,
    /* NPC_ALISA_STAND */ 1,
    /* NPC_MIRABELLE_STAND */ 1,
    /* NPC_REGIS_STAND */ 1,
    /* NPC_WADA_STAND */ 1,
    /* NPC_HARVEST_GODDESS_STAND */ 1,
    /* child A, baby */ 1,
    /* child A, toddler */ 3,
    /* child A, child */ 3,
    /* child B, baby */ 1,
    /* child B, toddler */ 3,
    /* child B, child */ 3,
};

/* The display name buffer of npc_name_format. */
static char s_display_name[13];

// --------------------
// FUNCTIONS
// --------------------

/* The display name of character `npc`: the player's name (NPC_PLAYER), the child's (NPC_CHILD_A and
 * _B), otherwise its label (MSG_LABEL_NAMES), copied into the buffer. */
char *npc_name_format(int npc)
{
    if (npc == NPC_PLAYER)
        return GameState::instance()->player_name;
    if (npc == NPC_CHILD_A || npc == NPC_CHILD_B)
        return GameState::instance()->child_name;
    MI_CpuFill8(s_display_name, 0, sizeof(s_display_name));
    MessageManager::instance()->copy_text(MSG_BANK_LABELS, npc + MSG_LABEL_NAMES, s_display_name,
                                          sizeof(s_display_name));
    return s_display_name;
}

const char *npc_model_name_get(int id)
{
    GameState *game_state = GameState::instance();

    if (id == NPC_CHILD_A)
        return npc_model_name_table[CHILD_A_STAGES + game_state->stat_get(STAT_CHILD_STAGE)];
    if (id != NPC_CHILD_B)
        return npc_model_name_table[id];
    return npc_model_name_table[CHILD_B_STAGES + game_state->stat_get(STAT_CHILD_STAGE)];
}

int npc_cell_set_count_get(int id)
{
    GameState *game_state = GameState::instance();

    if (id == NPC_CHILD_A)
        return npc_cell_set_counts[CHILD_A_STAGES + game_state->stat_get(STAT_CHILD_STAGE)];
    if (id != NPC_CHILD_B)
        return npc_cell_set_counts[id];
    return npc_cell_set_counts[CHILD_B_STAGES + game_state->stat_get(STAT_CHILD_STAGE)];
}

const int *npc_cell_set_ids_get(int id)
{
    if (id == NPC_PLAYER_M_TOOL)
        return player_m_tool_cell_sets;
    if (id == NPC_PLAYER_W_TOOL)
        return player_w_tool_cell_sets;
    return 0;
}
