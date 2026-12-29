/* npc_model.hpp: an inhabitant's cell files, model name and printed name. */
#ifndef IOH_NPC_MODEL_HPP
#define IOH_NPC_MODEL_HPP

/* `id` and `npc` are NpcIds. */
int npc_cell_set_count_get(int id);
const int *npc_cell_set_ids_get(int id);
const char *npc_model_name_get(int id);
char *npc_name_format(int npc);

#endif
