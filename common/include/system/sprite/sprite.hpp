/* sprite.hpp: the sprite factories. The types are in system/sprite/sprite_types.hpp (CellSprite)
 * and system/sprite/billboard_sprite.hpp (the billboard draw list). */
#ifndef IOH_SPRITE_HPP
#define IOH_SPRITE_HPP

#include "common/fx.hpp"

#include "system/sprite/sprite_types.hpp"

/* rom/pics/item/item.bin: each item's icon is two segments, its cells (id * ITEM_ICON_SEGMENTS)
 * then its palette. */
#define ITEM_ICON_SEGMENTS 2

/* The sprite factories: each makes a CellSprite of one picture and its palette; free it with
 * CellSprite::destroy. `flags` are CellSpriteFlag bits.
 *
 * - _screen places it at a screen position (pixels), _world at a world position.
 * - With `void *tiles, void *palette` the two files are already in memory, and tiles_name and
 *   palette_name are what the resource caches know them by; with paths they are loaded.
 * - _sized draws w by h pixels instead of the picture's own size; the picture keeps its scale and
 *   is cut or repeated to fill them.
 * - queue_transfer: upload the picture to VRAM in the next V-blank, else now. */

/* Item `item`'s icon, from the item archive's tiles and palette segments, which the caller has
 * loaded. */
CellSprite *item_icon_sprite_create(int item, void *tiles, void *palette, short x, short y,
                                    unsigned int flags, unsigned char queue_transfer);
CellSprite *item_icon_sprite_create_world(int item, void *tiles, void *palette, VecFx32 *pos,
                                          int flags, unsigned char queue_transfer);
void item_sprite_names_build(char **tex, char **pal, int id);
CellSprite *sprite_create_screen_named(void *tiles, void *palette, short x, short y,
                                       const char *tiles_name, const char *palette_name,
                                       unsigned int flags, unsigned char queue_transfer);
CellSprite *sprite_create_screen_named_sized(void *tiles, void *palette, short x, short y, int w,
                                             int h, const char *tiles_name,
                                             const char *palette_name, unsigned int flags,
                                             unsigned char queue_transfer);
CellSprite *sprite_create_screen(const char *tiles, const char *palette, short x, short y,
                                 unsigned int flags);
CellSprite *sprite_create_screen_sized(const char *tiles, const char *palette, short x, short y,
                                       int w, int h, unsigned int flags);
CellSprite *sprite_create_world_files(const char *tiles, const char *palette, VecFx32 pos,
                                      unsigned int flags);
CellSprite *sprite_create_world(void *tiles, void *palette, VecFx32 pos, const char *tiles_name,
                                const char *palette_name, int flags, unsigned char queue_transfer);

/* The iterator of BillboardDrawList::sort: a position in the draw list's sprite pointers, passed by
 * value. */
struct SpriteSortIterator {
    SpriteSortIterator(CellSprite **at) : current(at)
    {
    }
    CellSprite *&operator*() const
    {
        return *current;
    }
    SpriteSortIterator &operator++()
    {
        ++current;
        return *this;
    }
    SpriteSortIterator &operator--()
    {
        --current;
        return *this;
    }
    SpriteSortIterator operator+(int distance) const
    {
        return SpriteSortIterator(current + distance);
    }
    int operator-(const SpriteSortIterator &other) const
    {
        return current - other.current;
    }
    bool operator<(const SpriteSortIterator &other) const
    {
        return current < other.current;
    }
    bool operator==(const SpriteSortIterator &other) const
    {
        return current == other.current;
    }
    bool operator!=(const SpriteSortIterator &other) const
    {
        return !(*this == other);
    }
    CellSprite **current;
};
/* The sort's comparison: whether `first` draws before `second` (BillboardDrawList::sort_key_less,
 * by depth). */
typedef int (*SpriteSortLess)(CellSprite *first, CellSprite *second);

#endif
