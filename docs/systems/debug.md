# Debug support

The developers' debugging aids are still in the game, switched off: a screen for failed asserts, a layer for printing
text over the picture, and meters for the frame time. A player never sees any of it.

## The assert screen

`DebugAssertCtx::report` takes a failed assert (file, line, function, condition, message) and shows it. The answer
decides what happens: ignore this assert from now on, go on, or stop. The game installs `DebugAssertDisplayCtx` at
start-up, whose screen has its own loop: R switches "ignore", and holding B, X and Y leaves it.

**No code calls `report`**, so the screen never comes up.

## Printing

`debug_print_at(screen, x, y, fmt, ...)` and the functions around it (`src/system/debug/debug_print.cpp`) are empty. The
calls are still there: in the frame loop, in the assert screen, where the field, the title and the upper screen's panels
are set up, and in the test whether a point lies on the field.

## The meters

`GameApp::run` measures how long updating, drawing and the whole frame take, in percent of a 30 fps frame, and keeps
the peak of each until B is pressed. It would print them if `GameApp::show_frame_meters` were set, which nothing does.

## Edges

- An assert is ignored by the address of its file's name and its line. The same name from another place is another
  assert. The list of ignored asserts is a ring: a full one drops its oldest.
- After the assert screen the upper and the lower screen show the same layers, those the main engine had.

## For modders

The [boundary audit](../audits/debug.md) lists each unchecked access.

- To use the aids, fill in `debug_print_at` and set `show_frame_meters`; the calls are all there.
- `report` writes its message into a buffer of 1,000 bytes and doesn't check the length.

## The code

Start with `DebugAssertCtx::report`.

| File | What |
|---|---|
| `src/system/debug/debug_assert_ctx.cpp` | `DebugAssertCtx`: reporting and ignoring |
| `src/system/debug/debug_print.cpp` | the empty print layer, and `DebugAssertDisplayCtx` |
| `src/main/FarmMain.cpp` | the meters |
