# Where the NitroSystem, NitroSDK and C runtime files come from

Most files in `src/lib/nns/`, `src/lib/nns_ioh/`, `src/lib/nitro/`, `src/lib/runtime/` and `src/lib/msl/` are the
libraries' own source files, taken whole from public repositories, each at the path it has there. `libraries.toml`
names the repositories, their commits and how each file is compiled; `config/libraries/` has the recipe that `kiloflop
setup` makes each file from. "Files written here" lists the others. None is made from a prebuilt archive. This page
says which version of each library the game has, and how that shows in its bytes.

| Folder | Source | License |
|---|---|---|
| `fnd/`, `g2d/`, `g3d/`, `gfd/`, `snd/` | https://github.com/ntrtwl/NitroSystem: NitroSystem of 2007-11-26 (071126) | none stated; same author and terms as NitroSDK (ntrtwl/NitroSDK) |
| `src/lib/nns_ioh/` | https://github.com/RushRE/SonicRushAdventure-Decomp, `lib/NitroSystem/src`: the older NitroSystem that Sonic Rush Adventure has | no license file; attributed in each file's header |

## Files written here

These are written from the game's code, not taken from a source file:

- `src/lib/runtime/*.s`: the compiler's helpers for floating-point and 64-bit numbers and for division. They were
  hand-written assembly to begin with. The names of the objects, their order and the labels are those of pret/pokediamond
  (https://github.com/pret/pokediamond, commit b623abef1b).
- `src/lib/runtime/semihosted_console_io/` and `ieee_status/`, and `_ExitProcess.c` and `func_020378ac.c` in `src/lib/msl/`:
  small functions of the runtime and of MSL.
- `src/lib/nitro/libsyscall.s`: the calls into the DS's BIOS. The filler between them comes from your ROM when the game is
  built.
- `NNS_G2dSetupSoftwareSpriteCamera.c`, `NNS_G3dGetResDataByName.cpp` and `NNSi_G2dSplitCharUTF16.cpp` in `src/lib/nns/`: single
  functions in the game's version, beside the public file that has the rest.

`src/lib/msl/locale/locale.c` is the file of the twewy decompilation (https://github.com/Yotona/twewy, commit c23d6f0b7d).
The repository is CC0; the code is Metrowerks'.

## NitroSystem

NitroSystem and the SDK are library code. A function of theirs is never written as the game's own C++: it is the
library's source, in the version the game has.

## Static functions and data

A static function or object of a library file has its source name and `local` in `symbols.txt`; two files may have statics
of the same name. A reference from another file to such an object (`BuildInfo` points at the start of `.bss`, which is
`heapcommon.c`'s `sRootListInitialized`) is written as the nearest global label below it plus an offset.

The game's linker left out every function that nothing calls. Those functions are in the library's file, but have no
address in `symbols.txt`.

## An older NitroSystem than the public one

The game's NitroSystem is older than 071126, and an even older one is in Sonic Rush Adventure. Its decompilation has
reconstructed that version: no NULL and range checks in the G3D accessors, `NNS_G3dAnmObjInit` without the `numMapData` and
`funcAnm` stores. The game's version sits between the two, so each file comes from the one that matches:

- From 071126 unchanged: `sbc.c`, `gecom.c`, `cgtool/*.c`, the heaps in `fnd/` and others. `g3d/sbc.c` needs the game's
  older header without the checks, `common/nns_include_ioh/nnsys/g3d/binres/res_struct_accessor_inline.h`.
- From Sonic Rush Adventure: `g3d/kernel.c`, `g3d/anm.c`, `g3d/glbstate.c`, `g3d/model.c`, `g3d/util.c`,
  `g3d/cgtool.c`, `g3d/binres/res_struct_accessor_anm.c`, `g3d/anm/nsbma.c`, `nsbta.c` and `nsbtp.c`, `snd/sndarc.c`,
  `snd/player.c`, `gfd/gfd_TexVramMan.c` and `gfd_PlttVramMan.c`. `snd/player.c` has another name
  there, `snd/snd_player.c`. (`snd/main.c` and `snd/heap.c` are 071126's.)
- The game's own revision, with the difference explained at the top of the file:
  - `g3d/anm/nsbca.c`: no normalizing `else` branch in `getRotData_` and `getRotDataEx_`.
  - `snd/sndarc_stream.c`: Sonic Rush Adventure's file plus 071126's `extVolume` (`NNS_SndArcStrmSetVolume`, 127 when a
    stream is prepared, added into `NNSi_SndArcStrmMain`'s volume). The handle checks (`NNSi_SndStrmHandleIsValid`) and
    the unsigned `sampleRate * offset / 1000` are still Sonic Rush Adventure's.
  - `gfd/VramManager/gfdi_LinkedListVramMan_Common.c`: `NNSi_GfdFreeLnkVram` merges in its own loop, reading the region
    through one pointer and writing a second, where 071126 calls `TryToMergeBlockRegion_`. `gfd_LinkedListTexVramMan.c`
    and `gfd_LinkedListPlttVramMan.c`: the Reset functions do not call `NNSi_GfdMergeAllFreeBlocks`. The decompilation
    of Pokemon Ranger: Shadows of Almia (https://github.com/Kuruyia/pokeranger2,
    `subprojects/packagefiles/NitroSystem_patch/0003` and `0004`, commit e4bc42f) found the same two changes in its 2008
    NitroSystem.
  - `g2d/g2d_OAM.c`: `DoReserveArea_` fills `(to - from)` halfwords of the reservation table, where 071126 fills
    `(to - from + 1)`. The file owns the OAM manager's 4 KB of `.bss` (`oamCache_`).

`fnd/expheap.c` is 071126's: Sonic Rush Adventure sets `MIN_FREE_BLOCK_SIZE` to 0, and the game has 4.

A function-local `const` that the code uses only as a number still gets bytes in `.rodata` (`nsbma.c`'s `cmask0` and
`cmask1`, 16 bytes). The game's linker left them out.

## NitroSDK

`src/lib/nitro/<library>/<file>` is `libraries/<library>/src/<file>` of https://github.com/ntrtwl/NitroSDK, NitroSDK 4.2.
The game's SDK was compiled with 2.0/sp1p2 or a build close to it: `RTC_ConvertDateTimeToSecond` and `OS_Sleep` differ from
2.0/sp2p2 on, `STD_TVSNPrintf` from sp1p5 on, and 2.0/base differs in 24 objects. `<stdarg.h>` is MSL's: its `va_start`
rounds the argument address down to a word (`bic rN, rN, #3`, in `WMi_SendCommand`, `OS_SPrintf` and `STD_TSScanf`). The
SDK's string functions (`std/std_string.c`, `std/std_sprintf.c`) are in overlay 8, where NitroWiFi uses them.

GCC does not accept some C that the original compiler does. These files differ from the public ones for it, and still
compile to the same object: `dgt/hash2.c` includes `<string.h>`; `spi/pm.c` declares `PMi_Lock`, `PMi_WaitBusy` and
`PMi_DummyCallback` static in its prototypes, as in their definitions; `mb/mb_parent.c` clears `mbc` itself where it
assigned NULL through a cast; `math/checksum.c` advances `input` by an assignment, not through a cast
(`*((u16 *)input)++`). So do `nns_ioh/snd/sndarc_stream.c` (the ADPCM header is read through a pointer) and
`nns/NNS_G2dSetupSoftwareSpriteCamera.c`.

A middleware id string (`SDK_DEFINE_MIDDLEWARE` or `SDK_MIDDLEWARE_STRING` between `nitro/version_begin.h` and
`version_end.h`, for example `card_backup.c`'s `cardi_backup_assert`) is in the file's `.version` section. The linker
places those sections after crt0's code and the module parameters at the start of the ARM9 module, whichever module has the
rest of the file.

## The C++ exception runtime

The ARM9 module has CodeWarrior's C++ exception runtime. Every file of it in `src/lib/runtime/` is
Metrowerks' own, from https://github.com/mid-kid/mw-libraries (CodeWarrior for DS 2.0's ARM_EABI_Support_DS2.0; no license
file, used with attribution): CompressedNumbers.cpp, ExceptionHandler.cpp, StaticInitializers.cpp, MWException.cpp,
cxxabi_alloc.cpp, cxxabi_rtti.cpp and ExceptionHandlerTS.cpp. How the runtime was compiled shows in these places:

- `-Cpp_exceptions on`: `__unexpected`'s try and catch.
- `-RTTI on`: the `bad_exception` vtable points at its typeinfo.
- `-ipa file`: `NextAction`'s loop, and the order of the weak members.
- LIBVER 10 (ds/2.0/sp1p5): `__TransferControl` and `__rethrow` in ExceptionHandlerTS.cpp have the `mov pc, address` of
  the branch before sp2.

Their headers are in `common/mw_include/`; they are the same in every release of DS 2.0, so the files are the ones that the
game's compiler came with. Notes on single files:

- The game has none of the runtime's exception tables (`.exceptix` is empty).
- `std::exception`'s weak members are another object's copies (its typeinfo and its name). The typeinfo
  section of ExceptionHandler.cpp keeps an unused copy beside `bad_exception`'s, while every reference goes to
  the first one.
- StaticInitializers.cpp's `__sinit__` is the SDK linker script's name for the table of static initializers.
  `IsInSpecification` takes `char *`, and `DestroyArrayRange` is in cxxabi_alloc.cpp's unnamed namespace (the compiler
  writes that as `_ZN26@unnamed@cxxabi_alloc_cpp@...`).
- cxxabi_rtti.cpp owns its `.data` whole (the eleven typeinfos in one section, `std::type_info`'s
  name, the vtables of the class typeinfos, the ten class names). The typeinfos of the fundamental types, which it also
  defines, are not in the game, but they decide the order of the others. The destructor of `type_info` that the game has is
  the base-object one (D2), which the class destructors call.

## MSL C

The MSL C files directly in `src/lib/msl/` are Metrowerks' originals from the same repository. They match under 2.0/sp1p2
(build 126): `longlong2str` in printf.c differs under 2.0/sp1p5, and every other function that the game has matches under
both. The originals have every platform's variant behind `#if`.
