/* debug_assert_ctx.hpp, the header of debug_assert_ctx.cpp: DebugAssertCtx, the assert handler's
 * base class (the message buffer, the ring of ignored asserts and the report path). The assert
 * screen's derived context is debug_print.hpp's DebugAssertDisplayCtx. */
#ifndef IOH_DEBUG_ASSERT_CTX_HPP
#define IOH_DEBUG_ASSERT_CTX_HPP

#include "common/types.h"

/* One ignored assert. */
struct DebugAssertIgnore {
    const char *file;
    int line;
};

IOH_CHECK_SIZE(DebugAssertIgnore, 0x8);

/* What DebugAssertCtx::display returns, read by report(); any other value stops the game with
 * exit(value). */
enum DebugAssertAction {
    DEBUG_ASSERT_IGNORE = -3,   /* add the assert to the ignored ring and go on */
    DEBUG_ASSERT_CONTINUE = -2, /* go on */
    DEBUG_ASSERT_HALT = -1,     /* hang (the base display's answer) */
};

class DebugAssertCtx
{
  public:
    DebugAssertCtx(int message_size, int ignore_capacity);
    virtual ~DebugAssertCtx();
    /* Unless ignored, format the message and show it, then act on display's DebugAssertAction. */
    virtual void report(const char *file, int line, const char *func, const char *cond,
                        const char *fmt, ...);
    virtual void install();
    virtual bool is_ignored(const char *file, int line, const char *unused);
    virtual void ignore(const char *file, int line);
    virtual DebugAssertAction display(const char *file, int line, const char *func,
                                      const char *cond, const char *message);

    char *message;
    DebugAssertIgnore *ignored;
    int ignore_capacity;
    int ignore_next; /* the ring's next slot */
};

IOH_CHECK_OFFSET(DebugAssertCtx, message, 0x04);
IOH_CHECK_OFFSET(DebugAssertCtx, ignored, 0x08);
IOH_CHECK_OFFSET(DebugAssertCtx, ignore_capacity, 0x0c);
IOH_CHECK_OFFSET(DebugAssertCtx, ignore_next, 0x10);
IOH_CHECK_SIZE(DebugAssertCtx, 0x14);

/* The installed handler; the static default handler when none is. */
extern DebugAssertCtx *debug_assert_current_context;
extern DebugAssertCtx debug_assert_default_context;

#endif
