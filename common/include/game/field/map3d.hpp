/* The map the player is on: its models, the objects and doors standing at its locators, and the
 * triangles that stop, carry or trigger. Reached through FieldScene.map3d.
 *
 * Maps up to MAP_AREA_LAST are outdoors: the clock runs there, and the weather costs stamina. */
#ifndef IOH_MAP3D_H
#define IOH_MAP3D_H

#include <nnsys/g3d/binres/res_struct.h>
#include <nnsys/g3d/kernel.h>
#include <nitro/fx/fx_cp.h>

#include "common/event_ids.hpp"
#include "common/map_ids.hpp"
#include "common/types.h"

#include "game/field/ground.hpp"
#include "game/field/triangle_collision.hpp"

#include "system/objects/object_node.hpp"

struct FieldScene;
struct ModelInstance;

#define TRIANGLE_CORNERS 3

/* A triangle of a wall, a target or a script node. */
struct MapTriangle {
    VecFx32 normal;
    VecFx32 corners[TRIANGLE_CORNERS];
    /* The corners' average. No code reads it, and moving a triangle leaves it behind. */
    VecFx32 centroid;
    /* No code reads it: an angle, mostly one corner's. */
    fx32 unk_3C;
    u8 unk_40[4]; /* never written by the exporter */
};
IOH_CHECK_SIZE(MapTriangle, 0x44);
IOH_CHECK_OFFSET(MapTriangle, normal, 0x00);
IOH_CHECK_OFFSET(MapTriangle, corners, 0x0C);
IOH_CHECK_OFFSET(MapTriangle, centroid, 0x30);
IOH_CHECK_OFFSET(MapTriangle, unk_3C, 0x3C);
IOH_CHECK_OFFSET(MapTriangle, unk_40, 0x40);

/* A locator's, target's or model node's name. */
#define MAP3D_NAME_SIZE NNS_G3D_RESNAME_SIZE
/* a festival decoration's prefix: "spr_" .. */
#define FESTIVAL_DECORATION_PREFIX_LENGTH 4

#define MAP3D_MODELS 32
#define MAP3D_OBJECTS 200
#define MAP3D_DOORS 64

struct TargetName {
    char name[MAP3D_NAME_SIZE];
};
IOH_CHECK_SIZE(TargetName, 0x10);

#define MAP3D_TARGETS 200
#define MAP3D_SCRIPT_TARGETS 128

/* The locators store an event as an angle in degrees, -180 to 179: an event from 180 up is
 * stored this much less, and the target queries add it back. */
#define MAP3D_LOCATOR_EVENT_WRAP 360

/* A named place on the map, and the event a touch on it starts. */
struct Map3dLocator {
    char name[MAP3D_NAME_SIZE];
    VecFx32 position;
    s32 event_fx; /* the event, a whole fx32 (MAP3D_LOCATOR_EVENT_WRAP) */
    u8 unk_20[8]; /* no code reads it */
};

/* The header of a triangle file (.atr, .ltr). */
struct TriangleFileHeader {
    char magic[4]; /* "ATR" */
    u32 count;
    u32 unk_008; /* no code reads it */
    u32 offset;  /* of the triangles, from the file's start */
    /* how many of them the queries test */
    u32 query_count;
    char name[MAP3D_NAME_SIZE]; /* a segment without a model: the locator it stands at */
    /* No code reads it here; a map's .lot file has its locators' offset and count at the end. */
    u8 unk_024[0x180];
};
IOH_CHECK_SIZE(TriangleFileHeader, 0x1A4);
IOH_CHECK_OFFSET(TriangleFileHeader, magic, 0x00);
IOH_CHECK_OFFSET(TriangleFileHeader, count, 0x04);
IOH_CHECK_OFFSET(TriangleFileHeader, unk_008, 0x08);
IOH_CHECK_OFFSET(TriangleFileHeader, offset, 0x0C);
IOH_CHECK_OFFSET(TriangleFileHeader, query_count, 0x10);
IOH_CHECK_OFFSET(TriangleFileHeader, name, 0x14);
IOH_CHECK_OFFSET(TriangleFileHeader, unk_024, 0x24);

struct SummitSky;
class ResourceBank;

/* The ground models' animation files. */
enum Map3dAnmFile {
    MAP3D_NSBTA,
    MAP3D_NSBCA,
    MAP3D_NSBMA,
    MAP3D_ANM_FILE_COUNT,
};

/* The objects' and doors' files, by extension: models (.bin, .dr), triangles (.ltr) and
 * animations. */
enum Map3dBank {
    MAP3D_BANK_BIN,
    MAP3D_BANK_LTR,
    MAP3D_BANK_DR,
    MAP3D_BANK_DRA,
    MAP3D_BANK_WNA,
    MAP3D_BANK_TXA,
    MAP3D_BANK_MTA,
    MAP3D_BANK_CHA,
    MAP3D_BANK_COUNT,
};

/* An object's animations, by the file they come from. */
enum Map3dObjectSlot {
    MAP3D_SLOT_WNA,
    MAP3D_SLOT_TXA,
    MAP3D_SLOT_MTA,
    MAP3D_SLOT_CHA,
};
#define MAP3D_DOOR_SLOT 0 /* a door's only animation (.dra) */

/* The doors' numbers, as the scripts play them: one list over the maps, in the order of each
 * map's object columns. */
enum ScriptDoor {
    SCRIPT_DOOR_HOUSE = 0,       /* RANCH_OBJ_MY: the Ranch's doors are numbered by their columns */
    SCRIPT_DOOR_STABLE = 1,      /* RANCH_OBJ_PET */
    SCRIPT_DOOR_BARN = 3,        /* RANCH_OBJ_STABLE */
    SCRIPT_DOOR_COOP = 5,        /* RANCH_OBJ_HEN */
    SCRIPT_DOOR_MAKER_SHED = 7,  /* RANCH_OBJ_MAKER */
    SCRIPT_DOOR_GREENHOUSE = 9,  /* RANCH_OBJ_GREEN */
    SCRIPT_DOOR_INN = 10,        /* WEST_TOWN_OBJ_INNA */
    SCRIPT_DOOR_TARO_HOUSE = 11, /* WEST_TOWN_OBJ_BROKER */
    SCRIPT_DOOR_MIRABELLE_SHOP = 12,       /* WEST_TOWN_OBJ_ANIMAL */
    SCRIPT_DOOR_GANNON_SHOP = 13,          /* WEST_TOWN_OBJ_CARPENTER */
    SCRIPT_DOOR_CHEN_STORE = 14,           /* WEST_TOWN_OBJ_PEDDLER */
    SCRIPT_DOOR_DINER = 15,                /* EAST_TOWN_OBJ_RES */
    SCRIPT_DOOR_CAFE = 16,                 /* EAST_TOWN_OBJ_CAFE */
    SCRIPT_DOOR_MANSION = 17,              /* EAST_TOWN_OBJ_RICH */
    SCRIPT_DOOR_LANNA_HOUSE = 18,          /* EAST_TOWN_OBJ_IDOL */
    SCRIPT_DOOR_PIERRE_HOUSE = 19,         /* EAST_TOWN_OBJ_GOURMET */
    SCRIPT_DOOR_HOTEL = 20,                /* EAST_TOWN_OBJ_INNB */
    SCRIPT_DOOR_CHURCH = 21,               /* FOREST_OBJ_CHURCH */
    SCRIPT_DOOR_WITCH_PRINCESS_HOUSE = 22, /* FOREST_OBJ_WITCH */
    SCRIPT_DOOR_DENNY_HOUSE = 23,          /* BEACH_OBJ_TUMBLE */
    SCRIPT_DOOR_TENT_LEFT = 24,            /* JUNGLE_OBJ_TENTA */
    SCRIPT_DOOR_TENT_RIGHT = 25,           /* JUNGLE_OBJ_TENTB */
    /* no script plays it; the mountain (no door model) counts its columns from it */
    SCRIPT_DOOR_UNUSED_26 = 26,
    SCRIPT_DOOR_INN_ROOM_A = 27,   /* INN_SMALL_OBJ_INAD01_D, INN_LARGE_OBJ_INAD01_D */
    SCRIPT_DOOR_INN_ROOM_B = 28,   /* INN_SMALL_OBJ_INAD02_D, INN_LARGE_OBJ_INAD02_D */
    SCRIPT_DOOR_INN_ROOM_C = 29,   /* INN_LARGE_OBJ_INAD03_D (the large Inn only) */
    SCRIPT_DOOR_INN_ROOM_D = 30,   /* INN_LARGE_OBJ_INAD04_D (the large Inn only) */
    SCRIPT_DOOR_HOTEL_ROOM_A = 33, /* HOTEL_SMALL_OBJ_INBD01_D, HOTEL_LARGE_OBJ_INBD03_D */
    SCRIPT_DOOR_HOTEL_ROOM_B = 34, /* HOTEL_SMALL_OBJ_INBD02_D, HOTEL_LARGE_OBJ_INBD04_D */
    SCRIPT_DOOR_HOTEL_ROOM_C = 35, /* HOTEL_LARGE_OBJ_INBD05_D (the large Hotel only) */
    SCRIPT_DOOR_HOTEL_ROOM_D = 36, /* HOTEL_LARGE_OBJ_INBD06_D (the large Hotel only) */
    SCRIPT_DOOR_HOTEL_ROOM_E = 37, /* HOTEL_LARGE_OBJ_INBD07_D (the large Hotel only) */
};

/* Map3d::door_state: what the map's door does. */
enum MapDoorState {
    MAP_DOOR_IDLE = -1,
    MAP_DOOR_OPENING = 0,
    MAP_DOOR_CLOSING = 1,
};

/* The map, in POOL_MAP3D. */
struct Map3d : ObjectNode {
    Map3d(MapId map_type, FieldScene *field_scene, int festival_decoration);
    virtual ~Map3d();
    virtual bool update();
    virtual void render();

    /* collision_push_out: how near a wall the player can come, and how many pushes it tries */
    static const fx32 push_out_radius;
    static const int push_out_tries;
    /* object_edge_slide and object_edge_probe keep the player off the objects' edges */
    static const VecFx32 object_edge_slide_up;
    static const VecFx32 object_edge_probe_down;
    static const fx32 object_edge_probe_reach; /* how far down it looks */
    static const VecFx32 object_edge_probe_up;

    bool move_resolve(VecFx32 *from, VecFx32 *dir, int scale, VecFx32 *out);
    /* `out` never gets the hit: only zeros */
    bool ray_hit(VecFx32 *origin, VecFx32 *direction, int length, VecFx32 *out, VecFx32 *unused);
    int script_event_under(VecFx32 *source);
    bool is_water_at(VecFx32 *point);
    bool is_fishing_water_at(VecFx32 *point);
    int bed_zone_at(VecFx32 *point);
    void reset_3d_set(u8 value);
    void change_to(MapId map_type);
    void decoration_set(int event);
    bool atr_load(char *name);
    bool lot_load(char *name);
    bool models_load(char *models, char *texture_anm, char *joint_anm, char *material_anm);
    bool objects_load(char *index, char *models, char *triangles, char *wna, char *txa, char *mta,
                      char *cha);
    bool doors_load(char *index, char *models, char *anims);
    void door_play(int door_index);
    void door_play_back(int door_index);
    bool door_playing();
    bool collision_push_out(VecFx32 *from, VecFx32 *dir, int scale, VecFx32 *out);
    bool ray_collision_hit(VecFx32 *from, VecFx32 *dir, int limit, VecFx32 *out, VecFx32 *unused);
    int ray_collision_nearest(VecFx32 *from, VecFx32 *direction, s32 limit, VecFx32 *out,
                              MapTriangle **triangle);
    bool collision_nearest(VecFx32 *out, int *best, VecFx32 *point, int radius);
    bool object_edge_slide(VecFx32 *from, VecFx32 *to, VecFx32 *out);
    bool ray_target_hit(VecFx32 *from, const VecFx32 *direction, s32 limit, VecFx32 *out);
    bool segment_hit(VecFx32 *from, VecFx32 *to);
    bool object_edge_probe(VecFx32 *from, VecFx32 *to, VecFx32 *out, VecFx32 *edge_start,
                           VecFx32 *edge_end);
    int ray_target_nearest(VecFx32 *from, const VecFx32 *direction, s32 limit, MapTriangle **out);
    bool triangle_edge_cross(VecFx32 *hit, VecFx32 *edge_a, VecFx32 *edge_b, VecFx32 *from,
                             VecFx32 *to, MapTriangle *tri);
    int script_event_on_ray(VecFx32 *point, const VecFx32 *direction, int range);
    EventId target_event_id_at_point(VecFx32 *point);
    bool name_base_copy(char *dst, char *src);
    bool locator_name_find(char *dst, char *key);
    EventId locator_event_id(char *name);
    int locator_count_by_base(char *key);
    bool is_script_node_name(char *name);
    int script_node_event_id(char *name);
    bool locator_place_model(ModelInstance *model, char *key, int any);
    VecFx32 locator_position_by_base(char *name);
    VecFx32 locator_position(char *name);
    EventId target_under_screen_point(u16 *x, u16 *y, int radius, VecFx32 *hit_pos); /* ITCM */
    bool triangle_ray_hit(MapTriangle *triangle, VecFx32 *point, VecFx32 origin, VecFx32 dir,
                          s32 *distance, VecFx32 *hit); /* ITCM */
    bool locator_place_model_at(ModelInstance *model, char *key, char *name, int any, int index);
    void anim_play(char *name, Map3dObjectSlot slot, int play);
    void anim_stop(char *name, Map3dObjectSlot slot);

    bool is_type(MapId map_type) const
    {
        return type == map_type;
    }

    s32 decoration; /* the festival decoration the map loads with, or -1 */
    MapId type;
    MapId next_type; /* the map to build when this one is deleted */
    MapId prev_type;
    NNSG3dResFileHeader *g3_resource; /* the ground models' file */
    NNSG3dResFileHeader *anm_files[MAP3D_ANM_FILE_COUNT];
    ModelInstance *models[MAP3D_MODELS]; /* the ground */
    ModelInstance *objects[MAP3D_OBJECTS];
    ModelInstance *doors[MAP3D_DOORS];
    u8 object_lights[MAP3D_OBJECTS]; /* the object's windows and lamps light up in the evening */
    ModelInstance *col_model;        /* never loaded */
    bool has_col_model;
    ResourceBank *banks[MAP3D_BANK_COUNT];
    struct FieldScene *scene;
    SummitSky *summit_sky; /* on the mountaintop */
    u8 locators_loaded;    /* false without a .lot file: no objects, doors or targets */
    /* the walls (.atr): the file's header, then its triangles */
    u32 collision_header;
    u32 collision_triangle_count;
    u8 collision_header_08[8];
    u32 query_count; /* how many of them the queries test */
    u8 collision_header_rest[400];
    MapTriangle *collision_triangles;
    /* the objects' triangles and their names: what can be touched, fished in or bumped into */
    TriangleFileHeader target_header; /* the last file's */
    MapTriangle target_triangles[MAP3D_TARGETS];
    TargetName target_names[MAP3D_TARGETS];
    s32 target_count;
    /* the script nodes' triangles: standing on one starts its event */
    TriangleFileHeader script_header;
    MapTriangle script_triangles[MAP3D_SCRIPT_TARGETS];
    TargetName script_names[MAP3D_SCRIPT_TARGETS];
    s32 script_count;
    /* which objects are script nodes and are not drawn: 128 flags for up to 200 objects, so a map
     * with more objects would write past them */
    u8 script_node[MAP3D_SCRIPT_TARGETS];
    /* the locators (.lot): the file's header, then the table */
    u8 locator_header[396];
    u32 locator_offset;
    u32 locator_count;
    u8 unk_787C[0x10]; /* no code reads it */
    Map3dLocator *locators;
    s32 model_count; /* the ground models in the file */
    MapDoorState door_state;
    s32 door;
    bool change_map; /* build next_type's map when this one is deleted */
    u8 unk_789D;     /* the constructor clears it; nothing reads it */
    u8 reset_3d;     /* drop every texture from VRAM on the change */
    s32 unk_78A0;    /* the constructor clears it; nothing reads it */
};
IOH_CHECK_OFFSET(Map3d, collision_header, 0x5D0);
IOH_CHECK_OFFSET(Map3d, unk_78A0, 0x78A0);

IOH_CHECK_OFFSET(Map3d, type, 0x18);
IOH_CHECK_OFFSET(Map3d, scene, 0x5C4);
IOH_CHECK_OFFSET(Map3d, locators_loaded, 0x5CC);
IOH_CHECK_OFFSET(Map3d, target_triangles, 0x91C);
IOH_CHECK_OFFSET(Map3d, target_names, 0x3E3C);
IOH_CHECK_OFFSET(Map3d, target_count, 0x4ABC);
IOH_CHECK_OFFSET(Map3d, locator_count, 0x7878);
IOH_CHECK_OFFSET(Map3d, locators, 0x788C);
IOH_CHECK_OFFSET(Map3d, objects, 0xB4);
IOH_CHECK_OFFSET(Map3d, banks, 0x5A4);
IOH_CHECK_OFFSET(Map3d, target_header, 0x778);
IOH_CHECK_OFFSET(Map3d, script_header, 0x4AC0);
IOH_CHECK_OFFSET(Map3d, collision_triangles, 0x774);
IOH_CHECK_OFFSET(Map3d, model_count, 0x7890);
IOH_CHECK_OFFSET(Map3d, script_triangles, 0x4C64);
IOH_CHECK_OFFSET(Map3d, script_count, 0x7664);
IOH_CHECK_OFFSET(Map3d, locator_header, 0x76E8);
IOH_CHECK_OFFSET(Map3d, change_map, 0x789C);
IOH_CHECK_SIZE(Map3d, 0x78A4);
IOH_CHECK_SIZE(Map3dLocator, 0x28);

void map3d_position_copy(VecFx32 *dst, VecFx32 *src);

#endif
