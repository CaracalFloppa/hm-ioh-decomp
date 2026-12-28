# ui/name_entry

The name-entry keyboard and the birthday entry, with their shared upper screen SubNameBirth

Notes: docs/systems/name-entry.md.

Files ([how to read the list](../../README.md#original-files)):

- [`input_birthday_bg.cpp`](input_birthday_bg.cpp) \* — The birthday entry screen's background: three pictures from the screen's .bin
- [`input_birthday_button.cpp`](input_birthday_button.cpp) \* — The button the birthday entry screen's season and day buttons derive from: a MenuWidget that, when pressed, takes the screen's cursor, moves it onto itself and applies its choice
- [`input_birthday_date.cpp`](input_birthday_date.cpp) \* — The birthday entry screen's chosen date: the day and the season the buttons hand over, and the glyphs that show them
- [`input_birthday_ok.cpp`](input_birthday_ok.cpp) \* — The birthday entry screen's OK button: the birthday01 picture, which confirms the chosen date when released
- [`input_screen_bg.cpp`](input_screen_bg.cpp) \* — The name entry screen's background picture, under the keyboard
- [`input_screen_keyboard.cpp`](input_screen_keyboard.cpp) \* — The name entry screen's keyboard: the two key modes (letters, digits and signs), their 62 keys (NameKey), the cursor attached to the last key pressed
- [`input_screen_ok.cpp`](input_screen_ok.cpp) \* — The name entry screen's OK button
- [`InputBirthday.cpp`](InputBirthday.cpp) — Birthday entry screen
- [`InputBirthdayDay.cpp`](InputBirthdayDay.cpp) — Birthday entry screen: the thirty day buttons
- [`InputBirthdaySeason.cpp`](InputBirthdaySeason.cpp) — Birthday entry screen: the four season buttons
- [`InputScreen.cpp`](InputScreen.cpp) — Name entry screen
- [`InputScreenDisp.cpp`](InputScreenDisp.cpp) — Name entry screen: the display row
- [`InputScreenDispChar.cpp`](InputScreenDispChar.cpp) — Name entry screen: one character of the display row
- [`InputScreenKeyBoardChar.cpp`](InputScreenKeyBoardChar.cpp) — Name entry screen: one keyboard key
- [`InputScreenKeyMode.cpp`](InputScreenKeyMode.cpp) — Name entry screen: the keyboard mode buttons
- [`SubNameBirth.cpp`](SubNameBirth.cpp) — Upper screen: the name and birthday entry screens

\* our name for it: the original file's is unknown.
