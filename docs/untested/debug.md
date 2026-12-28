# Untested: Debug support

What the tests of [Debug support](../systems/debug.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/main/FarmMain.cpp`

- `frame_time_percent(float)` and the three frame-time meters in `GameApp::run`: they only run while
  `GameApp::show_frame_meters` is set, and nothing sets it. What they would print goes to `debug_print_at`, which is
  empty.
- `GameApp::run`, the lid without Wi-Fi: the console sleeps until the lid is opened, and nothing opens it in a session.
- `GameApp::run` after its loop, `SceneManager::~SceneManager()`, `Singleton<SceneManager>::~Singleton()` and
  `DebugAssertDisplayCtx::~DebugAssertDisplayCtx()`: they only run once the card has been pulled out.
- `GameApp::~GameApp()`: the game's only `GameApp` is a global object, and the program never ends.

| Function | What can change unnoticed |
|---|---|
| `game_vblank_handler` | a number one higher |
| `GameApp::GameApp` | a value not stored (2 places); the call to `sound_voices_clear` left out |
| `GameApp::run` | the number 33,514 one higher; the number 33,514 one lower |

## `src/system/debug/debug_assert_ctx.cpp`

- `DebugAssertCtx::report`, `is_ignored`, `ignore` and `display`: nothing calls `report`, and the other three only run once
  it has been called.
- The destructors: the installed handler's runs only after the card is pulled out. The default handler's would run when
  the program ends, which it never does.

## `src/system/debug/debug_print.cpp`

- `debug_print_at(int, int, int, char const*, ...)` and the other print functions are empty, so there is nothing in them
  to test.
- `debug_print_card_event()`: runs only when the card is pulled out, which no session does. It is empty too.
- `debug_print_begin()` and `DebugAssertDisplayCtx::display(char const*, int, char const*, char const*, char const*)`: the
  assert screen. It only opens from `DebugAssertCtx::report`, which nothing calls.
- `DebugAssertDisplayCtx::~DebugAssertDisplayCtx()`: runs only after the card is pulled out.
