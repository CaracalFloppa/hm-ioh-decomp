/* Crossing points in the horizontal plane: a person's circle against a map's triangle, and a
 * line against another line or a quad's edges. */
#include "game/field/triangle_collision.hpp"

#include <nitro/fx/fx_vec.h>

#include "game/field/map3d.hpp"

// --------------------
// DATA
// --------------------

static const VecFx32 plane_normal_up = {0, FX32_ONE, 0};
static const VecFx32 zero_vector = {0, 0, 0};

#include <nitro/itcm_begin.h>

// --------------------
// FUNCTIONS
// --------------------

/* origin + offset. */
static inline fx32 offset_coordinate(const fx32 &origin, fx32 offset)
{
    return offset + origin;
}

/* Where the segment from `origin` to `origin` + `dir` crosses the plane through `plane_point`;
 * false when it does not, or only at `origin` itself. */
bool segment_plane_hit(VecFx32 *out, VecFx32 *origin, VecFx32 *dir, VecFx32 *plane_point,
                       const VecFx32 *normal)
{
    VecFx32 to_plane;
    fx32 numerator;
    fx32 den;
    fx32 scale;

    VEC_Subtract(plane_point, origin, &to_plane);
    numerator = VEC_DotProduct(normal, &to_plane);
    den = VEC_DotProduct(dir, normal);
    if (den == 0)
        return false;
    scale = FX_Div(numerator, den);
    if (scale <= 0 || scale > FX32_ONE)
        return false;
    VEC_MultAdd(scale, dir, origin, out);
    return true;
}

/* Whether a triangle comes within `radius` of `point`, seen at the point's height; `out` is the
 * triangle's nearest place there and `distance` how far it is. A triangle turned away from the
 * point is never hit.
 *
 * At the point's height the triangle is a line between the two of its edges that cross that
 * height. The nearest place is on that line, or at one of its ends. */
int triangle_sphere_hit(VecFx32 *out, int *distance, VecFx32 *point, int radius, VecFx32 *corner_a,
                        VecFx32 *corner_b, VecFx32 *corner_c, MapTriangle *triangle)
{
    VecFx32 edge;
    VecFx32 crossings[3];
    int crossing_distance[3];
    VecFx32 crossing;
    VecFx32 segment;
    VecFx32 to_point;
    VecFx32 segment_back;
    VecFx32 to_point_back;
    VecFx32 nearest;
    int count = 0;
    int hit_distance;
    fx32 along;
    fx32 along_back;
    int i;

    VEC_Subtract(corner_a, point, &edge);
    if (VEC_DotProduct(&edge, &triangle->normal) > 0) {
        VEC_Subtract(corner_b, point, &edge);
        if (VEC_DotProduct(&edge, &triangle->normal) > 0) {
            VEC_Subtract(corner_c, point, &edge);
            if (VEC_DotProduct(&edge, &triangle->normal) > 0)
                return count;
        }
    }
    VEC_Subtract(corner_b, corner_a, &edge);
    if (segment_plane_hit(&crossing, corner_a, &edge, point, &plane_normal_up)) {
        crossings[count] = crossing;
        crossing_distance[count] = VEC_Distance(point, &crossing);
        count++;
    }
    VEC_Subtract(corner_c, corner_b, &edge);
    if (segment_plane_hit(&crossing, corner_b, &edge, point, &plane_normal_up)) {
        crossings[count] = crossing;
        crossing_distance[count] = VEC_Distance(point, &crossing);
        count++;
    }
    VEC_Subtract(corner_a, corner_c, &edge);
    if (segment_plane_hit(&crossing, corner_c, &edge, point, &plane_normal_up)) {
        crossings[count] = crossing;
        crossing_distance[count] = VEC_Distance(point, &crossing);
        count++;
    }
    if (count != 2)
        return 0;
    VEC_Subtract(&crossings[1], &crossings[0], &segment);
    VEC_Subtract(point, &crossings[0], &to_point);
    along = VEC_DotProduct(&segment, &to_point);
    VEC_Subtract(&crossings[0], &crossings[1], &segment_back);
    VEC_Subtract(point, &crossings[1], &to_point_back);
    along_back = VEC_DotProduct(&segment_back, &to_point_back);
    if (along > 0 && along_back > 0) {
        fx32 length = VEC_Mag(&segment);
        VEC_MultAdd(FX_Div(along, FX_Mul(length, length)), &segment, &zero_vector, &nearest);
        hit_distance = VEC_Distance(&to_point, &nearest);
        if (hit_distance > radius)
            return 0;
        VEC_Add(&crossings[0], &nearest, out);
        *distance = hit_distance;
    } else {
        i = crossing_distance[0] >= crossing_distance[1];
        hit_distance = crossing_distance[i];
        if (hit_distance > radius)
            return 0;
        *out = crossings[i];
        *distance = hit_distance;
    }
    return 1;
}

/* Whether the lines start-end and from-to cross, seen from above; `out` is where, at height 0. */
bool segments_cross(VecFx32 *out, VecFx32 *start, VecFx32 *end, VecFx32 *from, VecFx32 *to)
{
    VecFx32 segment;
    VecFx32 offset;
    VecFx32 edge;
    VecFx32 other_edge;
    fx32 denom;
    fx32 scale;
    fx32 other_scale;

    VEC_Subtract(start, end, &segment);
    if (VEC_Mag(&segment) <= 0)
        return false;
    VEC_Subtract(from, to, &segment);
    if (VEC_Mag(&segment) <= 0)
        return false;
    VEC_Subtract(start, from, &offset);
    VEC_Subtract(end, start, &edge);
    VEC_Subtract(to, from, &other_edge);
    denom = -FX_Mul(edge.z, other_edge.x) + FX_Mul(edge.x, other_edge.z);
    if (denom == 0)
        return false;
    scale = FX_Div(FX_Mul(offset.z, other_edge.x) - FX_Mul(offset.x, other_edge.z), denom);
    other_scale = FX_Div(FX_Mul(offset.z, edge.x) - FX_Mul(offset.x, edge.z), denom);
    if (scale < 0 || scale > FX32_ONE || other_scale < 0 || other_scale > FX32_ONE)
        return false;
    VEC_Set(out, offset_coordinate(start->x, FX_Mul(edge.x, scale)), 0,
            offset_coordinate(start->z, FX_Mul(edge.z, scale)));
    return true;
}

/* The edge of `quad` that the line from-to crosses nearest `from`, seen from above. `hit` is
 * where the line crosses the last edge it crosses, not always the nearest one. */
bool quad_edge_cross(VecFx32 *hit, VecFx32 *edge_start, VecFx32 *edge_end, VecFx32 *from,
                     VecFx32 *to, VecFx32 *quad)
{
    int nearest = 0x7fffffff;
    bool found = false;
    int i;

    for (i = 0; i < QUAD_CORNERS; i++) {
        VecFx32 start;
        VecFx32 end;
        VEC_Set(&start, quad[i].x, quad[i].y, quad[i].z);
        VEC_Set(&end, quad[(i + 1) % QUAD_CORNERS].x, quad[(i + 1) % QUAD_CORNERS].y,
                quad[(i + 1) % QUAD_CORNERS].z);
        if (segments_cross(hit, from, to, &start, &end)) {
            int crossing_distance = VEC_Distance(from, hit);
            if (crossing_distance < nearest) {
                nearest = crossing_distance;
                *edge_start = start;
                *edge_end = end;
                found = true;
            }
        }
    }
    return found;
}

#include <nitro/itcm_end.h>

/* {FX32_ONE, 0}; no code reads it. */
static const fx32 s_unk_020ce390[] = {FX32_ONE, 0};
