// host-test: src/system/input/TouchManager.cpp src/system/input/touch_manager_row.cpp
// host-test: src/system/input/input_touch_init.cpp src/ui/menu_widget.cpp src/system/objects/ManageList.cpp
/* touch.cpp: the touch panel's start-up and TouchManager's key groups (docs/systems/input.md). */
#include "game_heap.hpp"
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <nitro/gx/gx.h>

#include "system/input/TouchManager.hpp"
#include "system/input/input.hpp"
#include "system/input/input_touch_init.hpp"
#include "ui/menu_widget.hpp"

/* What input_update fills each frame (input.cpp); the tests set them. */
u8 g_touch_flags;
u16 g_touch_x;
u16 g_touch_y;

namespace {
int g_fade_layer[2];
int g_master_brightness;
int g_tp_calls;
bool g_tp_has_calibration;
int g_terminated;
int g_calibration_set;
} // namespace

bool brightness_fade_active(int layer)
{
    return g_fade_layer[layer];
}

/* The SDK's brightness read (gx.c), behind GX_GetMasterBrightness: the test's value for the main engine. */
extern "C" int GXx_GetMasterBrightness_(vu16 *reg)
{
    return reg == &reg_GX_MASTER_BRIGHT ? g_master_brightness : 0;
}

extern "C" void TP_Init(void)
{
    g_tp_calls++;
}

extern "C" int TP_GetUserInfo(TPCalibrateParam *param)
{
    if (!g_tp_has_calibration)
        return 0;
    param->x0 = 1;
    param->y0 = 2;
    param->xDotSize = 3;
    param->yDotSize = 4;
    return 1;
}

extern "C" void TP_SetCalibrateParam(const TPCalibrateParam *param)
{
    g_calibration_set = param->x0 + param->y0 + param->xDotSize + param->yDotSize;
}

extern "C" void OS_Terminate(void)
{
    g_terminated++;
}

namespace {

/* A button that counts what the touch did to it. */
struct Button : MenuWidget {
    int presses, outsides, none;
    Button() : presses(0), outsides(0), none(0) {}
    void press() { presses++; }
    void outside() { outsides++; }
    void not_touching() { none++; }
};

void touch(int x, int y, u8 flags)
{
    g_touch_x = x;
    g_touch_y = y;
    g_touch_flags = flags;
}

void test_touch_init()
{
    // With a stored calibration it is installed. With none the program stops: OS_Terminate does not return on the DS,
    // but does here, so what comes after it is not checked.
    g_tp_has_calibration = true;
    input_touch_init();
    CHECK(g_tp_calls == 1 && g_calibration_set == 10 && g_terminated == 0);
    g_tp_has_calibration = false;
    g_calibration_set = 0;
    input_touch_init();
    CHECK(g_terminated == 1);
}

void test_widget_rect()
{
    // The rectangle is inclusive at both ends: x .. x + width, y .. y + height.
    Button b;
    b.rect_set(10, 20, 30, 40);
    touch(40, 60, TOUCH_DOWN);
    CHECK(b.contains_touch() == 1);
    touch(41, 60, TOUCH_DOWN);
    CHECK(b.contains_touch() == 0);
    touch(10, 20, TOUCH_DOWN | TOUCH_PRESSED);
    CHECK(b.update_hover() == MENU_TOUCH_INSIDE && b.press_started == 1 && b.presses == 1);
    touch(10, 20, 0); // the position stays after the stylus lifts; only the flags say so
    CHECK(b.update_hover() == MENU_TOUCH_NONE && b.press_started == 0 && b.none == 1);
}

void test_widget_gates()
{
    Button b;
    b.rect_set(0, 0, 20, 20);

    // press_gate: the stylus came down this frame, inside.
    touch(5, 5, TOUCH_DOWN | TOUCH_PRESSED);
    b.update_hover();
    CHECK(b.press_gate() && !b.repeat_gate() && !b.release_gate());

    // repeat_gate: a press that started inside is still held there when the touch repeat fires.
    touch(5, 5, TOUCH_DOWN | TOUCH_REPEAT);
    b.update_hover();
    CHECK(b.repeat_gate() && !b.press_gate());

    // Sliding out clears the press: no confirm, and no release on the outside frame.
    touch(50, 50, TOUCH_DOWN | TOUCH_REPEAT);
    b.update_hover();
    CHECK(!b.repeat_gate() && b.press_started == 0);

    // release_gate: the stylus lifted this frame and the previous frame was inside.
    touch(5, 5, TOUCH_DOWN);
    b.update_hover();
    touch(5, 5, TOUCH_RELEASED);
    b.update_hover();
    CHECK(b.release_gate() && b.touch_released());
    touch(50, 50, TOUCH_DOWN);
    b.update_hover();
    touch(50, 50, TOUCH_RELEASED);
    b.update_hover();
    CHECK(!b.release_gate() && b.touch_released());

    // set_outside: hover outside, the press dropped, outside() called, last frame's hover kept.
    touch(5, 5, TOUCH_DOWN | TOUCH_PRESSED);
    b.update_hover();
    int outsides = b.outsides;
    b.set_outside();
    CHECK(b.hover == MENU_TOUCH_OUTSIDE && b.prev_hover == MENU_TOUCH_INSIDE && b.press_started == 0);
    CHECK(b.outsides == outsides + 1);
}

void test_groups()
{
    TouchManager manager;
    Button low_a, low_b, high, later;
    manager.row_add(&high, 0, 0, 50, 50, 5);
    TouchManagerRow *row_a = manager.row_add(&low_a, 100, 100, 10, 10, 2);
    manager.row_add(&low_b, 0, 0, 50, 50, 2);
    manager.row_add(&later, 0, 0, 50, 50, 9);
    CHECK(manager.count == 4);

    // The lower key takes the touch: group 2 is asked, a widget in it is touched, so groups 5 and 9 are only told
    // the touch is outside them. Every row of the touched group is still asked.
    touch(10, 10, TOUCH_DOWN);
    CHECK(manager.update());
    CHECK(low_b.presses == 1 && low_a.outsides == 1);
    CHECK(high.presses == 0 && high.outsides == 1 && later.outsides == 1);
    CHECK(manager.find_row(2) == &low_b && manager.find_row(5) == &high);
    CHECK(manager.find_row(3) == 0);

    // No widget of a group touched: the next group is asked.
    touch(10, 10, TOUCH_DOWN);
    row_a->enable_gated(0);
    manager.row_add(&low_a, 100, 100, 10, 10, 2)->deactivate(); // a row dropped before the update
    low_b.rect_set(200, 200, 5, 5);
    int high_presses = high.presses;
    manager.update();
    CHECK(high.presses == high_presses + 1 && later.outsides == 2);
    CHECK(manager.count == 4); // the deactivated row is removed by the update

    // A disabled row is skipped by update and find_row, and cannot be enabled once deactivated.
    CHECK(manager.find_row(2) == 0);
    row_a->deactivate();
    row_a->enable_gated(1);
    CHECK(row_a->enabled_get() == 0 && row_a->widget_get() == 0);
    manager.update();
    CHECK(manager.count == 3);

    // Disabled manager: update does nothing and still returns true.
    int later_outsides = later.outsides;
    manager.enabled_set(0);
    CHECK(manager.update());
    CHECK(later.outsides == later_outsides);
    manager.reset(); // empties the list and enables the manager again
    CHECK(manager.count == 0 && manager.enabled == 1);
}

void test_gate()
{
    TouchManager manager;
    Button b;
    manager.row_add(&b, 0, 0, 50, 50, 1);
    touch(5, 5, TOUCH_DOWN);

    // Any fade layer on either screen, or the main engine's brightness away from normal, holds the update.
    g_fade_layer[0] = 1;
    manager.update_gated();
    g_fade_layer[0] = 0;
    g_fade_layer[1] = 1;
    manager.update_gated();
    g_fade_layer[1] = 0;
    g_master_brightness = -16;
    CHECK(manager.update_gated());
    CHECK(b.presses == 0);
    g_master_brightness = 0;
    manager.update_gated();
    CHECK(b.presses == 1);
}

} // namespace

int main()
{
    test_touch_init();
    test_widget_rect();
    test_widget_gates();
    test_groups();
    test_gate();
    return host_check_report("touch");
}
