# lib/msl

Metrowerks MSL C library, one file per original object file. `kiloflop setup` makes most of them from Metrowerks' own sources; `locale/locale.c`, `_ExitProcess.c` and `func_020378ac.c` (a function whose name is unknown) are written out here. [NOTICE.md](../../../NOTICE.md) says where each comes from.

Sources:

- [`_ExitProcess.c`](_ExitProcess.c)
- `abort_exit_ARM.c` *(made by `kiloflop setup`)*
- `ansi_files.c` *(made by `kiloflop setup`)*
- `ansi_fp.c` *(made by `kiloflop setup`)*
- `arith.c` *(made by `kiloflop setup`)*
- `assert.c` *(made by `kiloflop setup`)*
- `buffer_io.c` *(made by `kiloflop setup`)*
- `critical_regions_NITRO.c` *(made by `kiloflop setup`)* (data only)
- `ctype.c` *(made by `kiloflop setup`)* (data only)
- `direct_io.c` *(made by `kiloflop setup`)*
- `e_pow.c` *(made by `kiloflop setup`)*
- `errno.c` *(made by `kiloflop setup`)* (data only)
- `extras.c` *(made by `kiloflop setup`)*
- `file_io.c` *(made by `kiloflop setup`)*
- `file_pos.c` *(made by `kiloflop setup`)*
- `float.c` *(made by `kiloflop setup`)* (data only)
- [`func_020378ac.c`](func_020378ac.c)
- `ios.cpp` *(made by `kiloflop setup`)*
- `locale.cpp` *(made by `kiloflop setup`)*
- [`locale/locale.c`](locale/locale.c) (data only)
- `math_ARM.c` *(made by `kiloflop setup`)*
- `math_api.c` *(made by `kiloflop setup`)*
- `math_sun.c` *(made by `kiloflop setup`)*
- `mbstring.c` *(made by `kiloflop setup`)*
- `mem.c` *(made by `kiloflop setup`)*
- `mem_funcs.c` *(made by `kiloflop setup`)*
- `msl_thread.cpp` *(made by `kiloflop setup`)*
- `printf.c` *(made by `kiloflop setup`)*
- `qsort.c` *(made by `kiloflop setup`)*
- `rand.c` *(made by `kiloflop setup`)*
- `s_copysign.c` *(made by `kiloflop setup`)*
- `s_fabs.c` *(made by `kiloflop setup`)*
- `s_frexp.c` *(made by `kiloflop setup`)*
- `s_ldexp.c` *(made by `kiloflop setup`)*
- `scanf.c` *(made by `kiloflop setup`)*
- `signal.c` *(made by `kiloflop setup`)*
- `string.c` *(made by `kiloflop setup`)*
- `strtold.c` *(made by `kiloflop setup`)*
- `strtoul.c` *(made by `kiloflop setup`)*
- `w_pow.c` *(made by `kiloflop setup`)*
- `wchar_io.c` *(made by `kiloflop setup`)*
- `wstring.c` *(made by `kiloflop setup`)*
