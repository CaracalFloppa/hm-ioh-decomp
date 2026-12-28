/* The character a model shows: the event models (npc_is_event_model) map through the file's table,
 * any other id is its own character. */
#include "game/npcs/inhabitant_of_model.hpp"

#include "common/npc_ids.hpp"

// --------------------
// DATA
// --------------------

/* The character of each special model, NPC_PLAYER_M.. (npc_is_event_model admits NPC_ID_COUNT too,
 * whose read lands on the next table). */
static const NpcId s_model_npc_ids[NPC_ID_COUNT - NPC_PLAYER_M] = {
    /* NPC_PLAYER_M */ NPC_MARK,
    /* NPC_PLAYER_M_RUN */ NPC_MARK,
    /* NPC_PLAYER_M_TOOL */ NPC_MARK,
    /* NPC_PLAYER_M_RAISE */ NPC_MARK,
    /* NPC_PLAYER_W */ NPC_CHELSEA,
    /* NPC_PLAYER_W_RUN */ NPC_CHELSEA,
    /* NPC_PLAYER_W_TOOL */ NPC_CHELSEA,
    /* NPC_PLAYER_W_RAISE */ NPC_CHELSEA,
    /* NPC_PLAYER_W_DANCE */ NPC_CHELSEA,
    /* NPC_FALSE_VAUGHN */ NPC_VAUGHN,
    /* NPC_FALSE_ELLIOT */ NPC_ELLIOT,
    /* NPC_FALSE_DENNY */ NPC_DENNY,
    /* NPC_FALSE_SHEA */ NPC_SHEA,
    /* NPC_FALSE_PIERRE */ NPC_PIERRE,
    /* NPC_FALSE_PIERRE2 */ NPC_PIERRE,
    /* NPC_FALSE_JULIA */ NPC_JULIA,
    /* NPC_FALSE_JULIA2 */ NPC_JULIA,
    /* NPC_FALSE_NATALIE */ NPC_NATALIE,
    /* NPC_FALSE_NATALIE2 */ NPC_NATALIE,
    /* NPC_FALSE_LANNA */ NPC_LANNA,
    /* NPC_FALSE_LANNA2 */ NPC_LANNA,
    /* NPC_FALSE_SABRINA */ NPC_SABRINA,
    /* NPC_FALSE_SABRINA2 */ NPC_SABRINA,
    /* NPC_FALSE_WITCH_PRINCESS */ NPC_WITCH_PRINCESS,
    /* NPC_MARK_STAND */ NPC_MARK,
    /* NPC_CHELSEA_STAND */ NPC_CHELSEA,
    /* NPC_VAUGHN_STAND */ NPC_VAUGHN,
    /* NPC_ELLIOT_STAND */ NPC_ELLIOT,
    /* NPC_DENNY_STAND */ NPC_DENNY,
    /* NPC_SHEA_STAND */ NPC_SHEA,
    /* NPC_PIERRE_STAND */ NPC_PIERRE,
    /* NPC_JULIA_STAND */ NPC_JULIA,
    /* NPC_NATALIE_STAND */ NPC_NATALIE,
    /* NPC_LANNA_STAND */ NPC_LANNA,
    /* NPC_SABRINA_STAND */ NPC_SABRINA,
    /* NPC_WITCH_PRINCESS_STAND */ NPC_WITCH_PRINCESS,
    /* NPC_CHILD_A_LV3_STAND */ NPC_CHILD_A,
    /* NPC_CHILD_B_LV3_STAND */ NPC_CHILD_B,
    /* NPC_KAREN_STAND */ NPC_KAREN,
    /* NPC_POPURI_STAND */ NPC_POPURI,
    /* NPC_DR_TRENT_STAND */ NPC_DR_TRENT,
    /* NPC_CLIFF_STAND */ NPC_CLIFF,
    /* NPC_CHEN_STAND */ NPC_CHEN,
    /* NPC_CHARLIE_STAND */ NPC_CHARLIE,
    /* NPC_FELICIA_STAND */ NPC_FELICIA,
    /* NPC_TARO_STAND */ NPC_TARO,
    /* NPC_GANNON_STAND */ NPC_GANNON,
    /* NPC_ELIZA_STAND */ NPC_ELIZA,
    /* NPC_NATHAN_STAND */ NPC_NATHAN,
    /* NPC_ALISA_STAND */ NPC_ALISA,
    /* NPC_MIRABELLE_STAND */ NPC_MIRABELLE,
    /* NPC_REGIS_STAND */ NPC_REGIS,
    /* NPC_WADA_STAND */ NPC_WADA,
    /* NPC_HARVEST_GODDESS_STAND */ NPC_HARVEST_GODDESS,
};

// --------------------
// FUNCTIONS
// --------------------

NpcId inhabitant_of_model(int index)
{
    if (npc_is_event_model(index))
        return s_model_npc_ids[index - NPC_PLAYER_M];
    return (NpcId)index;
}

/* Whether an NPC model index is one of the special models, NPC_PLAYER_M..NPC_ID_COUNT inclusive. */
bool npc_is_event_model(int index)
{
    if (index >= NPC_PLAYER_M) {
        if (index <= NPC_ID_COUNT)
            return true;
    }
    return false;
}
