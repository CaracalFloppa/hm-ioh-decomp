/* The field menu's icon bar: the player's touch menu at the side edge of the lower screen, a tab
 * (the "return" button) and four row buttons that slide in and out together. Built by the player
 * constructor (PlayerUser::PlayerUser, PlayerUser.menu_icon) and driven by the player's ticker
 * (PlayerUser.cpp).
 *
 * MenuRegion is the touch-region base: a sliding offset, a touch rectangle in
 * 20.12 fixed point and the press/hold/release tests against it. Its destructor is empty.
 *
 * The touch rectangle is a RegionBox (common/region_box.hpp). */
#ifndef IOH_PLAYER_MENU_ICON_H
#define IOH_PLAYER_MENU_ICON_H

#include "common/region_box.hpp"
#include "common/types.h"

#include "system/sprite/cell.hpp"

/* The field menu's rows (PlayerMenuIcon::rows: the buttons that slide in beside the tab), by what
 * PlayerUser::menu_row_dispatch does with a touched one. */
enum PlayerMenuRow {
    PLAYER_MENU_ROW_DIARY, /* SCENE_DIARY (save or load) */
    PLAYER_MENU_ROW_RUCKSACK,
    PLAYER_MENU_ROW_ASSETS, /* SCENE_SHISAN_MAIN */
    PLAYER_MENU_ROW_SIDE,   /* move the bar to the other screen edge (PLAYER_MENU_FLIP_OUT) */
    PLAYER_MENU_ROW_COUNT
};

/* MenuRegion::state: the region's slide. */
enum MenuRegionState {
    MENU_REGION_SLIDING_IN,
    MENU_REGION_SLIDING_OUT,
    MENU_REGION_IN,
    MENU_REGION_OUT
};

/* PlayerMenuIcon::state: open and close on the tab, or the move to the other edge. */
enum PlayerMenuState {
    PLAYER_MENU_IDLE,     /* the tab opens and closes the rows */
    PLAYER_MENU_FLIP_OUT, /* everything slides out */
    /* once out: the UI orientation flips, everything slides in on the other side */
    PLAYER_MENU_FLIP_IN,
    PLAYER_MENU_FLIP_SETTLE /* back to idle once the rows are in */
};

class PlayerUser;
struct FieldScene;

class MenuRegion
{
  public:
    MenuRegion(int width, int height);
    virtual ~MenuRegion()
    {
    }

    void set_rect(int left, int top);
    void set_left(int left);
    bool press_check();   /* touch went down inside */
    bool hold_check();    /* touch held inside */
    bool release_check(); /* touch released inside */
    void place_cell(Cell *cell, int x, int y, u16 sequence, u8 alpha);
    void button_update(); /* pressed follows the touch */
    void play_sound(int id);

    /* Whether the region is sliding. */
    bool sliding() const
    {
        bool hit = true;

        if (state != MENU_REGION_SLIDING_IN && state != MENU_REGION_SLIDING_OUT)
            hit = false;
        return hit;
    }

    s8 pressed;
    s32 state;      /* MenuRegionState */
    s8 delay;       /* frames before the slide starts */
    float slide;    /* the slide offset in pixels */
    RegionBox rect; /* the touch rectangle */
    s32 width;
    s32 height;
};
IOH_CHECK_OFFSET(MenuRegion, pressed, 0x04);
IOH_CHECK_OFFSET(MenuRegion, state, 0x08);
IOH_CHECK_OFFSET(MenuRegion, slide, 0x10);
IOH_CHECK_OFFSET(MenuRegion, rect, 0x14);
IOH_CHECK_OFFSET(MenuRegion, height, 0x2C);

/* The tab: 40 x 24 pixels. */
class FieldMenuTab : public MenuRegion
{
  public:
    FieldMenuTab(const u8 *gfx);
    virtual ~FieldMenuTab();

    void build_cell(const u8 *gfx);
    void update();
    void set_side(int right);
    void slide_in(s8 delay);  /* from MENU_REGION_OUT */
    void slide_out(s8 delay); /* from MENU_REGION_IN */
    void deactivate();

    s8 active;
    Cell *cell;
};
IOH_CHECK_OFFSET(FieldMenuTab, active, 0x30);
IOH_CHECK_SIZE(FieldMenuTab, 0x38);

/* A FieldMenuRowButton's four cells (build_cells: menu_icon01 twice, menu_icon02, menu_icon03): the
 * button, the pressed overlay drawn over it, the row's label and its icon (their sequence is the
 * row; the side row has no icon, and its label is one sequence further in the left-handed
 * layout). */
enum FieldMenuRowCell {
    ROW_CELL_BUTTON,
    ROW_CELL_PRESSED,
    ROW_CELL_LABEL,
    ROW_CELL_ICON,
    ROW_CELL_COUNT
};

/* A row button: 104 x 32 pixels, four cells (FieldMenuRowCell). */
class FieldMenuRowButton : public MenuRegion
{
  public:
    FieldMenuRowButton(int index, const u8 *gfx);
    virtual ~FieldMenuRowButton();

    void build_cells(const u8 *gfx);
    void update();
    void set_side(int right);
    void slide_in(s8 delay);  /* from MENU_REGION_OUT */
    void slide_out(s8 delay); /* from MENU_REGION_IN */
    void snap_out();

    s8 index;
    Cell *cells[ROW_CELL_COUNT];
};
IOH_CHECK_OFFSET(FieldMenuRowButton, index, 0x30);
IOH_CHECK_SIZE(FieldMenuRowButton, 0x44);

/* The icon bar. */
class PlayerMenuIcon
{
  public:
    PlayerMenuIcon(FieldScene *scene, PlayerUser *player);
    virtual ~PlayerMenuIcon();

    void load_gfx();
    void release_gfx();
    void update();
    void animate();
    int touched_row();
    void close();
    void play_sound(int id);
    bool is_active();

    s32 state; /* PlayerMenuState */
    FieldScene *scene;
    PlayerUser *player;
    u8 *gfx; /* the menu's .bin of pictures, by language */
    FieldMenuTab *tab;
    FieldMenuRowButton *rows[PLAYER_MENU_ROW_COUNT];
    s8 row_pressed[PLAYER_MENU_ROW_COUNT];
    s8 busy;
};
IOH_CHECK_OFFSET(PlayerMenuIcon, gfx, 0x10);
IOH_CHECK_OFFSET(PlayerMenuIcon, rows, 0x18);
IOH_CHECK_OFFSET(PlayerMenuIcon, busy, 0x2C);
IOH_CHECK_SIZE(PlayerMenuIcon, 0x30);

#endif
