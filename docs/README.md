# Documents

Pick the line that fits.

**I want to know how the game works.** Open the page of the system in [systems/](systems/README.md). Each starts with
what the player sees. If you wait for somebody or something in the game, begin with
[what opens what](systems/what-opens-what.md). Good next pages: [animals](systems/animals.md),
[crops](systems/crops-and-fields.md), [shops](systems/shops.md), [inhabitants](systems/npcs.md). The game's bugs are in
[bugs.md](bugs.md).

Three words are on nearly every page. *IoH* is this game, Island of Happiness. *Retail* is the game as it was sold. A
*session* is a test that plays a piece of the game in an emulator ([evidence/sessions/](../evidence/sessions/README.md)).

**I want to change something.** Read "For modders" on the system's page: it lists what a change must keep. If it is data
(items, prices, text, pictures, sounds), start with [formats/](formats/README.md). If it is a scene or a line of
dialogue, start with [script-vm.md](systems/script-vm.md) and [script-commands.md](systems/script-commands.md).

**I want to help with the decompilation.** Read [architecture.md](architecture.md), then
[CONTRIBUTING.md](../CONTRIBUTING.md).

## The program

| Page | What |
|---|---|
| [architecture.md](architecture.md) | how the program is put together: modules, layers, objects, memory, a frame |
| [systems/](systems/README.md) | one page for each part of the game and of the engine |
| [formats/](formats/README.md) | one page for each kind of data file |
| [data-files.md](data-files.md) | every file of the ROM and the code that loads it |
| [classes.md](classes.md) | every class with virtual functions |
| [bugs.md](bugs.md) | the game's bugs |
| [bug_proofs.md](bug_proofs.md) | the proof of each |

## The work

| Page | What |
|---|---|
| [CONTRIBUTING.md](../CONTRIBUTING.md) | what there is to do and how each change is checked |
| [NAMING_VOCABULARY.md](NAMING_VOCABULARY.md) | the words for names and comments, and the maturation tiers |
| [mwcc.md](mwcc.md) | how the original compiler behaves, for matching |
| [modern-compiler.md](modern-compiler.md) | building the game, or a mod, with a GCC of today |
| [evidence](../evidence/README.md) | how a file is tested until it counts as understood |
| [audits/](audits/) | each unchecked access in the code, and why it is safe or a bug |
| [untested/](untested/README.md) | what the tests are known to miss, by system |
