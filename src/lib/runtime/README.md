# lib/runtime

Metrowerks CodeWarrior for DS 2.0 C++ exception handling, RTTI, static initializers, and ARM ABI runtime helpers (`src/lib/runtime/`).

- The C++ runtime sources (`CompressedNumbers.cpp`, `ExceptionHandler.cpp`, `ExceptionHandlerTS.cpp`, `MWException.cpp`, `StaticInitializers.cpp`, `cxxabi_*.cpp`) are Metrowerks' own; `kiloflop setup` makes them from `vendor/mw-libraries/`.
- The ARM EABI assembly helpers (`*.s`) provide low-level compiler support routines (`_s32_div_f`, `_ll_*`, floating-point helpers) linked into ARM9.

See [IMPORT.md](../nns/IMPORT.md) and [NOTICE.md](../../../NOTICE.md) for where they come from.
