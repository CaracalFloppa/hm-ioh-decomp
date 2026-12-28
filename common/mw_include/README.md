# Metrowerks' original library headers (CodeWarrior for DS 2.0)

The headers that Metrowerks' library files (`src/lib/runtime/*.cpp`, `src/lib/msl/`) and the game's own sources include.
The repository has none of them, because they are not ours to share. They have no license file and are used with attribution
(NOTICE.md). `kiloflop setup` makes each from
https://github.com/mid-kid/mw-libraries (ARM_EABI_Support_DS2.0) by the recipes in `config/libraries/mw-libraries.txt`. A
recipe adds the comment that names the file's source; the rest is Metrowerks' own text. Metrowerks' `typeinfo` also carries GNU CC's
under `#ifdef __GNUC__`; the recipe leaves that part out.

`mslconfig`, `ansi_prefix.ARM.h`, `PREFIX_NITRO.h` (included before every MSL C file) and `ctime` are templates (`.in`)
there, with their `@NAME@` fields filled in for 2.0/sp1p5, the game's compiler. `libver.h` is the version header for that
compiler (LIBVER 10), which is included before every library source.

To add a header, write it here with that comment and run `kiloflop library common/mw_include/NAME vendor/mw-libraries/PATH`.
