/* sprite_screen.cpp: the upper screen's sprite base, the class the Sub* panels with sprites
 * derive from. */
#include "ui/sprite_screen.hpp"

#include <nitro/hw/ARM9/mmap_global.h>
#include <nitro/mi/memory.h>

#include "common/heap.h"

#include "system/render/gx_display_init.hpp"
#include "system/sprite/sprite_engine.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Reset the sprite layer, set the screen bounds and clear the first 12 of sub_oam_shadow's 96
 * entries (the size is in bytes). */
SpriteScreen::SpriteScreen()
{
    sprite_layer_reset();
    sprite_layer_bounds_set(-32, -32, 288, 224);
    MIi_CpuClearFast(0, sub_oam_shadow, 0x60);
}

/* Hide every sprite of both engines. */
SpriteScreen::~SpriteScreen()
{
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_OAM), HW_OAM_SIZE);
    MIi_CpuClearFast(OBJ_OFFSCREEN_Y, reinterpret_cast<GXOamAttr *>(HW_DB_OAM), HW_DB_OAM_SIZE);
}
