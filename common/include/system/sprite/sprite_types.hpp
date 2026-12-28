/* sprite_types.hpp: the two kinds of sprite. CellSprite is one still textured quad of the main
 * screen's 3D engine (sprite.cpp; system/sprite/sprite.hpp makes them); ObjStream is a played
 * animation of the sub screen's hardware sprites (sprite_engine.cpp;
 * system/sprite/sprite_engine.hpp holds the sprite layers). A Cell (system/sprite/cell.hpp) is
 * an animated picture of several sprites. */
#ifndef IOH_SPRITE_TYPES_HPP
#define IOH_SPRITE_TYPES_HPP

#include <nnsys/g2d/g2d_Image.h>

#include "common/fx.hpp"
#include "common/types.h"

/* A .knce block (ObjStream::attach): a 4-byte header, then u16 offsets from the block's start,
 * one per entry (ObjStream::anim_at, ObjStream::cell_at). */
struct ObjStreamBank {
    u32 size; /* ObjStream::attach steps over it to the next block */
    u16 offsets[1];
};
#define OBJ_STREAM_BANK_HEADER 4 /* the size word: a bank of this size holds nothing */

/* One record of an animation: ObjStream::select_record copies its length and id. */
struct ObjStreamRecord {
    u16 length; /* the frames it shows */
    u16 id;     /* the cell sprite_packet_emit draws (ObjStream::cell_at) */
};

/* An animation, the entry ObjStream::anim_at returns. */
struct ObjStreamAnim {
    u8 end_mode;       /* an ObjStreamEndMode */
    u8 restart_record; /* ObjStream::restart selects it */
    u16 count;         /* ObjStream::advance stops or restarts after it */
    ObjStreamRecord records[1];
};

/* An animation's end_mode, the ObjStream::state it plays in: what ObjStream::advance does after the
 * last record. */
enum ObjStreamEndMode {
    OBJ_STREAM_END_STOP,    /* stop */
    OBJ_STREAM_END_RESTART, /* restart at restart_record */
    OBJ_STREAM_END_HOLD,    /* stay on the last record */
    OBJ_STREAM_END_HOLD_3,  /* the same as OBJ_STREAM_END_HOLD */
    OBJ_STREAM_ATTACHED = 5 /* attach's state, before init picks an animation */
};

/* ObjStream::playback's bit. */
enum ObjStreamPlayback {
    OBJ_STREAM_PLAYING = 0x01 /* init starts the animation, stop ends it (inactive tests it) */
};

/* ObjStream::display: bit 0 shows the stream (sprite_layer_submit leaves it out otherwise); bits
 * 1..2 are its OAM entries' mode (sprite_packet_emit: attr0 bits 10..11, GX_OAM_ATTR01_MODE_MASK).
 * attach sets OBJ_STREAM_SHOWN. */
enum ObjStreamDisplay { OBJ_STREAM_SHOWN = 0x01, OBJ_STREAM_OAM_MODE = 0x06 };

/* ObjStream::oam_effect: bits 0..4 go to its OAM entries' attr1 bits 9..13 (the rotation / scaling
 * parameter, or the flips), bits 6..7 to attr0 bits 8..9 (rotation / scaling on, double size:
 * GX_OAM_ATTR01_RSENABLE_MASK) (sprite_packet_emit). attach clears it; nothing else writes it. */
#define OBJ_STREAM_EFFECT_RS_ENABLE 0xC0

/* Streamed OBJ animation object: attach clears it and points it at a .knce
 * file, init picks one of its animations, advance plays it. The Sub* screens
 * hold arrays of them. */
struct ObjStream {
    ObjStreamBank *cells; /* attach: the .knce's second block */
    ObjStreamBank *anims; /* attach: the .knce's first block; anim_at */
    /* attach: the .knce's third block, characters sprite_packet_emit queues for OBJ VRAM.
     * Nothing reads that queue: a file with characters of its own would draw whatever is in VRAM
     * (the game's files carry none). */
    ObjStreamBank *chars;
    ObjStreamAnim *anim; /* init: the selected animation */
    u8 playback;         /* ObjStreamPlayback: OBJ_STREAM_PLAYING (init sets it, stop clears it) */
    u8 display;          /* ObjStreamDisplay bits: attach sets OBJ_STREAM_SHOWN */
    /* The OAM entries' palette number and priority (sprite_packet_emit: attr2 bits 12..15 and
     * 10..11); attach leaves them to the screens (SubVChatRoom's member marks take palette 1,
     * priority 1). */
    u8 palette;
    u8 priority;
    u8 oam_effect; /* the OAM entries' rotation / scaling bits (OBJ_STREAM_EFFECT_RS_ENABLE) */
    s32 state;     /* an ObjStreamEndMode: the animation's end_mode */
    u16 animation; /* init's animation index */
    u16 record_index;
    u16 record_id;
    fx32 record_length; /* the record's length, in frames */
    fx32 position;      /* the frames played of it */
    u32 vram_offset;    /* sprite_obj_vram_upload's offset */
    /* 1 when the character block holds characters (size > OBJ_STREAM_BANK_HEADER):
     * sprite_packet_emit then takes each entry's characters from it, unit by unit; 0 the cells name
     * VRAM characters directly. */
    BOOL has_chars;
    u8 dirty;

    bool attach(char *file);
    void init(int index);
    ObjStreamAnim *anim_at(int index) const;
    u8 *cell_at(int id) const;
    void select_record(int index);
    void advance(int delta);
    bool inactive() const;
    void restart();
    void stop();
    u8 anim_end_mode_get() const;
    int state_get() const;
};

IOH_CHECK_OFFSET(ObjStream, cells, 0x00);
IOH_CHECK_OFFSET(ObjStream, anims, 0x04);
IOH_CHECK_OFFSET(ObjStream, chars, 0x08);
IOH_CHECK_OFFSET(ObjStream, anim, 0x0C);
IOH_CHECK_OFFSET(ObjStream, playback, 0x10);
IOH_CHECK_OFFSET(ObjStream, display, 0x11);
IOH_CHECK_OFFSET(ObjStream, palette, 0x12);
IOH_CHECK_OFFSET(ObjStream, oam_effect, 0x14);
IOH_CHECK_OFFSET(ObjStream, state, 0x18);
IOH_CHECK_OFFSET(ObjStream, animation, 0x1C);
IOH_CHECK_OFFSET(ObjStream, record_index, 0x1E);
IOH_CHECK_OFFSET(ObjStream, record_id, 0x20);
IOH_CHECK_OFFSET(ObjStream, record_length, 0x24);
IOH_CHECK_OFFSET(ObjStream, position, 0x28);
IOH_CHECK_OFFSET(ObjStream, vram_offset, 0x2C);
IOH_CHECK_OFFSET(ObjStream, dirty, 0x34);
IOH_CHECK_SIZE(ObjStream, 0x38);

/* A pair of screen distances (MsgSelect's frame). */
struct CellSpriteXY {
    s16 x;
    s16 y;
};

/* A cell sprite's screen rectangle and alpha: x, y are the screen position
 * (CellSprite::set_position), w, h the size CellSprite::init_draw copies into the draw size; alpha
 * (0..31) is the polygon alpha BillboardDrawList::draw_sprite draws with (0 skips the sprite) and
 * the fade's level. Every caller stores 0 in unk_08 and unk_0A, and no reader of either is known.
 */
struct CellSpriteRect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    u16 unk_08;
    u8 unk_0A;
    u8 alpha;

    /* Fills the rectangle and alpha. */
    void fill(short pos_x, short pos_y, short width, short height, unsigned short unk08,
              unsigned char unk0A, unsigned char alpha_level);
    /* The same, through a call to fill. */
    void set_wrapper(short pos_x, short pos_y, short width, short height, unsigned short unk08,
                     unsigned char unk0A, unsigned char alpha_level);
};

/* CellSprite::draw_flags' bits, which the billboard draw list reads (BillboardDrawList::submit,
 * draw_sprite). */
enum CellSpriteFlag {
    CELL_SPRITE_HIDDEN = 0x01, /* submit skips it */
    CELL_SPRITE_FLIP_S = 0x10, /* the texture mirrored left to right (s0 and s1 swapped) */
    CELL_SPRITE_FLIP_T = 0x20, /* the texture mirrored top to bottom (t0 and t1 swapped) */
    /* submit projects its world position to the screen, as for CELL_SPRITE_WORLD, which every
     * sprite with this flag has as well; draw_sprite does not read it */
    CELL_SPRITE_PROJECTED = 0x40,
    /* the texture scrolls: draw_sprite adds scroll_s_step / scroll_t_step to scroll_s / scroll_t
     * each draw */
    CELL_SPRITE_SCROLL = 0x80,
    CELL_SPRITE_WORLD = 0x100, /* placed at a world position (sprite_create_world sets it) */
    /* lit by the scene's light color plus 8 per channel (the crop and structure sprites) */
    CELL_SPRITE_LIT_BRIGHT = 0x200,
    CELL_SPRITE_TINTED = 0x800, /* drawn in its own color, tint */
    /* a screen-placed sprite drawn at a world depth, as a world sprite is */
    CELL_SPRITE_WORLD_DEPTH = 0x1000,
    CELL_SPRITE_LIT = 0x2000, /* lit by the scene's light color (the field cells' ground sprites) */
    /* a world sprite more than 4 units in front of the focus keeps its depth (draw_sprite does not
     * pull it back towards the focus): an item the player holds */
    CELL_SPRITE_NO_DEPTH_PULL = 0x8000,
};

/* A cell sprite (sprite.cpp): one image and one palette from the resource caches, drawn as a
 * textured quad at a screen position or, as a billboard, at a world position. The factories are in
 * system/sprite/sprite.hpp; CellSprite::destroy releases both cache entries and frees it. The image
 * is a NitroSystem image proxy, its attributes a copy CellSprite::init_draw takes, the palette a
 * palette proxy. */
struct CellSprite {
    s32 z;            /* depth sort key: world.z, or 0 on screen (CellSprite::set_z) */
    u16 draw_size_x;  /* CellSprite::init_draw: size.x */
    u16 draw_size_y;  /* size.y */
    u8 *image_data;   /* the file's buffer, 0 without one of its own (image_cache_load) */
    u8 *palette_data; /* the same for the palette (palette_cache_load) */
    s8 scroll_s;      /* the texture scroll (CELL_SPRITE_SCROLL), in texels */
    s8 scroll_s_step; /* added to scroll_s each draw */
    s8 scroll_t;
    s8 scroll_t_step;         /* added to scroll_t each draw */
    u32 draw_flags;           /* CellSpriteFlag bits */
    u32 image_key;            /* g_image_cache's key, released by CellSprite::destroy */
    NNSG2dCharacterData *chr; /* the image's character data (cell size in W, H) */
    NNSG2dImageProxy image;
    /* the image's texture VRAM key (NNS_GfdAllocTexVram), released by CellSprite::destroy */
    u32 vram_key;
    NNSG2dImageAttr image_attr;
    NNSG2dImagePaletteProxy palette;
    u32 palette_key;     /* g_palette_cache's key */
    VecFx32 world;       /* world.z is also the draw depth */
    CellSpriteRect rect; /* CellSpriteRect::fill */
    u16 tint;            /* the GXRgb color of CELL_SPRITE_TINTED (ToolRangeGrid::mark_place) */
    u8 image_key_type;   /* the image's g_image_cache entry type */
    u8 unk_93;           /* no code names it; a copy of the sprite copies it */

    void set_depth(int z); /* the depth from a whole number of units */
    void set_z(int z);
    void set_position(short x, short y);
    void draw_flags_set(unsigned int mask);
    void draw_flags_clear(unsigned int mask);
    /* The draw size, depth and image attributes from the sprite's own (world: the depth from
     * world.z, else 0). */
    void init_draw(bool world);
    /* Releases both cache entries and frees the sprite (the factories' counterpart; null is
     * allowed). */
    static void destroy(CellSprite *sprite);
};

IOH_CHECK_OFFSET(CellSprite, z, 0x00);
IOH_CHECK_OFFSET(CellSprite, draw_size_x, 0x04);
IOH_CHECK_OFFSET(CellSprite, draw_size_y, 0x06);
IOH_CHECK_OFFSET(CellSprite, image_data, 0x08);
IOH_CHECK_OFFSET(CellSprite, palette_data, 0x0C);
IOH_CHECK_OFFSET(CellSprite, scroll_s, 0x10);
IOH_CHECK_OFFSET(CellSprite, draw_flags, 0x14);
IOH_CHECK_OFFSET(CellSprite, image_key, 0x18);
IOH_CHECK_OFFSET(CellSprite, chr, 0x1C);
IOH_CHECK_OFFSET(CellSprite, image, 0x20);
IOH_CHECK_OFFSET(CellSprite, vram_key, 0x44);
IOH_CHECK_OFFSET(CellSprite, image_attr, 0x48);
IOH_CHECK_OFFSET(CellSprite, palette, 0x60);
IOH_CHECK_OFFSET(CellSprite, palette_key, 0x74);
IOH_CHECK_OFFSET(CellSprite, world, 0x78);
IOH_CHECK_OFFSET(CellSprite, rect, 0x84);
IOH_CHECK_OFFSET(CellSprite, tint, 0x90);
IOH_CHECK_OFFSET(CellSprite, image_key_type, 0x92);
IOH_CHECK_SIZE(CellSprite, 0x94);
IOH_CHECK_SIZE(CellSpriteRect, 0xC);

#endif
