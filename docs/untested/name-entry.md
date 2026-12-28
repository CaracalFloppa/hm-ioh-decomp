# Untested: Name and birthday entry

What the tests of [Name and birthday entry](../systems/name-entry.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/name_entry/InputBirthday.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthday::InputBirthday` | a value not stored; a condition reversed (2 places); the number 1,640 one lower |
| `InputBirthday::cursor_create` | the call to `Cell::sequence_set` left out; a value not stored |

No session enters the destructor of `InputBirthday`.

## `src/ui/name_entry/input_birthday_button.cpp`

No session enters the destructor of `InputBirthdayButton`.

## `src/ui/name_entry/input_birthday_date.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthdayDate::~InputBirthdayDate` | a number one higher |
| `InputBirthdayDate::render` | a number one higher |
| `InputBirthdayDate::is_chosen` | a condition reversed; a number one higher |
| `InputBirthdayDate::day_set` | a number one lower |
| `InputBirthdayDate::season_set` | a number one higher |

No session enters the destructor of `InputBirthdayDate`.

## `src/ui/name_entry/input_birthday_bg.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthdayBg::InputBirthdayBg` | a value not stored; a number one higher; the call to `CellSprite::set_depth` left out |

No session enters the destructor of `InputBirthdayBg`.

## `src/ui/name_entry/InputScreen.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreen::InputScreen` | a number one lower; the call to `File::close` left out |
| `InputScreen::~InputScreen` | a number one higher (2 places) |

No session enters `InputScreen::name_get` or the destructor of `InputScreen`.

## `src/ui/name_entry/InputScreenDisp.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenDisp::~InputScreenDisp` | a value not stored |
| `InputScreenDisp::render` | a number one higher |
| `InputScreenDisp::has_text_from` | a number one higher |
| `InputScreenDisp::confirm` | a condition reversed |
| `InputScreenDisp::name_build` | a value not stored |

No session enters `InputScreenDisp::name_get` or the destructor of `InputScreenDisp`.

## `src/ui/name_entry/InputScreenDispChar.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenDispChar::InputScreenDispChar` | the call to `MenuWidget::MenuWidget` left out; the call to `MI_CpuFill8` left out; a number one lower |
| `InputScreenDispChar::~InputScreenDispChar` | a value not stored; a number one higher |
| `InputScreenDispChar::update` | a number one lower |
| `InputScreenDispChar::array_create` | the call to `InputScreenDisp::screen_get` left out |
| `InputScreenDispChar::init` | the call to `Cell::sequence_set` left out |
| `InputScreenDispChar::copy_state` | a value not stored |
| `InputScreenDispChar::has_text` | a condition reversed; a number one higher |
| `InputScreenDispChar::clear` | a value not stored |

No session enters the destructor of `InputScreenDispChar`.

## `src/ui/name_entry/input_screen_keyboard.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenKeyboard::InputScreenKeyboard` | the call to `InputScreenKeyboard::edit_keys_enable` left out |
| `InputScreenKeyboard::update` | a number one higher |
| `InputScreenKeyboard::key_press` | a condition reversed |
| `InputScreenKeyboard::key_cursor_set` | the call to `InputScreenKeyboard::key_cursor_clear` left out |
| `InputScreenKeyboard::key_cursor_clear` | a value not stored |
| `InputScreenKeyboard::cursor_build` | a value not stored |

No session enters the destructor of `InputScreenKeyboard`.

## `src/ui/name_entry/InputScreenKeyBoardChar.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenKeyBoardChar::InputScreenKeyBoardChar` | the call to `MenuWidget::MenuWidget` left out |
| `InputScreenKeyBoardChar::enable` | a value not stored |
| `InputScreenKeyBoardChar::key_pos_y` | a number one higher |

No session enters the destructor of `InputScreenKeyBoardChar`.

## `src/ui/name_entry/InputScreenKeyMode.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenKeyMode::InputScreenKeyMode` | the call to `MenuWidget::MenuWidget` left out |
| `InputScreenKeyMode::~InputScreenKeyMode` | a value not stored |
| `InputScreenKeyMode::press` | a number one higher |
| `InputScreenKeyMode::array_create` | the call to `InputScreenKeyboard::screen_get` left out; a number one lower (2 places); the call to `InputScreenKeyMode::set_selected` left out |
| `InputScreenKeyMode::init` | a number one lower |
| `InputScreenKeyMode::button_y` | a number one lower |

No session enters the destructor of `InputScreenKeyMode`.

## `src/ui/name_entry/InputBirthdaySeason.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthdaySeason::~InputBirthdaySeason` | a value not stored; the call to `InputBirthdayButton::~InputBirthdayButton` left out |

No session enters the destructor of `InputBirthdaySeason`.

## `src/ui/name_entry/InputBirthdayDay.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthdayDay::~InputBirthdayDay` | a value not stored; a number one lower; the call to `InputBirthdayButton::~InputBirthdayButton` left out |

No session enters the destructor of `InputBirthdayDay`.

## `src/ui/name_entry/input_birthday_ok.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputBirthdayOk::InputBirthdayOk` | a number one higher; a value not stored (2 places); the call to `Cell::sequence_set` left out |
| `InputBirthdayOk::~InputBirthdayOk` | a number one lower; a number that becomes 0 |
| `InputBirthdayOk::outside` | a condition reversed (2 places) |

No session enters the destructor of `InputBirthdayOk`.

## `src/ui/name_entry/input_screen_ok.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenOk::InputScreenOk` | the call to `MenuWidget::MenuWidget` left out; a value not stored; a number one higher; a number one lower; a number that becomes 0 |
| `InputScreenOk::~InputScreenOk` | a number one lower; a number that becomes 0 |

No session enters the destructor of `InputScreenOk`.

## `src/ui/name_entry/input_screen_bg.cpp`

| Function | What can change unnoticed |
|---|---|
| `InputScreenBg::render` | a number one higher |
| `InputScreenBg::InputScreenBg` | a value not stored; a condition reversed; a number one higher |
