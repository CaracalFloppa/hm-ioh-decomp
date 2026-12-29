/* The map: loads its models, objects, doors and locators for the season, plays their animations,
 * and answers what a point, a move, a ray or a touch meets on it. */
#include "system/filesystem/File.hpp" /* first: the order decides how the constants lie in memory */
#include "game/field/map3d.hpp"

#include <nitro/fx/fx_cp.h>
#include <stdlib.h>
#include <nitro/mi/memory.h>
#include <nnsys/g3d/model.h>
#include <nnsys/g3d/util.h>
#include <string.h>
#include <nnsys/gfd/VramManager/gfd_LinkedListTexVramMan.h>
#include <nitro/os/ARM9/cache.h>
#include <nnsys/g3d/binres/res_struct_accessor_anm.h>
#include <nnsys/g3d/binres/res_struct_accessor.h>

#include "common/event_ids.hpp"
#include "common/game_stat_ids.hpp"
#include "common/heap.h"
#include "common/map_ids.hpp"
#include "common/map_object_ids.hpp"
#include "common/object_manager.hpp"

#include "game/calendar/festival_calendar.hpp"
#include "game/calendar/game_clock.hpp"
#include "game/field/festival_decoration.hpp"
#include "game/field/Game.hpp"
#include "game/field/ground.hpp"
#include "game/field/map3d_object_rules.hpp"
#include "game/field/scene_camera.hpp"
#include "game/field/summit_sky.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/records_object.hpp"
#include "game/player/PlayerUser.hpp"

#include "system/filesystem/resource_bank.hpp"
#include "system/math/triangle_test.hpp"
#include "system/render/model.hpp"
#include "system/render/world_to_screen.hpp"

// --------------------
// DATA
// --------------------

/* The seasonal maps' file suffixes, summer to winter (spring has none): season_suffixes[season -
 * 1]. */
static const char *season_suffixes[SEASON_COUNT - 1] = {
    /* SEASON_SUMMER */ "_summer",
    /* SEASON_FALL */ "_autumn",
    /* SEASON_WINTER */ "_winter",
};

/* The maps' files, without season or extension. */
static const char *map_names[MAP_COUNT] = {
    /* MAP_MOUNTAINTOP_AREA */ "rom/maps/summit_area",
    /* MAP_MOUNTAIN_AREA */ "rom/maps/mountain_area",
    /* MAP_FOREST_AREA */ "rom/maps/forest_area",
    /* MAP_WEST_TOWN_AREA */ "rom/maps/town00_area",
    /* MAP_EAST_TOWN_AREA */ "rom/maps/town01_area",
    /* MAP_BEACH_AREA */ "rom/maps/seaside_area",
    /* MAP_JUNGLE_AREA */ "rom/maps/wild_area",
    /* MAP_MEADOW_AREA */ "rom/maps/Prairie_area",
    /* MAP_RANCH_AREA */ "rom/maps/Pasture_area",
    /* MAP_RICE_FIELD_AREA */ "rom/maps/rice_area",
    /* MAP_CHURCH_ROOM */ "rom/maps/church_room",
    /* MAP_WITCH_ROOM */ "rom/maps/witch_room",
    /* MAP_INN_SMALL_ROOM */ "rom/maps/inna01_room",
    /* MAP_INN_LARGE_ROOM */ "rom/maps/inna02_room",
    /* MAP_INNAGUA01_ROOM */ "rom/maps/innagua01_room",
    /* MAP_INNAGUB01_ROOM */ "rom/maps/innagub01_room",
    /* MAP_INNAGUC01_ROOM */ "rom/maps/innaguc01_room",
    /* MAP_INNAGUD01_ROOM */ "rom/maps/innagud01_room",
    /* MAP_CHEN_SHOP_ROOM */ "rom/maps/peddler_room",
    /* MAP_TARO_HOUSE_ROOM */ "rom/maps/broker01_room",
    /* MAP_CARPENTER_ROOM */ "rom/maps/carpenter01_room",
    /* MAP_ANIMAL_STORE_ROOM */ "rom/maps/animal01_room",
    /* MAP_RICH01_ROOM */ "rom/maps/rich01_room",
    /* MAP_RICH02_ROOM */ "rom/maps/rich02_room",
    /* MAP_RICHUP_ROOM */ "rom/maps/richup_room",
    /* MAP_GOURMET_ROOM */ "rom/maps/gourmet_room",
    /* MAP_IDOL_ROOM */ "rom/maps/idol_room",
    /* MAP_DINER_ROOM */ "rom/maps/restaurant_room",
    /* MAP_CAFE_ROOM */ "rom/maps/cafe_room",
    /* MAP_HOTEL_SMALL_ROOM */ "rom/maps/innb01_room",
    /* MAP_HOTEL_LARGE_ROOM */ "rom/maps/innb02_room",
    /* MAP_INNBGUA_ROOM */ "rom/maps/innbgua_room",
    /* MAP_INNBGUB_ROOM */ "rom/maps/innbgub_room",
    /* MAP_INNBGUC_ROOM */ "rom/maps/innbguc_room",
    /* MAP_INNBGUD_ROOM */ "rom/maps/innbgud_room",
    /* MAP_INNBGUE_ROOM */ "rom/maps/innbgue_room",
    /* MAP_FISHER_ROOM */ "rom/maps/fisher_room",
    /* MAP_TENT_ROOM */ "rom/maps/tent_room",
    /* MAP_MY01_ROOM */ "rom/maps/my01_room",
    /* MAP_MY02_ROOM */ "rom/maps/my02_room",
    /* MAP_MY03_ROOM */ "rom/maps/my03_room",
    /* MAP_MY04_ROOM */ "rom/maps/my04_room",
    /* MAP_STABLE_ROOM */ "rom/maps/pet_room",
    /* MAP_BARN_SMALL_ROOM */ "rom/maps/stable01_room",
    /* MAP_BARN_MEDIUM_ROOM */ "rom/maps/stable02_room",
    /* MAP_BARN_XL_ROOM */ "rom/maps/stable03_room",
    /* MAP_COOP_SMALL_ROOM */ "rom/maps/hen01_room",
    /* MAP_COOP_MEDIUM_ROOM */ "rom/maps/hen02_room",
    /* MAP_COOP_XL_ROOM */ "rom/maps/hen03_room",
    /* MAP_MAKER_SHED_SMALL_ROOM */ "rom/maps/maker01_room",
    /* MAP_MAKER_SHED_XL_ROOM */ "rom/maps/maker02_room",
    /* MAP_GREENHOUSE_SMALL_ROOM */ "rom/maps/green01_room",
    /* MAP_GREENHOUSE_XL_ROOM */ "rom/maps/green02_room",
    /* MAP_MINEA_ROOM */ "rom/maps/minea_room",
    /* MAP_MINEB_ROOM */ "rom/maps/mineb_room",
    /* MAP_MINEC_ROOM */ "rom/maps/minec_room",
    /* MAP_MINED_ROOM */ "rom/maps/mined_room",
    /* MAP_MINEE_ROOM */ "rom/maps/minee_room",
    /* MAP_OPENING */ "rom/maps/opening",
};
IOH_CHECK_COUNT(map_names, MAP_COUNT);

// --------------------
// CONSTANTS
// --------------------

/* A file name: the map's, with the season's suffix for an outdoor map, then the extension
 * `text`. */
#define BUILD_NAME(buf, text)                                                                      \
    do {                                                                                           \
        strncpy(buf, map_names[type], MAP3D_PATH_SIZE);                                            \
        if (type < MAP_ROOM_FIRST) {                                                               \
            if (date.season != SEASON_SPRING)                                                      \
                strncat(buf, season_suffixes[date.season - 1], 7);                                 \
        }                                                                                          \
        strncat(buf, text, sizeof(text) - 1);                                                      \
    } while (0)

/* The constructor's file names. */
enum Map3dFileName {
    MAP3D_FILE_COL,
    MAP3D_FILE_CHA,
    MAP3D_FILE_MTA,
    MAP3D_FILE_TXA,
    MAP3D_FILE_WNA,
    MAP3D_FILE_DRA,
    MAP3D_FILE_DR,
    MAP3D_FILE_IDX,
    MAP3D_FILE_BIN,
    MAP3D_FILE_LTR,
    MAP3D_FILE_NSBMA,
    MAP3D_FILE_NSBCA,
    MAP3D_FILE_NSBTA,
    MAP3D_FILE_NSBMD,
    MAP3D_FILE_LOT,
    MAP3D_FILE_ATR,
    MAP3D_FILE_COUNT,
};

#define MAP3D_PATH_SIZE 64 /* a map file's path */
#define MAP3D_COLUMNS 64   /* the most object columns an index file can have */

/* The windows' and lamps' materials: which of the scene's lights shine on them (a bit each), and
 * the glow. */
#define WINDOW_LIGHT_DAY 1
#define WINDOW_LIGHT_NIGHT 2
#define WINDOW_GLOW_OPAQUE 31
#define WINDOW_GLOW_HIDDEN 0

#define DOOR_DRAW_RANGE FX32_CONST(60) /* outdoors, how far from the player a door is still drawn */
/* The hair's breadth that keeps a point pushed out of a wall, or off an object's edge, from
 * touching it. */
#define PUSH_OUT_GAP FX32_CONST(0.005)
#define EDGE_GAP 4
#define WALL_SLIDE_PROBES 10
#define LOCATOR_REACH                                                                              \
    FX32_CONST(0.05) /* target_event_id_at_point: the point is the locator's own */
#define TALL_TARGET_LIFT                                                                           \
    22 /* pixels: a sign, shelf or phone is touched above its place on the ground */

// --------------------
// FUNCTIONS
// --------------------

/* Load the map. Before 6:00 it is still yesterday's season. `festival_decoration` (-1 none) only
 * matters while the files load. */
Map3d::Map3d(MapId map_type, FieldScene *field_scene, int festival_decoration)
{
    GameDate date;
    GameDate now;
    char bufs[MAP3D_FILE_COUNT][MAP3D_PATH_SIZE];
    int i;
    int day_start_seconds;
    int now_seconds;
    bool before_day_start;
    Clock *clock;

    scene = field_scene;
    summit_sky = 0;
    reset_3d = 0;
    locators_loaded = 0;
    type = map_type;
    next_type = MAP_NONE;
    prev_type = MAP_NONE;
    model_count = 0;
    decoration = festival_decoration;

    for (i = 0; i < MAP3D_MODELS; i++)
        models[i] = 0;
    for (i = 0; i < MAP3D_OBJECTS; i++) {
        objects[i] = 0;
        object_lights[i] = 0;
    }
    for (i = 0; i < MAP3D_DOORS; i++)
        doors[i] = 0;

    static const Clock day_start = {{6, 0}};

    clock = game_clock_get();
    day_start_seconds = game_clock_hhmm_to_seconds(day_start.v);
    now_seconds = game_clock_hhmm_to_seconds(clock->v);
    before_day_start = day_start_seconds > now_seconds;
    game_date_get(&now);
    date = now;
    date.day = before_day_start == true ? date.day - 1 : date.day;
    if (before_day_start && date.day == -1) {
        date.day = SEASON_DAY_COUNT - 1;
        if (date.season != SEASON_SPRING)
            date.season--;
        else
            date.season = SEASON_WINTER;
    }

    BUILD_NAME(bufs[MAP3D_FILE_ATR], ".atr");
    BUILD_NAME(bufs[MAP3D_FILE_LOT], ".lot");
    BUILD_NAME(bufs[MAP3D_FILE_NSBMD], ".NSBMD");
    BUILD_NAME(bufs[MAP3D_FILE_NSBTA], ".NSBTA");
    BUILD_NAME(bufs[MAP3D_FILE_NSBCA], ".NSBCA");
    BUILD_NAME(bufs[MAP3D_FILE_NSBMA], ".NSBMA");
    BUILD_NAME(bufs[MAP3D_FILE_LTR], ".ltr");
    BUILD_NAME(bufs[MAP3D_FILE_BIN], ".bin");
    BUILD_NAME(bufs[MAP3D_FILE_IDX], ".idx");
    BUILD_NAME(bufs[MAP3D_FILE_DR], ".dr");
    BUILD_NAME(bufs[MAP3D_FILE_DRA], ".dra");
    BUILD_NAME(bufs[MAP3D_FILE_WNA], ".wna");
    BUILD_NAME(bufs[MAP3D_FILE_TXA], ".txa");
    BUILD_NAME(bufs[MAP3D_FILE_MTA], ".mta");
    BUILD_NAME(bufs[MAP3D_FILE_CHA], ".cha");

    atr_load(bufs[MAP3D_FILE_ATR]);
    locators_loaded = lot_load(bufs[MAP3D_FILE_LOT]);
    models_load(bufs[MAP3D_FILE_NSBMD], bufs[MAP3D_FILE_NSBTA], bufs[MAP3D_FILE_NSBCA],
                bufs[MAP3D_FILE_NSBMA]);
    if (locators_loaded) {
        objects_load(bufs[MAP3D_FILE_IDX], bufs[MAP3D_FILE_BIN], bufs[MAP3D_FILE_LTR],
                     bufs[MAP3D_FILE_WNA], bufs[MAP3D_FILE_TXA], bufs[MAP3D_FILE_MTA],
                     bufs[MAP3D_FILE_CHA]);
        doors_load(bufs[MAP3D_FILE_IDX], bufs[MAP3D_FILE_DR], bufs[MAP3D_FILE_DRA]);
    }

    change_map = 0;
    unk_789D = 0;
    has_col_model = false;
    /* A <map>_col model was once loaded here; the switch is always off. */
    if (has_col_model) {
        strncpy(bufs[MAP3D_FILE_COL], map_names[type], MAP3D_PATH_SIZE);
        strncat(bufs[MAP3D_FILE_COL], "_col.nsbmd", sizeof("_col.nsbmd") - 1);
        col_model = 0;
        col_model = model_load_file(bufs[MAP3D_FILE_COL]);
        if (col_model == 0)
            has_col_model = false;
    }

    if (map_type == MAP_MOUNTAINTOP_AREA)
        summit_sky = new (g_object_manager.pool[POOL_SUMMIT_SKY_MAP]) SummitSky(scene);

    unk_78A0 = 0;
    door_state = MAP_DOOR_IDLE;
    door = 0;
    decoration = -1; /* it was for lot_load */
    scene->map3d = this;
}

template <class T> inline void delete_object(T *object)
{
    delete object;
}

/* A map change builds the next map in its place. */
Map3d::~Map3d()
{
    unsigned int i;
    int j;
    int k;

    if (summit_sky != 0) {
        delete_object(summit_sky);
        summit_sky = 0;
    }
    if (has_col_model) {
        col_model->free();
        delete col_model;
    }
    delete[] collision_triangles;
    delete[] locators;
    if (g3_resource != 0) {
        NNS_G3dResDefaultRelease(g3_resource);
        delete[] g3_resource;
    }
    if (anm_files[MAP3D_NSBTA] != 0)
        delete[] anm_files[MAP3D_NSBTA];
    if (anm_files[MAP3D_NSBCA] != 0)
        delete[] anm_files[MAP3D_NSBCA];
    if (anm_files[MAP3D_NSBMA] != 0)
        delete[] anm_files[MAP3D_NSBMA];
    for (i = 0; i < MAP3D_MODELS; i++) {
        if (models[i] == 0)
            break;
        models[i]->free();
        delete models[i];
    }
    if (locators_loaded != 0) {
        for (j = 0; j < MAP3D_OBJECTS; j++) {
            if (objects[j] == 0)
                break;
            for (k = 0; k < MODEL_ANM_SLOTS; k++) {
                if (objects[j]->anm_slots[k] != 0)
                    delete objects[j]->anm_slots[k]->file;
            }
            objects[j]->free();
            if (!objects[j]->shares_buffer)
                delete objects[j]->buffer;
            delete objects[j];
        }
        for (j = 0; j < MAP3D_DOORS; j++) {
            if (doors[j] != 0) {
                if (doors[j]->anm_slots[MAP3D_DOOR_SLOT] != 0)
                    delete doors[j]->anm_slots[MAP3D_DOOR_SLOT]->file;
                doors[j]->free();
                delete doors[j]->buffer;
                delete doors[j];
            }
        }
    }
    if (locators_loaded != 0) {
        delete banks[MAP3D_BANK_BIN];
        delete banks[MAP3D_BANK_LTR];
        delete banks[MAP3D_BANK_DR];
        delete banks[MAP3D_BANK_DRA];
        delete banks[MAP3D_BANK_WNA];
        delete banks[MAP3D_BANK_TXA];
        delete banks[MAP3D_BANK_MTA];
        delete banks[MAP3D_BANK_CHA];
    }
    if (change_map) {
        if (reset_3d != 0) {
            NNS_GfdResetLnkTexVramState();
            NNS_GfdDumpLnkTexVramManager();
        }
        new (g_object_manager.pool[POOL_MAP3D]) Map3d(next_type, scene, (signed char)decoration);
    }
}

/* Step the animations of the models, the objects and the door that is playing. On an outdoor map an
 * object that stands still has its windows and lamps lit from the evening on (object_lights). */
bool Map3d::update()
{
    u32 i;
    u32 j;
    u32 k;
    int window_index;
    int light_index;
    ModelInstance *object;
    G3AnmSlot *anim;
    NNSG3dAnmObj *anm;
    DayPhase phase;
    int limit;
    NNSG3dResMdl *model;
    NNSG3dResMat *window_mats;
    NNSG3dResMat *light_mats;
    int window_mat;
    int light_mat;
    NNSG3dResName window_name;
    NNSG3dResName light_name;

    if (change_map)
        return false;

    for (i = 0; i < MAP3D_MODELS; i++) {
        if (models[i] == 0)
            break;
        for (j = 0; j < models[i]->anm_count; j++) {
            if (models[i]->anm_slots[j] != 0) {
                models[i]->anm_slots[j]->anm->frame += FX32_ONE;
                anm = models[i]->anm_slots[j]->anm;
                if (anm->frame >= NNS_G3dAnmObjGetNumFrame(anm))
                    anm->frame = 0;
            }
        }
    }

    for (k = 0; k < MAP3D_OBJECTS; k++) {
        object = objects[k];
        if (object == 0)
            break;
        anim = object->anm_slots[MAP3D_SLOT_WNA];
        if (anim != 0) {
            if (anim->state != ANM_SLOT_STOPPED) {
                anim->anm->frame += FX32_ONE;
                anim = objects[k]->anm_slots[MAP3D_SLOT_WNA];
                anm = anim->anm;
                limit = NNS_G3dAnmObjGetNumFrame(anm);
                if (anm->frame >= limit) {
                    if (anim->state == ANM_SLOT_LOOP)
                        anm->frame = 0;
                    else
                        anm->frame = limit - FX32_ONE;
                }
            } else if (type <= MAP_AREA_LAST) {
                phase = game_clock_day_phase();
                const char *window[] = {"window1", "window2"};
                const char *light[] = {"light1", "light2"};
                for (window_index = 0, light_index = 0; window_index < ARRAY_COUNT(window);
                     window_index++, light_index++) {
                    model = objects[k]->model_info;
                    window_mats = (NNSG3dResMat *)((u8 *)model + model->ofsMat);
                    MIi_CpuClearFast(0, &window_name, MAP3D_NAME_SIZE);
                    strncpy(window_name.name, window[window_index], MAP3D_NAME_SIZE);
                    model = objects[k]->model_info;
                    light_mats = (NNSG3dResMat *)((u8 *)model + model->ofsMat);
                    MIi_CpuClearFast(0, &light_name, MAP3D_NAME_SIZE);
                    strncpy(light_name.name, light[light_index], MAP3D_NAME_SIZE);
                    if (window_mats != 0 && light_mats != 0) {
                        window_mat = NNS_G3dGetResDictIdxByName(&window_mats->dict, &window_name);
                        light_mat = NNS_G3dGetResDictIdxByName(&light_mats->dict, &light_name);
                        if (window_mat != -1) {
                            if (phase >= DAY_PHASE_EVENING && object_lights[k] != 0) {
                                objects[k]->anm_slots[MAP3D_SLOT_WNA]->anm->frame = FX32_ONE;
                                NNS_G3dMdlGetMdlLightEnableFlag(objects[k]->model_info, window_mat);
                                NNS_G3dMdlSetMdlLightEnableFlag(objects[k]->model_info, window_mat,
                                                                WINDOW_LIGHT_NIGHT);
                            } else {
                                objects[k]->anm_slots[MAP3D_SLOT_WNA]->anm->frame = 0;
                                NNS_G3dMdlSetMdlLightEnableFlag(objects[k]->model_info, window_mat,
                                                                WINDOW_LIGHT_DAY);
                            }
                        }
                        if (light_mat != -1) {
                            if (phase >= DAY_PHASE_EVENING && object_lights[k] != 0) {
                                NNS_G3dMdlGetMdlLightEnableFlag(objects[k]->model_info, light_mat);
                                NNS_G3dMdlSetMdlLightEnableFlag(objects[k]->model_info, light_mat,
                                                                WINDOW_LIGHT_NIGHT);
                                NNS_G3dMdlSetMdlAlpha(objects[k]->model_info, light_mat,
                                                      WINDOW_GLOW_OPAQUE);
                            } else {
                                NNS_G3dMdlSetMdlLightEnableFlag(objects[k]->model_info, light_mat,
                                                                WINDOW_LIGHT_DAY);
                                NNS_G3dMdlSetMdlAlpha(objects[k]->model_info, light_mat,
                                                      WINDOW_GLOW_HIDDEN);
                            }
                        }
                    }
                }
            }
        }
        // the object's other three animations
        if (objects[k]->anm_slots[MAP3D_SLOT_TXA] != 0 &&
            objects[k]->anm_slots[MAP3D_SLOT_TXA]->state != ANM_SLOT_STOPPED) {
            anm = objects[k]->anm_slots[MAP3D_SLOT_TXA]->anm;
            anm->frame += FX32_ONE;
            anm = objects[k]->anm_slots[MAP3D_SLOT_TXA]->anm;
            limit = NNS_G3dAnmObjGetNumFrame(anm);
            if (anm->frame >= limit) {
                if (objects[k]->anm_slots[MAP3D_SLOT_TXA]->state == ANM_SLOT_LOOP)
                    anm->frame = 0;
                else
                    anm->frame = limit - FX32_ONE;
            }
        }
        if (objects[k]->anm_slots[MAP3D_SLOT_MTA] != 0 &&
            objects[k]->anm_slots[MAP3D_SLOT_MTA]->state != ANM_SLOT_STOPPED) {
            anm = objects[k]->anm_slots[MAP3D_SLOT_MTA]->anm;
            anm->frame += FX32_ONE;
            anm = objects[k]->anm_slots[MAP3D_SLOT_MTA]->anm;
            limit = NNS_G3dAnmObjGetNumFrame(anm);
            if (anm->frame >= limit) {
                if (objects[k]->anm_slots[MAP3D_SLOT_MTA]->state == ANM_SLOT_LOOP)
                    anm->frame = 0;
                else
                    anm->frame = limit - FX32_ONE;
            }
        }
        if (objects[k]->anm_slots[MAP3D_SLOT_CHA] != 0 &&
            objects[k]->anm_slots[MAP3D_SLOT_CHA]->state != ANM_SLOT_STOPPED) {
            anm = objects[k]->anm_slots[MAP3D_SLOT_CHA]->anm;
            anm->frame += FX32_ONE;
            anm = objects[k]->anm_slots[MAP3D_SLOT_CHA]->anm;
            limit = NNS_G3dAnmObjGetNumFrame(anm);
            if (anm->frame >= limit) {
                if (objects[k]->anm_slots[MAP3D_SLOT_CHA]->state == ANM_SLOT_LOOP)
                    anm->frame = 0;
                else
                    anm->frame = limit - FX32_ONE;
            }
        }
    }

    if (door_state != MAP_DOOR_IDLE) {
        if (doors[door] != 0 && doors[door]->anm_slots[MAP3D_DOOR_SLOT] != 0) {
            anm = doors[door]->anm_slots[MAP3D_DOOR_SLOT]->anm;
            if (door_state == MAP_DOOR_OPENING) {
                anm->frame += FX32_ONE;
                anm = doors[door]->anm_slots[MAP3D_DOOR_SLOT]->anm;
                if (anm->frame >= NNS_G3dAnmObjGetNumFrame(anm))
                    door_state = MAP_DOOR_IDLE;
            } else if (anm->frame != 0) {
                anm->frame -= FX32_ONE;
                anm = doors[door]->anm_slots[MAP3D_DOOR_SLOT]->anm;
                if (anm->frame <= 0) {
                    anm->frame = 0;
                    door_state = MAP_DOOR_IDLE;
                }
            }
        }
    }
    return true;
}

/* Queue the models, the objects in view (script nodes are never drawn) and the doors: every door
 * indoors, outdoors those near the player, or near the camera's target when there is no player. */
void Map3d::render()
{
    VecFx32 center = {0, 0, 0};
    u32 i;

    if (scene->player == 0) {
        if (scene->camera == 0)
            return;
        center = scene->camera->look_at;
    } else {
        center = *scene->player->pos();
    }
    for (i = 0; i < MAP3D_MODELS; i++) {
        if (models[i] == 0)
            break;
        ModelList::instance()->push(models[i]);
    }
    for (i = 0; i < MAP3D_OBJECTS; i++) {
        if (objects[i] == 0)
            break;
        if (script_node[i] == 0)
            ModelList::instance()->push_if_visible(objects[i]);
    }
    for (i = 0; i < MAP3D_DOORS; i++) {
        ModelInstance *extra = doors[i];

        if (extra == 0)
            continue;
        if (type <= MAP_AREA_LAST) {
            int dx = center.x - extra->position.x;
            int dz = center.z - extra->position.z;

            if (dx < 0)
                dx = -dx;
            if (dx > DOOR_DRAW_RANGE)
                continue;
            if (dz < 0)
                dz = -dz;
            if (dz > DOOR_DRAW_RANGE)
                continue;
        }
        ModelList::instance()->push(extra);
    }
}

/* Move from `from` by `scale` along `dir`: pushed out of the walls, then slid along the objects'
 * edges. `out` is where the move ends. True when a wall or more than one edge was in the way. */
bool Map3d::move_resolve(VecFx32 *from, VecFx32 *dir, int scale, VecFx32 *out)
{
    bool first;
    bool second;

    first = collision_push_out(from, dir, scale, out);
    VecFx32 pushed = *out;
    second = object_edge_slide(from, &pushed, out);
    return !(!first && !second);
}

/* Whether the ray hits a wall, or its end lies over an object's triangle. */
bool Map3d::ray_hit(VecFx32 *origin, VecFx32 *direction, int length, VecFx32 *out, VecFx32 *unused)
{
    VecFx32 query;

    static const VecFx32 down = {0, -FX32_ONE, 0};

    VEC_MultAdd(length, direction, origin, &query);
    if (ray_collision_hit(origin, direction, length, out, unused) ||
        ray_target_hit(&query, &down, FX32_CONST(1024), out))
        return true;
    return false;
}

/* The event of the script node under `source` (script_event_on_ray), looked for from a little
 * above it. */
int Map3d::script_event_under(VecFx32 *source)
{
    static const VecFx32 down = {0, -FX32_ONE, 0};
    VecFx32 point;

    point.x = source->x;
    point.y = source->y + FX32_CONST(10);
    point.z = source->z;
    return script_event_on_ray(&point, &down, FX32_CONST(1024));
}

/* Whether the watering can fills at `point`: over a target triangle named "water", on the ranch
 * and in the greenhouses. */
bool Map3d::is_water_at(VecFx32 *point)
{
    static const VecFx32 down = {0, -FX32_ONE, 0};
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    s32 distance;
    u32 i;

    if (type != MAP_RANCH_AREA && type != MAP_GREENHOUSE_SMALL_ROOM &&
        type != MAP_GREENHOUSE_XL_ROOM)
        return false;
    if (locators_loaded == 0)
        return false;
    ray_origin = *point;
    ray_dir.x = down.x;
    ray_dir.y = down.y;
    ray_dir.z = down.z;
    for (i = 0; i < (u32)target_count; i++) {
        if (strcmp(target_names[i].name, "water") != 0)
            continue;
        if (triangle_ray_hit(&target_triangles[i], point, ray_origin, ray_dir, &distance, 0))
            return true;
    }
    return false;
}

/* Whether a line can be cast at `point`: over a target named "fis..", but not the fish tanks
 * ("fishtank") or a "fis_..". Water that is covered doesn't count: a stretch of the river by a
 * finished bridge ("fisd", "fisf"), the sea at the beach by the ship in port ("fisl"). */
bool Map3d::is_fishing_water_at(VecFx32 *point)
{
    static const VecFx32 down = {0, -FX32_ONE, 0};
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    s32 distance;
    u32 i;

    if (locators_loaded == 0)
        return false;
    ray_origin = *point;
    ray_dir.x = down.x;
    ray_dir.y = down.y;
    ray_dir.z = down.z;
    for (i = 0; i < (u32)target_count; i++) {
        if (strstr(target_names[i].name, "fishtank") != 0)
            continue;
        if (strstr(target_names[i].name, "fis_") != 0)
            continue;
        if (strstr(target_names[i].name, "fis") == 0)
            continue;
        if (strstr(target_names[i].name, "fisd") != 0 &&
            GameState::instance()->stat_get(STAT_BRIDGE_B_STAGE) == BUILD_DONE)
            continue;
        if (strstr(target_names[i].name, "fisf") != 0 &&
            GameState::instance()->stat_get(STAT_BRIDGE_A_STAGE) == BUILD_DONE)
            continue;
        if (strstr(target_names[i].name, "fisl") != 0 && type == MAP_BEACH_AREA &&
            map_object_variant_get(type, BEACH_OBJ_SHIP) != -1)
            continue;
        if (triangle_ray_hit(&target_triangles[i], point, ray_origin, ray_dir, &distance, 0))
            return true;
    }
    return false;
}

/* Which of the bed's two zones `point` is in: 1 beside it, 0 at its end, -1 neither. Also 0 on a
 * map without locators. */
int Map3d::bed_zone_at(VecFx32 *point)
{
    static const VecFx32 down = {0, -FX32_ONE, 0};
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    s32 distance;
    u32 i;

    if (locators_loaded == 0)
        return 0;
    ray_origin = *point;
    ray_dir.x = down.x;
    ray_dir.y = down.y;
    ray_dir.z = down.z;
    for (i = 0; i < (u32)script_count; i++) {
        if (strcmp(script_names[i].name, "be00") != 0 && strcmp(script_names[i].name, "be01") != 0)
            continue;
        if (triangle_ray_hit(&script_triangles[i], point, ray_origin, ray_dir, &distance, 0)) {
            return strcmp(script_names[i].name, "be01") == 0;
        }
    }
    return -1;
}

void Map3d::reset_3d_set(u8 value)
{
    reset_3d = value;
}

/* Change to another map. Leaving the mine ends the trip: its value counts for the assets book,
 * and the next trip starts from 0. */
void Map3d::change_to(MapId map_type)
{
    prev_type = type;
    next_type = map_type;
    if (map_type == MAP_MINEA_ROOM && prev_type == MAP_MOUNTAIN_AREA) {
        RecordsObject::instance()->mine_trip_value_set(0);
    }
    if (prev_type >= MAP_MINEA_ROOM && prev_type <= MAP_MINEE_ROOM) {
        if (next_type < MAP_MINEA_ROOM || next_type > MAP_MINEE_ROOM) {
            RecordsObject::instance()->mine_trip_value_keep_best();
            RecordsObject::instance()->mine_trip_value_set(0);
        }
    }
    change_map = true;
}

void Map3d::decoration_set(int event)
{
    decoration = GameState::instance()->festival_decoration_get(event);
}

/* Load the walls (.atr). */
bool Map3d::atr_load(char *name)
{
    File file;
    u32 i;

    file.open(name);
    if (file.is_closed())
        return false;
    file.read(sizeof(TriangleFileHeader), &collision_header);
    collision_triangles = new ("map3d.cpp(1073)") MapTriangle[collision_triangle_count];
    for (i = 0; i < collision_triangle_count; i++)
        file.read(sizeof(MapTriangle), &collision_triangles[i]);
    return true;
}

/* Load the locators (.lot). With a festival decoration, its own lose their prefix ("hen_" ..),
 * so that they answer to the plain names and the festival's models stand there. */
bool Map3d::lot_load(char *name)
{
    File file;
    unsigned int i;

    file.open(name);
    if (file.is_closed())
        return false;
    file.read(sizeof(TriangleFileHeader), locator_header);
    file.seek(locator_offset, FS_SEEK_SET);
    locators = new ("map3d.cpp(1097)") Map3dLocator[locator_count];
    for (i = 0; i < locator_count; i++) {
        file.read(sizeof(Map3dLocator), &locators[i]);
        if (decoration != -1) {
            const char *decoration_prefixes[FESTIVAL_DECORATION_COUNT] = {
                /* FESTIVAL_DECORATION_HEN */ "hen_",
                /* FESTIVAL_DECORATION_RAM */ "ram_",
                /* FESTIVAL_DECORATION_HOR */ "hor_",
                /* FESTIVAL_DECORATION_COW */ "cow_",
                /* FESTIVAL_DECORATION_DOG */ "dog_",
                /* FESTIVAL_DECORATION_MOC */ "moc_",
                /* FESTIVAL_DECORATION_GOD */ "god_",
                /* FESTIVAL_DECORATION_FIR */ "fir_",
                /* FESTIVAL_DECORATION_SNO */ "sno_",
                /* FESTIVAL_DECORATION_COK */ "cok_",
                /* FESTIVAL_DECORATION_ORE */ "ore_",
                /* FESTIVAL_DECORATION_HAR */ "har_",
                /* FESTIVAL_DECORATION_RIC */ "ric_",
                /* FESTIVAL_DECORATION_FIS */ "fis_",
                /* FESTIVAL_DECORATION_SOB */ "sob_",
                /* FESTIVAL_DECORATION_SPR */ "spr_",
                /* FESTIVAL_DECORATION_SUM */ "sum_",
                /* FESTIVAL_DECORATION_AUT */ "aut_",
                /* FESTIVAL_DECORATION_WIN */ "win_",
            };
            if (strstr(locators[i].name, decoration_prefixes[decoration]) != 0) {
                signed char suffix[MAP3D_NAME_SIZE];
                int j;
                /* reads past the name into the position, but the name's end is copied before
                 * that */
                for (j = 0; j < MAP3D_NAME_SIZE; j++)
                    suffix[j] = locators[i].name[j + FESTIVAL_DECORATION_PREFIX_LENGTH];
                strcpy(locators[i].name, (char *)suffix);
            }
        }
    }
    return true;
}

/* The name of entry `idx` of a G3D dictionary. */
static inline const NNSG3dResName *g3_res_name_by_idx(const NNSG3dResDict *dict, unsigned int idx)
{
    NNSG3dResDictEntryHeader *hdr = (NNSG3dResDictEntryHeader *)((u8 *)dict + dict->ofsEntry);
    return (NNSG3dResName *)((u8 *)hdr + hdr->ofsName + sizeof(NNSG3dResName) * idx);
}

/* Load the ground's models and give each the animations of its name. */
bool Map3d::models_load(char *models, char *texture_anm, char *joint_anm, char *material_anm)
{
    NNSG3dResMdlSet *set;
    unsigned char i;
    ModelInstance *model;

    g3_resource = 0;
    anm_files[MAP3D_NSBTA] = 0;
    anm_files[MAP3D_NSBCA] = 0;
    anm_files[MAP3D_NSBMA] = 0;
    g3_resource = (NNSG3dResFileHeader *)model_load_anm_file(models);
    anm_files[MAP3D_NSBTA] = model_load_anm_file(texture_anm);
    anm_files[MAP3D_NSBCA] = model_load_anm_file(joint_anm);
    anm_files[MAP3D_NSBMA] = model_load_anm_file(material_anm);
    set = NNS_G3dGetMdlSet(g3_resource);
    model_count = set->dict.numEntry;
    for (i = 0; i < set->dict.numEntry; i++) {
        model = model_create_from_buffer(g3_resource, i);
        if (anm_files[MAP3D_NSBTA] != 0) {
            NNSG3dResAnmCommon *anm = static_cast<NNSG3dResAnmCommon *>(
                NNS_G3dGetAnmByName(anm_files[MAP3D_NSBTA], g3_res_name_by_idx(&set->dict, i)));
            if (anm != 0) {
                model->add_anm(anm, MODEL_ANM_TXA);
            }
        }
        if (anm_files[MAP3D_NSBCA] != 0) {
            NNSG3dResAnmCommon *anm = static_cast<NNSG3dResAnmCommon *>(
                NNS_G3dGetAnmByName(anm_files[MAP3D_NSBCA], g3_res_name_by_idx(&set->dict, i)));
            if (anm != 0) {
                model->add_anm(anm, MODEL_ANM_CHA);
            }
        }
        if (anm_files[MAP3D_NSBMA] != 0) {
            NNSG3dResAnmCommon *anm = static_cast<NNSG3dResAnmCommon *>(
                NNS_G3dGetAnmByName(anm_files[MAP3D_NSBMA], g3_res_name_by_idx(&set->dict, i)));
            if (anm != 0) {
                model->add_anm(anm, MODEL_ANM_MTA);
            }
        }
        this->models[i] = model;
    }
    return true;
}

/* The name of the model's first node says what the model is: "feedbox_01", "be00_..". */
inline char *ModelInstance::first_node_name()
{
    return (char *)g3_res_name_by_idx(&model_info->nodeInfo.dict, 0)->name;
}

static inline fx32 translated_coordinate(fx32 coordinate, fx32 offset)
{
    return coordinate + offset;
}

/* Move a triangle into the map's coordinate system. */
#define TRANSLATE_CORNER(corner, offset)                                                           \
    do {                                                                                           \
        (corner).x = translated_coordinate((corner).x, (offset).x);                                \
        (corner).y = translated_coordinate((corner).y, (offset).y);                                \
        (corner).z = translated_coordinate((corner).z, (offset).z);                                \
    } while (0)

#define TRANSLATE_TRIANGLE(triangle, offset)                                                       \
    do {                                                                                           \
        TRANSLATE_CORNER((triangle)->corners[0], *(offset));                                       \
        TRANSLATE_CORNER((triangle)->corners[1], *(offset));                                       \
        TRANSLATE_CORNER((triangle)->corners[2], *(offset));                                       \
    } while (0)

/* Build the map's objects. The index file has a column for each, with how many variants of it (a
 * barn's three sizes) the banks hold; map_object_variant_get says which one stands there now. Its
 * model goes to the locator its first node names, and its triangles go with it.
 *
 * A model whose name several locators share ("feedbox_01" ..) is copied to each: on the barns and
 * coops as many as were bought, on the ranch only the signs in use. A variant without a model is
 * only triangles, at the locator its triangle file names. The triangles of a script node
 * ("SCRIPT..", the bed's zones) are kept apart: they start events. */
bool Map3d::objects_load(char *index, char *models, char *triangles, char *wna, char *txa,
                         char *mta, char *cha)
{
    u8 entries;
    u8 counts[MAP3D_COLUMNS];
    s8 variants[MAP3D_COLUMNS];
    char name[MAP3D_NAME_SIZE];
    char base[MAP3D_NAME_SIZE];
    char instance[MAP3D_NAME_SIZE];
    TriangleFileHeader *header_read;
    u32 i;
    bool scripted;
    u32 node_index;
    bool has_no_model;
    MapTriangle *target;
    s32 *count_read;
    char *node;
    u8 segment;
    u32 matches;
    u32 k;
    u32 size;
    ModelInstance *model;
    u32 copies;
    u8 *data;

    MI_CpuFill8(counts, 0, sizeof(counts));
    File file;
    TriangleFileHeader header;
    file.open(index);
    file.read(1, &entries);
    for (int j = 0; j < entries; j++)
        file.read(1, &counts[j]);
    MI_CpuFill8(variants, 0, sizeof(variants));

    banks[MAP3D_BANK_BIN] = new ("map3d.cpp(1257)") ResourceBank(models);
    banks[MAP3D_BANK_LTR] = new ("map3d.cpp(1258)") ResourceBank(triangles);
    banks[MAP3D_BANK_WNA] = new ("map3d.cpp(1259)") ResourceBank(wna);
    banks[MAP3D_BANK_TXA] = new ("map3d.cpp(1260)") ResourceBank(txa);
    banks[MAP3D_BANK_MTA] = new ("map3d.cpp(1261)") ResourceBank(mta);
    banks[MAP3D_BANK_CHA] = new ("map3d.cpp(1262)") ResourceBank(cha);

    segment = 0;
    target_count = 0;
    script_count = 0;
    for (i = 0, node_index = 0; i < entries; i++) {
        has_no_model = false;
        scripted = false;
        if (counts[i] == 0)
            continue;

        // the variant, which a few events choose themselves
        if (is_type(MAP_BEACH_AREA) && scene->event_id == EVENT_WALK_THIS_WAY) {
            variants[i] = 0;
        } else if (is_type(MAP_TENT_ROOM) && scene->event_id == EVENT_FRIEND_OF_WADA) {
            if (i <= TENT_OBJ_DOGUB)
                variants[i] = -1;
        } else if (is_type(MAP_MEADOW_AREA) && scene->event_id == EVENT_SNOW_FESTIVAL_SETUP) {
            if (i == MEADOW_OBJ_SNOW)
                variants[i] = -1;
        } else if (is_type(MAP_MEADOW_AREA) && scene->field_mode == FIELD_MODE_SNOW_FESTIVAL) {
            if (i == MEADOW_OBJ_SNOW)
                variants[i] = -1;
        } else {
            variants[i] = map_object_variant_get(type, i);
        }
        if (variants[i] == -1) {
            segment += counts[i];
            continue;
        }

        // its model
        size = banks[MAP3D_BANK_BIN]->size(segment + variants[i]);
        if (size == 0) {
            has_no_model = true;
        } else {
            data = new ("map3d.cpp(1330)") u8[size];
            banks[MAP3D_BANK_BIN]->read(segment + variants[i], size, data);
            model = model_create_from_buffer_setup((NNSG3dResFileHeader *)data, 0);
            model->shares_buffer = false;
            node = model->first_node_name();
            script_node[node_index] = is_script_node_name(node);
            if (script_node[node_index]) {
                scripted = true;
                strncpy(name, node, MAP3D_NAME_SIZE);
            }
            MI_CpuFill8(base, 0, sizeof(base));
            if (!scripted) {
                name_base_copy(base, node);
                matches = locator_count_by_base(base);
            } else {
                strncpy(base, name, MAP3D_NAME_SIZE);
                matches = 1;
            }
            if (matches == 0) {
                model->free();
                delete model;
                delete[] data;
                segment += counts[i];
                continue;
            }

            if (matches != 1 && !scripted) {
                if (type == MAP_BARN_SMALL_ROOM || type == MAP_BARN_MEDIUM_ROOM ||
                    type == MAP_BARN_XL_ROOM) {
                    if (strcmp("feedbox_01", node) == 0)
                        matches = GameState::instance()->stat_get(STAT_BARN_FEEDER_COUNT);
                    if (strcmp("maternity_01", node) == 0)
                        matches = GameState::instance()->stat_get(STAT_BARN_PEN_COUNT);
                }
                if (type == MAP_COOP_SMALL_ROOM || type == MAP_COOP_MEDIUM_ROOM ||
                    type == MAP_COOP_XL_ROOM) {
                    if (strcmp("feedbox_01", node) == 0)
                        matches = GameState::instance()->stat_get(STAT_COOP_FEEDER_COUNT);
                    if (strcmp("incubator_01", node) == 0)
                        matches = GameState::instance()->stat_get(STAT_COOP_INCUBATOR_COUNT);
                }
                if (matches == 0) {
                    model->free();
                    delete model;
                    delete[] data;
                    segment += counts[i];
                    continue;
                }

                /* one copy per locator, all sharing the model's buffer, each with its triangles */
                for (k = 0, copies = 0; k < matches; k++) {
                    MI_CpuFill8(instance, 0, sizeof(instance));
                    strcpy(instance, base);
                    if (type == MAP_RANCH_AREA && strstr(node, "sign") != 0 &&
                        map_sign_variant_ranch_area(k) == -1)
                        continue;
                    script_node[node_index] = 0;
                    objects[node_index] = new ("map3d.cpp(1442)") ModelInstance;
                    *objects[node_index] = *model;
                    if (copies != 0)
                        objects[node_index]->reinit(model->buffer);
                    locator_place_model_at(objects[node_index], base, instance, 0, (u8)k);

                    size = banks[MAP3D_BANK_LTR]->size(segment + variants[i]);
                    if (size != 0) {
                        u8 *buffer = new ("map3d.cpp(1460)") u8[size];
                        banks[MAP3D_BANK_LTR]->read(segment + variants[i], size, buffer);
                        DC_FlushRange(buffer, size);
                        header_read = &target_header;
                        target = target_triangles;
                        count_read = &target_count;
                        MI_CpuCopy8(buffer, header_read, sizeof(TriangleFileHeader));
                        MapTriangle *triangle_source =
                            (MapTriangle *)(buffer + header_read->offset);
                        u32 triangle_index;
                        for (triangle_index = 0; triangle_index < header_read->count;
                             triangle_index++, triangle_source++) {
                            MI_CpuCopy8(triangle_source, &target[*count_read + triangle_index],
                                        sizeof(MapTriangle));
                            TRANSLATE_TRIANGLE(&target[*count_read + triangle_index],
                                               &objects[node_index]->position);
                            strncpy(target_names[*count_read + triangle_index].name, instance,
                                    MAP3D_NAME_SIZE);
                        }
                        delete[] buffer;
                        *count_read += triangle_index;
                    }
                    node_index++;
                    copies++;
                }
                strncpy(base, name, MAP3D_NAME_SIZE); /* not read again */
                /* correct only for a column with one variant: a second one would shift every later
                 * column */
                segment++;
                delete model;
                continue;
            }

            strncpy(name, node, MAP3D_NAME_SIZE);
            locator_place_model(model, base, 0);
        }

        /* its triangles: at the model, or at the locator the triangle file names */
        size = banks[MAP3D_BANK_LTR]->size(segment + variants[i]);
        if (size != 0) {
            u8 *buffer = new ("map3d.cpp(1533)") u8[size];
            banks[MAP3D_BANK_LTR]->read(segment + variants[i], size, buffer);
            DC_FlushRange(buffer, size);
            MI_CpuCopy8(buffer, &header, sizeof(TriangleFileHeader));
            if (has_no_model) {
                locator_name_find(name, header.name);
                scripted = is_script_node_name(name);
            }
            if (scripted) {
                header_read = &script_header;
                target = script_triangles;
                count_read = &script_count;
            } else {
                header_read = &target_header;
                target = target_triangles;
                count_read = &target_count;
            }
            DC_FlushRange(buffer, size);
            MI_CpuCopy8(buffer, header_read, sizeof(TriangleFileHeader));
            MapTriangle *triangle_source = (MapTriangle *)(buffer + header_read->offset);
            u32 triangle_index;
            for (triangle_index = 0; triangle_index < header_read->count;
                 triangle_index++, triangle_source++) {
                MI_CpuCopy8(triangle_source, &target[*count_read + triangle_index],
                            sizeof(MapTriangle));
                if (has_no_model) {
                    VecFx32 position = locator_position_by_base(name);
                    TRANSLATE_TRIANGLE(&target[*count_read + triangle_index], &position);
                } else {
                    TRANSLATE_TRIANGLE(&target[*count_read + triangle_index], &model->position);
                }
                if (scripted)
                    strncpy(script_names[*count_read + triangle_index].name, name, MAP3D_NAME_SIZE);
                else
                    strncpy(target_names[*count_read + triangle_index].name, name, MAP3D_NAME_SIZE);
            }
            delete[] buffer;
            *count_read += triangle_index;
        }

        // its animations
        if (!scripted && !has_no_model) {
            if ((u32)(segment + variants[i]) < banks[MAP3D_BANK_WNA]->segment_count()) {
                size = banks[MAP3D_BANK_WNA]->size(segment + variants[i]);
                if (size != 0) {
                    u8 *buffer = new ("map3d.cpp(1634)") u8[size];
                    banks[MAP3D_BANK_WNA]->read(segment + variants[i], size, buffer);
                    model->set_anm_slot(NNS_G3dGetAnmByIdx(buffer, 0), MAP3D_SLOT_WNA,
                                        MODEL_ANM_WNA);
                    model->anm_slots[MAP3D_SLOT_WNA]->file = buffer;
                    model->anm_slots[MAP3D_SLOT_WNA]->anm->frame = map_object_first_frame(type, i);
                    if (i == BEACH_OBJ_SHIP) {
                        if (type == MAP_BEACH_AREA && scene->event_id != EVENT_WALK_THIS_WAY) {
                            model->anm_slots[MAP3D_SLOT_WNA]->state = ANM_SLOT_HOLD_END;
                            model->anm_slots[MAP3D_SLOT_WNA]->anm->frame = FX32_ONE;
                        }
                    } else if (i == BEACH_OBJ_NORIROCK && type == MAP_BEACH_AREA &&
                               GameState::instance()->stat_get(STAT_SEAWEED_TODAY) == 0) {
                        model->anm_slots[MAP3D_SLOT_WNA]->state = ANM_SLOT_HOLD_END;
                        model->anm_slots[MAP3D_SLOT_WNA]->anm->frame = FX32_ONE;
                    }
                }
            }
            if ((u32)(segment + variants[i]) < banks[MAP3D_BANK_TXA]->segment_count()) {
                size = banks[MAP3D_BANK_TXA]->size(segment + variants[i]);
                if (size != 0) {
                    u8 *buffer = new ("map3d.cpp(1680)") u8[size];
                    banks[MAP3D_BANK_TXA]->read(segment + variants[i], size, buffer);
                    model->set_anm_slot(NNS_G3dGetAnmByIdx(buffer, 0), MAP3D_SLOT_TXA,
                                        MODEL_ANM_TXA);
                    model->anm_slots[MAP3D_SLOT_TXA]->file = buffer;
                    model->anm_slots[MAP3D_SLOT_TXA]->state = map_object_anim_loops(type, i);
                    if (type == MAP_FISHER_ROOM &&
                        scene->event_id == EVENT_STARRY_NIGHT_FESTIVAL_DENNY &&
                        i == FISHER_OBJ_NABE) {
                        model->anm_slots[MAP3D_SLOT_TXA]->anm->frame = FX32_ONE;
                        model->anm_slots[MAP3D_SLOT_TXA]->state = ANM_SLOT_HOLD_END;
                    }
                    if (type == MAP_TENT_ROOM &&
                        scene->event_id == EVENT_STARRY_NIGHT_FESTIVAL_SHEA && i == TENT_OBJ_NABE) {
                        model->anm_slots[MAP3D_SLOT_TXA]->anm->frame = FX32_ONE;
                        model->anm_slots[MAP3D_SLOT_TXA]->state = ANM_SLOT_HOLD_END;
                    }
                }
            }
            if ((u32)(segment + variants[i]) < banks[MAP3D_BANK_MTA]->segment_count()) {
                size = banks[MAP3D_BANK_MTA]->size(segment + variants[i]);
                if (size != 0) {
                    u8 *buffer = new ("map3d.cpp(1725)") u8[size];
                    banks[MAP3D_BANK_MTA]->read(segment + variants[i], size, buffer);
                    model->set_anm_slot(NNS_G3dGetAnmByIdx(buffer, 0), MAP3D_SLOT_MTA,
                                        MODEL_ANM_MTA);
                    model->anm_slots[MAP3D_SLOT_MTA]->file = buffer;
                    model->anm_slots[MAP3D_SLOT_MTA]->state = map_object_anim_loops(type, i);
                }
            }
            if ((u32)(segment + variants[i]) < banks[MAP3D_BANK_CHA]->segment_count()) {
                size = banks[MAP3D_BANK_CHA]->size(segment + variants[i]);
                if (size != 0) {
                    u8 *buffer = new ("map3d.cpp(1752)") u8[size];
                    banks[MAP3D_BANK_CHA]->read(segment + variants[i], size, buffer);
                    model->set_anm_slot(NNS_G3dGetAnmByIdx(buffer, 0), MAP3D_SLOT_CHA,
                                        MODEL_ANM_CHA);
                    model->anm_slots[MAP3D_SLOT_CHA]->file = buffer;
                    model->anm_slots[MAP3D_SLOT_CHA]->state = map_object_anim_loops(type, i);
                }
            }
        }

        if (!has_no_model) {
            if (type == MAP_CARPENTER_ROOM && i == CARPENTER_OBJ_DAI01)
                model->position.y += FX32_CONST(0.5);
            objects[node_index] = model;
            object_lights[node_index] = map_object_lights_at_night(type, i);
            node_index++;
        }
        segment += counts[i];
    }
    return true;
}

#undef TRANSLATE_TRIANGLE
#undef TRANSLATE_CORNER

/* Build the map's doors from the same columns: a door's model at the locator its first node
 * names, with its opening animation. A door without an animation is neither kept nor freed: its
 * model leaks. No shipped map has one. */
bool Map3d::doors_load(char *index, char *models, char *anims)
{
    u8 entries;
    u8 counts[MAP3D_COLUMNS];
    s8 variants[MAP3D_COLUMNS];
    char base[MAP3D_NAME_SIZE];
    ModelInstance *model;
    u8 *data;
    u8 *anm_data;
    char *node;
    u32 size;
    u32 i;
    u8 segment;
    int door_index;

    MI_CpuFill8(counts, 0, sizeof(counts));
    File file;
    file.open(index);
    file.read(1, &entries);
    for (int j = 0; j < entries; j++)
        file.read(1, &counts[j]);
    MI_CpuFill8(variants, 0, sizeof(variants));

    banks[MAP3D_BANK_DR] = new ("map3d.cpp(1814)") ResourceBank(models);
    banks[MAP3D_BANK_DRA] = new ("map3d.cpp(1815)") ResourceBank(anims);

    segment = 0;
    i = 0;
    door_index = 0;
    for (; i < entries; i++) {
        if (counts[i] == 0)
            continue;
        variants[i] = map_object_variant_get(type, i);
        if (variants[i] == -1) {
            segment += counts[i];
            door_index++;
            continue;
        }
        if ((u32)(segment + variants[i]) >= banks[MAP3D_BANK_DR]->segment_count())
            break;
        size = banks[MAP3D_BANK_DR]->size(segment + variants[i]);
        if (size == 0) {
            segment += counts[i];
            door_index++;
            continue;
        }
        data = new ("map3d.cpp(1855)") u8[size];
        banks[MAP3D_BANK_DR]->read(segment + variants[i], size, data);
        model = model_create_from_buffer_setup((NNSG3dResFileHeader *)data, 0);
        node = model->first_node_name();
        MI_CpuFill8(base, 0, sizeof(base));
        name_base_copy(base, node);
        locator_place_model(model, base, 0);

        size = banks[MAP3D_BANK_DRA]->size(segment + variants[i]);
        if (size == 0) {
            segment += counts[i];
            door_index++;
            continue;
        }
        anm_data = new ("map3d.cpp(1880)") u8[size];
        banks[MAP3D_BANK_DRA]->read(segment + variants[i], size, anm_data);
        model->add_anm(NNS_G3dGetAnmByName(anm_data, (const NNSG3dResName *)node), MODEL_ANM_CHA);
        model->anm_slots[MAP3D_DOOR_SLOT]->file = anm_data;
        doors[door_index] = model;
        door_index++;
        segment += counts[i];
    }
    return true;
}

/* Open a door (a ScriptDoor). The doors are numbered over all maps: the map's offset takes the
 * number to the object's column. */
void Map3d::door_play(int door_index)
{
    if (type == MAP_RANCH_AREA) {
        /* no offset */
    } else if (type == MAP_WEST_TOWN_AREA) {
        door_index -= SCRIPT_DOOR_INN - WEST_TOWN_OBJ_INNA;
    } else if (type == MAP_EAST_TOWN_AREA) {
        door_index -= SCRIPT_DOOR_DINER - EAST_TOWN_OBJ_RES;
    } else if (type == MAP_FOREST_AREA) {
        door_index -= SCRIPT_DOOR_CHURCH - FOREST_OBJ_CHURCH;
    } else if (type == MAP_BEACH_AREA) {
        door_index -= SCRIPT_DOOR_DENNY_HOUSE - BEACH_OBJ_TUMBLE;
    } else if (type == MAP_JUNGLE_AREA) {
        door_index -= SCRIPT_DOOR_TENT_LEFT - JUNGLE_OBJ_TENTA;
    } else if (type == MAP_MOUNTAIN_AREA) {
        door_index -= SCRIPT_DOOR_UNUSED_26;
    } else if (type == MAP_INN_SMALL_ROOM) {
        door_index -= SCRIPT_DOOR_INN_ROOM_A - INN_SMALL_OBJ_INAD01_D;
    } else if (type == MAP_INN_LARGE_ROOM) {
        door_index -= SCRIPT_DOOR_INN_ROOM_A - INN_LARGE_OBJ_INAD01_D;
    } else if (type == MAP_HOTEL_SMALL_ROOM) {
        door_index -= SCRIPT_DOOR_HOTEL_ROOM_A - HOTEL_SMALL_OBJ_INBD01_D;
    } else if (type == MAP_HOTEL_LARGE_ROOM) {
        door_index -= SCRIPT_DOOR_HOTEL_ROOM_A - HOTEL_LARGE_OBJ_INBD03_D;
    }
    door = door_index;
    door_state = MAP_DOOR_OPENING;
}

/* Close it again. The door has to be open: on a shut one nothing ends the playing, and a script
 * that waits for it hangs. The game's scripts always open the door first. */
void Map3d::door_play_back(int door_index)
{
    door_play(door_index);
    door_state = MAP_DOOR_CLOSING;
}

bool Map3d::door_playing()
{
    return door_state != MAP_DOOR_IDLE;
}

const fx32 Map3d::push_out_radius = FX32_CONST(2.05);
const int Map3d::push_out_tries = 3;

/* Move from `from` by `scale` along `dir` into `out`, pushed out of the nearest wall. A move that
 * needs a third push is given up (`out` = `from`), even if that push would do. Returns whether it
 * was pushed. */
bool Map3d::collision_push_out(VecFx32 *from, VecFx32 *dir, int scale, VecFx32 *out)
{
    VecFx32 start = *from;
    bool found = false;
    int i;
    VecFx32 hit;
    VecFx32 push;
    int distance;

    VEC_MultAdd(scale, dir, from, out);
    for (i = 0; i < push_out_tries; i++) {
        if (!collision_nearest(&hit, &distance, out, push_out_radius))
            break;
        VEC_Subtract(out, &hit, &push);
        VEC_MultAdd(FX_Div(push_out_radius - distance, distance) + PUSH_OUT_GAP, &push, out, out);
        found = true;
    }
    if (i >= push_out_tries)
        *out = start;
    return found;
}

/* Whether the ray hits a wall within `limit`. `out` does not get the point: it is always zero. */
bool Map3d::ray_collision_hit(VecFx32 *from, VecFx32 *dir, int limit, VecFx32 *out, VecFx32 *unused)
{
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    int i;
    int count;
    bool found = false;
    int best = limit;
    VecFx32 result;
    struct {
        s32 distance;
        VecFx32 point;
    } hit;

    {
        VecFx32 *point = &hit.point;
        point->x = 0;
        point->y = 0;
        point->z = 0;
    }
    ray_origin = *from;
    ray_dir.x = dir->x;
    ray_dir.y = dir->y;
    ray_dir.z = dir->z;
    count = query_count;
    for (i = 0; i < count; i++) {
        if (triangle_ray_hit(&collision_triangles[i], from, ray_origin, ray_dir, &hit.distance,
                             0) &&
            hit.distance < best) {
            best = hit.distance;
            found = true;
            result.x = hit.point.x;
            result.y = hit.point.y;
            result.z = hit.point.z;
        }
    }
    if (found) {
        result.x = 0;
        result.y = 0;
        result.z = 0;
    }
    if (found && out != 0) {
        out->x = result.x;
        out->y = result.y;
        out->z = result.z;
    }
    return found;
}

/* The nearest wall the ray hits within `limit`: the triangle, and the point into `out`. */
int Map3d::ray_collision_nearest(VecFx32 *from, VecFx32 *direction, s32 limit, VecFx32 *out,
                                 MapTriangle **triangle)
{
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    s32 distance;
    VecFx32 hit;
    int found = 0;
    int i;
    int count;

    ray_origin = *from;
    ray_dir.x = direction->x;
    ray_dir.y = direction->y;
    ray_dir.z = direction->z;
    count = query_count;
    for (i = 0; i < count; i++) {
        MapTriangle *entry = &collision_triangles[i];
        if (triangle_ray_hit(entry, from, ray_origin, ray_dir, &distance, &hit) &&
            distance < limit) {
            limit = distance;
            out->x = hit.x;
            out->y = hit.y;
            out->z = hit.z;
            *triangle = entry;
            found = 1;
        }
    }
    return found;
}

/* The nearest wall within `radius` of `point`: the nearest point on it into `out`, its distance
 * into `best`. */
bool Map3d::collision_nearest(VecFx32 *out, int *best, VecFx32 *point, int radius)
{
    bool found;
    unsigned int i;
    VecFx32 hit;
    int distance;
    MapTriangle *entry;

    found = false;
    *best = FX32_MAX;
    for (i = 0; i < query_count; i++) {
        entry = &collision_triangles[i];
        if (triangle_sphere_hit(&hit, &distance, point, radius, &entry->corners[0],
                                &entry->corners[1], &entry->corners[2], entry) != 0 &&
            distance < *best) {
            found = true;
            out->x = hit.x;
            out->y = hit.y;
            out->z = hit.z;
            *best = distance;
        }
    }
    return found;
}

const VecFx32 Map3d::object_edge_slide_up = {0, FX32_ONE, 0};

/* Keep a move off the objects' edges. `out` comes in as the wanted point (`to`) and is pushed
 * back from edge to edge, up to ten times; when more than one was in the way, it is set once
 * more against the last, or back to `from`. Returns true only in that case, not after a single
 * push. */
bool Map3d::object_edge_slide(VecFx32 *from, VecFx32 *to, VecFx32 *out)
{
    struct {
        VecFx32 to_crossing;
        VecFx32 normal;
        VecFx32 edge;
        VecFx32 crossing;
        VecFx32 edge_b;
        VecFx32 edge_a;
    } stack;
    int count;
    bool crosses;
    int along_normal;
    bool result = false;

    if (locators_loaded == 0)
        return result;
    count = 0;
    do {
        if (!object_edge_probe(from, out, out, &stack.edge_a, &stack.edge_b))
            break;
        count++;
    } while (count < WALL_SLIDE_PROBES);
    if (count == 0) {
        out->x = to->x;
        out->y = to->y;
        out->z = to->z;
    } else if (count > 1) {
        crosses = segments_cross(&stack.crossing, &stack.edge_a, &stack.edge_b, from, to);
        if (crosses) {
            VEC_Subtract(&stack.edge_b, &stack.edge_a, &stack.edge);
            VEC_CrossProduct(&stack.edge, &object_edge_slide_up, &stack.normal);
            VEC_Normalize(&stack.normal, &stack.normal);
            VEC_Subtract(&stack.crossing, to, &stack.to_crossing);
            along_normal = VEC_DotProduct(&stack.normal, &stack.to_crossing);
            VEC_MultAdd(along_normal + EDGE_GAP, &stack.normal, to, out);
            if (object_edge_probe(from, out, out, &stack.edge_a, &stack.edge_b)) {
                out->x = from->x;
                out->y = from->y;
                out->z = from->z;
            }
        }
        result = true;
    }
    return result;
}

/* Whether the ray hits an object's triangle within `limit`. `out` does not get the point: it is
 * always zero. */
bool Map3d::ray_target_hit(VecFx32 *from, const VecFx32 *direction, s32 limit, VecFx32 *out)
{
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    VecFx32 point = {0, 0, 0};
    s32 distance;
    bool found = false;
    u32 i;

    if (!locators_loaded)
        return false;
    ray_origin = *from;
    ray_dir.x = direction->x;
    ray_dir.y = direction->y;
    ray_dir.z = direction->z;
    for (i = 0; i < target_count; i++) {
        if (triangle_ray_hit(&target_triangles[i], from, ray_origin, ray_dir, &distance, 0) &&
            distance < limit) {
            limit = distance;
            found = true;
        }
    }
    if (found && out != 0) {
        VEC_Set(out, 0, 0, 0);
    }
    return found;
}

const VecFx32 Map3d::object_edge_probe_down = {0, -FX32_ONE, 0};
const fx32 Map3d::object_edge_probe_reach = FX32_CONST(1024);
const VecFx32 Map3d::object_edge_probe_up = {0, FX32_ONE, 0};

/* Whether the move from `from` to `to` crosses an edge of the object under `to`: the edge into
 * `edge_start` and `edge_end`, and `to` pushed back over it into `out`. */
bool Map3d::object_edge_probe(VecFx32 *from, VecFx32 *to, VecFx32 *out, VecFx32 *edge_start,
                              VecFx32 *edge_end)
{
    VecFx32 hit;
    VecFx32 edge_a;
    VecFx32 edge_b;
    VecFx32 edge;
    VecFx32 normal;
    VecFx32 delta;
    MapTriangle *wall;

    if (ray_target_nearest(to, &object_edge_probe_down, object_edge_probe_reach, &wall) != 0 &&
        triangle_edge_cross(&hit, &edge_a, &edge_b, from, to, wall)) {
        *edge_start = edge_a;
        *edge_end = edge_b;
        VEC_Subtract(&edge_b, &edge_a, &edge);
        VEC_CrossProduct(&edge, &object_edge_probe_up, &normal);
        VEC_Normalize(&normal, &normal);
        VEC_Subtract(&hit, to, &delta);
        VEC_MultAdd(VEC_DotProduct(&normal, &delta) + EDGE_GAP, &normal, to, out);
        return true;
    }
    return false;
}

/* The nearest object's triangle the ray hits within `limit`. */
int Map3d::ray_target_nearest(VecFx32 *from, const VecFx32 *direction, s32 limit, MapTriangle **out)
{
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    s32 distance;
    int found = 0;
    u32 i;

    if (!locators_loaded)
        return 0;
    ray_origin = *from;
    ray_dir.x = direction->x;
    ray_dir.y = direction->y;
    ray_dir.z = direction->z;
    for (i = 0; i < target_count; i++) {
        if (triangle_ray_hit(&target_triangles[i], from, ray_origin, ray_dir, &distance, 0) &&
            distance < limit) {
            limit = distance;
            *out = &target_triangles[i];
            found = 1;
        }
    }
    return found;
}

/* The first edge of a triangle the move crosses, and where (`hit`). */
bool Map3d::triangle_edge_cross(VecFx32 *hit, VecFx32 *edge_a, VecFx32 *edge_b, VecFx32 *from,
                                VecFx32 *to, MapTriangle *tri)
{
    VecFx32 corner;
    VecFx32 next_corner;
    int i;

    for (i = 0; i < TRIANGLE_CORNERS; i++) {
        VEC_Set(&corner, tri->corners[i].x, tri->corners[i].y, tri->corners[i].z);
        VEC_Set(&next_corner, tri->corners[(i + 1) % TRIANGLE_CORNERS].x,
                tri->corners[(i + 1) % TRIANGLE_CORNERS].y,
                tri->corners[(i + 1) % TRIANGLE_CORNERS].z);
        if (segments_cross(hit, from, to, &corner, &next_corner)) {
            *edge_a = corner;
            *edge_b = next_corner;
            return true;
        }
    }
    return false;
}

/* The event of the nearest script node the ray hits within `range`, -1 for none or for a zone of
 * the bed. 0 on a map without locators. */
int Map3d::script_event_on_ray(VecFx32 *point, const VecFx32 *direction, int range)
{
    char *name;
    VecFx32 ray_origin;
    VecFx32 ray_dir;
    VecFx32 zero = {0, 0, 0};
    MapTriangle *triangle;
    s32 distance;
    int found;
    int best;
    u32 i;

    if (locators_loaded == 0)
        return 0;
    ray_origin = *point;
    ray_dir.x = direction->x;
    ray_dir.y = direction->y;
    ray_dir.z = direction->z;
    found = 0;
    for (i = 0; i < (u32)script_count; i++) {
        triangle = &script_triangles[i];
        if (triangle_ray_hit(triangle, point, ray_origin, ray_dir, &distance, 0) &&
            distance < range) {
            range = distance;
            found = 1;
            best = i;
        }
    }
    if (!found)
        return -1;
    name = script_names[best].name;
    return script_node_event_id(name);
}

/* The event of the target that stands at `point`. */
EventId Map3d::target_event_id_at_point(VecFx32 *point)
{
    u32 i;

    for (i = 0; i < target_count; i++) {
        VecFx32 pos = locator_position(target_names[i].name);
        if (VEC_Distance(&pos, point) <= LOCATOR_REACH) {
            int id = locator_event_id(target_names[i].name);
            if (id < 0)
                id += MAP3D_LOCATOR_EVENT_WRAP;
            return (EventId)id;
        }
    }
    return EVENT_NONE;
}

/* The SDK's vector math, inline for triangle_ray_hit. */
// NOLINTNEXTLINE(readability-identifier-length): the SDK's notation, VEC_DotProduct(a, b)
static inline fx32 ray_dot(const VecFx32 *a, const VecFx32 *b)
{
    return (fx32)(((fx64)a->x * b->x + (fx64)a->y * b->y + (fx64)a->z * b->z + FX32_HALF) >>
                  FX32_SHIFT);
}

// NOLINTNEXTLINE(readability-identifier-length): the SDK's notation, VEC_CrossProduct(a, b)
static inline void ray_cross(const VecFx32 *a, const VecFx32 *b, VecFx32 *out)
{
    out->x = (fx32)(((fx64)a->y * b->z - (fx64)a->z * b->y + FX32_HALF) >> FX32_SHIFT);
    out->y = (fx32)(((fx64)a->z * b->x - (fx64)a->x * b->z + FX32_HALF) >> FX32_SHIFT);
    out->z = (fx32)(((fx64)a->x * b->y - (fx64)a->y * b->x + FX32_HALF) >> FX32_SHIFT);
}

static inline void ray_scale(VecFx32 *out, fx32 scale, const VecFx32 *vector)
{
    out->x = (fx32)(((fx64)scale * vector->x + FX32_HALF) >> FX32_SHIFT);
    out->y = (fx32)(((fx64)scale * vector->y + FX32_HALF) >> FX32_SHIFT);
    out->z = (fx32)(((fx64)scale * vector->z + FX32_HALF) >> FX32_SHIFT);
}

#include <nitro/itcm_begin.h>

/* The event of the target under a touch, and where it stands (`hit_pos`); none when it is
 * farther than `radius` pixels from the player. The ranch's coops, barns and silos never answer:
 * any name that holds "hen", "stable" or "stasilo". */
EventId Map3d::target_under_screen_point(u16 *x, u16 *y, int radius, VecFx32 *hit_pos)
{
    ScreenPoint point;
    u32 i;

    if (scene->player == 0)
        return EVENT_NONE;
    point.x = *x;
    point.y = *y;
    if (!locators_loaded)
        return EVENT_NONE;
    for (i = 0; i < target_count; i++) {
        MapTriangle *descriptor = &target_triangles[i];
        char *name = target_names[i].name;
        if (strstr(name, "hen") != 0 || strstr(name, "hensilo") != 0 ||
            strstr(name, "stable") != 0 || strstr(name, "stasilo") != 0)
            continue;
        bool off_screen = true;
        int corner_xs[TRIANGLE_CORNERS];
        int corner_ys[TRIANGLE_CORNERS];
        VecFx32 corners[TRIANGLE_CORNERS];
        ScreenPoint corner_points[TRIANGLE_CORNERS];
        int j;
        for (j = 0; j < TRIANGLE_CORNERS; j++) {
            corners[j] = descriptor->corners[j];
            if (world_to_screen(&corners[j], &corner_xs[j], &corner_ys[j]) != -1)
                off_screen = false;
            corner_points[j].x = corner_xs[j];
            if (strstr(name, "sign") != 0 || strstr(name, "shelf") != 0 ||
                strstr(name, "quality") != 0 || strstr(name, "phone") != 0)
                corner_points[j].y = corner_ys[j] - TALL_TARGET_LIFT;
            else
                corner_points[j].y = corner_ys[j];
        }
        if (off_screen)
            continue;
        ScreenTriangle triangle = {corner_points[0], corner_points[1], corner_points[2]};
        if (!point_in_triangle_test(&point, &triangle))
            continue;
        VecFx32 pos = locator_position(target_names[i].name);
        int target_x, target_y;
        world_to_screen(&pos, &target_x, &target_y);
        VecFx32 target_screen;
        target_screen.x = target_x << FX32_SHIFT;
        target_screen.y = target_y << FX32_SHIFT;
        target_screen.z = 0;
        int player_x, player_y;
        world_to_screen(scene->player->pos(), &player_x, &player_y);
        VecFx32 player_screen;
        player_screen.x = player_x << FX32_SHIFT;
        player_screen.y = player_y << FX32_SHIFT;
        player_screen.z = 0;
        if (radius < VEC_Distance(&target_screen, &player_screen) >> FX32_SHIFT)
            return EVENT_NONE;
        if (hit_pos != 0)
            *hit_pos = pos;
        int id = locator_event_id(target_names[i].name);
        if (id < 0)
            id += MAP3D_LOCATOR_EVENT_WRAP;
        return (EventId)id;
    }
    return EVENT_NONE;
}

/* Whether the ray meets the triangle: ahead of its origin, and inside all three edges.
 * `distance` is the hit's from `point`. */
bool Map3d::triangle_ray_hit(MapTriangle *triangle, VecFx32 *point, VecFx32 origin, VecFx32 dir,
                             s32 *distance, VecFx32 *hit)
{
    VecFx32 to_plane;
    VecFx32 step;
    VecFx32 position;
    VecFx32 to_corner[TRIANGLE_CORNERS];
    VecFx32 cross;
    fx32 den;
    fx32 scale;
    bool inside;

    den = ray_dot(&triangle->normal, &dir);
    if (den != 0) {
        to_plane.x = triangle->corners[0].x;
        to_plane.x -= origin.x;
        to_plane.y = triangle->corners[0].y;
        to_plane.y -= origin.y;
        to_plane.z = triangle->corners[0].z;
        to_plane.z -= origin.z;
        scale = FX_Div(ray_dot(&triangle->normal, &to_plane), den);
        ray_scale(&step, scale, &dir);
        if (ray_dot(&dir, &step) >= 0) {
            position.x = origin.x + step.x;
            position.y = origin.y + step.y;
            position.z = origin.z + step.z;
            inside = false;
            to_corner[0].x = triangle->corners[0].x - position.x;
            to_corner[0].y = triangle->corners[0].y - position.y;
            to_corner[0].z = triangle->corners[0].z - position.z;
            to_corner[1].x = triangle->corners[1].x - position.x;
            to_corner[1].y = triangle->corners[1].y - position.y;
            to_corner[1].z = triangle->corners[1].z - position.z;
            ray_cross(&to_corner[0], &to_corner[1], &cross);
            if (ray_dot(&triangle->normal, &cross) >= 0) {
                to_corner[2].x = triangle->corners[2].x - position.x;
                to_corner[2].y = triangle->corners[2].y - position.y;
                to_corner[2].z = triangle->corners[2].z - position.z;
                ray_cross(&to_corner[1], &to_corner[2], &cross);
                if (ray_dot(&triangle->normal, &cross) >= 0) {
                    ray_cross(&to_corner[2], &to_corner[0], &cross);
                    if (ray_dot(&triangle->normal, &cross) >= 0)
                        inside = true;
                }
            }
            if (inside) {
                *distance = VEC_Distance(point, &position);
                if (hit != NULL)
                    *hit = position;
                return true;
            }
        }
    }
    return false;
}

/* Whether something stands between `from` and `to`: a wall on the way, or an object's triangle
 * under `to`. */
bool Map3d::segment_hit(VecFx32 *from, VecFx32 *to)
{
    VecFx32 dir;
    VecFx32 hit_point;
    MapTriangle *triangle;
    s32 distance;
    s32 length;
    s32 best;
    int found;
    u32 i;

    VEC_Subtract(to, from, &dir);
    length = VEC_Mag(&dir);
    if (length == 0)
        return false;
    VEC_Normalize(&dir, &dir);
    if (ray_collision_nearest(from, &dir, length, &hit_point, &triangle) != 0)
        return true;
    found = 0;
    dir.x = 0;
    dir.y = -FX32_ONE;
    dir.z = 0;
    VecFx32 zero = {0, 0, 0};
    VecFx32 nearest;
    VecFx32 down;
    VecFx32 start;
    if (locators_loaded) {
        map3d_position_copy(&start, to);
        best = FX32_CONST(1024);
        map3d_position_copy(&down, &dir);
        for (i = 0; i < target_count; i++) {
            if (triangle_ray_hit(&target_triangles[i], to, start, down, &distance, 0) &&
                distance < best) {
                best = distance;
                map3d_position_copy(&nearest, &zero);
                found = 1;
            }
        }
        if (found) {
            nearest.x = 0;
            nearest.y = 0;
            nearest.z = 0;
            map3d_position_copy(&hit_point, &nearest);
        }
    }
    return found;
}

#include <nitro/itcm_end.h>

/* The bed has two zones: be01 beside it, where the player lies down, and be00 at its end. */
static char event_separator[] = "_";
static char position_separator[] = "_";
static char value_bed_side[] = "be01";
static char value_bed_end[] = "be00";
static char script_bed_side[] = "be01";
static char script_bed_end[] = "be00";
static char script_prefix[] = "SCRIPT";

/* Copy a name up to its '_' into `dst`; false when it has none. */
bool Map3d::name_base_copy(char *dst, char *src)
{
    int i;

    for (i = 0; i < MAP3D_NAME_SIZE; i++) {
        char letter = src[i];
        if (letter == '_')
            return true;
        dst[i] = letter;
    }
    return false;
}

/* Copy the name of the first locator whose name holds `key` into `dst`. */
bool Map3d::locator_name_find(char *dst, char *key)
{
    u32 i;

    for (i = 0; i < locator_count; i++) {
        if (strstr(locators[i].name, key) != 0) {
            strcpy(dst, locators[i].name);
            return true;
        }
    }
    return false;
}

/* Copy a name up to its '_' into `dst`. */
static inline void name_base(char *dst, char *src)
{
    int j;
    for (j = 0; j < MAP3D_NAME_SIZE; j++) {
        char letter = src[j];
        if (letter == '_')
            break;
        dst[j] = letter;
    }
}

/* The event of the locator called `name`; a locator without a '_' also answers to a longer name
 * that starts with its own up to the '_'. */
EventId Map3d::locator_event_id(char *name)
{
    char base_name[MAP3D_NAME_SIZE];
    u32 i;

    MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
    for (i = 0; i < locator_count; i++) {
        MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
        if (strstr(locators[i].name, event_separator) != 0) {
            strcpy(base_name, name);
        } else {
            name_base(base_name, name);
        }
        if (strstr(locators[i].name, base_name) != 0 && strcmp(locators[i].name, base_name) == 0)
            return (EventId)(locators[i].event_fx >> FX32_SHIFT);
    }
    return EVENT_NONE;
}

/* How many locators are called `key` up to their '_'. */
int Map3d::locator_count_by_base(char *key)
{
    int matches = 0;
    u32 i;
    char base_name[MAP3D_NAME_SIZE];

    for (i = 0; i < locator_count; i++) {
        if (strstr(locators[i].name, key) == 0)
            continue;
        MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
        name_base(base_name, locators[i].name);
        if (strcmp(base_name, key) == 0)
            matches++;
    }
    return matches;
}

/* Whether the name is a script node's or a zone's of the bed. */
bool Map3d::is_script_node_name(char *name)
{
    if (strstr(name, script_prefix) == 0 && strstr(name, script_bed_end) == 0 &&
        strstr(name, script_bed_side) == 0) {
        return false;
    }
    return true;
}

/* The event number in a script node's name. It starts at the first character that isn't one of S,
 * C, R, I, P, T and _, so after "SCRIPT_". -1 for a zone of the bed, 0 for a name without a
 * number. */
int Map3d::script_node_event_id(char *name)
{
    int i;

    if (strstr(name, value_bed_end) != 0 || strstr(name, value_bed_side) != 0)
        return -1;
    for (i = 0; name[i] != 0; i++) {
        char letter = name[i];
        if (letter != 'S' && letter != 'C' && letter != 'R' && letter != 'I' && letter != 'P' &&
            letter != 'T' && letter != '_')
            return atoi(&name[i]);
    }
    return 0;
}

/* Place `model` at the locator called `key`, or at the first one when `any`. */
bool Map3d::locator_place_model(ModelInstance *model, char *key, int any)
{
    u32 i;

    for (i = 0; i < locator_count; i++) {
        if (!any) {
            if (strstr(locators[i].name, key) == 0)
                continue;
            if (strcmp(locators[i].name, key) != 0)
                continue;
        }
        {
            Map3dLocator *locator = &locators[i];
            model->position = locator->position;
            return true;
        }
    }
    return false;
}

/* The place of the locator called `name` up to its '_', or of the first one when there is none. */
VecFx32 Map3d::locator_position_by_base(char *name)
{
    char base_name[MAP3D_NAME_SIZE];
    u32 i;

    MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
    name_base(base_name, name);
    for (i = 0; i < locator_count; i++) {
        if (strstr(locators[i].name, base_name) != 0 && strcmp(locators[i].name, base_name) == 0)
            return locators[i].position;
    }
    return locators[0].position;
}

/* The place of the locator called `name` (as in locator_event_id), or of the first one when
 * there is none. */
VecFx32 Map3d::locator_position(char *name)
{
    char base_name[MAP3D_NAME_SIZE];
    u32 i;

    MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
    for (i = 0; i < locator_count; i++) {
        MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
        if (strstr(locators[i].name, position_separator) != 0) {
            strcpy(base_name, name);
        } else {
            name_base(base_name, name);
        }
        if (strstr(locators[i].name, base_name) != 0 && strcmp(locators[i].name, base_name) == 0)
            return locators[i].position;
    }
    return locators[0].position;
}

/* Place `model` at the `index`th locator called `key` up to its '_' (any when `any`), and copy
 * that locator's name into `name`. */
bool Map3d::locator_place_model_at(ModelInstance *model, char *key, char *name, int any, int index)
{
    u8 match = 0;
    u32 idx;
    char base_name[MAP3D_NAME_SIZE];

    for (idx = 0; idx < locator_count; idx++) {
        if (any == 0) {
            if (strstr(locators[idx].name, key) == 0)
                continue;
            MI_CpuFill8(base_name, 0, MAP3D_NAME_SIZE);
            name_base(base_name, locators[idx].name);
            if (strcmp(base_name, key) != 0)
                continue;
        }
        if (match != index) {
            match = match + 1;
            continue;
        }
        strcpy(name, locators[idx].name);
        {
            Map3dLocator *locator = &locators[idx];
            model->position = locator->position;
        }
        return true;
    }
    return false;
}

void map3d_position_copy(VecFx32 *dst, VecFx32 *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* On every object whose model has a node called `name`: play animation `slot` once from its
 * start, or without `play` stop it where it is. */
void Map3d::anim_play(char *name, Map3dObjectSlot slot, int play)
{
    NNSG3dResName res_name;
    u32 i;

    MIi_CpuClearFast(0, &res_name, MAP3D_NAME_SIZE);
    strncpy(res_name.name, name, MAP3D_NAME_SIZE);
    for (i = 0; i < MAP3D_OBJECTS; i++) {
        if (objects[i] == 0)
            return;
        if (objects[i]->anm_slots[slot] != 0 &&
            NNS_G3dGetResDictIdxByName(&objects[i]->model_info->nodeInfo.dict, &res_name) != -1) {
            if (play != 0) {
                objects[i]->anm_slots[slot]->state = ANM_SLOT_HOLD_END;
                objects[i]->anm_slots[slot]->anm->frame = 0;
            } else {
                objects[i]->anm_slots[slot]->state = ANM_SLOT_STOPPED;
            }
        }
    }
}

/* The same objects: stop animation `slot` and rewind it. */
void Map3d::anim_stop(char *name, Map3dObjectSlot slot)
{
    NNSG3dResName res_name;
    u32 i;

    MIi_CpuClearFast(0, &res_name, MAP3D_NAME_SIZE);
    strncpy(res_name.name, name, MAP3D_NAME_SIZE);
    for (i = 0; i < MAP3D_OBJECTS; i++) {
        if (objects[i] == 0)
            return;
        if (objects[i]->anm_slots[slot] != 0 &&
            NNS_G3dGetResDictIdxByName(&objects[i]->model_info->nodeInfo.dict, &res_name) != -1) {
            objects[i]->anm_slots[slot]->anm->frame = 0;
            objects[i]->anm_slots[slot]->state = ANM_SLOT_STOPPED;
        }
    }
}

/* Never used. */
static const fx32 s_unk_0219f24c[] = {0xCD,     0x4040,   0x400000, 0x400000,
                                      0x400000, 0x400000, 0x400000, 0x40};
