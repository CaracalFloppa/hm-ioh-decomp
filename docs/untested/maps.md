# Untested: The map and its files

What the tests of [The map and its files](../systems/maps.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/field/map3d_object_rules.cpp`

| Function | What can change unnoticed |
|---|---|
| `map_object_first_frame` | a number one higher |

## `src/game/field/summit_sky.cpp`

| Function | What can change unnoticed |
|---|---|
| `SummitSky::update` | a number that becomes 0; a condition reversed (2 places); the call to `NNSi_G3dModifyPolygonAttrMask` left out; a number one lower |
| `SummitSky::load_layers` | the call to `game_date_get` left out; a number that becomes 0 |
| `SummitSky::set_blend` | the call to `NNS_G3dMdlSetMdlAlphaAll` left out (2 places) |
| `SummitSky::SummitSky` | a number one higher |
| `SummitSky::~SummitSky` | a number one higher |

No session enters the destructor of `SummitSky`.
