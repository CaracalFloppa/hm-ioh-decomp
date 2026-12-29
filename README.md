# Harvest Moon DS: Island of Happiness decompilation

A complete, matching decompilation of *Harvest Moon DS: Island of Happiness* (Nintendo DS, USA). All of its code and data
is now source that builds the exact retail game, byte for byte.

- **100% matched:** all 10,730 functions, libraries included
- **Real C++:** no assembly in the game's own code
- **Documented:** [a page for each system](docs/systems/README.md) and [a list of known bugs](docs/bugs.md)
- **Tested:** 352 of 369 game source files [checked in an emulator](evidence/README.md)
- **Moddable:** edit [items, shops, text and pictures](docs/formats/README.md), or build with a modern compiler

Questions, ideas or bugs? [Join the Discord](https://discord.gg/fHpHvt5jxZ).

Built with [ds-decomp](https://github.com/AetiasHax/ds-decomp) (`dsd`) and the original Metrowerks CodeWarrior compilers.

| project | game | ROM |
|---|---|---|
| `ioh/` | Harvest Moon DS: Island of Happiness (USA, ABJE rev 0) | `HM_DS_IOH_ABJEE9_00.nds`, SHA-1 `5b30601c44106c8b125db4c7bc20a82a8dfb0cf0` |

This repository omits the ROM image, extracted game filesystem/assets, proprietary compiler packages, and SDK headers.
You need your own dump of the cartridge (`kiloflop setup` reconstructs vendored library headers/sources locally from
pinned public reconstructions). Its sequel, *Sunshine Islands*, shares most of the engine.

## A little background on why this was made

This project started from me trying to play this game again after years away. When I was very young (maybe 8 or 9 years old) this was easily my favorite DS game. I had no idea how to play it optimally, of course, and I mostly just messed around, slowly improving my island development numbers over time without any knowledge of what actually went into that. My save was year 30 (that's 3600 in-game days, although I definitely slept through many, if not most of them). Tragically, one day I turned my DS off while saving (when I meant to press "load") and that was that. The save file was listed as "corrupted", and I had zero technical skills at the time to even attempt to recover it. I would consider this a "core memory" of my childhood. I remember being seriously upset, and it was probably a turning point for my relationship with video games, because I remember shortly after corrupting the save I got an Action Replay. 

Years later, I'm going through my old cartridges, and I see Island of Happiness sitting there. While looking at Island of Happiness, I get an idea: I might have the knowledge and tools to dump and repair the save! So I put the game in my 3DS, dump the cart and save, and upload it to my computer over FTP. A bit of analysis later, and I discover the only thing actually stopping the game from loading the save is a 16-bit additive checksum in the save header. Yep. The save data was entirely intact and contained a valid gamestate (presumably somewhere between what it was before and after my save/load, but both saves were in the mines, so not much had changed). Fix the checksum, and the save loads just fine. 

If the very existence of this repo didn't make it obvious, this sent me down a massive rabbit hole. See, Island of Happiness is a good game, but it has one very obvious flaw the minute you start playing: the touch controls. See, the stock Island of Happiness control scheme is rather... nontraditional. You move your character with the stylus, you can only perform most actions with the stylus, and you can only use menus with the stylus. For a kid who doesn't know any better, you pick it up effortlessly. For an adult who has spent years playing other types of games it's a nightmare, and for certain actions, it gets to be downright frustrating. 

So, after recovering my save, I started looking into ways to patch the controls. Luckily, we have a good template for this. See, this game's sequel uses pretty much the same base engine (it shares a significant portion of code either byte-matching or slightly edited). So I wanted to patch the controls to match that game. Movement was easy to patch. Just poke a few areas of memory and you're off to the races. B to run? Simple, same deal, now you're actually racing. However, basically everything else required significantly more engineering.

The issue was that without knowing what the game's engine does under the hood, you can't just start throwing extra code into memory. How do you know it's actually unused? You could easily cause the game to run out of memory, or worse, by throwing off the alignments the game expects, cause corruption. Well, I ended up discovering a spot I could put the code. The DS has extremely slow main memory. It runs on a 16-bit bus at half the clock of the main ARM9 CPU, and the ARM9 is an in-order core with just 8KB of instruction cache and 4KB of data cache. The designers of the DS anticipated that this would be an issue for game developers, and so they added some extra fast memory that sits on the CPU, called TCM (tightly coupled memory). Developers could choose hot code/data to run from this memory instead of main memory. 

This is exactly the seam my original patch exploited. The developers of Island of Happiness left a significant portion of this memory free, and it could be verified to be free. So my patch went in, and I could actually add new behavior to the game. Still, there's a problem: I don't actually understand the code I'm poking at, or the side effects of poking at it, and this unused TCM is very small. Frankly, the patch just didn't work that well, and it was too hard to iterate on it. So I did the sensible thing and decided to start reverse engineering the game to figure out how to patch the game.

## How this was made

I am a human developer who uses AI assistance to accelerate development. I work on this in my free time, and AI is very good at speeding up the process of producing matching C/C++. This project started off with me not really knowing what to expect. I had a Deepseek orchestrator choosing functions to work on and delegating them to subagents. While this technically worked to produce matching bytes, it was extremely inefficient (Deepseek was not able to figure out harder functions), and I discovered the code quality was exceptionally bad once I started reviewing. It had all of the characteristics of low quality AI "decomps", and worse, it was (trying to) match C++ as C. This did not meet my goals of documenting the game and making it modder-friendly, so I had to shift gears.

At first, I tried to have Deepseek do a better job. The problem was the rot had already spread too far, and LLMs tend to be biased to match the code they see in a repo. This is when I brought in Claude as a new orchestrator for the project. I began instituting strict code quality standards based on my reviews and had it write tools to ensure that every commit had the same or fewer of every category of bad code. (Those counts are not in this repository.) I also had Claude oversee the Deepseek orchestrator. 

I also began reconstructing the game's numerous C++ classes. Island of Happiness is very much written in an object-oriented style, so this structure is required to understand the code. This is when Claude discovered that the developers had left debug strings in their memory allocator, that had survived into the retail game! This gave the project a massive boost at a critical time, allowing insight into the original file boundaries and naming conventions. The decomp snowballed from there: code quality got better very rapidly, and as quality got better, the names got better, and the code understanding got better. Modern LLMs are more than capable of doing this work.

Then, I started working on producing emulator-tested fact sheets for the code. This greatly helped with naming and understanding the game as a whole. I have discovered countless quirks that no wiki documents. A major post-release plan is to build a decomp-backed, definitive wiki for this game. AI also accelerated emulator testing, because it can run headless and poke and prod at the game with custom scripts much faster than I can.

At this point of the decomp, every function matches, and every byte of data is owned. What remains is polish. I would love to have more inline comments, as well as function/data names reviewed. I am just one person, and I can only do so much of that verification on my own, but I would already consider the repo human-readable. Feel free to give feedback.

## What is matched, and how it is counted

Every code module links byte-identically to retail: the ARM9 program, its ITCM and DTCM autoloads, the ten overlays
(ov000-ov009), and the ARM7 program (tracked separately from the 10,730 ARM9+overlay function
denominator). Packaged `.nds` images match the 64 MiB dump byte for byte. `ninja progress` prints the figures; `ninja
check` checks the match on
every change.

- **Game code** (the game's own code, 867,808 B): 100% matched source. Every game function is C++, but for one C
  file (`src/system/heap/memory_manager.c`), and compiles
  to retail's bytes, with no assembly and no tricks to force a match.
- **Library code** (728,128 B: NitroSDK, NitroSystem, the MSL C / C++ library and runtime, and the Wi-Fi
  libraries of overlays 5, 6 and 8) is counted apart: 100% built from source, partly from public reconstructions
  of those libraries (see "Library sources") and partly decompiled here. A function counts as library code by
  where it lives (`src/lib/`, the `sdk` kind, the library overlays 6 and 8).
- **ITCM** (the fast-memory code the ARM9 copies at boot) is counted with the ARM9: 11,760 B, 100%.
- **Assembly and bytes from your ROM.** Some library code is assembly: the 22 `.s` files of the compiler's runtime, two of
  NitroSDK's, and functions in the SDK's C files. One of the two, `src/lib/nitro/libsyscall.s`, has the 18 system calls as
  code and takes the 1,972 B of filler around them from your ROM (`.incbin`).
- **Retail data not yet owned by a source: 0 B.** All of the code modules' data is defined in source. What the
  link still takes from dsd's gap objects is 60 B of `.bss` link holes: words the linker leaves between owned
  objects, with no ROM bytes and no code that uses them. One table's source order is a guess: the animal sprite names in
  `actor_shadow.cpp`, where the compiler sorts the file's data by size and many written orders give the
  same bytes.
- **[objdiff](https://github.com/encounter/objdiff)** reads 100% code, functions and data for both categories,
  `game` and `library`. Its overall data figure is 99.98%: dsd's 17 gap units (196 B: the link holes and alignment
  padding) belong to no category.
- **Names.** Most names are not the developers'. 4,592 are the original ones, proven by the game's bytes or by library
  files that match them. 897 follow from how the code is built, such as a class's destructor. 7,143 were inferred from what
  the code does, and any of those can be wrong. 23 are placeholders. `symbols/ioh_abje_confidence.tsv` lists every one.

## Building it

The game is built by [Kiloflop](https://github.com/CaracalFloppa/kiloflop), a toolkit for matching decompilations of DS
games. You need Python 3.11 or later, git, and your own dump of the cartridge. It works on Windows and on Linux:
Arch, Ubuntu 24.04, Debian 13, Fedora 40, or later.

- On Arch: `sudo pacman -S python git`
- On Ubuntu or Debian: `sudo apt install python3-venv git`

```
git clone https://github.com/CaracalFloppa/hm-ioh-decomp && cd hm-ioh-decomp
python3 -m venv .venv && . .venv/bin/activate       # Windows: python -m venv .venv, then .venv\Scripts\activate
pip install -r requirements.txt                     # Kiloflop, in the version this game uses, and ninja
kiloflop setup path/to/your/dump.nds                # the compilers, the libraries' sources, the unpacked ROM
ninja                                               # builds the game and compares it with the ROM
```

`ninja` ends without an error when every byte matches. The compiler warns about one line of `MiniMap.cpp`: the original
function has no return value there, which does no harm. `ninja rom` then packs `build/ioh.nds`, and `ninja check` runs
every check that a change has to pass. Everything that setup downloads is pinned by its SHA-256 or its commit, and
nothing of it is committed.

Kiloflop's own documents explain the rest: [working on a game](https://github.com/CaracalFloppa/kiloflop#work-on-a-game)
in objdiff and a code editor, [how the build works](https://github.com/CaracalFloppa/kiloflop/blob/main/docs/build.md)
from a source file to the ROM, and [the checks](https://github.com/CaracalFloppa/kiloflop/blob/main/docs/checks.md).

**Editing just the game's data.** The data files (items, shops, text, pictures, sounds) can be edited as YAML, PNG and text, and
built back into a ROM: [docs/formats](docs/formats/README.md).

## Library sources

The game holds Nintendo's NitroSDK and NitroSystem, Metrowerks' C and C++ library, and the libraries behind Nintendo
Wi-Fi Connection. Others have reconstructed those libraries in public, mostly without a license file, so this repository
doesn't hold their files. It has a recipe for each instead, in `config/libraries/`: which lines of which public file, and
the few lines of our own. `kiloflop setup` fetches the public sources, which `libraries.toml` lists with their commits, and
makes the files. [NOTICE.md](NOTICE.md) names every source.

What `src/lib/` does hold is what no public source could be the base of. The settings screens for Nintendo Wi-Fi
Connection (overlay 6, `src/lib/wifi/setup/`) and the ranking session (`src/lib/wifi/dwc_ranksession.c`) were rebuilt here
to match the game, with Nintendo's prebuilt library as the reference: names that are public elsewhere are kept, and the
others are our own. The rest is the assembly of the compiler's runtime and of the system calls, and a few single functions.

## Repository layout

```
src/                the sources by purpose: main/, system/, ui/, game/, and lib/ for the libraries
common/include/     the game's headers, in the same folders as src/
common/             also the libraries' headers
ioh/config/         what is at each address of the game: the files of ds-decomp (dsd)
kiloflop.toml       how Kiloflop builds this game: compilers, flags, the link
libraries.toml      where each library's source comes from, and how it is compiled
config/             the libraries' recipes, the tables of the script tools, and the words the `names` check looks for
symbols/            what is known about each function and variable, with the evidence for its name
docs/               README.md says where to start; each system of the game has a page in docs/systems/
evidence/           which files have been tested in the running game, and how
tools/              the readers and writers of the game's data files
```

## License

The contributors' own work here (tools, build system, configuration, documentation, reconstructed source) is
dedicated to the public domain under [CC0 1.0](LICENSE). The game belongs to its publishers and
developers, and this repository grants no rights to it. Code imported from other projects keeps its own terms;
[NOTICE.md](NOTICE.md) lists each source.
