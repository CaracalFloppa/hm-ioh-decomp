# Notice: what this repository's license covers

**Our own work is dedicated to the public domain under CC0 1.0** (`LICENSE`). That covers the tools, the build
system, the configuration, the research and documentation, and the reconstructed source the contributors wrote for
the game code. Kiloflop, the toolkit that builds the game, is a project of its own under the MIT license.

**The game is not ours.** *Harvest Moon DS: Island of Happiness* is copyrighted by its publishers and developers.
This repository contains no game data: no ROMs, no assets and no retail binaries. You need your own dump of the
cartridge, and nothing here grants any right to the game.

**Third-party code keeps its own terms.** The table below lists the projects whose code or names are used here, and
the CC0 dedication doesn't apply to what comes from them.

**Where the library files are.** The repositories marked "fetched" are downloaded by `kiloflop setup` at a pinned
commit and are not part of this repository, and neither are most of the files they are the source of.
`config/libraries/` has a recipe for each of those: it names the original and says what to take from it, line by
line, with the changes, and `kiloflop setup` makes the file. The recipes hold our comments and short pieces of other
versions of the originals. These library files are in the repository itself: `src/lib/wifi/setup/` (but for
`md5.c`), `src/lib/wifi/dwc_ranksession.c`, `src/lib/runtime/` (`*.s`, `ieee_status/` and `semihosted_console_io/`),
`src/lib/nitro/libsyscall.s`, `src/lib/msl/locale/locale.c`, `src/lib/msl/_ExitProcess.c` and `func_020378ac.c`,
three functions in `src/lib/nns/`, and of the headers `common/include/common/g3d_res_inline_old.hpp`,
`common/wifi_include/nitro-dwc/dwc_version.h` and the ones in `common/dwcutil_include/`, `common/sdk_stub/` and
`common/wifi_stub/`. [src/lib/nns/IMPORT.md](src/lib/nns/IMPORT.md) and
[src/lib/wifi/IMPORT.md](src/lib/wifi/IMPORT.md) say which version of each library the game has and what was
changed.

**Nintendo's prebuilt libraries as a reference.** `src/lib/wifi/setup/` and `src/lib/wifi/dwc_ranksession.c` were
rebuilt from the game's code with `libdwcutil.a` and `libdwcranking.a` of NitroDWC 2.2 beside it, Nintendo's own
builds with their debug information, as they are in ntrtwl/NitroDWC. Neither file is part of this repository, and
nothing links against them. The function names of NitroWiFi's libssl and NitroDWC's ac and auth libraries were checked
against the symbol tables of such archives.

**Who wrote the Wi-Fi setup code.** The code in `src/lib/wifi/setup/` was written by Nintendo, by NEC (the client for the
Aterm access points and their "Raku Raku Musen Start", and `apc.c`) and by Buffalo (AOSS). It is rebuilt here from the
game's code. We know of no terms for it, and the CC0 dedication doesn't cover their work. The Rijndael and MD5 files in
that folder have terms of their own (last two rows of the table).

| Source | Where it is used | Terms |
| --- | --- | --- |
| [ntrtwl/NitroSDK](https://github.com/ntrtwl/NitroSDK) (fetched; commit `9eec6c92c9`) | `src/lib/nitro/` but for `libsyscall.s`; the headers | no license file; used with attribution |
| [ntrtwl/NitroSystem](https://github.com/ntrtwl/NitroSystem) (fetched; commit `d636fb5d2b`) | `src/lib/nns/`; `g2d/g2d_OAM.c` and `gfd/VramManager/` in `src/lib/nns_ioh/`; `common/nns_include_ioh/`; the accessors in `common/include/common/g3d_res_inline_old.hpp` | no license file; used with attribution |
| [RushRE/SonicRushAdventure-Decomp](https://github.com/RushRE/SonicRushAdventure-Decomp) (fetched; commit `fb9b7e4dd9`) | the rest of `src/lib/nns_ioh/` (an older NitroSystem), `src/system/render/world_to_screen.cpp` (the game's copy of `NNS_G3dWorldPosToScrPos`), `src/lib/wifi/wh/` and `common/include/common/wh.h` (NitroSDK's wireless helper); names only: the two callbacks in `src/lib/wifi/dwc_ranksession.c`, `src/lib/wifi/setup/dwc_mov_*` | no license file; used with attribution |
| [Gericom/TrainDS](https://github.com/Gericom/TrainDS) (commit `11d66af479`) | `src/lib/wifi/wh/` (the order and the declarations of the wireless helper's functions) | no license file, and Nintendo's own notice in the file it was compared with; a reference only, nothing is fetched from it |
| [ntrtwl/NitroWiFi](https://github.com/ntrtwl/NitroWiFi) (fetched; commit `9b762d8129`, PR #4 libssl `040f28a557`) | `src/lib/wifi/nitro-wifi/` | no license file; used with attribution |
| [ntrtwl/NitroDWC](https://github.com/ntrtwl/NitroDWC) (fetched; commit `9136bfa0bf`, PR #14 ac `2ec6806fcd`, PR #15 auth `969466cb84`) | `src/lib/wifi/nitro-dwc/`, `hashtable.c` in `src/lib/wifi/gamespy/`, `common/wifi_include/`; its bundled copy of GameSpy's code in `src/lib/wifi/nitro-dwc/libraries/gs/` and in `gp/`, `gt2/`, `natneg/` and `nonport.h` of `common/wifi_include/nitro-dwc/` has GameSpy's terms, below; names and headers for `src/lib/wifi/dwc_ranksession.c` and `src/lib/wifi/setup/` | no license file; used with attribution |
| [ntrtwl/libvct](https://github.com/ntrtwl/libvct) (fetched; commit `233a224c5e`) | `src/lib/vchat/` | no license file; used with attribution. `g711.c` is Sun Microsystems' G.711 code, "provided for unrestricted use"; its notice is kept in the file |
| [nitrocaster/GameSpy](https://github.com/nitrocaster/GameSpy) (fetched; commit `d1deb2d1a9`) | `src/lib/wifi/gamespy/` | BSD license, copyright (c) 2011 IGN Entertainment, Inc.; the sources don't repeat it: its text is in the repository's `license.txt` and at the end of [src/lib/wifi/IMPORT.md](src/lib/wifi/IMPORT.md). `md5c.c` is RSA's (below) |
| [yannicksuter/mscharged-decomp](https://github.com/yannicksuter/mscharged-decomp) (fetched; commit `b843f01b0b`) | `src/lib/wifi/nitro-dwc/` and `common/wifi_include/nitro-dwc/` (NitroDWC 3.0's changes since 2.2: `dwc_reliable.c` and `.h`, parts of `dwc_friend.c`, `dwc_account.c` and others); the names inside `src/lib/wifi/dwc_ranksession.c` | CC0 1.0 |
| [Kuruyia/pokeranger2](https://github.com/Kuruyia/pokeranger2) (commit `e4bc42f`) | `src/lib/nns_ioh/gfd/VramManager/` (one loop in `gfdi_LinkedListVramMan_Common.c`, and which calls the older version lacks) | no license file; used with attribution |
| [pret/pokediamond](https://github.com/pret/pokediamond) (commit `b623abef1b`) | `src/lib/runtime/*.s` (object names, link order, label names) | no license file; used with attribution |
| [mid-kid/mw-libraries](https://github.com/mid-kid/mw-libraries) (fetched; commit `f0f7b14e42`): Metrowerks' own library sources, from CodeWarrior for DS 2.0 | `src/lib/runtime/*.cpp` (the C++ exception runtime), `src/lib/msl/` but for the three files named above, `common/mw_include/` (their headers, which the game's sources include too) | no license file; used with attribution. `e_pow.c`, `s_fabs.c`, `s_ldexp.c`, `s_copysign.c`, `w_pow.c` and `s_frexp.c` in `src/lib/msl/` and `common/mw_include/fdlibm.h` are Sun Microsystems' fdlibm (1993), free to use as long as its notice is preserved, and `common/mw_include/msl_utility` has parts of Boost (copyright Steve Cleary, Beman Dawes, Howard Hinnant and John Maddock 2000, free to use as long as the notice appears in all copies; copyright John Maddock, Jeremy Siek and Jaakko Järvi 1999-2000, under the Boost Software License 1.0); the files keep these notices. Metrowerks' `typeinfo` also has a part for GCC, which is GNU CC's under the GPL: that part is left out, and none of it is here |
| [Yotona/twewy](https://github.com/Yotona/twewy) (fetched; commit `c23d6f0b7d`) | the C library's headers (`vendor/msl-include/`), which `common/sdk_stub/`, `common/wifi_stub/` and `common/dwcutil_include/` add to; `src/lib/msl/locale/locale.c` | the repository is CC0; `locale.c` itself is Metrowerks' code |
| [Project-Holon/aletheia](https://github.com/Project-Holon/aletheia) (commit `0e405aba`) | `src/lib/wifi/setup/` (names; `GetWLanSetElement` in `aterm_exchange.c` was checked against it) | names only, no code (its tools and documents are MIT; its `src/` carries no license grant) |
| [fuddlesworth/pokebw2](https://github.com/fuddlesworth/pokebw2) (commit `0d9be105`) | `src/lib/wifi/setup/` (names) | GPL-3.0; names only, no code copied or adapted |
| [CacaBueno64/ie3ogres](https://github.com/CacaBueno64/ie3ogres) (commit `faade08d`) | `src/lib/wifi/setup/` (names) | no license file; names only, no code |
| [jwfeniello/Warioware-D.I.Y.-decomp](https://github.com/jwfeniello/Warioware-D.I.Y.-decomp) (commit `d234033a`) | `src/lib/wifi/setup/` (names) | no license file; names only, no code |
| [decompals/wibo](https://github.com/decompals/wibo), [AetiasHax/ds-decomp](https://github.com/AetiasHax/ds-decomp), [encounter/objdiff](https://github.com/encounter/objdiff) | build tools (fetched) | their own licenses |
| Rijndael reference code, rijndael-alg-fst.c v3.0 (Rijmen, Bosselaers, Barreto), as read in FreeBSD's [sys/crypto/rijndael/rijndael-alg-fst.c](https://github.com/freebsd/freebsd-src/blob/main/sys/crypto/rijndael/rijndael-alg-fst.c) ($KAME 1.10) | `rijndael-alg-fst.c` and `.h` in `src/lib/wifi/setup/` | public domain ("This code is hereby placed in the public domain."); the authors' notice is kept in the file |
| RSA Data Security, Inc. MD5 Message-Digest Algorithm (RFC 1321 md5c.c), as read in `vendor/gamespy/src/GameSpy/md5c.c` | `src/lib/wifi/setup/md5.c`, and `md5c.c` in `src/lib/wifi/gamespy/` | RSA's license: copy and use granted if identified as the "RSA Data Security, Inc. MD5 Message-Digest Algorithm"; the notice is kept in the files |

Other projects helped. But for the stack named below, no line of their code is in this repository:

- [rayanht/mwcc](https://github.com/rayanht/mwcc) and [JackPriceBurns/mwcc](https://github.com/JackPriceBurns/mwcc)
  (both CC0), decompilations of CodeWarrior's GameCube compiler: how the compiler orders and colors registers
  ([docs/mwcc.md](docs/mwcc.md)).
- [StanHash/fomt](https://github.com/StanHash/fomt) (no license file), the decompilation of *Friends of Mineral Town*:
  it has the same script machine. The stack of that machine (`common/fixed_stack.hpp`) follows its source: the same three
  short functions under the same names, because both games' code does the same there.
- [liolu/harvest-moon-ds-decomp](https://github.com/liolu/harvest-moon-ds-decomp) (CC0), the decompilation of *Harvest
  Moon DS*: a comparison of the two games' code, to see what they share.

No GPL-licensed code is copied or adapted.
