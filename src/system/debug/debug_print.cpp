/* debug_print.cpp: the debug print layer, empty in the final build, and the assert screen that uses
 * it. Every print function does nothing. The engine still calls them: the boot and frame loop
 * (FarmMain.cpp: init, vblank, card_event, flush), the assert screen (below: begin, enable, vblank,
 * at, flush) and the Sub* screens' constructors (mode). */
#include "system/debug/debug_print.hpp"

#include <nitro/gx/g2.h>
#include <nitro/gx/gx.h>
#include <nitro/os.h>

#include "system/debug/debug_assert_ctx.hpp"
#include "system/input/input.hpp"
#include "system/sprite/brightness_fade.hpp"

// --------------------
// FUNCTIONS
// --------------------

void debug_print_init()
{
}

void debug_print_begin()
{
}

void debug_print_card_event()
{
}

void debug_print_vblank()
{
}

void debug_print_flush()
{
}

void debug_print_mode(bool enable)
{
}

void debug_print_enable(bool enable)
{
}

/* Print at (x, y) on a debug screen, printf-style; the callers pass the screen and position first
 * (ground.cpp, the assert screen). Its body is empty in the final build. */
void debug_print_at(int screen, int x, int y, const char *fmt, ...)
{
}

/* The assert screen. Shows the base display, then loops on the sub screen's debug print: R toggles
 * "ignore", holding B + X + Y leaves. (The screen's own line says X ignores the error; the toggle
 * is R.) Nothing in the game calls report, and the prints are empty, so the screen never shows. */
DebugAssertAction DebugAssertDisplayCtx::display(const char *file, int line, const char *func,
                                                 const char *cond, const char *msg)
{
    int saved_planes;
    bool ignore;

    /* These are the main screen's planes, but the exit gives them to the sub screen. */
    saved_planes = GX_GetVisiblePlane();
    GXS_SetVisiblePlane(GX_PLANEMASK_BG3);
    G2S_SetBG3Offset(0, 0);

    debug_print_begin();
    debug_print_enable(true);
    brightness_fade_stop(FADE_SCREEN_SUB);
    DebugAssertCtx::display(file, line, func, cond, msg);

    ignore = false;
    frame_count = 0;
    for (;;) {
        OS_WaitVBlankIntr();
        debug_print_vblank();
        input_update();
        if (g_keys_pressed & PAD_BUTTON_R) {
            ignore = !ignore;
        }
        if ((g_keys_held & PAD_BUTTON_B) && (g_keys_held & PAD_BUTTON_X) &&
            (g_keys_held & PAD_BUTTON_Y)) {
            debug_print_flush();
            break;
        }
        if (frame_count < 60) {
            debug_print_at(0, 10, 2, "<<ASSERT>>");
        } else if (frame_count > 80) {
            frame_count = 0;
        }
        frame_count++;
        debug_print_at(0, 0, 4, "Program exception !!");
        debug_print_at(0, 0, 5, "Please report this message.");
        debug_print_at(0, 0, 7, "File:%s", file != 0 ? file : "?");
        debug_print_at(0, 0, 8, "Line:%d", line > 0 ? line : 0);
        debug_print_at(0, 0, 9, "Func:%s", func != 0 ? func : "?");
        debug_print_at(0, 0, 10, "Cond:%s", cond != 0 ? cond : "?");
        debug_print_at(0, 0, 11, "%s", msg != 0 ? msg : "?");
        debug_print_at(0, 0, 14, "Press X to ignore this error.");
        debug_print_at(0, 0, 15, "Press B + X + Y to continue.");
        debug_print_at(0, 0, 17, "[%s] Ignore (press R)", ignore ? "O" : " ");
        debug_print_flush();
    }

    GXS_SetVisiblePlane(saved_planes);
    return ignore ? DEBUG_ASSERT_IGNORE : DEBUG_ASSERT_CONTINUE;
}
