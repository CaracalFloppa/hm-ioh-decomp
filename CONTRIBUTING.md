# Contributing

Every function of the game compiles to the original's bytes. What is left is making the source read like the original:
better names, types and comments, and pages that explain each system. You can help with any of it, and a small change is as
welcome as a large one.

Set the project up as the [README](README.md#building-it) says. Then the work is always the same three steps:

```
ninja                       # after each edit: does it still match? A few seconds
ninja check                 # before you share it: ten checks and one table
kiloflop diff FILE FUNCTION # when a function stopped matching: the original beside yours
```

Kiloflop, which these commands belong to, has its own documents: [working on a
game](https://github.com/CaracalFloppa/kiloflop#work-on-a-game) in objdiff and a code editor, and [what each check
asks](https://github.com/CaracalFloppa/kiloflop/blob/main/docs/checks.md). Without a ROM, `kiloflop setup --without-rom` is
enough for work on names and documents. A change to `src/` or `common/` has to be built against the ROM.

## Things to do

| Work | Where to start |
| --- | --- |
| Name something that is still `data_...`, `unk_1C` or `UnkClass_...` | [Names](#names) |
| Explain a system, or correct its page | [docs/systems/](docs/systems/README.md). A page says what the code shows; when it says something else, correct the page |
| Find a bug of the original game | [docs/bugs.md](docs/bugs.md) lists the known ones |
| Make a function easier to read | [The source](#the-source), and [docs/mwcc.md](docs/mwcc.md) for what the compiler does with it |
| Decode more of the game's data | [docs/formats/](docs/formats/README.md) |

## The source

The aim is the source as its developers could have written it. That it matches is not enough: a match that depends on a
trick is not finished.

- **C++ as C++.** The game is C++. Only the libraries and one file of the game (`src/system/heap/memory_manager.c`) are C. A class is declared once, in the header of its file,
  with its virtual functions, and its functions are members. The compiler sets the vtable pointer. A virtual function is
  called by its name.
- **Fields, not offsets.** `p->count`, never `*(int *)((char *)p + 0x10)`. `IOH_CHECK_OFFSET` and `IOH_CHECK_SIZE`
  (`common/include/common/types.h`) check the layout of a struct when it is compiled.
- **No tricks for the compiler.** No assembly, no `goto`, no `volatile` outside the hardware's registers, no cast or
  variable that is there only to steer it, no call through a cast function type. When the original passes other arguments
  than the declaration has, the declaration is wrong.
- **Nothing by address.** Functions and variables have names. A mod moves them, and then a number is wrong.
- **Numbers that say what they are.** An id by its name, flags as an enum, `FX32_CONST(4.5)`, `ARRAY_COUNT(table)`.
  Quantities are decimal; masks, colors and register values are hexadecimal.
- **A `bool` is tested as it is**, `if (found)` or `if (!found)`. Where the code says `== true` or `!= false`, the original
  compares the value, and the shorter form doesn't match.
- **A table that belongs to an enum** has one row a line, with the constant in a comment, and `IOH_CHECK_COUNT` behind it.

Each source but one (`build_schedule_stats.cpp`) has a header of the same name in the same folder of `common/include/`, which declares what others may use.
Nobody declares another file's functions or variables. A source includes its own header first, then `<system>` headers, then
the game's by path. Every file includes what it uses itself. The order can matter to the bytes, because it decides the
order in which classes are defined, and so where their vtables and static members lie ([docs/mwcc.md](docs/mwcc.md)).
That is why some fifty sources include something else before their own header, mostly `system/filesystem/File.hpp`. Leave those
as they are.

A pragma for the optimizer (`#pragma optimization_level`, `#pragma opt_...`) around one function is allowed when plain code
matches only then: some of the original's functions were compiled with other settings than their file.

### Comments

A comment is a note from someone who wrote the code: what it does, why, and what would surprise a reader. It doesn't tell
how the code was decompiled, and it doesn't repeat the code. Inside a function it points out what a careful reader could
miss: a rounding that changes the result, a condition that is never true, a search that reports success when it fails.

A bug of the original stays, because the build has to match. Mark the line: `/* BUG: what goes wrong, when, and what a
player sees. */`. Put the proof in [docs/bug_proofs.md](docs/bug_proofs.md) under the function's name. The entry in
[docs/bugs.md](docs/bugs.md) begins with a title and what a player sees, in words that need no knowledge of the code, and ends with
the words of your comment.

## Names

`kiloflop rename OLD NEW` changes a name in the sources, in `symbols.txt`, which the build links by, and in
`symbols/ioh_abje.yaml`, which has the evidence for each name. A rename never changes a byte, and `ninja` proves it.

A name needs evidence. The best is what the developers left in the game: file names in the memory allocator's tags,
text, sound labels, tables of names. The next best is behavior that you can show: what the function writes, who calls it
and when. Write the evidence in the entry's comment, so that someone else can check it. Without evidence the placeholder
stays. It is honest, and a wrong name misleads everyone after you.

`symbols/ioh_abje_confidence.tsv` lists what each name rests on. Where it says only "named from the
code", the evidence still has to be written down: a good first contribution.

[docs/NAMING_VOCABULARY.md](docs/NAMING_VOCABULARY.md) says what the common verbs promise (`get` and `is_` change nothing,
`update` runs every frame) and which units a name carries. Characters, items and places have the names of the English game.

## Tested files

`evidence/` records which files have been tested in the running game, and how. A change to the code of such a file means
that it has to be tested again. That takes programs which are not in this repository, so say in your change what you
altered and leave the record as it is. [evidence/README.md](evidence/README.md) explains it.

## Sharing a change

Keep a change to one topic. `ninja check` has to pass; say so when a part was skipped because you have no ROM. The message
says what changed and why, and for a name what the evidence is. Never commit anything from the ROM, from `vendor/` or from
`toolchain/`; git ignores all three. Library files are not in the repository either: `kiloflop library FILE` records a
change to one.
