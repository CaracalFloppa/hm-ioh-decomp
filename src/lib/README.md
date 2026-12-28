# lib

The libraries the game was linked with, one file for each of their object files.

Folders:

- [`msl/`](msl/) Metrowerks MSL C library, one file per original object file
- [`nitro/`](nitro/) NitroSDK 4.2, one folder per library and one file per original object file
- [`nns/`](nns/) NitroSystem (NNS), one folder per library (fnd, g2d, g3d, gfd, snd), at the version the game was linked with (IMPORT.md); IoH's older copies of some files are in `nns_ioh/`
- [`vchat/`](vchat/) The voice-chat library linked into overlay 005: codecs (8 kHz ADPCM 2/3/4-bit, 8-bit), jitter buffer and playout, the peer/call protocol
- [`wifi/`](wifi/) NitroWiFi, DWC and GameSpy (overlay 008)

Sources:

- `nns_ioh/g2d/g2d_OAM.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/anm.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/anm/nsbma.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/anm/nsbta.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/anm/nsbtp.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/binres/res_struct_accessor_anm.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/cgtool.c` *(made by `kiloflop setup`)* (data only)
- `nns_ioh/g3d/glbstate.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/kernel.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/model.c` *(made by `kiloflop setup`)*
- `nns_ioh/g3d/util.c` *(made by `kiloflop setup`)*
- `nns_ioh/gfd/VramManager/gfd_LinkedListPlttVramMan.c` *(made by `kiloflop setup`)*
- `nns_ioh/gfd/VramManager/gfd_LinkedListTexVramMan.c` *(made by `kiloflop setup`)*
- `nns_ioh/gfd/VramManager/gfdi_LinkedListVramMan_Common.c` *(made by `kiloflop setup`)*
- `nns_ioh/gfd/gfd_PlttVramMan.c` *(made by `kiloflop setup`)*
- `nns_ioh/gfd/gfd_TexVramMan.c` *(made by `kiloflop setup`)*
- `nns_ioh/snd/player.c` *(made by `kiloflop setup`)*
- `nns_ioh/snd/sndarc.c` *(made by `kiloflop setup`)*
- `nns_ioh/snd/sndarc_stream.c` *(made by `kiloflop setup`)*
- `runtime/CompressedNumbers.cpp` *(made by `kiloflop setup`)*
- `runtime/ExceptionHandler.cpp` *(made by `kiloflop setup`)*
- `runtime/ExceptionHandlerTS.cpp` *(made by `kiloflop setup`)*
- `runtime/MWException.cpp` *(made by `kiloflop setup`)*
- `runtime/StaticInitializers.cpp` *(made by `kiloflop setup`)*
- `runtime/cxxabi_alloc.cpp` *(made by `kiloflop setup`)*
- `runtime/cxxabi_ptmf.cpp` *(made by `kiloflop setup`)* (data only)
- `runtime/cxxabi_rtti.cpp` *(made by `kiloflop setup`)*
- [`runtime/d_add.s`](runtime/d_add.s)
- [`runtime/d_div.s`](runtime/d_div.s)
- [`runtime/d_dtof.s`](runtime/d_dtof.s)
- [`runtime/d_dtoi.s`](runtime/d_dtoi.s)
- [`runtime/d_dtoull.s`](runtime/d_dtoull.s)
- [`runtime/d_itod.s`](runtime/d_itod.s)
- [`runtime/d_mul.s`](runtime/d_mul.s)
- [`runtime/d_sqrt.s`](runtime/d_sqrt.s)
- [`runtime/d_sub.s`](runtime/d_sub.s)
- [`runtime/f_add.s`](runtime/f_add.s)
- [`runtime/f_cmp.s`](runtime/f_cmp.s)
- [`runtime/f_div.s`](runtime/f_div.s)
- [`runtime/f_ftod.s`](runtime/f_ftod.s)
- [`runtime/f_ftoi.s`](runtime/f_ftoi.s)
- [`runtime/f_ftou.s`](runtime/f_ftou.s)
- [`runtime/f_itof.s`](runtime/f_itof.s)
- [`runtime/f_mul.s`](runtime/f_mul.s)
- [`runtime/f_sub.s`](runtime/f_sub.s)
- [`runtime/ieee_status/_fp_init.c`](runtime/ieee_status/_fp_init.c)
- [`runtime/ll_div.s`](runtime/ll_div.s)
- [`runtime/ll_mul.s`](runtime/ll_mul.s)
- [`runtime/s32_div_f.s`](runtime/s32_div_f.s)
- [`runtime/semihosted_console_io/__close_console.c`](runtime/semihosted_console_io/__close_console.c)
- [`runtime/semihosted_console_io/__read_console.c`](runtime/semihosted_console_io/__read_console.c)
- [`runtime/semihosted_console_io/__write_console.c`](runtime/semihosted_console_io/__write_console.c)
- [`runtime/semihosted_console_io/sys_exit.c`](runtime/semihosted_console_io/sys_exit.c)
- [`runtime/semihosted_console_io/sys_readc.c`](runtime/semihosted_console_io/sys_readc.c)
- [`runtime/semihosted_console_io/sys_writec.c`](runtime/semihosted_console_io/sys_writec.c)
- [`runtime/u32_div_f.s`](runtime/u32_div_f.s)
