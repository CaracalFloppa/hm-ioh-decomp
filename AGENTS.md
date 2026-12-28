# For coding agents

This is a matching decompilation of *Harvest Moon DS: Island of Happiness*: C++ that the game's own compiler turns into
the original's bytes. All of it matches. The work now is names, types, comments, documents and mods.

Read in this order: [README.md](README.md) to set it up, [CONTRIBUTING.md](CONTRIBUTING.md) for the rules of the source,
[docs/architecture.md](docs/architecture.md) for the program, and the page in [docs/systems/](docs/systems/README.md) of the
system you work on.

## Commands

| Command | Use it |
| --- | --- |
| `kiloflop setup ROM` | Once in a new checkout or worktree. `--without-rom` if there is no ROM: never look for one elsewhere |
| `ninja` | After every edit to `src/` or `common/`. Exit code 0 means that every byte matches |
| `kiloflop diff FILE [FUNCTION]` | When it doesn't match. The difference is per instruction |
| `kiloflop rename OLD NEW` | For every rename. It keeps `symbols.txt` and `symbols/ioh_abje.yaml` in step with the source |
| `kiloflop fix [FILE]` | Formats |
| `ninja check` | Before you say that you are done. `build/check/<check>.json` has all problems when the table shows the first 20 |

The commands need the project's Python environment: activate `.venv` in the same shell. Judge a command by its exit code,
and don't pipe `ninja` into another program, which hides the code.

## Where things are

- `ioh/config/arm9/**/symbols.txt` has the address of each name, `delinks.txt` the addresses that each source covers,
  `relocs.txt` what refers to what. An overlay has its own three files.
- `symbols/ioh_abje.yaml` is large. Search it for a name; don't read it whole.
- `src/README.md` explains the folders, and each folder's `README.md` lists its files.
- `docs/classes.md` has every class with virtual functions, `docs/data-files.md` every file of the ROM and the code that loads it.
- `build/`, `vendor/`, `toolchain/`, `ioh/extract/` and `decoded/` are made by the tools. Don't edit or commit them.

## Rules

- A function that doesn't match is reported as such, with the difference that is left. Never make one match by assembly, a
  cast, a needless variable or a changed check.
- When a check fails, correct the source. Exceptions are for the cases in Kiloflop's docs/checks.md, each with its reason.
- Don't invent a name. Without evidence, `unk_1C` stays.
- Comments describe the game. They don't mention addresses, the decompilation, you or your task, and the compiler only
  where it decides the shape of the code.
- A bug of the original stays, marked with a `BUG:` comment and a proof.
- Don't change `evidence/`: it is the record of tests that have been run.
- Commit and push only when you are asked to.
