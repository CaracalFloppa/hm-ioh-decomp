/* debug_assert_ctx.cpp: the assert handler's base class: the message buffer, the list of ignored
 * asserts (file, line) and the report path. install is defined in FarmMain.cpp. */
#include "system/debug/debug_assert_ctx.hpp"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// --------------------
// DATA
// --------------------

/* The default handler and the installed one, which starts out as the default. */
DebugAssertCtx debug_assert_default_context(0, 0);

DebugAssertCtx *debug_assert_current_context = &debug_assert_default_context;

// --------------------
// FUNCTIONS
// --------------------

DebugAssertCtx::DebugAssertCtx(int message_size, int ignore_capacity)
{
    message = 0;
    ignored = 0;
    this->ignore_capacity = 0;
    ignore_next = 0;
    if (message_size > 0)
        message = new char[message_size];
    if (ignore_capacity > 0) {
        ignored = new DebugAssertIgnore[ignore_capacity];
        this->ignore_capacity = ignore_capacity;
    }
}

/* Free both buffers; an installed handler hands back to the default one. */
DebugAssertCtx::~DebugAssertCtx()
{
    delete[] message;
    delete[] ignored;
    if (debug_assert_current_context == this)
        debug_assert_current_context = &debug_assert_default_context;
}

void DebugAssertCtx::report(const char *file, int line, const char *func, const char *cond,
                            const char *fmt, ...)
{
    va_list arguments;
    DebugAssertAction status;

    if (is_ignored(file, line, func))
        return;
    if (message != 0) {
        if (fmt == 0) {
            *message = 0;
        } else {
            va_start(arguments, fmt);
            vsprintf(message, fmt, arguments);
            va_end(arguments);
        }
    }
    status = display(file, line, func, cond, message);
    if (status != DEBUG_ASSERT_IGNORE) {
        if (status == DEBUG_ASSERT_CONTINUE)
            return;
        if (status != DEBUG_ASSERT_HALT)
            exit(status);
        for (;;)
            ;
    }
    ignore(file, line);
}

/* Whether the assert at `file`:`line` is ignored (`unused`, its function's name, is not read). */
bool DebugAssertCtx::is_ignored(const char *file, int line, const char *unused)
{
    int i;

    if (ignored != 0 && file != 0 && line > 0) {
        for (i = 0; i < ignore_capacity; i++) {
            /* The file names compare as pointers: the same name from another file's string is a
             * different assert. */
            if (ignored[i].file == file && ignored[i].line == line)
                return true;
        }
    }
    return false;
}

void DebugAssertCtx::ignore(const char *file, int line)
{
    if (ignored == 0 || file == 0)
        return;
    if (line <= 0)
        return;
    ignored[ignore_next].file = file;
    ignored[ignore_next].line = line;
    ignore_next = (ignore_next + 1) % ignore_capacity;
}

/* The base shows nothing. */
DebugAssertAction DebugAssertCtx::display(const char *file, int line, const char *func,
                                          const char *cond, const char *message)
{
    return DEBUG_ASSERT_HALT;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_021151cc;
