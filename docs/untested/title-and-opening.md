# Untested: Title, opening, language select and staff roll

What the tests of [Title, opening, language select and staff roll](../systems/title-and-opening.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/title/10thLogo.cpp`

57 of 60 sampled mutants are noticed or explained. With each of these changes the tests
still pass:

- `TenthLogo::TenthLogo`: the logo's sub BG0 characters load at VRAM offset 1 instead of 0.
- `TenthLogo::TenthLogo`: its sub BG palette loads at offset 1 instead of 0.
- `TenthLogo::TenthLogo`: its sub BG0 screen loads at offset 1 instead of 0.

  The three loads go by DMA, and GBATEK, the reference for the DS's hardware, documents the forced alignment of a
  misaligned address for CPU access only, so whether these change the picture is open.
- Not entered: `TenthLogo`'s complete destructor.

## `src/ui/title/LicenseLogo.cpp`

50 of 60 sampled mutants are noticed or explained. With each of these changes the tests
still pass:

- `LicenseLogo::LicenseLogo`: the constructor tests `new`'s result against 1 instead of 0 (a heap block is
  never 1).
- `LicenseLogo::LicenseLogo`: the constructor skips `file.close()`; the `File`'s destructor closes it.
- `LicenseLogo::LicenseLogo`: `GXS_SetVisiblePlane` clears the sub screen's window-0 bit instead of the
  five plane bits, so planes left on from the page before stay on.
- `LicenseLogo::LicenseLogo`: it clears plane bits 1..4 only (BG0's bit is set right after).
- `LicenseLogo::LicenseLogo`: the sub BG0 control keeps bit 1 of the old priority but not bit 0 (both are
  cleared right after).
- `LicenseLogo::LicenseLogo`: the sub BG0 control keeps none of its old priority and mosaic bits.
- `LicenseLogo::LicenseLogo`: the logo's sub BG0 characters load at VRAM offset 1 instead of 0.
- `LicenseLogo::LicenseLogo`: its sub BG palette loads at offset 1 instead of 0.
- `LicenseLogo::LicenseLogo`: the `File` destructor's `close()` is skipped (the file is closed already).
- `LicenseLogo::~LicenseLogo`: the deleting destructor does not store the vtable pointer.
- `LicenseLogo::~LicenseLogo`: the deleting destructor tests the table against 1 instead of 0.
- Not entered: `LicenseLogo`'s complete destructor.

## `src/ui/title/NATLogo.cpp` and `src/ui/title/MMVLogo.cpp`

50 of 60 sampled mutants are noticed or explained in each. The two logos are built the same way: ten changes go
unnoticed in both, and one more in each. With each of these changes the tests still pass:

- the constructor asks for 7 bytes instead of 8 for the 8-byte `XbbTable` (the heap rounds both to 8).
- the constructor tests `new`'s result against 1 instead of 0. In `NATLogo` also: the test is turned around, so the
  handle's constructor is skipped when `new` succeeds.
- the constructor skips `file.close()`; the `File`'s destructor closes it.
- the sub BG0 characters, the sub BG palette and the sub BG0 screen load at VRAM offset 1 instead of 0 (three changes; by
  DMA, see `10thLogo.cpp`).
- the `File` destructor's `close()` is skipped (the file is closed already).
- the deleting destructor does not store the vtable pointer.
- the deleting destructor tests the table against 1 instead of 0.
- `update` compares the timer as `(timer + 1) & 0xFE` (the next scene is asked for at 60, which is even, so at the same
  count).
- In `MMVLogo` also: the logo's scene pointer is never stored (nothing reads it).
- Not entered: each logo's complete destructor.

## `src/ui/title/LanguageButton.cpp`

59 of 60 sampled mutants are noticed or explained. With each of these changes the tests
still pass:

- `LanguageButton::~LanguageButton`: the destructor releases the button's cell with `keep_buffers` 1, so the
  cell's loaded buffers are not freed.
- Not entered: `LanguageButton`'s deleting destructor (the buttons are destroyed by the window's `delete[]`).

## `src/ui/title/LanguageLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `LanguageLabel::LanguageLabel` | the call to `MenuWidget::MenuWidget` left out; a value not stored |
| `LanguageLabel::press` | a number one higher; a condition reversed |
| `LanguageLabel::submit` | a number one higher; a number one lower; a number that becomes 0 |
| `LanguageLabel::array_create` | a number one lower |

No session enters the destructor of `LanguageLabel`.

## `src/ui/title/LanguageMain.cpp`

| Function | What can change unnoticed |
|---|---|
| `LanguageMain::update` | the call to `LanguageBack::labels_submit` left out |

No session enters the destructor of `LanguageMain`.

## `src/ui/title/LanguageWindow.cpp`

| Function | What can change unnoticed |
|---|---|
| `LanguageWindow::release` | the call to `operator delete[]` left out; a condition reversed |
| `LanguageWindow::LanguageWindow` | a value not stored (2 places) |

No session enters the destructor of `LanguageWindow`.

## `src/ui/title/OpeningScreen.cpp`

| Function | What can change unnoticed |
|---|---|
| `OpeningScreen::OpeningScreen` | the call to `File::close` left out |
| `OpeningScreen::~OpeningScreen` | a number one lower; a number that becomes 0 |
| `OpeningScreen::update` | a number one higher |

No session enters `OpeningScreen::render` or the destructor of `OpeningScreen`.

## `src/ui/title/Staffroll.cpp`

| Function | What can change unnoticed |
|---|---|
| `Staffroll::Staffroll` | the call to `gx_planes_enable_and_bg_scroll_reset` left out; the call to `File::close` left out |
| `Staffroll::row_spawn` | a number one higher |
| `Staffroll::rows_animate` | a number one higher |

No session enters `Staffroll::rows_release_all` or the destructor of `Staffroll`.

## `src/ui/title/TitleBack.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleBack::TitleBack` | the call to `CellSprite::set_depth` left out; a value not stored |
| `TitleBack::~TitleBack` | a number one higher |
| `TitleBack::labels_pressed_clear` | a number that becomes 0; a condition reversed |
| `TitleBack::prompt_blink` | a number one lower (2 places) |

No session enters the destructor of `TitleBack`.

## `src/ui/title/TitleLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleLabel::TitleLabel` | the call to `MenuWidget::MenuWidget` left out |
| `TitleLabel::~TitleLabel` | a value not stored; a number that becomes 0; a number one higher |
| `TitleLabel::press` | a condition reversed |
| `TitleLabel::submit` | a condition reversed; a number one higher; a number one lower; a number that becomes 0 |
| `TitleLabel::array_create` | a number one lower |
| `TitleLabel::init` | a condition reversed; a number that becomes 0 |

No session enters the destructor of `TitleLabel`.

## `src/ui/title/TitleMain.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleMain::TitleMain` | a number one lower |
| `TitleMain::~TitleMain` | a number one higher (3 places) |
| `TitleMain::update` | the call to `sound_play` left out; the call to `TitleBack::labels_submit` left out |

No session enters the destructor of `TitleMain`.

## `src/ui/title/WifiInit.cpp`

| Function | What can change unnoticed |
|---|---|
| `WifiInit::WifiInit` | a number one higher |
| `WifiInit::~WifiInit` | a number one higher; a number that becomes 0; a condition reversed; the call to `ObjectPool::update` left out |

No session enters the destructor of `WifiInit`.

## `src/ui/title/title_fade.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleFade::cell_show` | a number one higher (3 places) |
| `TitleFade::shadow_show` | a number one higher (3 places); a number one lower; a number that becomes 0 |

## `src/ui/title/title_logo.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleLogo::TitleLogo` | the call to `gx_planes_enable_and_bg_scroll_reset` left out; a number that becomes 0 |
| `TitleLogo::~TitleLogo` | a number one lower (2 places) |
| `TitleLogo::intro_skip` | a number one higher (2 places) |
| `TitleLogo::logo_intro_start` | a number that becomes 0 (2 places); the number 49,344 one higher; the number 49,344 one lower; the number 49,344 that becomes 0; a number one lower; a value not stored |
| `TitleLogo::copyright_load` | a number one higher; a number one lower; a number that becomes 0 |
| `TitleLogo::update` | a value not stored |

No session enters the destructor of `TitleLogo`.

## `src/ui/title/language_back.cpp`

| Function | What can change unnoticed |
|---|---|
| `LanguageBack::LanguageBack` | a number one higher; the call to `CellSprite::set_depth` left out |
| `LanguageBack::~LanguageBack` | a number one lower; a number that becomes 0; a value not stored |
| `LanguageBack::render` | a condition reversed (2 places); a number that becomes 0; a value not stored; a number one higher |
| `LanguageBack::label_cell_get` | a number one higher |

No session enters the destructor of `LanguageBack`.

## `src/ui/title/title_scene.cpp`

| Function | What can change unnoticed |
|---|---|
| `TitleScene::~TitleScene` | the call to `ObjectNode::operator delete` left out |
| `TitlePageLoader::page_release` | a condition reversed |
| `TitleScene::colors_apply` | a value not stored |
| `TitleScene::render` | the call to `ObjectPool::render` left out |
| `TitlePageLoader::page_build` | a number one higher |

No session enters the destructors of `TitleScene` and `TitlePageLoader`.
