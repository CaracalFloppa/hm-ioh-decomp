/* triangle_test.hpp: the point-in-triangle test the touch-target pick
 * (target_under_screen_point) runs on projected screen points. */
#ifndef IOH_TRIANGLE_TEST_HPP
#define IOH_TRIANGLE_TEST_HPP

/* A point on the screen (world_to_screen's output). */
struct ScreenPoint {
    int x;
    int y;
};

/* A triangle of three projected corners. */
struct ScreenTriangle {
    ScreenPoint p[3];
};

/* The point's side of the edge: 1, -1, or 0 on its line. */
int triangle_orientation_test(ScreenPoint *point, ScreenPoint *edge);
/* 1 inside, -1 on an edge or a corner, 0 outside. */
int point_in_triangle_test(ScreenPoint *point, ScreenTriangle *triangle);

#endif
