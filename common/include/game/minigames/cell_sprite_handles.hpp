/* cell_sprite_handles.hpp: the minigames' cell and sprite handles, the classes of
 * src/game/minigames/cell_sprite_handles.cpp. */
#ifndef IOH_CELL_SPRITE_HANDLES_HPP
#define IOH_CELL_SPRITE_HANDLES_HPP

#include "common/types.h"

#include "system/sprite/cell.hpp"
#include "system/sprite/sprite_types.hpp"

/* The depth ranks a handle is created on (the `layer` of create / create_sized), back to front;
 * MinigameScene::ui_layer_z gives each its z. Named by rank: the page background sits far
 * behind, the hand and the text in front. */
enum SceneUiLayer {
    SCENE_UI_LAYER_BACKGROUND = 0, /* z -1000: FullScreenSprite */
    SCENE_UI_LAYER_LOW = 1,        /* z 10: the end button, the board under the milking machine */
    /* z 11: the milking machine, the milk bottles and the arrow, the paw button */
    SCENE_UI_LAYER_MIDDLE = 2,
    SCENE_UI_LAYER_HIGH = 3,   /* z 12: the milk bottles' frames */
    SCENE_UI_LAYER_HIGHER = 4, /* z 13: no handle in the game uses it */
    SCENE_UI_LAYER_TOP = 5,    /* z 20: the hand, the words and their paw, the icons */
    SCENE_UI_LAYER_COUNT
};

/* CellHandle: the owner of one animated cell in the animal minigames (the four files: character,
 * cell bank, animation bank, palette), drawn through the widget list. A member of the touch
 * buttons, the milk bottles, the milking machine, the words and their paw. */
class CellHandle
{
  public:
    CellHandle();
    ~CellHandle(); /* release */

    void create(const char *tiles, const char *cells, const char *anims, const char *palette, int x,
                int y, SceneUiLayer layer);
    void release(); /* frees the cell, keeping its loaded files */
    void submit();  /* add the cell to the widget list */
    void set_pos(int x, int y);
    void sequence_set(int sequence); /* the cell's animation sequence */
    void get_pos(int *x, int *y);
    void check(); /* empty */

    Cell *cell;
};
IOH_CHECK_SIZE(CellHandle, 0x4);

/* SpriteHandle: the owner of one screen sprite in the animal minigames (a member of the sprite
 * effects, the milk bottles and their arrow, the milking board, the petting hand and the
 * full-screen picture). */
class SpriteHandle
{
  public:
    SpriteHandle();
    ~SpriteHandle(); /* release */

    void create(const char *tiles, const char *palette, int x, int y, SceneUiLayer layer);
    void create_sized(const char *tiles, const char *palette, int x, int y, int w, int h,
                      SceneUiLayer layer);
    void release();
    void submit(); /* queue on the billboard draw list */
    void set_pos(int x, int y);
    void set_alpha(int alpha); /* the sprite's alpha, at most 31 */
    void get_pos(int *x, int *y);
    int get_alpha();
    void check(); /* empty */

    CellSprite *sprite;
};
IOH_CHECK_SIZE(SpriteHandle, 0x4);

#endif
