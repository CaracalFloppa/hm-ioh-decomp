# system/text

Messages, fonts, text boxes and the message choice box (MsgSelect)

Notes: docs/systems/text-and-fonts.md.

Files ([how to read the list](../../README.md#original-files)):

- [`Font.cpp`](Font.cpp) — The game font: glyphs, code tables, text palettes
- [`FontManager.cpp`](FontManager.cpp) — The text labels of a screen
- [`FontNode.cpp`](FontNode.cpp) — A text label: a string or number drawn as glyph sprites
- [`MessageManager.cpp`](MessageManager.cpp) — Messages: the language's message bank and substitutions
- [`Msg.cpp`](Msg.cpp) — Message text object
- [`MsgCharacter.cpp`](MsgCharacter.cpp) — Talk box: one speaker, the face, the name plate and the hearts
- [`MsgSelect.cpp`](MsgSelect.cpp) — Talk box: the list of choices
- [`MsgTalk.cpp`](MsgTalk.cpp) — The talk text box
- [`SubFontManager.cpp`](SubFontManager.cpp) — Upper screen: text and numbers, the base of the Sub* screens
- [`text_tables.cpp`](text_tables.cpp) \* — Two text tables of the menus
- [`text_window.cpp`](text_window.cpp) \* — The talk box's window, class TextWindow: its frame, its tail and the skip arrow

\* our name for it: the original file's is unknown.
