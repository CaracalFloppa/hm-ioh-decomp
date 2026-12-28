# symbols/: what is known about each name

The build doesn't read these files. `kiloflop rename` writes a new name here as well as in the sources, and the `names`
check of `ninja check` compares them with `symbols.txt`.

- `ioh_abje.yaml`: every named function and data object of Island of Happiness (USA, rev 0), by address: `name`,
  `aka` (other spellings of the name: its plain form beside a mangled C++ name, or the developers' own word for it),
  `program` (arm9 when absent, else itcm / dtcm / arm7 / ovNNN), `size`, `status`, and a `comment` that says what the
  thing is or does and which source file it is in. `status: anchor` is a proven reference point; `status: approx` was
  located or named approximately.
- `ioh_abje_confidence.tsv`: how sure each name is, and what it rests on. One row per yaml entry, then one per class
  name (section `class`): section, program, address, name, confidence, the yaml's status, evidence.

The names were chosen with the help of AI. "Named from the code" in the evidence is no more than that.

The confidence, strongest first (a member `X::m` takes the weaker of `X` and `m`):

| Confidence | Meaning |
|---|---|
| byte-proven | The original name. The source comes from a public file that spells it, and builds to the game's bytes; or an original library object with the same code has it |
| structural | What the code is fixes the name: a constructor or destructor, a vtable, a thunk, a file's static initializer; a class whose members fill a file that the ROM names; a library function by its place among the others |
| inferred | Chosen from what the code does. The evidence says whether texts of the game back it |
| placeholder | No name yet: `func_`, `data_`, `UnkClass_`, `unk_` |
