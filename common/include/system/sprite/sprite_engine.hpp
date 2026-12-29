/* sprite_engine.hpp: the header of src/system/sprite/sprite_engine.cpp. */
#ifndef IOH_SPRITE_ENGINE_HPP
#define IOH_SPRITE_ENGINE_HPP

#include <nitro/gx/g2_oam.h>

#include "system/sprite/sprite_types.hpp"

/* A layer list node (SpriteLayerState.nodes): one sprite_layer_submit call. */
struct SpriteNode {
    s32 unk_00; /* no code touches it */
    SpriteNode *next;
    s16 x; /* pixels */
    s16 y;
    ObjStream *obj;
    u16 key; /* the list is sorted by it, highest first */
};

IOH_CHECK_OFFSET(SpriteNode, next, 0x04);
IOH_CHECK_OFFSET(SpriteNode, x, 0x08);
IOH_CHECK_OFFSET(SpriteNode, obj, 0x0C);
IOH_CHECK_OFFSET(SpriteNode, key, 0x10);
IOH_CHECK_SIZE(SpriteNode, 0x14);

/* One of the three layers: a sorted singly linked list behind a sentinel node (key 0), and
 * `head`, a node near the middle where sprite_layer_submit starts its search (before_head_count
 * nodes before it, after_head_count from it on). */
struct SpriteLayer {
    SpriteNode sentinel;
    SpriteNode *head;
    u16 before_head_count;
    u16 after_head_count;
};

IOH_CHECK_OFFSET(SpriteLayer, head, 0x14);
IOH_CHECK_OFFSET(SpriteLayer, before_head_count, 0x18);
IOH_CHECK_OFFSET(SpriteLayer, after_head_count, 0x1A);
IOH_CHECK_SIZE(SpriteLayer, 0x1C);

/* A .knch file's character block, after the file's magic (KnchFile). */
struct ObjCharBlock {
    u32 size;        /* the block's size: the file's, less its magic */
    u16 data_offset; /* the characters, from the block's start */
    u16 data_size;
};

/* A .knch file: the magic "KnCH", then its character block (sprite_obj_vram_upload). */
struct KnchFile {
    char magic[4];
    ObjCharBlock block;
};
IOH_CHECK_OFFSET(KnchFile, block, 4);

/* A .knce file: the magic "KnCE", then its three banks back to back, each found from the size of
 * the one before: the animations (here), the cells and the characters (ObjStream::attach). */
struct KnceFile {
    char magic[4];
    ObjStreamBank anims;
};
IOH_CHECK_OFFSET(KnceFile, anims, 4);

/* A screen rectangle in 20.12 fixed point. */
struct SpriteRect {
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
};

/* The engines a mask names (sprite_oam_shadow_flush, sprite_obj_vram_offset_set / _get); one
 * engine's bit is also its number (sprite_screen_configure, sprite_obj_vram_upload's engine). */
enum SpriteEngineMask { SPRITE_ENGINE_MAIN = 0x01, SPRITE_ENGINE_SUB = 0x02 };

/* The layers' state: the node pool, the three layers, the visible area and the OAM they drain
 * into. */
struct SpriteLayerState {
    u16 node_count;
    SpriteNode nodes[127];
    SpriteLayer layers[3];
    SpriteRect bounds; /* sprite_layer_bounds_set */
    SpriteRect view;   /* bounds scrolled by sprite_view_scroll_set */
    s32 scroll_x;      /* pixels */
    s32 scroll_y;
    GXOamAttr *oam; /* the next free entry (sprite_screen_configure) */
    s32 oam_left;
    u32 obj_vram; /* HW_OBJ_VRAM or HW_DB_OBJ_VRAM */
    SpriteEngineMask engine;
    s16 char_shift; /* sprite_obj_char_shift_get */
    s32 obj_vram_offset[2];
    u32 unk_a88; /* no code touches it */
};

IOH_CHECK_OFFSET(SpriteLayerState, layers, 0x9F0);
IOH_CHECK_OFFSET(SpriteLayerState, bounds, 0xA44);
IOH_CHECK_OFFSET(SpriteLayerState, char_shift, 0xA7C);
IOH_CHECK_OFFSET(SpriteLayerState, obj_vram_offset, 0xA80);
IOH_CHECK_SIZE(SpriteLayerState, 0xA8C);

/* The 32-byte character units of one OBJ by (attr0 >> 13) * 4 + (attr1 >> 14): [shape][color
 * mode][size]. */
extern const u16 obj_char_units[24];
extern GXOamAttr main_oam_shadow[4];
extern GXOamAttr sub_oam_shadow[96];
extern SpriteLayerState g_sprite_layer_state;

int sprite_obj_vram_upload(char *knch, SpriteEngineMask engine, int offset, ObjStream *owner);
void sprite_layer_reset(void);
void sprite_layer_bounds_set(int left, int top, int right, int bottom);
void sprite_screen_configure(GXOamAttr *oam, int count, SpriteEngineMask engine);
void sprite_view_scroll_set(int x, int y);
void sprite_layer_submit(int index, unsigned int key, int x, int y, ObjStream *stream);
void sprite_layer_drain(void);

void sprite_oam_shadow_flush(int engines);
void sprite_oam_shadow_clear(int dmaNo);
GXOamAttr *sprite_packet_emit(GXOamAttr *oam, int x, int y, ObjStream *stream);
void sprite_obj_vram_offset_set(int engines, int value);
int sprite_obj_vram_offset_get(unsigned int engines);
void sprite_char_transfer_queue(void *source, void *destination, int size);

#endif
