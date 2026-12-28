# src/ — the source, sorted by purpose

The source of the decompilation, in the spirit of the Harvest Moon 64 decomp: folders by what the code
does (`main/`, `system/`, `ui/`, `game/`, `lib/`), files named after their functions, or after the
original file they reconstruct (`SubItemDetail.cpp`).

The original files keep the developers' names, many of them romanized Japanese (`ShisanSyukkaLabel.cpp`):
[GLOSSARY.md](GLOSSARY.md) explains the words, and each folder's README describes every original file in one line.

These are the files the build compiles: every `delinks.txt` entry names one by its path from the
repository root.

A source is in the folder of its system, or in its library's under `lib/`. Each folder's
`README.md` says what it holds, where the system is documented, and links every source in it.

## Original files

A folder's README lists its files, each with one line on what it holds. A name without a mark is the
original file's own. A name with `*` is ours, for code whose original file is unknown: some of these are
whole files, some only one function that lies between two files (`bitmap_to_tiles.cpp`), left apart until
something shows where it belongs. Where each file lies in the game's code is in the `delinks.txt` files under
`ioh/config/arm9/`.