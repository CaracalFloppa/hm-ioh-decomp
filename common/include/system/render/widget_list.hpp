/* widget_list.hpp: WidgetList, the cells (Cell, animated 2D pictures) to draw this frame. Their
 * owners add() a cell each frame; the scene calls update, render and clear. BillboardDrawList
 * (system/sprite/billboard_sprite.hpp) is the same for the still pictures. */
#ifndef IOH_WIDGET_LIST_HPP
#define IOH_WIDGET_LIST_HPP

#include "system/sprite/billboard_sprite.hpp"

#include "common/fx.hpp"
#include "common/singleton.h"
#include "common/types.h"

struct Cell;

#define WIDGET_LIST_CAPACITY 256 /* the widget vector's room (reserve) */

/* How far update moves every cell animation on, in animation frames (fx32). */
#define CELL_ANIM_TICK FX32_CONST(2.5)

struct WidgetList : Singleton<WidgetList> {
    WidgetList();
    virtual ~WidgetList();

    void reserve();
    void clear();
    void add(Cell *cell);
    void update();
    void render();
    /* Draw one queued cell through its NitroSystem renderer: the polygon attributes from its
     * alpha and flags, then translate (world-positioned cells add the list's depth offset
     * world_cell_depth_offset), scale, and draw its cell animation or cell. render() calls it
     * for each cell. */
    void draw_cell(Cell *cell);
    void focus_set(const VecFx32 *pos, bool set);

    u8 in_world_scene; /* the cells stand among 3D models, so their depth counts (draw_cell) */
    u32 screen_base_z; /* added to a screen-space cell's depth in a world scene */
    u32 focus_z;       /* the depth the field's cells are sorted around (focus_set) */
    bool has_focus;
    std::vector<Cell *> widgets; /* reserved to WIDGET_LIST_CAPACITY */
};

IOH_CHECK_OFFSET(WidgetList, in_world_scene, 0x04);
IOH_CHECK_OFFSET(WidgetList, screen_base_z, 0x08);
IOH_CHECK_OFFSET(WidgetList, focus_z, 0x0C);
IOH_CHECK_OFFSET(WidgetList, has_focus, 0x10);
IOH_CHECK_OFFSET(WidgetList, widgets, 0x14);
IOH_CHECK_SIZE(WidgetList, 0x20);

#endif
