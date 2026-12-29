/* The player's sprite: the motion files, their cells, and the cell on the screen. */
#ifndef IOH_PLAYERMOTION_HPP
#define IOH_PLAYERMOTION_HPP

#include <nitro/os/common/tick.h>

#include "common/types.h"

#include "game/animals/actor_shadow.hpp"
#include "game/field/ground.hpp"

#include "game/player/motion.hpp"
#include "system/filesystem/File.hpp"

struct XbbTable;

/* The player's motion files. Their animations are numbered through all files in this order
 * (PlayerAnim). */
enum PlayerMotionFile {
    PLAYER_MOTION_BASE, /* boy1: walking, running, eating, throwing ... */
    PLAYER_MOTION_AXE,
    PLAYER_MOTION_FISHING_ROD,
    PLAYER_MOTION_HAMMER,
    PLAYER_MOTION_HOE,
    PLAYER_MOTION_HORSE,
    PLAYER_MOTION_RAISE, /* boy_raise: holding something up */
    PLAYER_MOTION_SICK,
    PLAYER_MOTION_SICKLE,
    PLAYER_MOTION_ANIMAL_DRUG, /* Animal Medicine */
    PLAYER_MOTION_BELL,
    PLAYER_MOTION_BRUSH,
    PLAYER_MOTION_CATTLE_SEED, /* Cow Miracle Potion */
    PLAYER_MOTION_HAIR_CLIP,   /* Clipper */
    PLAYER_MOTION_MILK_MACHINE,
    PLAYER_MOTION_SEED,
    PLAYER_MOTION_SHEEP_SEED, /* Sheep Miracle Potion */
    PLAYER_MOTION_WATERING_CAN,
    PLAYER_MOTION_COUNT,
};
#define PLAYER_ANIM_CELL_COUNT 61 /* the cells of all motion files: PLAYER_ANIM_COUNT */

/* The steps of loading a motion; load_step runs one a frame. */
enum MotionLoadStep {
    MOTION_LOAD_START,
    MOTION_LOAD_OPEN,
    MOTION_LOAD_READ,  /* the file is being read */
    MOTION_LOAD_BUILD, /* the file is read: make the cells */
    MOTION_LOAD_DONE,
};

/* PlayerMotion::set_motion's and set_cell's results. */
enum MotionResult {
    MOTION_STARTED = 1,       /* the load started, the cell is shown */
    MOTION_BUSY = -1,         /* a motion is still loading */
    MOTION_OUT_OF_RANGE = -2, /* set_motion: no such motion; set_cell: past the motion's cells */
    /* set_motion: the motion is already loaded; set_cell: there is no such cell */
    MOTION_UNCHANGED = -3,
};

struct Cell;

/* The player's sprite: the base motion's cells, those of one more motion, and the cell on the
 * screen. */
struct PlayerMotion {
    PlayerMotion();
    virtual ~PlayerMotion();
    void cells_layer_update(int over_horse);
    void cells_place(VecFx32 *pos);
    void load_step();
    MotionResult set_motion(int motion);
    MotionResult set_cell(int animation, int sequence);
    int cell_sequence_set(int sequence);
    void release_base_motion();
    void release_motion();
    bool active_cell_animating();
    void active_cell_submit();
    bool load_start();
    bool motion_file_open();
    bool motion_file_poll();
    bool build_cells();
    int motion_cell_count(int motion);
    int cell_base_index();
    void cell_set(int index, struct Cell *value);
    struct Cell *cell_get(int index);
    int largest_cell_get(int index);
    void cells_rebuild(XbbTable *table);
    void cells_create(XbbTable *table);
    void cells_vram_create(XbbTable *unused);
    void cells_anims_load(XbbTable *table);
    void cells_palette_load(XbbTable *table, int palette);
    void cells_animation_create();
    void *cell_data(XbbTable *table, int index, MotionCellFile file);
    int cell_data_size(XbbTable *table, int index, MotionCellFile file);
    int cell_file_index(XbbTable *unused, int index, MotionCellFile file);
    void active_cell_pause(bool paused);

    File base_motion_file;
    u8 *base_motion_data; /* PLAYER_MOTION_BASE's file, in the scratch area */
    File motion_file;
    u8 *motion_data;          /* the loaded motion's file, in the heap */
    struct Cell *active_cell; /* the cell on the screen */
    ActorShadow shadow;
    struct Cell
        *cells[PLAYER_ANIM_CELL_COUNT]; /* every motion's; 0 while its motion is not loaded */
    /* by motion: the cell with the most tiles owns the VRAM block */
    s32 largest_cell[PLAYER_MOTION_COUNT];
    s32 unk_1EC; /* set by the constructor, never read, like unk_1F0 */
    s32 unk_1F0;
    s32 motion;    /* the loaded one besides the base motion, 0 for none */
    s32 cell_base; /* the index of its first cell in cells[] */
    s32 cell_count;
    s32 anim; /* the PlayerAnim on the screen */
    MotionLoadStep load_state;
    u8 unk_208[8];     /* no code touches these bytes */
    OSTick load_ticks; /* how long the last build_cells took */
};

IOH_CHECK_OFFSET(PlayerMotion, base_motion_file, 0x04);
IOH_CHECK_OFFSET(PlayerMotion, base_motion_data, 0x50);
IOH_CHECK_OFFSET(PlayerMotion, motion_file, 0x54);
IOH_CHECK_OFFSET(PlayerMotion, shadow, 0xA8);
IOH_CHECK_OFFSET(PlayerMotion, cells, 0xB0);
IOH_CHECK_OFFSET(PlayerMotion, largest_cell, 0x1A4);
IOH_CHECK_OFFSET(PlayerMotion, motion, 0x1F4);
IOH_CHECK_OFFSET(PlayerMotion, load_state, 0x204);
IOH_CHECK_OFFSET(PlayerMotion, load_ticks, 0x210);
IOH_CHECK_SIZE(PlayerMotion, 0x218);

/* The cells of each motion, by motion + 1; the first number is 0. */
extern const int player_motion_cell_counts[PLAYER_MOTION_COUNT + 1];
/* The motion files, the boy's and the girl's. */
extern const char *player_motion_boy_paths[PLAYER_MOTION_COUNT];
extern const char *player_motion_girl_paths[PLAYER_MOTION_COUNT];

#endif
