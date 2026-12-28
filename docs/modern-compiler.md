# Building with a modern compiler

`ninja` builds the original game with the compiler of 2006, byte for byte. The same source also compiles with a GCC of today. You need
that for two things: to see that the code is ordinary C++, and to build a mod whose code you want smaller or faster than the old
compiler makes it.

The result plays like the game but isn't byte for byte the same, so no check compares it with the original. For work on the decompilation itself, stay
with `ninja`.

## What you need

- The game, set up and built once as the [README](../README.md#building-it) says. The GCC build takes the libraries (Nintendo's and the others')
  from there, as the original compiler made them; GCC compiles the game's own 369 files.
- `arm-none-eabi-g++`, version 15 or later. `arm-none-eabi-g++ --version` tells you what you have.

| System | Where from |
|---|---|
| Arch Linux | `sudo pacman -S arm-none-eabi-gcc` |
| Ubuntu 24.04, Debian 13, Fedora | their packages can be older than 15. Take the [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) for `arm-none-eabi`, unpack it, and put its `bin` folder into your `PATH` |
| Windows | the same page has an installer. Let it add itself to the `PATH`, and open a new terminal |

## The game

```
ninja gcc                   # makes build/ioh-gcc.nds
```

That took two minutes with three processor cores. `build/ioh-gcc.nds` starts in an emulator like the original, and needs less memory for its
code.

## A mod

`kiloflop mod` adds code of your own to the game, from a folder of its own; the game's files stay as they are. This one makes every animal
that hears the bell come: also stressed and sick ones, pregnant cows and sheep, and chickens. It is two files:

```
loyal-animals/
    mod.json                    {"id": "loyal-animals"}
    code/src/arm9/bell.cpp
```

```cpp
#include "game/animals/animal_record.hpp"
#include "mod.h"

MOD_REPLACES(_ZN12AnimalRecord16bell_answer_rollEv);
bool AnimalRecord::bell_answer_roll()
{
    return true;
}
```

The name in `MOD_REPLACES` is the function's name in `ioh/config/arm9/symbols.txt`. With the folder beside the game's:

```
kiloflop mod ../loyal-animals --out build/mod               # the original compiler
kiloflop mod ../loyal-animals --out build/mod-gcc --gcc     # GCC, for the game's code and the mod's
```

Each takes less than a minute and says at the end where the ROM is and what the mod costs. With the original compiler
the game with this mod has 2 KB less free memory than the original, because its code grows in steps of that size. With
GCC it has 82 KB more, because GCC's code is smaller. `--hybrid` is the third way: the game stays as it was, at its old
addresses, and only the mod is compiled by GCC.

Kiloflop's page about [mods](https://github.com/CaracalFloppa/kiloflop/blob/main/docs/mods.md) explains the rest: replacing a class,
parts that can be switched off, the fast memory, and the flags for GCC.

## What doesn't work

- **`ninja` with GCC.** GCC never makes the original's bytes. A change to the source still has to match with the old compiler.
- **An older GCC.** `ninja gcc` stops and says which version it found. `ninja check` leaves the GCC part out if there is no GCC of 15 or later;
  that isn't an error.
- **The libraries.** They are always the old compiler's. So `ninja gcc` needs the ROM and a finished `ninja` too.
- **Cheat codes and save states** of the original game. Every address is another one. Saved games of the original (`.sav`) work.
- **Reading past a table's end.** The original game does it in a few places and gets away with it, because of what happens to lie there
  ([bugs.md](bugs.md)). With another compiler something else lies there.
