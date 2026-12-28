# MessageData: the game's text

Everything the game says is in `rom/mes/MessageDataUS.bin`, a [bank](bank.md) of 128 subfiles. The script and the code
ask for a message by its subfile and its id, and `MessageManager` (`src/system/text/MessageManager.cpp`) finds it.

A subfile (`MessageSegmentHeader`):

```
u16 count
u16 offsets[count + 1]   message i's text runs from offsets[i] to offsets[i + 1], counted from the texts' start
u16 ids[count]           searched for the id asked for; "No Message@w" when it isn't there
the texts, each ending in a NUL
zero bytes to a multiple of four
```

Decoded, a subfile is its messages in file order, one character a byte. The control codes stay in the text (`@n` a new
line, `@p` a new page; [text and fonts](../systems/text-and-fonts.md) has the list). A control byte, or one from 0x80 to
0x9F, is written `\u00XX`.

```yaml
format: MessageData
subfiles:
  # subfile 0
  - messages:
      - {id: 0, text: "A made-up line.@nA second row."}
```

A subfile holds at most 65,535 bytes of text. A new message is not shown by itself: something has to ask for its id.

## ItemMessage.bin

`rom/mes/ItemMessage.bin` holds the items' names and descriptions in Japanese. It was left on the US cartridge, and no
code reads it. It is laid out like one subfile, but the text is Shift-JIS and has no NULs and no zero bytes at the end.
A text that would not come back the same is written `{hex: ...}`.

```yaml
format: ItemMessage
messages:
  - {id: 0, text: "架空@n文"}
```
