/* Crossing points in the horizontal plane. */
#ifndef IOH_TRIANGLE_COLLISION_HPP
#define IOH_TRIANGLE_COLLISION_HPP

#include <nitro/fx/fx.h>

struct MapTriangle;

#define QUAD_CORNERS 4 /* and as many edges */

bool segment_plane_hit(VecFx32 *out, VecFx32 *origin, VecFx32 *dir, VecFx32 *plane_point,
                       const VecFx32 *normal);
int triangle_sphere_hit(VecFx32 *out, int *distance, VecFx32 *point, int radius, VecFx32 *corner_a,
                        VecFx32 *corner_b, VecFx32 *corner_c, MapTriangle *triangle);
bool segments_cross(VecFx32 *out, VecFx32 *start, VecFx32 *end, VecFx32 *from, VecFx32 *to);
bool quad_edge_cross(VecFx32 *hit, VecFx32 *edge_start, VecFx32 *edge_end, VecFx32 *from,
                     VecFx32 *to, VecFx32 *quad);

#endif
