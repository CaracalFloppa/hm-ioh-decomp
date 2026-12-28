/* gx_display_init.hpp: the header of gx_display_init.cpp, the display set-up the scenes run. A
 * scene's display-init block calls gx_display_init_hook_pre_main, gx_display_init_main,
 * gx_display_init_hook_pre_sub and gx_display_init_sub in that order. The file ends with the 3D
 * light color. */
#ifndef IOH_GX_DISPLAY_INIT_HPP
#define IOH_GX_DISPLAY_INIT_HPP

#include "common/types.h"

/* Every VRAM bank released, the LCDC VRAM, both OAMs and both palettes cleared (GameApp's
 * constructor). */
void game_app_display_reset(void);
void gx_display_init_hook_pre_main(void); /* empty */
void gx_display_init_hook_pre_sub(void);  /* empty */
void gx_display_init_main(void);          /* main engine: 3D on BG0, VRAM banks, display on */
void gx_display_init_sub(void); /* sub engine: BG/OBJ banks, every layer visible, display on */
/* Enables every BG/OBJ plane of one engine (main when engine != 0, else sub) and zeroes its four BG
 * scroll offsets; returns the plane bits it found (DISPCNT bits 8-12). */
int gx_planes_enable_and_bg_scroll_reset(int main_engine);

/* The 3D light color: three 5-bit channels (the field packs them for NNS_G3dGlbLightColor). */
#define GX_LIGHT_CHANNEL_FULL 31 /* a channel's brightest value: the three of them are white */

/* OAM attribute 0 of an object at y 192, the first line below the screen: it does not show. */
#define OBJ_OFFSCREEN_Y 192

/* The light color's channels, in gx_light_color_set's order (FieldScene::light_setup passes them to
 * GX_RGB). */
enum GxLightChannel { GX_LIGHT_RED, GX_LIGHT_GREEN, GX_LIGHT_BLUE, GX_LIGHT_CHANNEL_COUNT };

u8 *gx_light_color_get(void);
void gx_light_color_reset(void);
void gx_light_color_set(int red, int green, int blue);

#endif
