# Name and birthday entry

When the game asks for a name you type it on a keyboard on the lower screen, at most six letters. Your birthday you pick
from four seasons and thirty days. Both take the stylus only. A script opens them and stores what you entered.

## What is asked, and when

| Name of | Asked by |
|---|---|
| you, your birthday, your ranch | the opening |
| you, as your spouse calls you | the scene after the wedding |
| your child | the birth |
| the island | the Harvest Goddess, once |
| the dog, the horse | the scenes in which they come |
| a chick, chicken, calf, lamb | a birth, a hatching, a purchase, or Taro's present of the first one |
| you, a friend and the friend's ranch | the [Wi-Fi](wifi.md) phone |

Each has a mode (`InputScreenMode`), which picks the title line, and the picture on the upper screen: you, or the animal
(`SubNameBirth`).

## The keyboard

There are two sheets of keys: the letters A to Z and a to z, and the digits with `? ! . ,`. Every other key is a space.
A key puts its letter into the marked place and moves the mark on; on the last place it stays, and the next letter
replaces the last. A touch on a letter of the name marks it.

| Key | Does | Refused when |
|---|---|---|
| Delete | takes away the marked letter; the rest moves up | there is nothing from there on |
| Backspace | takes away the letter before | at the first place |
| OK | ends the entry | there are only spaces |

## The birthday

You choose a season and a day, in either order; OK is refused until both are there. Any of the 120 days is allowed, also
festivals and other people's birthdays.

## How a script uses it

| Command | Does |
|---|---|
| `SCENE_REQUEST_BEGIN` | opens the screen |
| `NAME_ENTRY_DONE`, `BIRTHDAY_ENTRY_DONE` | waits for OK |
| `NAME_ENTRY_TEXT`, `BIRTHDAY_ENTRY_SEASON`, `BIRTHDAY_ENTRY_DAY` | give what was entered |
| `NAME_ENTRY_RESTART`, `BIRTHDAY_ENTRY_RESTART` | goes back to the entry, when you say no to "Is this right?" |
| `PLAYER_SET_NAME`, `RANCH_SET_NAME` and others | store a name |

## Edges

- There are title lines for a cow and a sheep, too, but no script ever asks for their names.
- A space moved by Delete or Backspace ends the stored name, though the screen still shows all of it. If it moves to the
  first place, the name is empty ([bug](../bugs.md#name-entry)).
- When all six places are filled, Backspace takes away the fifth letter, not the last ([bug](../bugs.md#name-entry)).
  Delete takes the last.
- After "no", the letters or the date are still there.
- There is no check for bad words.

## For modders

- A name has at most 12 bytes. The commands that store one copy it whole, and a longer one runs into the next field. The
  test mode `INPUT_MODE_TEST` takes 14 letters.
- A key's text is one byte. A letter of two bytes in the last place writes behind the name's memory.
- The buttons of the sheets, seasons and days are made in loops of 2, 4 and 30, and nothing checks their numbers. A new
  button needs a new row in each table.

## The code

Start with `InputScreen::confirm` and `InputScreenKeyboard::key_press`. All files are in `src/ui/name_entry/`.

| File | What |
|---|---|
| `InputScreen.cpp` | the name entry |
| `InputScreenDisp.cpp`, `InputScreenDispChar.cpp` | the name as you type it |
| `input_screen_keyboard.cpp`, `InputScreenKeyBoardChar.cpp`, `InputScreenKeyMode.cpp`, `input_screen_ok.cpp` | the keys |
| `InputBirthday.cpp` | the birthday |
| `InputBirthdaySeason.cpp`, `InputBirthdayDay.cpp`, `input_birthday_button.cpp`, `input_birthday_ok.cpp` | its buttons |
| `input_birthday_date.cpp`, `input_birthday_bg.cpp`, `input_screen_bg.cpp` | the date at the top, the backgrounds |
| `SubNameBirth.cpp` | the upper screen |
