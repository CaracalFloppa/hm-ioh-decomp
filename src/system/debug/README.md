# system/debug

The assert handler with its screen, and the debug print layer, which is empty

Notes: docs/systems/debug.md.

Files ([how to read the list](../../README.md#original-files)):

- [`debug_assert_ctx.cpp`](debug_assert_ctx.cpp) \* — The assert handler's base class: the message buffer, the list of ignored asserts (file, line) and the report path
- [`debug_print.cpp`](debug_print.cpp) \* — The debug print layer, empty in the final build, and the assert screen that uses it

\* our name for it: the original file's is unknown.
