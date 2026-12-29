/* The field HUD: the upper screen during field play, with the minimap, the clock and date, and the
 * stamina and fullness gauges. The developers called all of it MiniMap. The comments call it the
 * HUD, and "minimap" is only the map in it. One instance, g_field_hud, made by MiniMap::open with
 * `new MiniMap` from its own pool g_field_hud_pool. */
#ifndef IOH_MINIMAP_HPP
#define IOH_MINIMAP_HPP

#include "common/object_manager.hpp"
#include "common/types.h"

#include "system/filesystem/xbb_file.hpp"
#include "system/sprite/sprite_types.hpp"

/* MiniMap::landmark_visible: the map's landmarks (the buildings, and the bridges, rocks, mine and
 * boat). The icons are house.knce's 44 animations, all drawn at the screen's center with their own
 * offsets (draw_landmarks). Named from where each one sits on the map (each area's map list,
 * area_of_map, places the ones update_landmarks shows unconditionally) and the stat
 * update_landmarks shows it by. A building with a stage has two icons in one place, the gray roof
 * before it is built (_UNBUILT) and the blue one after; the inn's, mansion's, hotel's, Pierre's and
 * Lanna's houses', the tent's and the Witch Princess's gray ones are never shown. The ranch's first
 * four are always shown and named by their look only (red roof, yellow roof, small blue roof, small
 * red roof): which buildings they are is not established. */
enum MiniMapLandmark {
    MINIMAP_LANDMARK_RANCH_RED_ROOF,
    MINIMAP_LANDMARK_RANCH_YELLOW_ROOF,
    MINIMAP_LANDMARK_RANCH_BLUE_ROOF,
    MINIMAP_LANDMARK_RANCH_SMALL_RED_ROOF,
    MINIMAP_LANDMARK_COOP,
    MINIMAP_LANDMARK_BARN,
    MINIMAP_LANDMARK_GREENHOUSE,
    MINIMAP_LANDMARK_MAKER_SHED,
    MINIMAP_LANDMARK_MIRABELLE_SHOP_UNBUILT,
    MINIMAP_LANDMARK_MIRABELLE_SHOP,
    MINIMAP_LANDMARK_TARO_HOUSE, /* no gray icon of its own */
    MINIMAP_LANDMARK_INN_UNBUILT,
    MINIMAP_LANDMARK_INN,
    MINIMAP_LANDMARK_CHEN_STORE_UNBUILT,
    MINIMAP_LANDMARK_CHEN_STORE,
    MINIMAP_LANDMARK_GANNON_SHOP_UNBUILT,
    MINIMAP_LANDMARK_GANNON_SHOP,
    MINIMAP_LANDMARK_MANSION_UNBUILT,
    MINIMAP_LANDMARK_MANSION,
    MINIMAP_LANDMARK_PIERRE_HOUSE_UNBUILT,
    MINIMAP_LANDMARK_PIERRE_HOUSE,
    MINIMAP_LANDMARK_CAFE_UNBUILT,
    MINIMAP_LANDMARK_CAFE,
    MINIMAP_LANDMARK_DINER_UNBUILT,
    MINIMAP_LANDMARK_DINER,
    MINIMAP_LANDMARK_HOTEL_UNBUILT,
    MINIMAP_LANDMARK_HOTEL,
    MINIMAP_LANDMARK_LANNA_HOUSE_UNBUILT,
    MINIMAP_LANDMARK_LANNA_HOUSE,
    MINIMAP_LANDMARK_TENT_UNBUILT,
    MINIMAP_LANDMARK_TENT, /* the jungle's one building (MAP_TENT_ROOM) */
    MINIMAP_LANDMARK_DENNY_HOUSE_UNBUILT,
    MINIMAP_LANDMARK_DENNY_HOUSE,
    MINIMAP_LANDMARK_CHURCH_UNBUILT,
    MINIMAP_LANDMARK_CHURCH,
    MINIMAP_LANDMARK_WITCH_PRINCESS_HOUSE_UNBUILT,
    MINIMAP_LANDMARK_WITCH_PRINCESS_HOUSE, /* the forest's other building (MAP_WITCH_ROOM) */
    MINIMAP_LANDMARK_MINE,                 /* the cave mouth on the mountain */
    MINIMAP_LANDMARK_BRIDGE_C,
    /* the rock on the way to the rice area, until STAT_RICE_PADDY_FOUND */
    MINIMAP_LANDMARK_RICE_PADDY_ROCK,
    MINIMAP_LANDMARK_BRIDGE_A,
    MINIMAP_LANDMARK_BRIDGE_B,
    MINIMAP_LANDMARK_BOAT,        /* at the beach's jetty, once Mark or Chelsea has come */
    MINIMAP_LANDMARK_GANNON_ROCK, /* the rock in town, while Gannon has not come */
    MINIMAP_LANDMARK_COUNT
};

/* area_of_map: the map's areas the inhabitants' icons gather in, each around its own center
 * (place_inhabitant_icons), by area map (MAP_MOUNTAINTOP_AREA ..) with the rooms inside it. */
enum MiniMapArea {
    MINIMAP_AREA_MOUNTAINTOP,
    MINIMAP_AREA_MOUNTAIN, /* and the mines */
    MINIMAP_AREA_FOREST,   /* the church, the Witch Princess's house */
    MINIMAP_AREA_WEST_TOWN,
    MINIMAP_AREA_EAST_TOWN,
    MINIMAP_AREA_BEACH,
    MINIMAP_AREA_JUNGLE,
    MINIMAP_AREA_MEADOW,
    MINIMAP_AREA_RANCH, /* the ranch */
    MINIMAP_AREA_RICE_FIELD,
    MINIMAP_AREA_COUNT
};

/* The roads set_road_colors paints (STAT_ROAD_FROM_RANCH_STAGE ..), in its order. */
enum MiniMapRoad {
    MINIMAP_ROAD_FROM_RANCH,
    MINIMAP_ROAD_WEST_TOWN_MAIN,
    MINIMAP_ROAD_TO_BEACH,
    MINIMAP_ROAD_AT_REGIS,
    MINIMAP_ROAD_PIERRE_INN,
    MINIMAP_ROAD_AT_INN,
    MINIMAP_ROAD_CAFE_DINER,
    MINIMAP_ROAD_TO_MEADOW,
    MINIMAP_ROAD_COUNT
};

/* MiniMap::sprites, by what init_sprites attaches: the date's two digits (date_counter), the
 * inhabitants' icons and the festival badge (mapchara_icon), the gauges' two caps (ps_gauge), the
 * landmarks (house). */
#define MINIMAP_SPRITE_DATE 0
#define MINIMAP_SPRITE_INHABITANTS 2
#define MINIMAP_INHABITANT_ICONS                                                                   \
    31 /* MiniMap::inhabitant_icons: one per inhabitant id from NPC_MARK, one spare */
#define MINIMAP_SPRITE_FESTIVAL_BADGE (MINIMAP_SPRITE_INHABITANTS + MINIMAP_INHABITANT_ICONS)
#define MINIMAP_FESTIVAL_BADGE_ICON 30 /* the badge's mapchara_icon animation: the spare icon's */
#define MINIMAP_SPRITE_GAUGE_CAPS (MINIMAP_SPRITE_FESTIVAL_BADGE + 1)
#define MINIMAP_SPRITE_LANDMARKS (MINIMAP_SPRITE_GAUGE_CAPS + 2)
#define MINIMAP_SPRITE_COUNT (MINIMAP_SPRITE_LANDMARKS + MINIMAP_LANDMARK_COUNT)
#define MINIMAP_BG_PARTS 75 /* MiniMap::bg_parts: MiniMap0's first 75 files, the HUD's BG parts */

/* An inhabitant's icon: its screen position and whether it is shown this frame. */
struct InhabitantIcon {
    s16 x;
    s16 y;
    s8 visible; /* placed this frame: draw_inhabitant_icons draws it */
};
IOH_CHECK_OFFSET(InhabitantIcon, x, 0x00);
IOH_CHECK_OFFSET(InhabitantIcon, y, 0x02);
IOH_CHECK_OFFSET(InhabitantIcon, visible, 0x04);
IOH_CHECK_SIZE(InhabitantIcon, 0x06);

/* The HUD object: an ObjectNode with one more virtual, build_parts, which the constructor calls. */
struct MiniMap : ObjectNode {
    MiniMap();
    virtual ~MiniMap();
    virtual bool update();                  /* sub BG mode, always 1 */
    virtual void render();                  /* clock, gauges, icons */
    virtual void vblank();                  /* BG uploads, gauge windows */
    virtual void build_parts();             /* inhabitants, landmarks, road colors, badge */
    static void *operator new(size_t size); /* from g_field_hud_pool */
    static MiniMap *open();                 /* made on first use, then the sub screen set again */

    void load_gfx(); /* MiniMap0_<lang>.bin, MiniMap1.bin */
    void release_gfx0();
    void load_bg(); /* sub BG0/BG1, the 75 parts */
    void release_bg();
    void set_gauge_windows();
    void init_sprites(); /* the sub OBJ layer */
    void hide_sprites();
    void flush_sub_oam();
    void draw_clock(); /* date, clock, weather */
    void tick_gauges();
    void draw_gauge(int value, int max, u8 gauge);
    int gauge_cell_tile(int cell, int fill, int max, u8 gauge);
    int gauge_cap_frame(int fill, int max);
    void draw_landmarks();
    void draw_inhabitant_icons();
    void draw_festival_badge();
    void blit_part(u8 *cell, int x, int y, int w, int h); /* blit into BG1 */
    void clear_block(int x, int y, int w, int h);         /* BG1 clear */
    void submit_sprite(int x, int y, ObjStream *sprite);
    int area_of_map(int map);
    /* `id` is an NpcId. */
    int inhabitant_map(int id);
    void place_inhabitant_icons();
    void update_landmarks();
    void set_road_colors();
    void update_festival_badge();

    u8 *gfx[2];             /* MiniMap0_<lang>.bin, MiniMap1.bin, loaded whole */
    XbbTable *gfx_table[2]; /* their XBB tables; [0] and its file are
                                                   * released once the sprites are built */
    u8 *bg_parts[MINIMAP_BG_PARTS];
    ObjStream sprites[MINIMAP_SPRITE_COUNT];
    s32 gauge_cap_x[2]; /* the stamina and fullness bars' cap x */
    s16 stamina_display;
    s16 fullness_display;
    InhabitantIcon inhabitant_icons[MINIMAP_INHABITANT_ICONS];
    u8 landmark_visible[MINIMAP_LANDMARK_COUNT];
    bool festival_badge_visible;
};
IOH_CHECK_OFFSET(MiniMap, gfx, 0x14);
IOH_CHECK_OFFSET(MiniMap, gfx_table, 0x1C);
IOH_CHECK_OFFSET(MiniMap, bg_parts, 0x24);
IOH_CHECK_OFFSET(MiniMap, sprites, 0x150);
IOH_CHECK_OFFSET(MiniMap, gauge_cap_x, 0x12D0);
IOH_CHECK_OFFSET(MiniMap, stamina_display, 0x12D8);
IOH_CHECK_OFFSET(MiniMap, fullness_display, 0x12DA);
IOH_CHECK_OFFSET(MiniMap, inhabitant_icons, 0x12DC);
IOH_CHECK_OFFSET(MiniMap, landmark_visible, 0x1396);
IOH_CHECK_OFFSET(MiniMap, festival_badge_visible, 0x13C2);
IOH_CHECK_SIZE(MiniMap, 0x13C4);

extern MiniMap *g_field_hud;
void hud_pool_release(void);
void hud_pool_update(void);
void hud_pool_render(void);
void hud_pool_vblank(void);

#endif
