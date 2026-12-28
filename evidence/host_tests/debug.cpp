// host-test: src/system/debug/debug_assert_ctx.cpp src/system/debug/debug_print.cpp
/* debug.cpp: the assert handler and the assert screen (docs/systems/debug.md). */
#include "game_heap.hpp"
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include <nitro/gx/gx.h>

#include "system/debug/debug_assert_ctx.hpp"
#include "system/debug/debug_print.hpp"
#include "system/input/input.hpp"
#include "system/sprite/brightness_fade.hpp"

/* DebugAssertCtx::install is FarmMain.cpp's; it only makes the context current. */
void DebugAssertCtx::install()
{
    debug_assert_current_context = this;
}

/* The pad as input_update leaves it; the test plays a script of frames. */
u16 g_keys_pressed, g_keys_held, g_keys_released;

namespace {
struct Frame {
    u16 pressed, held;
};
const Frame *g_script;
int g_frame, g_frames_waited;
int g_fade_stopped = -1;
} // namespace

void input_update(void)
{
    g_keys_pressed = g_script[g_frame].pressed;
    g_keys_held = g_script[g_frame].held;
    g_frame++;
}

extern "C" void OS_WaitVBlankIntr(void)
{
    g_frames_waited++;
}

void brightness_fade_stop(int layer)
{
    g_fade_stopped = layer;
}

namespace {

const u16 LEAVE = PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y;

/* A handler that answers with a fixed action and records what it was shown. */
struct Scripted : DebugAssertCtx {
    int answer, shown;
    char last[64];
    Scripted(int message_size, int capacity, int answer)
        : DebugAssertCtx(message_size, capacity), answer(answer), shown(0)
    {
        last[0] = 0;
    }
    int display(const char *, int, const char *, const char *, const char *message)
    {
        shown++;
        std::strncpy(last, message ? message : "(none)", sizeof(last) - 1);
        return answer;
    }
};

void test_report()
{
    static const char file_a[] = "Game.cpp";
    static const char file_a_copy[] = "Game.cpp";

    // Continue: shown every time, never ignored. The message is formatted into the buffer.
    Scripted cont(64, 2, DEBUG_ASSERT_CONTINUE);
    cont.report(file_a, 10, "f", "x", "value %d", 7);
    cont.report(file_a, 10, "f", "x", "value %d", 8);
    CHECK(cont.shown == 2 && std::strcmp(cont.last, "value 8") == 0);
    cont.report(file_a, 10, "f", "x", 0); // no format: an empty message
    CHECK(cont.last[0] == 0);

    // Ignore: shown once, then the same file pointer and line are skipped.
    Scripted ign(64, 2, DEBUG_ASSERT_IGNORE);
    ign.report(file_a, 10, "f", "x", 0);
    ign.report(file_a, 10, "f", "x", 0);
    CHECK(ign.shown == 1);
    // The file names compare as pointers: the same text from another string is another assert.
    ign.report(file_a_copy, 10, "f", "x", 0);
    CHECK(ign.shown == 2);
    // Line 0 or no file is never ignored.
    ign.report(file_a, 0, "f", "x", 0);
    ign.report(file_a, 0, "f", "x", 0);
    CHECK(ign.shown == 4);

    // The ring keeps the last `capacity` asserts: a third one pushes out the first.
    ign.report(file_a, 30, "f", "x", 0);
    CHECK(ign.shown == 5);
    CHECK(!ign.is_ignored(file_a, 10, 0) && ign.is_ignored(file_a_copy, 10, 0) && ign.is_ignored(file_a, 30, 0));

    // No message buffer: display gets the null pointer.
    Scripted bare(0, 0, DEBUG_ASSERT_IGNORE);
    bare.report(file_a, 10, "f", "x", "dropped %d", 1);
    bare.report(file_a, 10, "f", "x", 0);
    CHECK(bare.shown == 2 && std::strcmp(bare.last, "(none)") == 0); // nothing to ignore into
}

void test_install()
{
    CHECK(debug_assert_current_context == &debug_assert_default_context);
    DebugAssertDisplayCtx *screen = new DebugAssertDisplayCtx; // installs itself
    CHECK(debug_assert_current_context == screen);
    CHECK(screen->ignore_capacity == 20);
    delete screen; // hands back to the default
    CHECK(debug_assert_current_context == &debug_assert_default_context);

    // A handler that is not installed leaves the current one alone when it goes.
    DebugAssertDisplayCtx *first = new DebugAssertDisplayCtx;
    Scripted *other = new Scripted(0, 0, 0);
    delete other;
    CHECK(debug_assert_current_context == first);
    delete first;
}

void test_screen()
{
    DebugAssertDisplayCtx screen;
    // The engines' visible planes as the display registers hold them.
    const int main_planes = 0x13;
    GX_SetVisiblePlane(main_planes);
    GXS_SetVisiblePlane(0x1f);

    // R toggles "ignore" on its press frame; B + X + Y held leaves. Three presses of R: on.
    static const Frame toggle_on[] = {
        {PAD_BUTTON_R, PAD_BUTTON_R}, {0, PAD_BUTTON_R}, {PAD_BUTTON_R, PAD_BUTTON_R}, {PAD_BUTTON_R, PAD_BUTTON_R},
        {0, PAD_BUTTON_B | PAD_BUTTON_X}, {0, LEAVE}};
    g_script = toggle_on;
    g_frame = g_frames_waited = 0;
    CHECK(screen.display("Game.cpp", 1, "f", "x", "m") == DEBUG_ASSERT_IGNORE);
    CHECK(g_frame == 6 && g_frames_waited == 6);
    CHECK(g_fade_stopped == FADE_SCREEN_SUB);
    // On leaving, the sub engine gets the main engine's planes from before, not its own.
    CHECK(GXS_GetVisiblePlane() == main_planes && GX_GetVisiblePlane() == main_planes);
    CHECK(screen.frame_count == 5); // reset on entry, counted on each frame shown

    static const Frame leave_at_once[] = {{0, LEAVE}};
    g_script = leave_at_once;
    g_frame = 0;
    CHECK(screen.display("Game.cpp", 1, "f", "x", "m") == DEBUG_ASSERT_CONTINUE);
    CHECK(screen.frame_count == 0);

    // Through report: "ignore" on the screen puts the assert in the ring.
    static const char file[] = "Game.cpp";
    g_script = toggle_on;
    g_frame = 0;
    CHECK(!screen.is_ignored(file, 5, 0));
    screen.report(file, 5, "f", "x", "m");
    CHECK(screen.is_ignored(file, 5, 0));
}

} // namespace

int main()
{
    test_report();
    test_install();
    test_screen();
    return host_check_report("debug");
}
