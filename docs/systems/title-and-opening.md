# Title, opening and credits

After four logos, which you can't skip, the title draws itself: the sky, the people, the name of the game. A touch opens
the menu with New Game, Continue and Wi-Fi. The storm picture of the opening and the credits belong here too, though the
field shows them.

## The title's pages

`TitleScene` shows one page at a time. `title_page_request` asks for the next, with a fade through white.

| Page | Class | Then |
|---|---|---|
| Wi-Fi check | `WifiInit` | the logos |
| license, Natsume, Marvelous, 10th anniversary | `LicenseLogo`, `NATLogo`, `MMVLogo`, `TenthLogo` | the next, after 60 frames (2 seconds) |
| title | `TitleMain` | what you choose |
| language | `LanguageMain` | the title; nothing ever asks for this page |

The Wi-Fi check reads the save chip and Nintendo's Wi-Fi data. It says so when that data was made on another DS and has
to be erased.

## The title

| State | What happens | A touch |
|---|---|---|
| intro | the people fade in, then the logo slides up | skips to the menu |
| prompt | "Touch the Screen" blinks | opens the menu |
| menu | the choices | chooses |

The menu closes again after 900 frames, half a minute. Continue is there only if one of the two saves is good.

New Game and Continue go to [the field](main-loop-and-scenes.md), which opens the diary to choose a file; Wi-Fi goes to
Nintendo's settings. After the file of a new game has been chosen, the opening (`EVENT_WALK_THIS_WAY`) asks for your
name, birthday and ranch ([name entry](name-entry.md)) and shows the storm (`OpeningScreen`).

## The languages

The game knows five languages, and none but English is ever used: every table of files and texts is read at its English
place. The language page works, with a yes and no in each language, but it can't be reached.

## The credits

`Staffroll` runs after your wedding and after the festival in your honor. Every 17 frames it takes the next line of
`MSG_BANK_STAFF_ROLL` and lets it rise by a pixel per frame. A `-` is an empty line. The first `:End` jumps to the
closing lines, which each stop for 200 frames; the second ends the credits. They can't be skipped.

## Edges

- If the save chip can't be read at the start, the game shows a message and stops there.
- L, R, START and SELECT don't restart the console on the title.
- Leaving the title forgets which save was in use.
- A press on a choice that slides off it chooses nothing, and neither does one still held when the menu closes.

## For modders

The [boundary audit](../audits/title-and-opening.md) lists each unchecked access.

- The credits need both `:End` lines, or they never end.
- A line of the credits has at most 63 bytes.
- They have 14 rows. A closing line keeps its row for about 430 frames, any other for 228; if a new line finds no row,
  it takes the first one away from its owner, and that text is never freed. The game's own credits need twelve.
- A sixth language needs a place in every table that the language page uses: the label's area, the window and its
  pictures.

## The code

Start with `TitleScene::update`, then `TitleMain::update`. All files are in `src/ui/title/`.

| File | What |
|---|---|
| `title_scene.cpp` | `TitleScene` and the change of pages |
| `WifiInit.cpp`, `LicenseLogo.cpp`, `NATLogo.cpp`, `MMVLogo.cpp`, `10thLogo.cpp` | the pages before the title |
| `TitleMain.cpp`, `TitleLabel.cpp` | the title and its menu |
| `TitleBack.cpp`, `title_fade.cpp`, `title_logo.cpp` | its pictures |
| `LanguageMain.cpp`, `LanguageLabel.cpp`, `LanguageWindow.cpp`, `LanguageButton.cpp`, `language_back.cpp` | the language page |
| `OpeningScreen.cpp`, `Staffroll.cpp` | the storm and the credits |
