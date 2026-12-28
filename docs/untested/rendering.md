# Untested: Displays and rendering

What the tests of [Displays and rendering](../systems/rendering.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/sprite/brightness_fade.cpp`

| Function | What can change unnoticed |
|---|---|
| `brightness_fade_state_reset` | a value not stored (4 places) |
| `brightness_fade_update` | a value not stored; a condition reversed |
| `brightness_fade_step` | a value not stored (2 places); a number one higher; a condition reversed |
| `brightness_fade_start` | a number one higher |

## `src/system/sprite/fade_overlay.cpp`

| Function | What can change unnoticed |
|---|---|
| `FadeOverlay::create_sprite` | a condition reversed; a value not stored |
| `FadeOverlay::release` | a number one higher |
| `FadeOverlay::show_tint` | a number one higher |
| `FadeOverlay::set_depth` | a number one higher |

No session enters the destructors of `FadeOverlay` and `Singleton<FadeOverlay>`.

## `src/system/sprite/screen_fade.cpp`

| Function | What can change unnoticed |
|---|---|
| `ScreenFade::ScreenFade` | a value not stored (4 places); the call to `CellSprite::draw_flags_set` left out; the call to `CellSprite::set_depth` left out |

No session enters the destructor of `ScreenFade`.

## `src/system/render/gx_display_init.cpp`

| Function | What can change unnoticed |
|---|---|
| `gx_display_init_main` | the call to `G3X_InitMtxStack` left out; a value not stored (2 places); the number 53,243 one higher; the number 53,243 one lower; a large constant one higher; a large constant one lower; a large constant that becomes 0 |
| `gx_light_color_set` | a value not stored (3 places) |

## `src/system/render/texture_size.cpp`

No session enters the destructors of `File` and `UnkClass_020CF888`.
