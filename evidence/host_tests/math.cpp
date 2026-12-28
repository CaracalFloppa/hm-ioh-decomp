// host-test: src/system/math/random.cpp src/system/math/triangle_test.cpp
/* math.cpp: the random number generator and the point-in-triangle test (docs/systems/math.md). */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include "system/math/random.hpp"
#include "system/math/triangle_test.hpp"

namespace {

void test_sequence()
{
    // Before any seed the state is 0xDEADBEEF; each draw is the top half of one LCG step. The expected values are
    // the C library's LCG worked by hand from that state.
    CHECK(rand_u16() == 0x1c01);
    CHECK(rand_u16() == 0x9f39);
    CHECK(rand_u32() == 0x6ac67d41u); // two steps, the first on top

    // A seed of 0 (the clock seed at any time whose hour, minute or second is 0) starts 0x0000, 0xd3dc.
    rand_seed_set(0);
    CHECK(rand_u16() == 0x0000);
    CHECK(rand_u16() == 0xd3dc);

    // The seed is the whole 32-bit state; reseeding repeats the sequence.
    rand_seed_set(-1);
    unsigned int first = rand_u16();
    rand_seed_set(-1);
    CHECK(rand_u16() == first);
}

void test_bounds()
{
    rand_seed_set(1234);
    bool seen_min = false, seen_max = false;
    for (int i = 0; i < 2000; i++) {
        u32 v = rand_range(3, 7);
        CHECK(v >= 3 && v <= 7);
        seen_min |= v == 3;
        seen_max |= v == 7;
        u32 w = rand_range(7, 3); // either order
        CHECK(w >= 3 && w <= 7);
        CHECK(rand_up_to(0) == 0);
    }
    CHECK(seen_min && seen_max); // both bounds included

    // rand_range(n, n) is n and still takes two steps of the generator.
    rand_seed_set(99);
    CHECK(rand_range(5, 5) == 5);
    unsigned int after_range = rand_u16();
    rand_seed_set(99);
    rand_u16();
    rand_u16();
    CHECK(rand_u16() == after_range);

    // rand_percent: 0 never, 100 always.
    for (int i = 0; i < 500; i++) {
        CHECK(!rand_percent(0));
        CHECK(rand_percent(100));
    }

    u32 a = 1, b = 2;
    swap(a, b);
    CHECK(a == 2 && b == 1);
}

void test_triangle()
{
    ScreenTriangle t = {{{0, 0}, {10, 0}, {0, 10}}};
    ScreenTriangle reversed = {{{0, 0}, {0, 10}, {10, 0}}};
    ScreenPoint inside = {2, 2}, edge = {5, 0}, corner = {10, 0}, hypotenuse = {5, 5}, outside = {6, 6};

    CHECK(point_in_triangle_test(&inside, &t) == 1);
    CHECK(point_in_triangle_test(&inside, &reversed) == 1); // either winding
    CHECK(point_in_triangle_test(&edge, &t) == -1);
    CHECK(point_in_triangle_test(&corner, &t) == -1);
    CHECK(point_in_triangle_test(&hypotenuse, &reversed) == -1);
    CHECK(point_in_triangle_test(&outside, &t) == 0);

    // A degenerate triangle (three points on a line): a point on the line counts as on an edge, any other point
    // is outside.
    ScreenTriangle flat = {{{0, 0}, {5, 0}, {10, 0}}};
    ScreenPoint on_line = {20, 0}, off_line = {3, 1};
    CHECK(point_in_triangle_test(&on_line, &flat) == -1);
    CHECK(point_in_triangle_test(&off_line, &flat) == 0);

    // Three corners on one pixel: every edge has no length, so every point of the screen is "on an edge".
    ScreenTriangle dot = {{{7, 7}, {7, 7}, {7, 7}}};
    ScreenPoint far_away = {200, 150};
    CHECK(point_in_triangle_test(&far_away, &dot) == -1);

    ScreenPoint edge_pts[2] = {{0, 0}, {10, 0}};
    ScreenPoint above = {5, 1}, below = {5, -1};
    CHECK(triangle_orientation_test(&above, edge_pts) == -triangle_orientation_test(&below, edge_pts));
}

} // namespace

int main()
{
    test_sequence();
    test_bounds();
    test_triangle();
    return host_check_report("math");
}
