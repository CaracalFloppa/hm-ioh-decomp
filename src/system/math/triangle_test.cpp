/* triangle_test.cpp: the point-in-triangle test. Its caller is the touch-target pick
 * target_under_screen_point (ITCM), which tests the touch point against each target's projected
 * corners. */
#include "system/math/triangle_test.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Which side of the edge edge[0] -> edge[1] the point lies on: the sign of the shoelace determinant
 * of the three. */
int triangle_orientation_test(ScreenPoint *point, ScreenPoint *edge)
{
    ScreenPoint at = *point;
    ScreenPoint from = edge[0];
    ScreenPoint to = edge[1];
    int turn = at.x * (from.y - to.y) + from.x * (to.y - at.y) + to.x * (at.y - from.y);

    if (turn > 0)
        return 1;
    if (turn < 0)
        return -1;
    return 0;
}

int point_in_triangle_test(ScreenPoint *point, ScreenTriangle *triangle)
{
    ScreenPoint first_edge[] = {{triangle->p[0].x, triangle->p[0].y},
                                {triangle->p[1].x, triangle->p[1].y}};
    ScreenPoint second_edge[] = {{triangle->p[1].x, triangle->p[1].y},
                                 {triangle->p[2].x, triangle->p[2].y}};
    ScreenPoint third_edge[] = {{triangle->p[2].x, triangle->p[2].y},
                                {triangle->p[0].x, triangle->p[0].y}};
    int first_turn = triangle_orientation_test(point, first_edge);
    int second_turn = triangle_orientation_test(point, second_edge);
    int third_turn = triangle_orientation_test(point, third_edge);

    if (first_turn > 0 && second_turn > 0 && third_turn > 0)
        return 1;
    if (first_turn < 0 && second_turn < 0 && third_turn < 0)
        return 1;
    if (first_turn >= 0 && second_turn >= 0 && third_turn >= 0)
        return -1;
    if (first_turn <= 0 && second_turn <= 0 && third_turn <= 0)
        return -1;
    return 0;
}
