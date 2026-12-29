/* debug_print.hpp: the debug print layer and the assert screen's context DebugAssertDisplayCtx. */
#ifndef IOH_DEBUG_PRINT_HPP
#define IOH_DEBUG_PRINT_HPP

#include "system/debug/debug_assert_ctx.hpp"

void debug_print_at(int screen, int x, int y, const char *fmt, ...);
void debug_print_begin();
void debug_print_card_event();
void debug_print_enable(bool enable);
void debug_print_flush();
void debug_print_init();
void debug_print_mode(bool enable);
void debug_print_vblank();

/* The application's context: the base plus the assert screen's frame counter, which wraps past 80.
 * Its destructor is implicit (GameApp::run deletes the context). */
class DebugAssertDisplayCtx : public DebugAssertCtx
{
  public:
    /* The application's handler (FarmMain.cpp's GameApp constructor): a 1000-byte message buffer,
     * room for 20 ignored asserts; installs itself. */
    DebugAssertDisplayCtx() : DebugAssertCtx(1000, 20)
    {
        install();
    }

    /* The base display, then the assert screen until B + X + Y; DEBUG_ASSERT_IGNORE when "ignore"
     * is on, else DEBUG_ASSERT_CONTINUE. */
    virtual DebugAssertAction display(const char *file, int line, const char *func,
                                      const char *cond, const char *msg);

    s32 frame_count;
};

IOH_CHECK_OFFSET(DebugAssertDisplayCtx, frame_count, 0x14);
IOH_CHECK_SIZE(DebugAssertDisplayCtx, 0x18);

#endif
