/* The inhabitant manager: the one global object (g_inhabitant_manager, built by a static
 * initializer) that holds the inhabitants' schedule slots, one per inhabitant id 0..101, and the
 * map each resident's schedule put it on when the map was last loaded; it spawns, finds and
 * despawns the live inhabitants on the field, routes a touch on one to its script event and applies
 * the daily and event relationship rules to the game-state records.
 *
 * A Singleton<InhabitantManager> (common/singleton.h): the base constructor sets the instance
 * pointer, and every caller reaches the manager through InhabitantManager::instance(). */
#ifndef IOH_INHABITANTMANAGER_HPP
#define IOH_INHABITANTMANAGER_HPP

#include "common/map_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/singleton.h"
#include "common/types.h"

#include "game/npcs/schedule.hpp"

/* the residents, NPC_MARK .. NPC_HARVEST_GODDESS */
#define RESIDENT_COUNT (NPC_HARVEST_GODDESS - NPC_MARK + 1)

struct AppearData;
struct ObjectNode;
struct Inhabitant;
class FieldScene;

struct InhabitantManager : Singleton<InhabitantManager> {
    InhabitantManager();
    virtual ~InhabitantManager();
    void reload_all_saved();
    void spawn_scheduled(MapId map);
    void live_list_release();
    void touch_update();
    Inhabitant *touch_select();
    void litter_penalty_apply(MapId map_id);
    /* `id` and `index` are NpcIds, an inhabitant's; `model` can be one of its models too. */
    ObjectNode *live_find(int id);
    void slot_install(int index, Schedule *src);
    void slot_release(int index);
    void slots_release_all();
    void presence_arrive(int id);
    void presence_leave(int id);
    void presence_return(int id);
    void relationship_daily_update();
    void presence_update_all();
    void reload_all_today();
    void reload_one_today(NpcId index);
    void spawn_model(int model, int x, int z, s8 facing);
    void despawn_if_live(int id);
    bool is_marriage_candidate(NpcId id);
    int scheduled_map_get(NpcId index);
    int resident_map_get(int id);
    bool is_used_id(int id);
    bool is_resident(int id);
    bool is_visitor(int id);
    bool has_schedule(int id);
    bool has_sleep_set(int id);
    int visitor_palette(int id);
    const int *cell_set_ids(int id);
    bool has_large_shadow(int id);
    FieldScene *field_scene();
    struct Player *player();
    bool is_step_current(int unused, Schedule *entry, int i);
    void despawn_by_id(int id);
    void appear_process(AppearData *appear, int id);

    Schedule slots[NPC_RECORD_COUNT];
    /* the map each resident's schedule put it on when the map was last loaded (spawn_scheduled), -1
     * none */
    int resident_maps[RESIDENT_COUNT];
};

IOH_CHECK_OFFSET(InhabitantManager, slots, 0x004);
IOH_CHECK_OFFSET(InhabitantManager, resident_maps, 0x664);
IOH_CHECK_SIZE(InhabitantManager, 0x6DC);

#endif
