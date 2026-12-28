/* sprite.cpp: the 3D billboard sprites (create from resource ids or item icons, position, flags,
 * delete) and the billboard draw list, a Singleton holding the sprites queued for drawing (submit
 * with screen clipping, depth sort, draw). The types are in system/sprite/billboard_sprite.hpp.
 *
 * The draw list's std::vector<CellSprite *> is MSL's (<vector>); the widget and model lists use the
 * same one. The depth sort is a template: a selection sort for short ranges, a median of three and
 * the quicksort. */
#include "system/sprite/sprite.hpp"

#include <nitro/gx/g3.h>
#include <nnsys/g2d/g2d_Image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nnsys/g3d/util.h>
#include <nnsys/gfd.h>
#include <nitro/gx/g3imm.h>
#include <nitro/math/math.h>

#include "common/heap.h"

#include "system/filesystem/loader.hpp"
#include "system/render/gx_display_init.hpp"
#include "system/render/texture_size.hpp"
#include "system/render/world_to_screen.hpp"
#include "system/sprite/billboard_sprite.hpp"
#include "system/sprite/cell.hpp"

// --------------------
// CONSTANTS
// --------------------

/* draw_sprite's CELL_SPRITE_LIT_BRIGHT: the light's color raised by this much a channel, up to the
 * channel's maximum. */
#define LIT_BRIGHT_BOOST 8
#define RGB555_MAX 31

/* draw_list_sort_quick: a run of up to SORT_SMALL_MAX goes to draw_list_sort_small; a longer one
 * samples its pivot candidates at one and SORT_SECOND_SAMPLE SORT_SAMPLE_PARTS-ths of the way (a
 * quarter, three quarters), each moved by the jitter, which steps round SORT_JITTER_FIRST ..
 * SORT_JITTER_END - 1 (-4 .. 4) across calls. */
#define SORT_SMALL_MAX 20
#define SORT_SAMPLE_PARTS 4
#define SORT_SECOND_SAMPLE 3
#define SORT_JITTER_FIRST (-4)
#define SORT_JITTER_END 5

// --------------------
// DATA
// --------------------

template <class T> T *Singleton<T>::s_instance;

/* The billboard pass's depth offset (FX32_CONST(5) from the constructor, added to every
 * world-positioned sprite's depth: WidgetList's world_cell_depth_offset twin) and two scroll
 * counters draw_sprite zeroes past +-127. Nothing else writes the counters, so the test never
 * fires and the sprites' own scroll_s / scroll_t are never wrapped (harmless: the texture
 * repeats). */
static int billboard_depth_offset;
static int billboard_scroll_s;
static int billboard_scroll_t;

// --------------------
// FUNCTIONS
// --------------------

void CellSprite::set_depth(int z)
{
    this->z = z << 12;
}

void CellSprite::set_z(int z)
{
    this->z = z;
}

void CellSprite::set_position(short x, short y)
{
    rect.x = x;
    rect.y = y;
}

void CellSprite::draw_flags_set(unsigned int mask)
{
    draw_flags |= mask;
}

void CellSprite::draw_flags_clear(unsigned int mask)
{
    draw_flags &= ~mask;
}

CellSprite *item_icon_sprite_create(int item, void *tiles, void *palette, short x, short y,
                                    unsigned int flags, unsigned char queue_transfer)
{
    char *pal;
    char *tex;

    item_sprite_names_build(&tex, &pal, item);
    return sprite_create_screen_named(tiles, palette, x, y, tex, pal, flags, queue_transfer);
}

CellSprite *item_icon_sprite_create_world(int item, void *tiles, void *palette, VecFx32 *pos,
                                          int flags, unsigned char queue_transfer)
{
    char *pal;
    char *tex;

    item_sprite_names_build(&tex, &pal, item);
    return sprite_create_world(tiles, palette, *pos, tex, pal, flags, queue_transfer);
}

/* The resource names of item `id`'s icon: "itemTex_<id>" and "itemPal_<id>", in two static
 * buffers. */
void item_sprite_names_build(char **tex, char **pal, int id)
{
    static const int prefix_len = strlen("itemTex_");
    static char names[][16] = {"itemTex_", "itemPal_"};
    char number[4];
    int i;

    sprintf(number, "%d", id);
    for (i = 0; i < ARRAY_COUNT(names); i++)
        strcpy(names[i] + prefix_len, number);
    *tex = names[0];
    *pal = names[1];
}

CellSprite *sprite_create_screen_named(void *tiles, void *palette, short x, short y,
                                       const char *tiles_name, const char *palette_name,
                                       unsigned int flags, unsigned char queue_transfer)
{
    CellSprite *sprite = new ("sprite.cpp(231)") CellSprite;

    if (queue_transfer != 0) {
        image_cache_load_transfer(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                  tiles_name, &sprite->image_key, &sprite->image_key_type);
        palette_cache_load_transfer(&sprite->palette, palette, &sprite->palette_key, palette_name);
    } else {
        image_cache_load_ex(&sprite->image, &sprite->chr, tiles, &sprite->vram_key, tiles_name,
                            &sprite->image_key, &sprite->image_key_type, 0);
        palette_cache_load_ex(&sprite->palette, palette, &sprite->palette_key, palette_name);
    }
    sprite->rect.fill(x, y, (short)(sprite->chr->W << 3), (short)(sprite->chr->H << 3), 0, 0,
                      CELL_ALPHA_OPAQUE);
    sprite->init_draw(0);
    sprite->draw_flags = flags & ~CELL_SPRITE_WORLD;
    return sprite;
}

CellSprite *sprite_create_screen_named_sized(void *tiles, void *palette, short x, short y, int w,
                                             int h, const char *tiles_name,
                                             const char *palette_name, unsigned int flags,
                                             unsigned char queue_transfer)
{
    CellSprite *sprite = new ("sprite.cpp(279)") CellSprite;

    if (queue_transfer != 0) {
        image_cache_load_transfer(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                  tiles_name, &sprite->image_key, &sprite->image_key_type);
        palette_cache_load_transfer(&sprite->palette, palette, &sprite->palette_key, palette_name);
    } else {
        image_cache_load_ex(&sprite->image, &sprite->chr, tiles, &sprite->vram_key, tiles_name,
                            &sprite->image_key, &sprite->image_key_type, 0);
        palette_cache_load_ex(&sprite->palette, palette, &sprite->palette_key, palette_name);
    }
    sprite->rect.fill(x, y, (short)w, (short)h, 0, 0, CELL_ALPHA_OPAQUE);
    sprite->init_draw(0);
    sprite->draw_flags = flags;
    sprite->draw_flags &= ~CELL_SPRITE_WORLD;
    return sprite;
}

CellSprite *sprite_create_screen(const char *tiles, const char *palette, short x, short y,
                                 unsigned int flags)
{
    CellSprite *sprite = new ("sprite.cpp(321)") CellSprite;

    sprite->image_data = image_cache_load(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                          &sprite->image_key, &sprite->image_key_type, 0);
    sprite->palette_data = palette_cache_load(&sprite->palette, palette, &sprite->palette_key);
    sprite->rect.fill(x, y, (short)(sprite->chr->W << 3), (short)(sprite->chr->H << 3), 0, 0,
                      CELL_ALPHA_OPAQUE);
    sprite->init_draw(0);
    sprite->draw_flags = flags & ~CELL_SPRITE_WORLD;
    return sprite;
}

CellSprite *sprite_create_screen_sized(const char *tiles, const char *palette, short x, short y,
                                       int w, int h, unsigned int flags)
{
    CellSprite *sprite = new ("sprite.cpp(361)") CellSprite;

    sprite->image_data = image_cache_load(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                          &sprite->image_key, &sprite->image_key_type, 0);
    sprite->palette_data = palette_cache_load(&sprite->palette, palette, &sprite->palette_key);
    sprite->rect.fill(x, y, (short)w, (short)h, 0, 0, CELL_ALPHA_OPAQUE);
    sprite->init_draw(0);
    sprite->draw_flags = flags & ~CELL_SPRITE_WORLD;
    return sprite;
}

CellSprite *sprite_create_world_files(const char *tiles, const char *palette, VecFx32 pos,
                                      unsigned int flags)
{
    CellSprite *sprite = new ("sprite.cpp(394)") CellSprite;
    int x;
    int y;

    sprite->image_data = image_cache_load(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                          &sprite->image_key, &sprite->image_key_type, 0);
    sprite->palette_data = palette_cache_load(&sprite->palette, palette, &sprite->palette_key);
    sprite->world = pos;
    NNS_G3dWorldPosToScrPos(&pos, &x, &y);
    sprite->rect.fill((short)x, (short)y, (short)(sprite->chr->W << 3),
                      (short)(sprite->chr->H << 3), 0, 0, CELL_ALPHA_OPAQUE);
    sprite->init_draw(1);
    sprite->draw_flags = flags | CELL_SPRITE_WORLD;
    return sprite;
}

CellSprite *sprite_create_world(void *tiles, void *palette, VecFx32 pos, const char *tiles_name,
                                const char *palette_name, int flags, unsigned char queue_transfer)
{
    CellSprite *sprite = new ("sprite.cpp(435)") CellSprite;
    int x;
    int y;

    if (queue_transfer != 0) {
        image_cache_load_transfer(&sprite->image, &sprite->chr, tiles, &sprite->vram_key,
                                  tiles_name, &sprite->image_key, &sprite->image_key_type);
        palette_cache_load_transfer(&sprite->palette, palette, &sprite->palette_key, palette_name);
    } else {
        image_cache_load_ex(&sprite->image, &sprite->chr, tiles, &sprite->vram_key, tiles_name,
                            &sprite->image_key, &sprite->image_key_type, 0);
        palette_cache_load_ex(&sprite->palette, palette, &sprite->palette_key, palette_name);
    }
    sprite->world = pos;
    world_to_screen(&pos, &x, &y);
    sprite->rect.fill(x, y, (short)(sprite->chr->W << 3), (short)(sprite->chr->H << 3), 0, 0,
                      CELL_ALPHA_OPAQUE);
    sprite->init_draw(1);
    sprite->draw_flags = flags | CELL_SPRITE_WORLD;
    return sprite;
}

/* fill, under the name most callers use. */
void CellSpriteRect::set_wrapper(short pos_x, short pos_y, short width, short height,
                                 unsigned short unk08, unsigned char unk0A,
                                 unsigned char alpha_level)
{
    fill(pos_x, pos_y, width, height, unk08, unk0A, alpha_level);
}

void CellSprite::destroy(CellSprite *sprite)
{
    if (sprite == 0)
        return;
    image_cache_release_by_key(sprite->image_key, sprite->image_key_type, sprite->vram_key);
    palette_cache_release_by_vram_key(sprite->palette_key);
    delete sprite;
}

/* Fills a sprite's rectangle and alpha. */
void CellSpriteRect::fill(short pos_x, short pos_y, short width, short height, unsigned short unk08,
                          unsigned char unk0A, unsigned char alpha_level)
{
    x = pos_x;
    y = pos_y;
    w = width;
    h = height;
    unk_08 = unk08;
    unk_0A = unk0A;
    alpha = alpha_level;
}

void CellSprite::init_draw(bool world)
{
    z = world ? this->world.z : 0;
    draw_size_x = rect.w;
    draw_size_y = rect.h;
    image_attr = image.attr;
    image_attr_pltt_use_set(&image_attr, 1);
    scroll_s = 0;
    scroll_s_step = 0;
    scroll_t = 0;
    scroll_t_step = 0;
}

BillboardDrawList::BillboardDrawList() : in_world_scene(0), screen_base_z(0)
{
    billboard_depth_offset = FX32_CONST(5);
}

BillboardDrawList::~BillboardDrawList()
{
}

void BillboardDrawList::reserve()
{
    sprites.reserve(BILLBOARD_SPRITES);
}

void BillboardDrawList::clear()
{
    sprites.clear();
}

void BillboardDrawList::submit(CellSprite *sprite)
{
    unsigned int flags = sprite->draw_flags;

    if ((flags & CELL_SPRITE_HIDDEN) != 0)
        return;
    if ((flags & CELL_SPRITE_PROJECTED) != 0 || (flags & CELL_SPRITE_WORLD) != 0) {
        int x;
        int y;
        int result;

        result = world_to_screen(&sprite->world, &x, &y);
        sprite->rect.x = x;
        sprite->rect.y = y;
        if (x < -(int)sprite->rect.w || x > sprite->rect.w + GX_LCD_SIZE_X ||
            y < -(int)sprite->rect.h || y > sprite->rect.h + GX_LCD_SIZE_Y) {
            if (result == -1)
                return;
        }
    }
    sprites.push_back(sprite);
}

int BillboardDrawList::sort_key_less(CellSprite *first, CellSprite *second)
{
    return first->z < second->z;
}

/* The sort (MSL's quicksort over the sprite pointers, a template over the comparison:
 * BillboardDrawList::sort's instance takes it by value and the recursion's
 * (draw_list_sort_quick<SpriteSortLess &>) by reference, and each instance has its own pivot jitter
 * counter, a local static. The selection sort and the median of three are instances too). A range
 * of up to 20 goes to the selection sort; otherwise the pivot is the median of three (the two
 * quarter points, each offset by the instance's jitter counter as it steps -4, -3, ..., 4, and the
 * last), the smaller part recurses and the loop goes on with the larger. When nothing sorts before
 * the pivot it moves to the front and the run equal to it is skipped. */
static inline void sort_swap(CellSprite **first, CellSprite **second)
{
    CellSprite *saved = *first;

    *first = *second;
    *second = saved;
}

/* The partition around *pivot (the range's last element after the median of three): i moves up past
 * what sorts before the pivot, j (a copy of the range's end, taken by value) down past what does
 * not, and the two swap until they cross. The first scan has no test for the end of the range, as
 * the pivot, the last element, stops it; the test before its loop reads the pivot through
 * `last`. */
template <class Less>
static inline void sort_partition_less(SpriteSortIterator &i, SpriteSortIterator j,
                                       const SpriteSortIterator &pivot,
                                       const SpriteSortIterator &last, Less &less)
{
    --j;
    if (less(*i, *(last + -1))) {
        do {
            ++i;
        } while (less(*i, *pivot));
    }
    while (i != --j && !less(*j, *pivot)) {}
    if (i < j) {
        sort_swap(i.current, j.current);
        ++i;
        for (;;) {
            while (less(*i, *pivot))
                ++i;
            while (!less(*--j, *pivot)) {}
            if (!(i < j))
                break;
            sort_swap(i.current, j.current);
            ++i;
        }
    }
}

/* MSL's partition step: partitions the range and reports whether nothing sorted before the
 * pivot. */
template <class Less>
static inline bool __partition(SpriteSortIterator &i, const SpriteSortIterator &first,
                               const SpriteSortIterator &pivot, const SpriteSortIterator &last,
                               Less &less)
{
    sort_partition_less(i, last, pivot, last, less);
    return i == first;
}

/* The run equal to the first element when nothing sorted before the pivot: i moves up past what
 * does not sort after *first, k (by value, from the range's end) down past what does, swapping
 * until they cross. i stops at the range's own end. */
template <class Less>
static inline void sort_partition_not_greater(SpriteSortIterator &i, SpriteSortIterator k,
                                              const SpriteSortIterator &last,
                                              const SpriteSortIterator &first, Less &less)
{
    if (!less(*first, *--k)) {
        while (i != last && !less(*first, *i))
            ++i;
        if (i < k)
            sort_swap(i.current, k.current);
    }
    if (i < k) {
        for (;;) {
            while (!less(*first, *i))
                ++i;
            while (less(*first, *--k)) {}
            if (!(i < k))
                break;
            sort_swap(i.current, k.current);
            ++i;
        }
    }
}

/* The sort's inline min_element: the first position in [first, last) nothing sorts before. */
template <class Less>
static inline SpriteSortIterator sort_min_element(SpriteSortIterator first, SpriteSortIterator last,
                                                  Less &less)
{
    SpriteSortIterator min = first;

    if (first != last) {
        while (++first != last) {
            if (less(*first, *min))
                min = first;
        }
    }
    return min;
}

/* The selection sort of a short range: the smallest of the rest moves to the front, one position
 * at a time, up to the last one. */
template <class Less>
void draw_list_sort_small(SpriteSortIterator first, SpriteSortIterator last, Less &less)
{
    if (first == last)
        return;
    SpriteSortIterator end = last;

    --end;
    while (first != end) {
        SpriteSortIterator min = sort_min_element(first, last, less);

        if (min.current != first.current)
            sort_swap(min.current, first.current);
        ++first;
    }
}

/* Orders *low, *median, *high by `less` (the iterators come by value, the comparison by
 * reference). */
template <class Less>
void draw_list_sort_median3(SpriteSortIterator low, SpriteSortIterator high,
                            SpriteSortIterator median, Less &less)
{
    bool low_in_place = !less(*median.current, *low.current);
    bool high_in_place = !less(*high.current, *median.current);

    if (low_in_place && high_in_place)
        return;
    if (!low_in_place && !high_in_place) {
        sort_swap(low.current, high.current);
        return;
    }
    if (less(*high.current, *low.current)) {
        sort_swap(low.current, high.current);
    }
    if (low_in_place) {
        sort_swap(high.current, median.current);
    } else {
        sort_swap(low.current, median.current);
    }
}

/* draw_list_sort_quick<SpriteSortLess> (BillboardDrawList::sort's) and
 * draw_list_sort_quick<SpriteSortLess &> (the recursion's). */
template <class Less>
void draw_list_sort_quick(SpriteSortIterator first, SpriteSortIterator last, Less less)
{
    static int jitter = SORT_JITTER_FIRST;

    for (;;) {
        int count = last.current - first.current;

        if (count <= 1)
            return;
        if (count <= SORT_SMALL_MAX) {
            draw_list_sort_small(first, last, less);
            return;
        }
        SpriteSortIterator first_sample =
            first + (count / SORT_SAMPLE_PARTS + jitter % SORT_JITTER_END);

        if (++jitter >= SORT_JITTER_END)
            jitter = SORT_JITTER_FIRST;
        count *= SORT_SECOND_SAMPLE;
        SpriteSortIterator second_sample =
            first + (count / SORT_SAMPLE_PARTS + jitter % SORT_JITTER_END);

        if (++jitter >= SORT_JITTER_END)
            jitter = SORT_JITTER_FIRST;
        SpriteSortIterator pivot = last;

        --pivot;
        draw_list_sort_median3(first_sample, second_sample, pivot, less);
        SpriteSortIterator i = first;
        if (__partition(i, first, pivot, last, less)) {
            sort_swap(i.current, pivot.current);
            ++i;
            sort_partition_not_greater(i, last, last, first, less);
            first = i;
        } else if (i - first < last - i) {
            draw_list_sort_quick<SpriteSortLess &>(first, i, less);
            first = i;
        } else {
            draw_list_sort_quick<SpriteSortLess &>(i, last, less);
            last = i;
        }
    }
}

/* The queued sprites in depth order (BillboardDrawList::sort_key_less). */
void BillboardDrawList::sort(int)
{
    CellSprite **first = &sprites[0];

    draw_list_sort_quick<SpriteSortLess>(SpriteSortIterator(first),
                                         SpriteSortIterator(first + sprites.size()), sort_key_less);
}

#include <nitro/itcm_begin.h>

/* Draws one queued sprite as a textured quad straight to the geometry engine: its texture and
 * palette (the sprite's VRAM keys), its color (CELL_SPRITE_LIT_BRIGHT: the light color plus
 * LIT_BRIGHT_BOOST; CELL_SPRITE_LIT: the light color; CELL_SPRITE_TINTED: its tint; else white),
 * alpha and polygon id. Then the translate: a world sprite adds the list's depth offset, plus a
 * depth scaled by its distance from the focus when one is set, or TOP_OF_SCREEN_DEPTH near the top
 * of the screen when none is; in a world scene a screen sprite sits SCREEN_SPACE_DEPTH plus
 * screen_base_z in front. Then the scale by the draw size and the quad, its texture coordinates
 * scrolled by CELL_SPRITE_SCROLL and flipped by CELL_SPRITE_FLIP_S / _T. */
void BillboardDrawList::draw_sprite(CellSprite *sprite)
{
    unsigned int alpha = sprite->rect.alpha;
    unsigned int flags;
    fx32 z;
    int scroll_s;
    int scroll_t;
    fx32 left_s;
    fx32 right_s;
    fx32 top_t;
    fx32 bottom_t;
    fx32 swap;

    if (alpha == 0)
        return;
    G3_TexImageParam(sprite->image_attr.fmt, GX_TEXGEN_TEXCOORD, sprite->image_attr.sizeS,
                     sprite->image_attr.sizeT, GX_TEXREPEAT_ST, GX_TEXFLIP_NONE,
                     sprite->image_attr.plttUse, NNS_GfdGetTexKeyAddr(sprite->vram_key));
    G3_TexPlttBase(NNS_GfdGetPlttKeyAddr(sprite->palette_key), sprite->image_attr.fmt);
    flags = sprite->draw_flags;
    if (flags & CELL_SPRITE_LIT_BRIGHT) {
        u8 *light = gx_light_color_get();
        u8 red = light[GX_LIGHT_RED] + LIT_BRIGHT_BOOST > RGB555_MAX
                     ? RGB555_MAX
                     : light[GX_LIGHT_RED] + LIT_BRIGHT_BOOST;
        u8 green = light[GX_LIGHT_GREEN] + LIT_BRIGHT_BOOST > RGB555_MAX
                       ? RGB555_MAX
                       : light[GX_LIGHT_GREEN] + LIT_BRIGHT_BOOST;
        u8 blue = light[GX_LIGHT_BLUE] + LIT_BRIGHT_BOOST > RGB555_MAX
                      ? RGB555_MAX
                      : light[GX_LIGHT_BLUE] + LIT_BRIGHT_BOOST;

        G3_MaterialColorDiffAmb(GX_RGB(red, green, blue), GX_RGB(31, 31, 31), TRUE);
    } else if (flags & CELL_SPRITE_LIT) {
        u8 *light = gx_light_color_get();

        G3_MaterialColorDiffAmb(
            GX_RGB(light[GX_LIGHT_RED], light[GX_LIGHT_GREEN], light[GX_LIGHT_BLUE]),
            GX_RGB(31, 31, 31), TRUE);
    } else if (flags & CELL_SPRITE_TINTED) {
        G3_MaterialColorDiffAmb(sprite->tint, GX_RGB(31, 31, 31), TRUE);
    } else {
        G3_MaterialColorDiffAmb(GX_RGB(31, 31, 31), GX_RGB(31, 31, 31), TRUE);
    }
    alpha = sprite->rect.alpha;
    G3_PolygonAttr(0, GX_POLYGONMODE_MODULATE, GX_CULL_NONE, alpha == 31 ? 0 : 31 - alpha, alpha,
                   GX_POLYGON_ATTR_MISC_FAR_CLIPPING | GX_POLYGON_ATTR_MISC_DISP_1DOT);
    G3_Identity();
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);

    flags = sprite->draw_flags;
    z = sprite->z;
    if ((flags & CELL_SPRITE_WORLD) || (flags & CELL_SPRITE_WORLD_DEPTH)) {
        if (has_focus) {
            fx32 depth = sprite->world.z;
            fx32 focus = focus_z;

            if (focus >= depth) {
                z += FX_Mul(MATH_ABS(focus - depth), FX32_CONST(0.35));
            } else if (focus <= depth) {
                fx32 distance = z - focus;

                if (!(flags & CELL_SPRITE_NO_DEPTH_PULL) && MATH_ABS(distance) > FX32_CONST(4))
                    z -= FX_Mul(MATH_ABS(distance) - FX32_CONST(4), FX32_CONST(0.45));
            }
            G3_Translate(sprite->rect.x << FX32_SHIFT, sprite->rect.y << FX32_SHIFT,
                         z + billboard_depth_offset);
        } else if (sprite->rect.y < 64) {
            G3_Translate(sprite->rect.x << FX32_SHIFT, sprite->rect.y << FX32_SHIFT,
                         z + billboard_depth_offset + TOP_OF_SCREEN_DEPTH);
        } else {
            G3_Translate(sprite->rect.x << FX32_SHIFT, sprite->rect.y << FX32_SHIFT,
                         z + billboard_depth_offset);
        }
    } else if (in_world_scene) {
        G3_Translate(sprite->rect.x << FX32_SHIFT, sprite->rect.y << FX32_SHIFT,
                     z + SCREEN_SPACE_DEPTH + screen_base_z);
    } else {
        G3_Translate(sprite->rect.x << FX32_SHIFT, sprite->rect.y << FX32_SHIFT, z);
    }
    G3_Scale(sprite->draw_size_x << FX32_SHIFT, sprite->draw_size_y << FX32_SHIFT, FX32_ONE);

    scroll_s = 0;
    scroll_t = 0;
    if (sprite->draw_flags & CELL_SPRITE_SCROLL) {
        sprite->scroll_s += sprite->scroll_s_step;
        sprite->scroll_t += sprite->scroll_t_step;
        if (billboard_scroll_s < -FX32_CONST(127))
            billboard_scroll_s = 0;
        if (billboard_scroll_s > FX32_CONST(127))
            billboard_scroll_s = 0;
        if (billboard_scroll_t < -FX32_CONST(127))
            billboard_scroll_t = 0;
        if (billboard_scroll_t > FX32_CONST(127))
            billboard_scroll_t = 0;
        scroll_s = sprite->scroll_s;
        scroll_t = sprite->scroll_t;
    }
    left_s = scroll_s << FX32_SHIFT;
    right_s = (sprite->rect.w + scroll_s) << FX32_SHIFT;
    top_t = scroll_t << FX32_SHIFT;
    bottom_t = (sprite->rect.h + scroll_t) << FX32_SHIFT;
    if (sprite->draw_flags & CELL_SPRITE_FLIP_S) {
        swap = left_s;
        left_s = right_s;
        right_s = swap;
    }
    if (sprite->draw_flags & CELL_SPRITE_FLIP_T) {
        swap = top_t;
        top_t = bottom_t;
        bottom_t = swap;
    }
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(left_s, top_t);
    G3_Vtx10(-FX16_HALF, -FX16_HALF, 0);
    G3_TexCoord(right_s, top_t);
    G3_Vtx10(FX16_HALF, -FX16_HALF, 0);
    G3_TexCoord(right_s, bottom_t);
    G3_Vtx10(FX16_HALF, FX16_HALF, 0);
    G3_TexCoord(left_s, bottom_t);
    G3_Vtx10(-FX16_HALF, FX16_HALF, 0);
    G3_End();
}

#include <nitro/itcm_end.h>

void BillboardDrawList::draw()
{
    unsigned int i;

    G3_PushMtx();
    for (i = 0; i < sprites.size(); i++)
        draw_sprite(sprites[i]);
    G3_PopMtx(1);
}

void BillboardDrawList::focus_set(const VecFx32 *pos, bool set)
{
    focus_z = pos->z;
    has_focus = set;
}
