# Emulator sessions

A session plays the game in an emulator from a saved game: buttons and touches, and checks of what is in memory and on
the screens. The sessions show whether the project understands a file. A small change in the file's code has to
make one of them fail ([what "understood" takes](../README.md#what-understood-takes)).

The programs that play the sessions aren't in this repository ([why](../README.md#the-programs)). You can read a session as a
description of what the game does, step by step, and of what is right afterwards.

## Finding one

The folders are those of `src/`: the shops' sessions are in `game/shops/`. Many sessions go through several systems, and
each lies in the folder that most of its files are from. So ask for the file:

    grep -rl src/game/shops/ShopMain.cpp evidence/sessions

`whole_game/` has two walks through the game that check no file of their own. They are for comparing two ROMs.

| Beside the sessions | |
| --- | --- |
| `boot.toml` | What every session starts with: the title, slot 1, the field; and the date and time of the console's clock, so that each run is the same |
| `names.toml`, `game/cooking/names.toml`, ... | Names for places in memory. The top one is for all sessions. A folder can have its own, for the sessions in it |
| `order.txt` | The order the sessions are played in. A new session needs no line |
| `shift_test.toml` | A session for a test that moves the game's code: the functions that the test puts in |

## A session's file

`game/shops/feather-hidden.toml` is the session `feather-hidden`. No two sessions have the same name.

    # What the session does and why, in a few sentences.
    save = "saves/IoH-newgame.sav"
    covers = ["src/game/shops/ShopMain.cpp"]

    # The first cell of the list (a comment says which class and field it is).
    names.CELL = "[SCREEN+0x1C]+0x14"

    steps = [
        "step 120",
        # A comment before each group of steps: which rule of the game they check.
        "expect CELL == 3",
    ]

- `save`: the saved game, mostly a made-up farm or a new game. They hold the game's own data, so they lie beside the
  checkout and are not in the repository. `blank:256K` is an empty cartridge memory.
- `covers`: the files in `src/` that its checks are about.
- `names.NAME`: a name that only this session uses. A name belongs in the file here when one session uses it, in the
  folder's `names.toml` when several there do, and at the top otherwise. It can use other names.
- `data_abort = "FUNCTION+OFFSET"`: the session shows a bug of the game up to its crash, and this is the instruction that crashes. Any
  other session fails when the game crashes.
- `required_overlays`, `min_samples`: what a run has to load, and how many pictures it has to give, to count.

A long session goes on in `NAME.2.toml`, `NAME.3.toml` and so on, which have only `steps`. The game runs on from one to
the next. A new part should begin where something new does. Better than a second part is a session of its own.

## Steps

| Step | |
| --- | --- |
| `step N` | Run N frames |
| `key BUTTONS [held=4] [settle=60]` | Hold buttons (A B SELECT START RIGHT LEFT UP DOWN R L X Y, joined with +) for `held` frames, then let go for `settle` frames |
| `touch X Y [held=6] [settle=60]` | Touch the bottom screen at (X, Y) for `held` frames, then let go for `settle` |
| `both BUTTONS X Y [held=4] [settle=60]` | Hold buttons and touch the bottom screen at once, then let go of both |
| `shot NAME` | Save both screens as NAME.png |
| `expect WHERE[:SIZE] OP VALUE` | Check the value at WHERE: 1, 2 or 4 bytes (4 when it doesn't say), unsigned; OP is `==` `!=` `<` `<=` `>` `>=` |
| `write WHERE[:SIZE] VALUE`, `write WHERE bytes:HEX` | Write a value, or bytes, into the running game |
| `call FUNCTION [ARG...] [-> OP VALUE]` | Call one of the game's functions between two frames, and check what it returned |
| `fingerprint NAME` | Compare all that the game has given to the display hardware (sprites, palettes, the video memory in use, the 2D registers, the 3D lists, both screens), and the game's heap, with the hashes of an unpatched run in `evidence/fingerprints.toml` |

WHERE, a function and an argument are a number, a symbol (mangled, or as in the source without its parameters), a name, or
`[WHERE]`, the word that is there; `+N` or `-N` can follow each of them.

## Tables, blocks and words

What repeats needn't be written out. It is read as the plain steps that come out of it. A mistake (a cell too few, a word that
nobody knows) stops the reading and names the file and the row.

**A table of cases** stands among the steps. `do` is played once for each row, and each name in `each` stands for the row's
cell in its column:

    # The smallest and the largest size (cm) of three fish.
    { each = "fish  min  max", do = [
        "call FishDataBase::species_size_min {FishDataBase} {fish} -> == {min}",
        "call FishDataBase::species_size_max {FishDataBase} {fish} -> == {max}",
    ], rows = [
        "   1   20   40",
        "   3   10   25",
        "   5   15   25",
    ] },

Short cases can share a row, with `|` between them: `"1 20 40 | 3 10 25 | 5 15 25"`. With `across`, a row goes on with a cell for
each of its values, which are the one name in `do` that stands nowhere else (here `holds`):

    # In which seasons (spring 0 to winter 3) three fish are there.
    { each = "fish", across = "season 0 1 2 3", do = [
        "call FishDataBase::is_in_season {FishDataBase} {fish} {season} -> == {holds}",
    ], rows = [
        "   6  1 1 1 0",
        "  12  1 0 1 1",
        "  17  0 1 1 0",
    ] },

Several names can go across together: `across = "sun/water 0/0 3/8 12/15"`.

Write a table when three cases or more differ only in a few numbers. Its columns have names that say what they are, and the
comment above it says which rule of the game it checks. A column `unk_...` still waits for its name.

**A block** is a group of steps with a name. In the session's file it is for this session alone; one for several sessions is
in their folder's `names.toml`, or in the top one, under `[blocks]`:

    blocks.press_twice = { takes = "button wait", do = ["key {button} settle={wait}", "key {button} settle={wait}"] }

and a step uses it: `"press_twice button=A wait=20"`. Write one when many places have the same steps. Without
`takes` it is always the same steps, and its name alone is the step. A block can't use another.

**A word** stands for a piece of a step, in this session's file: a number with a meaning, `words.OPENING_HOUR = "9"`, or a
place with a long name, `words.FishDataBase = "[_ZN9SingletonI12FishDataBaseE10s_instanceE]"`. The steps use it as `{OPENING_HOUR}`.
The names of the game's own enums are words already: `{STAT_BELL_BOUGHT}`, `{NPC_CHELSEA}`, `{ITEM_HOE}`, `{ACTION_HOE_USE}`,
`{PLAYER_ANIM_IDLE}` (their headers are in `common/include/`). `{NAME:x}` writes the number in hex, `{NAME:X}` the
same with capital digits, `{NAME:d}` in decimal, and `{NAME:le8}`, `{NAME:le16}` and `{NAME:le32}` as 1, 2 or 4 bytes, the
lowest first, for `bytes:`.

Write addresses in hex, or give them a name. Where a step needs the address in decimal, write it in hex all the same, in
braces with `:d` behind it: `words.GROUND_CELLS = "{0x21f2d24:d}"`.

`# The script: LIST_ADD, RANKING_INSERT` above a script's code names the commands that it calls. They are the names
`tools/script_dis.py` gives (config/script_commands.json); the wait at a script's end isn't listed.

## Where the expected numbers come from

A run of the unpatched game. A check says that the game still does what it did, and its comment and the page in
`docs/systems/` say why that is right.

**Addresses in the heap.** About 700 checks in 51 sessions expect a fixed one: where the unpatched game had put a scene, a file or a
text at that moment. A mod that allocates more or less memory, or whose heap starts elsewhere, moves them, and such a check fails
though nothing is wrong. How to recognize it:

- the expected value lies in the heap, which begins at 0x021FEAC0 in the unpatched game (those that these sessions
  expect are 0x0220A5B4 to 0x023CC7B4);
- the value found lies in the heap too, often off by the same amount in all of a session's failures;
- the place in the step is a pointer: a member of a scene or a list, or what `operator new` or a pool returned.

Checks of what lies behind the pointer still count. In a mod of your own, compare the pointer with the member that holds the same
object, or expect `!= 0`.
