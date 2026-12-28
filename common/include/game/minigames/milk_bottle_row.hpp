/* milk_bottle_row.hpp: the classes of src/game/minigames/milk_bottle_row.cpp: the milking
 * minigame's row of milk bottles. */
#ifndef IOH_MILK_BOTTLE_ROW_HPP
#define IOH_MILK_BOTTLE_ROW_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"

#include "system/objects/object_node.hpp"

class MilkBottleRow;

/* BottleArrow: the triangle that slides along the row and back, at the speed of the minigame's
 * progress stage. */
class BottleArrow
{
  public:
    BottleArrow();
    ~BottleArrow();
    void build_sprite(); /* triangle.NCBR at (x, MILK_ARROW_Y) */
    void release_sprite();
    void update(const MilkBottleRow *row); /* slide, bounce at the ends */
    void submit();
    int get_x();

    SpriteHandle sprite;
    s32 x;
    u8 moving_right;
};
IOH_CHECK_OFFSET(BottleArrow, x, 0x04);
IOH_CHECK_OFFSET(BottleArrow, moving_right, 0x08);
IOH_CHECK_SIZE(BottleArrow, 0xC);

/* A milk bottle's size (MilkBottle::size). */
enum MilkBottleSize { MILK_BOTTLE_L, MILK_BOTTLE_M, MILK_BOTTLE_S, MILK_BOTTLE_SIZES };
/* The row's bottles, left to right (every layout's x grow along the row). */
enum MilkRowBottle { MILK_ROW_LEFT, MILK_ROW_MIDDLE, MILK_ROW_RIGHT, MILK_ROW_BOTTLES };
#define MILK_ROW_LAYOUTS 3
#define MILK_SPEED_STAGES 5
#define MILK_PROGRESS_LIMIT 100 /* the progress that finishes the minigame (s_stage_ends' last) */
#define MILK_BOTTLE_MISS_POINTS (-12) /* the press hit no bottle (MilkBottle::score) */
/* The row's heights on the screen: the arrow (and the good / bad icon over it), the bottles'
 * frames, the bottles. */
#define MILK_ARROW_Y 146
#define MILK_FRAME_Y 172
#define MILK_BOTTLE_Y 169
/* The ends the arrow turns back at. */
#define MILK_ARROW_LEFT 48
#define MILK_ARROW_RIGHT 208

/* MilkBottle: one milk bottle of the row: its frame (a cell), its picture (a sprite), its size
 * (MilkBottleSize) and x. The arrow over it highlights it; a press while highlighted scores
 * once. */
class MilkBottle
{
  public:
    MilkBottle();
    ~MilkBottle();
    void configure(int size, int x);
    void release();
    void update(const BottleArrow *arrow); /* the highlight */
    void render();
    int score();         /* MILK_BOTTLE_MISS_POINTS when not highlighted, 0 when claimed */
    void build_frame();  /* the frame cell */
    void build_bottle(); /* the bottle's sprite */

    CellHandle frame;
    SpriteHandle bottle;
    s32 size;
    s32 x;
    u8 highlighted;
    bool claimed;
};
IOH_CHECK_OFFSET(MilkBottle, bottle, 0x04);
IOH_CHECK_OFFSET(MilkBottle, size, 0x08);
IOH_CHECK_OFFSET(MilkBottle, x, 0x0C);
IOH_CHECK_OFFSET(MilkBottle, highlighted, 0x10);
IOH_CHECK_OFFSET(MilkBottle, claimed, 0x11);
IOH_CHECK_SIZE(MilkBottle, 0x14);

/* The row's three bottles, a FixedArray<MilkBottle> held in the row. */
class MilkBottleArray : public FixedArray<MilkBottle>
{
  public:
    virtual bool empty() const
    {
        return false;
    }
    virtual const MilkBottle &operator[](u32 i) const
    {
        return entries[i];
    }
    virtual MilkBottle &operator[](u32 i)
    {
        return entries[i];
    }
    virtual u32 size() const
    {
        return ARRAY_COUNT(entries);
    }
    virtual MilkBottle *end()
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual const MilkBottle *end() const
    {
        return entries + ARRAY_COUNT(entries);
    }
    virtual MilkBottle *begin()
    {
        return entries;
    }
    virtual const MilkBottle *begin() const
    {
        return entries;
    }

    MilkBottle entries[MILK_ROW_BOTTLES];
};
IOH_CHECK_SIZE(MilkBottleArray, 0x40);

/* MilkBottleRow: the milking minigame's row of three milk bottles (one of three random layouts)
 * under a sliding arrow; a press on the button (PawButtonNode) scores the highlighted one. */
class MilkBottleRow : public ObjectNode
{
  public:
    MilkBottleRow();
    virtual ~MilkBottleRow();
    virtual bool update();
    virtual void render();
    static void *operator new(size_t size); /* a block of COW_POOL_BOTTLE_ROW */
    void score_press(); /* score the highlighted bottle: the progress, the icon and the sound */
    int speed_stage() const;     /* the progress's stage, 0..4 (s_stage_ends) */
    static int progress_limit(); /* MILK_PROGRESS_LIMIT */
    void post_update();          /* empty */

    BottleArrow arrow;
    MilkBottleArray bottles;
};
IOH_CHECK_OFFSET(MilkBottleRow, arrow, 0x14);
IOH_CHECK_OFFSET(MilkBottleRow, bottles, 0x20);
IOH_CHECK_SIZE(MilkBottleRow, 0x60);

#endif
