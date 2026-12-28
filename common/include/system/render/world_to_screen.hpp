/* world_to_screen.hpp: world_to_screen, the game's copy of NitroSystem's NNS_G3dWorldPosToScrPos in
 * fast memory. */
#ifndef IOH_WORLD_TO_SCREEN_HPP
#define IOH_WORLD_TO_SCREEN_HPP

#include "common/fx.hpp"
#include "common/types.h"

/* Project `pos` through the current camera and projection matrices into the viewport and write the
 * screen point. Returns 0 when it lies on screen, -1 when not. */
int world_to_screen(const VecFx32 *pos, int *screen_x, int *screen_y);

#endif
