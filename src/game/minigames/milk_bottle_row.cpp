/* milk_bottle_row.cpp: the milking minigame's row of milk bottles.
 * The classes are in game/minigames/milk_bottle_row.hpp. */
#include "game/minigames/milk_bottle_row.hpp"

#include "common/sound_labels.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/minigame.hpp"

#include "system/math/random.hpp"
#include "system/sound/sound.hpp"

// --------------------
// TYPES
// --------------------

/* A bottle's place in one of the three layouts. */
struct BottleSlot {
    MilkBottleSize size;
    s32 x;
};

/* A sprite's two files. */
struct SpriteFiles {
    const char *tiles;
    const char *palette;
};

/* An animated cell's four files, in CellHandle::create's order. */
struct FrameFiles {
    const char *tiles;
    const char *cells;
    const char *anims;
    const char *palette;
};

// --------------------
// DATA
// --------------------

/* The three layouts of the bottles. */
static const BottleSlot s_layouts[MILK_ROW_LAYOUTS][MILK_ROW_BOTTLES] = {
    {{MILK_BOTTLE_L, 75}, {MILK_BOTTLE_S, 125}, {MILK_BOTTLE_M, 180}},
    {{MILK_BOTTLE_M, 80}, {MILK_BOTTLE_S, 135}, {MILK_BOTTLE_L, 185}},
    {{MILK_BOTTLE_S, 90}, {MILK_BOTTLE_M, 145}, {MILK_BOTTLE_L, 185}}};

/* The progress stages' ends. */
static const s32 s_stage_ends[MILK_SPEED_STAGES] = {16, 36, 56, 76, 100};

/* The arrow's sprite files. */
static const char *s_arrow_tiles = "triangle.NCBR";
static const char *s_arrow_palette = "triangle.NCLR";

/* The points of a bottle taken, by size. */
static const s32 s_points[MILK_BOTTLE_SIZES] = {
    /* MILK_BOTTLE_L */ 12,
    /* MILK_BOTTLE_M */ 8,
    /* MILK_BOTTLE_S */ 4,
};

/* The frame's files, by the bottle's size: cells, cell bank, animation and palette. */
static FrameFiles s_frame_files[MILK_BOTTLE_SIZES] = {
    /* MILK_BOTTLE_L */ {"FRAME_L.NCBR", "FRAME_L.NCER", "FRAME_L.NANR", "FRAME.NCLR"},
    /* MILK_BOTTLE_M */ {"FRAME_M.NCBR", "FRAME_M.NCER", "FRAME_M.NANR", "FRAME.NCLR"},
    /* MILK_BOTTLE_S */ {"FRAME_S.NCBR", "FRAME_S.NCER", "FRAME_S.NANR", "FRAME.NCLR"}};

/* The bottle's files, by size. */
static SpriteFiles s_milk_files[MILK_BOTTLE_SIZES] = {
    /* MILK_BOTTLE_L */ {"MILK_L.NCBR", "MILK.NCLR"},
    /* MILK_BOTTLE_M */ {"MILK_M.NCBR", "MILK.NCLR"},
    /* MILK_BOTTLE_S */ {"MILK_S.NCBR", "MILK.NCLR"},
};

/* The bottle's x offset from its frame, by size. */
static const s32 s_bottle_x_offsets[MILK_BOTTLE_SIZES] = {
    /* MILK_BOTTLE_L */ 0,
    /* MILK_BOTTLE_M */ 4,
    /* MILK_BOTTLE_S */ 8,
};

/* The frame's width, by the bottle's size: the arrow highlights it within. */
static const s32 s_widths[MILK_BOTTLE_SIZES] = {
    /* MILK_BOTTLE_L */ 22,
    /* MILK_BOTTLE_M */ 30,
    /* MILK_BOTTLE_S */ 54,
};

/* The arrow's speed, by progress stage. */
static const s32 s_speeds[MILK_SPEED_STAGES] = {4, 6, 8, 10, 12};

// --------------------
// FUNCTIONS
// --------------------

MilkBottleRow::MilkBottleRow()
{
    arrow.build_sprite();
    const BottleSlot *layout = s_layouts[rand_range(0, MILK_ROW_LAYOUTS - 1)];
    for (u32 i = 0; i < MILK_ROW_BOTTLES; i++)
        bottles[i].configure(layout[i].size, layout[i].x);
}

MilkBottleRow::~MilkBottleRow()
{
    for (u32 i = 0; i < MILK_ROW_BOTTLES; i++)
        bottles[i].release();
    arrow.release_sprite();
}

bool MilkBottleRow::update()
{
    if (!Minigame::instance()->finished) {
        Minigame::instance()->tick_countdown();
        if (Minigame::instance()->finished)
            Minigame::instance()->next_step();
    }
    arrow.update(this);
    for (u32 i = 0; i < MILK_ROW_BOTTLES; i++)
        bottles[i].update(&arrow);
    post_update();
    return true;
}

void MilkBottleRow::render()
{
    arrow.submit();
    for (u32 i = 0; i < MILK_ROW_BOTTLES; i++)
        bottles[i].render();
}

void *MilkBottleRow::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_BOTTLE_ROW];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void MilkBottleRow::score_press()
{
    if (Minigame::instance()->finished)
        return;
    int best = MILK_BOTTLE_MISS_POINTS;
    u32 best_index;
    for (u32 i = 0; i < MILK_ROW_BOTTLES; i++) {
        int points = bottles[i].score();
        if (best < points) {
            best_index = i;
            best = points;
        }
    }
    Minigame::instance()->advance_progress(best);
    if (Minigame::instance()->finished)
        Minigame::instance()->next_step();
    int x = arrow.get_x();
    if (best > 0) {
        CowMinigame::show_good_icon(x, MILK_ARROW_Y);
        /* the cow's moo by the taken bottle's place in the row, whatever its size */
        switch (best_index) {
        case MILK_ROW_LEFT:
            sound_play(SEQ_COW_MOU, SOUND_VOICE_SE);
            break;
        case MILK_ROW_MIDDLE:
            sound_play(SEQ_COW_MOOU, SOUND_VOICE_SE);
            break;
        case MILK_ROW_RIGHT:
            sound_play(SEQ_COW_MOOUOU, SOUND_VOICE_SE);
            break;
        }
        sound_play(SEQ_COW_MILKTAMARU, SOUND_VOICE_SE);
    } else if (best < 0) {
        CowMinigame::show_bad_icon(x, MILK_ARROW_Y);
        sound_play(SEQ_COW_BAD, SOUND_VOICE_SE);
    }
}

int MilkBottleRow::speed_stage() const
{
    for (u32 i = 0; i < MILK_SPEED_STAGES; i++) {
        if (Minigame::instance()->progress <= s_stage_ends[i])
            return i;
    }
    return 0;
}

int MilkBottleRow::progress_limit()
{
    return MILK_PROGRESS_LIMIT;
}

void MilkBottleRow::post_update()
{
}

BottleArrow::BottleArrow() : x(MILK_ARROW_LEFT), moving_right(1)
{
}

BottleArrow::~BottleArrow()
{
    release_sprite();
}

void BottleArrow::build_sprite()
{
    release_sprite();
    sprite.create(s_arrow_tiles, s_arrow_palette, x, MILK_ARROW_Y, SCENE_UI_LAYER_MIDDLE);
}

void BottleArrow::release_sprite()
{
    sprite.release();
}

void BottleArrow::update(const MilkBottleRow *row)
{
    s32 step = s_speeds[row->speed_stage()];
    if (!moving_right)
        step = -step;
    x += step;
    if (x < MILK_ARROW_LEFT) {
        x = MILK_ARROW_LEFT;
        moving_right = 1;
    }
    if (x > MILK_ARROW_RIGHT) {
        x = MILK_ARROW_RIGHT;
        moving_right = 0;
    }
    sprite.set_pos(x + 5, MILK_ARROW_Y);
}

void BottleArrow::submit()
{
    sprite.submit();
}

int BottleArrow::get_x()
{
    return x;
}

MilkBottle::MilkBottle() : size(MILK_BOTTLE_L), x(0), highlighted(0), claimed(0)
{
}

MilkBottle::~MilkBottle()
{
    release();
}

void MilkBottle::configure(MilkBottleSize size, int x)
{
    this->size = size;
    this->x = x;
    build_frame();
    build_bottle();
}

void MilkBottle::release()
{
    bottle.release();
    frame.release();
}

void MilkBottle::update(const BottleArrow *arrow)
{
    s32 width = s_widths[size];
    s32 left = x - width / 2;
    s32 right = x + width / 2;
    bool over;
    if (left <= arrow->x && arrow->x < right)
        over = true;
    else
        over = false;
    highlighted = over;
    frame.sequence_set(highlighted);
    if (!highlighted)
        claimed = false;
}

void MilkBottle::render()
{
    bottle.submit();
    frame.submit();
}

int MilkBottle::score()
{
    int result = MILK_BOTTLE_MISS_POINTS;
    if (highlighted) {
        /* A second press before the arrow leaves the bottle scores 0, which
         * MilkBottleRow::score_press treats as neither hit nor miss: no icon, no sound, no
         * penalty. */
        if (claimed) {
            result = 0;
        } else {
            claimed = true;
            result = s_points[size];
        }
    }
    return result;
}

void MilkBottle::build_frame()
{
    frame.release();
    const FrameFiles &files = s_frame_files[size];
    frame.create(files.tiles, files.cells, files.anims, files.palette, x, MILK_FRAME_Y,
                 SCENE_UI_LAYER_HIGH);
}

void MilkBottle::build_bottle()
{
    bottle.release();
    const SpriteFiles &files = s_milk_files[size];
    bottle.create(files.tiles, files.palette, x + s_bottle_x_offsets[size], MILK_BOTTLE_Y,
                  SCENE_UI_LAYER_MIDDLE);
}
