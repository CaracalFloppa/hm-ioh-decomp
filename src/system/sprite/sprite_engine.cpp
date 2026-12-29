/* sprite_engine.cpp: the 2D sprite engine. Streamed OBJ animations (ObjStream), OBJ character
 * uploads, the three priority-sorted sprite layers and the OAM shadows they are drained into.
 */
#include "system/sprite/sprite_engine.hpp"

#include <nitro/gx/g2_oam.h>
#include <nitro/gx/gx_load.h>
#include <nitro/gx/gx.h>
#include <nitro/mi/dma.h>
#include <nitro/mi/memory.h>
#include <nitro/os/ARM9/cache.h>

#include "system/render/gx_display_init.hpp"
#include "system/sprite/sprite_obj_char_shift_get.hpp"
#include "system/sprite/sprite_transfer_queue_append.hpp"

// --------------------
// CONSTANTS
// --------------------

/* An OAM entry's position fields in its 16-bit attr0 / attr1 (the SDK's attr01 masks, shifted down
 * for attr1). */
#define OAM_Y_MASK GX_OAM_ATTR01_Y_MASK
#define OAM_X_MASK (GX_OAM_ATTR01_X_MASK >> GX_OAM_ATTR01_X_SHIFT)
#define OBJ_CHAR_UNIT_SHIFT 5 /* log2 of an ObjCharUnit's 32 bytes */
/* A layer keeps its head near the middle of its sorted list: once the nodes before and after the
 * head differ by more than this, the head moves back to the middle (sprite_layer_submit). */
#define SPRITE_LAYER_SKEW_MAX 5

/* The 1D OBJ character boundary (bytes) of each GX_OBJVRAMMODE_CHAR_1D_* mode: a character name
 * steps this far, so the mode's VRAM reach is 1024 of them (sprite_obj_vram_offset_set rounds up to
 * it). */
enum ObjCharBoundary {
    OBJ_CHAR_BOUNDARY_32K = 0x20,
    OBJ_CHAR_BOUNDARY_64K = 0x40,
    OBJ_CHAR_BOUNDARY_128K = 0x80,
    OBJ_CHAR_BOUNDARY_256K = 0x100,
};

// --------------------
// DATA
// --------------------

/* The main screen's OAM shadow (sprite_oam_shadow_flush uploads its first entry). */
GXOamAttr main_oam_shadow[4];
/* The sub screen's OAM shadow: sprite_oam_shadow_flush uploads it whole with GXS_LoadOAM. */
GXOamAttr sub_oam_shadow[96];
SpriteLayerState g_sprite_layer_state;

/* The 32-byte character units of one OBJ, by [shape][color mode][size] (sprite_packet_emit). */
const u16 obj_char_units[] = {
    1, 4, 16, 64, 2, 8, 32, 128, /* square */
    2, 4, 8,  32, 4, 8, 16, 64,  /* horizontal */
    2, 4, 8,  32, 4, 8, 16, 64,  /* vertical */
};

// --------------------
// TYPES
// --------------------

/* A cell record of the stream (ObjStream::cell_at): its OBJ count, then each OBJ's three
 * attribute halfwords. */
struct ObjCellEntry {
    u16 attr0;
    u16 attr1;
    u16 attr2;
};
IOH_CHECK_OFFSET(ObjCellEntry, attr1, 2);
IOH_CHECK_OFFSET(ObjCellEntry, attr2, 4);
IOH_CHECK_SIZE(ObjCellEntry, 6);

struct ObjCell {
    u16 count;
    ObjCellEntry entries[];
};
IOH_CHECK_OFFSET(ObjCell, entries, 2);

/* One 32-byte character unit of an OBJ character bank. */
struct ObjCharUnit {
    u8 pixels[32]; /* 8 x 8 at 4 bits a pixel */
};
IOH_CHECK_SIZE(ObjCharUnit, 32);

// --------------------
// FUNCTIONS
// --------------------

/* Clear the stream and point it at a .knce file's three blocks. */
bool ObjStream::attach(char *file)
{
    ObjStreamBank *anim_bank;
    ObjStreamBank *cell_bank;
    u32 cells_size;

    MI_CpuClear32(this, sizeof(ObjStream));
    anim_bank = &((KnceFile *)file)->anims;
    cell_bank = (ObjStreamBank *)((u8 *)anim_bank + anim_bank->size);
    cells_size = cell_bank->size;
    cells = cell_bank;
    anims = anim_bank;
    chars = (ObjStreamBank *)((u8 *)cell_bank + cells_size);
    display = OBJ_STREAM_SHOWN;
    state = OBJ_STREAM_ATTACHED;
    has_chars = chars->size > OBJ_STREAM_BANK_HEADER;
    dirty = 1;
    return true;
}

void ObjStream::init(int index)
{
    anim = anim_at(index);
    state = anim_end_mode_get();
    animation = index;
    position = 0;
    select_record(0);
    playback |= OBJ_STREAM_PLAYING;
}

ObjStreamAnim *ObjStream::anim_at(int index) const
{
    ObjStreamBank *bank = anims;
    return (ObjStreamAnim *)((u8 *)bank + bank->offsets[index]);
}

u8 *ObjStream::cell_at(int id) const
{
    ObjStreamBank *bank = cells;
    return (u8 *)bank + bank->offsets[id];
}

void ObjStream::select_record(int index)
{
    record_index = index;
    record_id = anim->records[index].id;
    record_length = anim->records[index].length << 12;
    dirty = 1;
}

void ObjStream::advance(int delta)
{
    int idx;

    if (inactive())
        return;
    if (delta < 0)
        return;
    position += delta;
    if (position < record_length)
        return;
    idx = record_index + 1;
    position -= record_length;
    if (idx < anim->count) {
        select_record(idx);
        return;
    }
    switch (state_get()) {
    case OBJ_STREAM_END_RESTART:
        restart();
        return;
    case OBJ_STREAM_END_STOP:
        stop();
        return;
    case OBJ_STREAM_END_HOLD:
    case OBJ_STREAM_END_HOLD_3:
        return;
    }
}

bool ObjStream::inactive() const
{
    return !(playback & OBJ_STREAM_PLAYING);
}

void ObjStream::restart()
{
    select_record(anim->restart_record);
}

void ObjStream::stop()
{
    playback &= ~OBJ_STREAM_PLAYING;
}

u8 ObjStream::anim_end_mode_get() const
{
    return anim->end_mode;
}

int ObjStream::state_get() const
{
    return state;
}

/* Load a .knch file's characters into OBJ VRAM at `offset` (engine 1 main, else sub) and
 * note the offset in `owner`; returns their size. */
int sprite_obj_vram_upload(char *knch, SpriteEngineMask engine, int offset, ObjStream *owner)
{
    ObjCharBlock *block = &((KnchFile *)knch)->block;
    u16 size = block->data_size;
    u16 src = block->data_offset;

    if (engine == SPRITE_ENGINE_MAIN)
        GX_LoadOBJ((u8 *)block + src, offset, size);
    else
        GXS_LoadOBJ((u8 *)block + src, offset, size);
    if (owner != 0)
        owner->vram_offset = offset;
    return size;
}

/* Empty the three layers and the node pool. */
void sprite_layer_reset(void)
{
    int i;

    for (i = 0; i < ARRAY_COUNT(g_sprite_layer_state.layers); i++) {
        g_sprite_layer_state.layers[i].sentinel.key = 0;
        g_sprite_layer_state.layers[i].sentinel.next = 0;
        g_sprite_layer_state.layers[i].head = &g_sprite_layer_state.layers[i].sentinel;
        g_sprite_layer_state.layers[i].before_head_count = 0;
        g_sprite_layer_state.layers[i].after_head_count = 0;
    }
    g_sprite_layer_state.node_count = 0;
}

/* The visible area in pixels (stored 20.12). */
void sprite_layer_bounds_set(int left, int top, int right, int bottom)
{
    g_sprite_layer_state.bounds.left = left << 12;
    g_sprite_layer_state.bounds.right = right << 12;
    g_sprite_layer_state.bounds.top = top << 12;
    g_sprite_layer_state.bounds.bottom = bottom << 12;
}

/* The OAM the layers drain into: `count` entries at `oam`, on `engine` (SPRITE_ENGINE_MAIN or
 * _SUB). */
void sprite_screen_configure(GXOamAttr *oam, int count, SpriteEngineMask engine)
{
    g_sprite_layer_state.oam = oam;
    g_sprite_layer_state.oam_left = count;
    g_sprite_layer_state.obj_vram = (engine == SPRITE_ENGINE_MAIN) ? HW_OBJ_VRAM : HW_DB_OBJ_VRAM;
    g_sprite_layer_state.engine = engine;
    g_sprite_layer_state.char_shift = sprite_obj_char_shift_get(engine);
}

/* Empty the layers and scroll the visible area by (x, y) pixels. */
void sprite_view_scroll_set(int x, int y)
{
    sprite_layer_reset();
    g_sprite_layer_state.scroll_x = x;
    g_sprite_layer_state.scroll_y = y;
    g_sprite_layer_state.view.left = g_sprite_layer_state.bounds.left + x * FX32_ONE;
    g_sprite_layer_state.view.right = g_sprite_layer_state.bounds.right + x * FX32_ONE;
    g_sprite_layer_state.view.top = g_sprite_layer_state.bounds.top + y * FX32_ONE;
    g_sprite_layer_state.view.bottom = g_sprite_layer_state.bounds.bottom + y * FX32_ONE;
}

/* Put `stream` on layer `index`'s list at (x, y) (20.12), sorted by `key` (descending);
 * `head` is kept near the middle of the list so a new node starts its search there. */
void sprite_layer_submit(int index, unsigned int key, int x, int y, ObjStream *stream)
{
    SpriteLayer *layer = &g_sprite_layer_state.layers[index];
    SpriteNode *node;
    SpriteNode *parent;
    SpriteNode *child;

    if (g_sprite_layer_state.node_count >= 127)
        return;
    if (!(stream->display & OBJ_STREAM_SHOWN))
        return;
    if (!(x > g_sprite_layer_state.view.left && g_sprite_layer_state.view.right > x &&
          y > g_sprite_layer_state.view.top && g_sprite_layer_state.view.bottom > y))
        return;
    node = &g_sprite_layer_state.nodes[g_sprite_layer_state.node_count];
    node->x = x >> 12;
    node->y = y >> 12;
    node->obj = stream;
    node->key = key;
    child = layer->head;
    if (key > child->key) {
        layer->before_head_count++;
        parent = &layer->sentinel;
    } else {
        layer->after_head_count++;
        parent = child;
    }
    child = parent->next;
    while (child != 0) {
        if (child->key < key)
            break;
        parent = child;
        child = child->next;
    }
    parent->next = node;
    node->next = child;
    g_sprite_layer_state.node_count++;
    int diff = layer->before_head_count - layer->after_head_count;
    if (diff > SPRITE_LAYER_SKEW_MAX || -diff > SPRITE_LAYER_SKEW_MAX) {
        int total = layer->before_head_count + layer->after_head_count;
        layer->before_head_count = total >> 1;
        layer->after_head_count = total - layer->before_head_count;
        child = layer->sentinel.next;
        for (int i = 0; i < layer->before_head_count; i++)
            child = child->next;
        layer->head = child;
    }
}

/* Emit every layer's nodes into the OAM while entries are left. */
void sprite_layer_drain(void)
{
    SpriteNode *node;
    int i;

    for (i = 0; i < ARRAY_COUNT(g_sprite_layer_state.layers); i++) {
        node = g_sprite_layer_state.layers[i].sentinel.next;
        while (node != 0 && g_sprite_layer_state.oam_left > 0) {
            g_sprite_layer_state.oam =
                sprite_packet_emit(g_sprite_layer_state.oam, node->x, node->y, node->obj);
            node = node->next;
        }
    }
}

/* Upload the shadows of the engines named (SpriteEngineMask). */
void sprite_oam_shadow_flush(int engines)
{
    if (engines & SPRITE_ENGINE_MAIN) {
        DC_FlushRange(main_oam_shadow, 8);
        GX_LoadOAM(main_oam_shadow, 0, 8);
    }
    if (engines & SPRITE_ENGINE_SUB) {
        DC_FlushRange(sub_oam_shadow, sizeof(sub_oam_shadow));
        GXS_LoadOAM(sub_oam_shadow, 0, sizeof(sub_oam_shadow));
    }
}

/* Move the main shadow's first entry and every entry of the sub shadow below the screen, by DMA. */
void sprite_oam_shadow_clear(int dma_no)
{
    DC_InvalidateRange(main_oam_shadow, 8);
    MI_DmaFill32(dma_no, main_oam_shadow, OBJ_OFFSCREEN_Y, 8);
    DC_InvalidateRange(sub_oam_shadow, sizeof(sub_oam_shadow));
    MI_DmaFill32(dma_no, sub_oam_shadow, OBJ_OFFSCREEN_Y, sizeof(sub_oam_shadow));
}

/* Write the OAM entries of `stream`'s current cell at (x, y) pixels into `oam`; returns the
 * next free entry. */
GXOamAttr *sprite_packet_emit(GXOamAttr *oam, int x, int y, ObjStream *stream)
{
    GXOamAttr *dst = oam;
    int screen_x = x - g_sprite_layer_state.scroll_x;
    int screen_y = y - g_sprite_layer_state.scroll_y;
    const ObjCellEntry *entry;
    int count;
    u32 palette_and_priority;
    int attr0_flags;
    u32 attr1_flags;
    int i;
    u32 char_units;
    u32 next_char;
    u32 attr2_base;

    const ObjCell *cell = reinterpret_cast<const ObjCell *>(stream->cell_at(stream->record_id));
    count = cell->count;
    entry = cell->entries;
    const int oam_left = g_sprite_layer_state.oam_left;
    /* The whole cell is skipped and sprite_layer_drain goes on: a later, smaller cell can still
     * take the entries left. */
    if (oam_left < count)
        return oam;

    attr0_flags = ((stream->oam_effect & OBJ_STREAM_EFFECT_RS_ENABLE) << 2) +
                  ((stream->display & OBJ_STREAM_OAM_MODE) << 9);
    palette_and_priority = (stream->palette << 12) + (stream->priority << 10);
    attr2_base = palette_and_priority + (stream->vram_offset >> g_sprite_layer_state.char_shift);
    next_char = stream->vram_offset >> g_sprite_layer_state.char_shift;
    attr1_flags = static_cast<u32>(stream->oam_effect) << 27;

    switch (stream->has_chars) {
    case false:
        for (i = 0; i < count; i++) {
            dst->attr0 = (entry->attr0 & (u16)~OAM_Y_MASK) +
                         ((screen_y + entry->attr0) & OAM_Y_MASK) + attr0_flags;
            dst->attr1 = (entry->attr1 & (u16)~OAM_X_MASK) +
                         ((screen_x + entry->attr1) & OAM_X_MASK) + (attr1_flags >> 18);
            dst->attr2 = entry->attr2 + attr2_base;
            entry++;
            dst++;
        }
        break;

    case true: {
        int char_unit_shift = g_sprite_layer_state.char_shift - OBJ_CHAR_UNIT_SHIFT;
        int char_unit_mask = (1u << char_unit_shift) - 1;
        /* The character bank stores its payload offset in its first offset-table entry. */
        u8 *char_bank = reinterpret_cast<u8 *>(stream->chars);
        ObjCharUnit *char_data =
            reinterpret_cast<ObjCharUnit *>(&char_bank[stream->chars->offsets[0]]);

        for (i = 0; i < count; i++) {
            u32 src_char;
            u32 attr2_flags;

            u32 attributes = entry->attr0;
            dst->attr0 = (attributes & (u16)~OAM_Y_MASK) + ((screen_y + attributes) & OAM_Y_MASK) +
                         attr0_flags;
            u32 shape_and_color = attributes >> 13;
            attributes = entry->attr1;
            dst->attr1 = (attributes & (u16)~OAM_X_MASK) + ((screen_x + attributes) & OAM_X_MASK) +
                         (attr1_flags >> 18);
            char_units = obj_char_units[(shape_and_color << 2) + (attributes >> 14)];
            attr2_flags = entry->attr2 & ~(u32)GX_OAM_ATTR2_NAME_MASK;
            src_char = entry->attr2 & GX_OAM_ATTR2_NAME_MASK;
            u32 attr2 = attr2_flags + next_char;
            attr2 += attr2_base & ~(u32)GX_OAM_ATTR2_NAME_MASK;
            dst->attr2 = attr2;
            dst++;
            if (stream->dirty) {
                sprite_char_transfer_queue(
                    &char_data[src_char],
                    reinterpret_cast<ObjCharUnit *>(g_sprite_layer_state.obj_vram +
                                                    (next_char << g_sprite_layer_state.char_shift)),
                    char_units * sizeof(ObjCharUnit));
            }
            next_char += (char_units + char_unit_mask) >> char_unit_shift;
            entry++;
        }
        stream->dirty = 0;
        break;
    }
    }

    g_sprite_layer_state.oam_left -= count;
    return dst;
}

/* Round `value` up to the OBJ character boundary of each engine in `engines`
 * (SpriteEngineMask) and keep it as that engine's OBJ VRAM offset. */
void sprite_obj_vram_offset_set(int engines, int value)
{
    if (engines & SPRITE_ENGINE_MAIN) {
        GXOBJVRamModeChar mapping = GX_GetOBJVRamModeChar();
        int mask = OBJ_CHAR_BOUNDARY_32K - 1;

        switch (mapping) {
        case GX_OBJVRAMMODE_CHAR_1D_64K:
            mask = OBJ_CHAR_BOUNDARY_64K - 1;
            break;
        case GX_OBJVRAMMODE_CHAR_1D_128K:
            mask = OBJ_CHAR_BOUNDARY_128K - 1;
            break;
        case GX_OBJVRAMMODE_CHAR_1D_256K:
            mask = OBJ_CHAR_BOUNDARY_256K - 1;
            break;
        }
        value = (value + mask) & ~mask;
        g_sprite_layer_state.obj_vram_offset[0] = value;
    }
    if (engines & SPRITE_ENGINE_SUB) {
        GXOBJVRamModeChar mapping = GXS_GetOBJVRamModeChar();
        int mask = OBJ_CHAR_BOUNDARY_32K - 1;

        switch (mapping) {
        case GX_OBJVRAMMODE_CHAR_1D_64K:
            mask = OBJ_CHAR_BOUNDARY_64K - 1;
            break;
        case GX_OBJVRAMMODE_CHAR_1D_128K:
            mask = OBJ_CHAR_BOUNDARY_128K - 1;
            break;
        case GX_OBJVRAMMODE_CHAR_1D_256K:
            mask = OBJ_CHAR_BOUNDARY_256K - 1;
            break;
        }
        value = (value + mask) & ~mask;
        g_sprite_layer_state.obj_vram_offset[1] = value;
    }
}

int sprite_obj_vram_offset_get(unsigned int engines)
{
    int offset = 0;

    if ((engines & SPRITE_ENGINE_MAIN) != 0)
        offset = g_sprite_layer_state.obj_vram_offset[0];
    if ((engines & SPRITE_ENGINE_SUB) != 0)
        offset = g_sprite_layer_state.obj_vram_offset[1];
    return offset;
}

/* Queue a copy of `size` bytes from `source` to `destination`. Nothing reads the queue, so the copy
 * never runs. */
void sprite_char_transfer_queue(void *source, void *destination, int size)
{
    sprite_transfer_queue_append(source, destination, size, 0);
}
