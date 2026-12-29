/* sprite_obj_char_shift_get.cpp: how far apart two OBJ character names are in VRAM, by the
 * display's mapping mode. */
#include <nitro/gx/gx.h>
#include "system/sprite/sprite_engine.hpp"

// --------------------
// CONSTANTS
// --------------------

/* An OBJ character name's step in VRAM, as a shift (log2 of its bytes): 32 bytes in 2D mapping and
 * in 1D mapping with a 32K boundary, 64 .. 256 with the larger 1D boundaries (DISPCNT's OBJ
 * character mapping). */
#define OBJ_CHAR_SHIFT_32 5
#define OBJ_CHAR_SHIFT_64 6
#define OBJ_CHAR_SHIFT_128 7
#define OBJ_CHAR_SHIFT_256 8

// --------------------
// FUNCTIONS
// --------------------

/* An engine's OBJ character name step, as a shift (sprite_screen_configure's char_shift), from its
 * OBJ character VRAM mode. */
int sprite_obj_char_shift_get(SpriteEngineMask engine)
{
    GXOBJVRamModeChar mapping;

    if (engine == SPRITE_ENGINE_MAIN)
        mapping = GX_GetOBJVRamModeChar();
    else
        mapping = GXS_GetOBJVRamModeChar();

    switch (mapping) {
    default:
    case GX_OBJVRAMMODE_CHAR_2D:
        return OBJ_CHAR_SHIFT_32;
    case GX_OBJVRAMMODE_CHAR_1D_32K:
        return OBJ_CHAR_SHIFT_32;
    case GX_OBJVRAMMODE_CHAR_1D_64K:
        return OBJ_CHAR_SHIFT_64;
    case GX_OBJVRAMMODE_CHAR_1D_128K:
        return OBJ_CHAR_SHIFT_128;
    case GX_OBJVRAMMODE_CHAR_1D_256K:
        return OBJ_CHAR_SHIFT_256;
    }
}
