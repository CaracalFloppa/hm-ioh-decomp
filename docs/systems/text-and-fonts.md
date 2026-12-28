# Text and fonts

Everything the game says is a message: a text with a bank and a number. A message can stop and wait for you, start a new
page, change its color and insert your name. People talk in the text box (`MsgTalk`), letter by letter; menus use the
same letters as labels.

## Messages

`MessageManager::text_load(bank, id)` reads a message from `rom/mes/MessageDataUS.bin`
([MessageData](../formats/MessageData.md)). A number that doesn't exist gives "No Message". The code knows ten such
files, two for each of five languages, one for a boy and one for a girl. The US game opens only the English one, for
both.

Text is Shift-JIS. An `@` with a letter is an order (`Msg::control_code`):

| Code | Does |
|---|---|
| `@n` | new line |
| `@w` | wait for the player |
| `@p` | new page |
| `@s` | end fast-forward |
| `@l` `@c` `@m` | your name, the child's name, your nickname |
| `@f` `@i` | the ranch's name, the island's name |
| `@t` | your title as a rancher |
| `@!` `@#` `@$` `@%` | what the game has put into slot 0, 1, 2 or 3 (`slot_set`): an item, a number, a price |
| `@1` `@2` `@0` | red, blue, the usual color |
| `@h` `@d` | nothing |

## The text box

`MsgTalk` belongs to the field. It has a frame, the arrow that says "go on", two places for a speaker, left and right,
with face, name and [heart](romance-and-family.md), and a list of choices.

| Speed | Letters |
|---|---|
| typed | 1 each frame, 30 a second |
| slow | 1 every second frame |
| fast | 2 each frame |
| instant | everything up to where the text waits |

A touch or a button (A, B, X, Y or the +Control Pad) shows the text up to the next wait at once, or goes on when the
text waits. A choice can only be touched. Up to six choices slide in from the sides (`MsgSelect`); when one has more
than 14 letters, all get the wide frame. The box closes one second after the choice.

A [script](script-vm.md) shows a message with its text commands and then reads the choice.

## Letters

| File in `rom/font/` | What |
|---|---|
| `FontIndex.bin` | letters of 16 x 16 pixels, for characters of two bytes |
| `FontIndex2.bin` | letters of 8 x 16 pixels, for characters of one byte |
| `font2x2.bin`, `font1x2.bin` | which letter belongs to which character |
| `*.NCLR` | eleven colors (`FontColor`) |

The format is on [font](../formats/font.md). On the lower screen each letter is a sprite of its own
([sprites](sprites-and-cells.md)); on the upper screen it is copied into the background. On the field the large letters
stay in their file and are read one by one when they are drawn (`font_load_index_streamed`), which saves memory.

| Class | What |
|---|---|
| `Font` | draws one letter |
| `Msg` | one message with its orders |
| `FontNode`, `FontManager` | a label, and the list of a menu's labels |
| `SubFontManager` | text and numbers on the upper screen |

## Edges

- An unknown speaker is shown as "???", drawn as six letters that overlap ([bug](../bugs.md#text)).
- An empty slot reads "\*\*\*\*\*\*".
- A character that the font doesn't have shows as a space. The search for it reads past the table's end first
  ([bug](../bugs.md#text)).

## For modders

The [boundary audit](../audits/text-and-fonts.md) lists each unchecked access.

**Texts**

- A page has at most 320 letters, with everything that is inserted. The game's fullest has 233.
- What is inserted isn't empty and has no `@` of its own.
- An inhabitant's name has at most 12 bytes (`npc_name_format`).
- A text put into a slot (`MessageManager::slot_set`) has at most 31 bytes. A longer one runs into the next slot.
- `MessageManager::copy_text` doesn't know how large the place is to which it copies. If you make a label longer, look
  who reads it.
- Text for the upper screen has no `@` and doesn't end in half a character: `SubFontManager::draw_text` would never
  stop.

**Choices**

- A list has at most six, and each has at least one letter.

**Numbers**

- A color is 0 to 10, a slot 0 to 3, a speaker's place 0 or 1, a palette of the upper screen 0 to 15.
- `token_len` of a label is 1 or 2, the bytes of a character.

**Fonts**

- Each character in the two tables needs its letter in the file.
- The picture of the heart has seven animations, one for each color.

## The code

Start with `Msg::advance` and `Msg::control_code`, then `MsgTalk::show_message_typed`. All files are in
`src/system/text/`.

| File | What |
|---|---|
| `MessageManager.cpp` | messages and slots |
| `Msg.cpp` | one message |
| `MsgTalk.cpp`, `MsgCharacter.cpp`, `MsgSelect.cpp`, `text_window.cpp` | text box, speaker, choices, frame |
| `Font.cpp` | letters and colors |
| `FontManager.cpp`, `FontNode.cpp`, `SubFontManager.cpp` | labels below and above |
| `text_tables.cpp` | the ten digits, and the seasons' names in five languages (the game shows the English ones) |
