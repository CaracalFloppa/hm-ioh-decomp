# How mwcc compiles: the rules the matching relies on

The game is built with Metrowerks CodeWarrior for DS, `mwccarm` 2.0/sp1p5 (Version 3.0 build 131; see below for how that
build was chosen), with the game's flags in `kiloflop.toml`: `-O4,p -enum int -char signed
-interworking -proc arm946e`, C++ exceptions and RTTI off. This page collects what was measured about that
compiler while the code was matched: small test files compiled with the pinned build and read back, and the
compiler's own decisions recorded by running it under a debugger. The open-source reconstruction of the Metrowerks
front end and optimizer (rayanht/mwcc, the PowerPC compiler of the same family) names many of the passes below;
`mwccarm`'s ARM back end differs from it where noted.

[CONTRIBUTING.md](../CONTRIBUTING.md) says what is not allowed. This page explains why a
shape gives the registers or the order it does.

## Which build

`2.0/sp1p5` is a release name; the program calls itself Version 3.0 build 131. A comparison over the whole game puts the
original's compiler at one of the builds 127 to 136. The ones that can still be had from that range (131, 133, 134 and
136) agree on every function of the game's own code. The next build, 137 (`2.0/sp2p2`), compiles two of them
differently, `game_stats_daily_refresh` and `Player::move_gait_set`. It is still the one that `kiloflop.toml` names for
`memory_manager.c`, whose functions come out the same with either. The libraries have compilers of their own
(`libraries.toml`).

The order of a class's destructors tells the versions apart: Version 3.0, the game's, writes D1, D0, D2, and the older
Version 2.0 (the releases `1.2/*`) D0, D1, D2. A 3.0 destructor whose body uses a template comes out as D2, D0, D1.

## Small things that decide a match

What was most often the reason when a function differed by a few instructions:

- **Two registers swapped.** Move one local variable's declaration before another's, or index a struct array
  (`arr[i].field`) where the source computes the address.
- **`memset` and `memcpy`** are expanded in place only when `<string.h>` declares them, and only for a small constant size.
  The same goes for what the compiler knows about other C library functions: after a call to one that is declared in its
  own header, values that were loaded before the call are not loaded again. `#pragma opt_obeyfunceffects off` turns that
  off for a function.
- **`strcpy(buffer, "text")`** becomes a copy of the text's bytes.
- **How a struct is copied shows its layout.** An assignment copies plain members one by one, and a member that is itself a
  struct or an array as a block (`ldm`, `stm`). A record that is copied as one block is a union with an array, or has one.
  Copy construction (`ItemStack rec = *src;`) loads other widths than an assignment.
- **`(x >> 4) >> 8` in two steps** means that an inline function returned the first one. The compiler joins the two shifts
  when they are in one expression.
- **Two values swapped between functions that are nearly the same** can mean that both call one inline function for the end.
- **`ldr r1, [r0, rN]!` followed by a call through `r1`** is a virtual call on an element of an array of objects.
- **`ldr r2, [r0]; ldr r2, [r2]; blx r2` on an object whose type is known** means that the source had a pointer or a
  reference to its base class. The compiler calls directly when it knows the type.
- **A register that stays unused** is often a value nobody declared: the function returns something, or the one it calls
  takes one more argument.
- **A store after the next call's arguments are ready** stood inside the argument: `f((obj->x = g()), 5);`.
- **A loop that starts with a jump to its test** is what `#pragma optimization_level 2` gives.
- **A switch as a table of jumps** needs its empty cases written out.
- **A function owns its literals.** Text and constant tables of a function are in its file's data, and their addresses
  belong to that file in `delinks.txt`.

## Register coloring

Callee-saved registers (r4..r11) go to values that live across a call; leaf code uses the scratch registers the
same way (r0..r3, ip, then lr). Values are colored one after another, each taking the lowest register that no
already-colored value it interferes with holds. With no register pressure the order is:

1. block-local values first, newest first: a value defined and used inside one basic block (a named local whose
   uses all lie in one straight-line run counts) is a temporary; the last defined gets the lowest register, its
   declaration order does not matter;
2. then the function's named locals that live across blocks, in declaration order: the first declared gets the
   lowest register (inner-scope and `for` declarations count where they stand; definition order, use count,
   loop depth and `const` do not matter);
3. then locals bound to an inline function's result, in the order the inlines are expanded;
4. then the parameters, last first: `this` is parameter 0, so it gets the highest register.

Underneath, mwcc numbers the named locals in reverse declaration order (each is prepended to the locals list as
it is parsed) and numbers its own temporaries (inline results, hoisted loop invariants, common subexpressions,
split lifetimes) below every named local; the simplify pass then takes nodes in ascending number. Rules 1-4 are
what that numbering gives in the simple cases. Consequences:

- A variable must be one web: a local reassigned after its old value is dead splits into several webs, each a
  temporary, and its declaration position stops mattering.
- `arr[c++] = v` moves `c` after all the named locals (with the inline results); `arr[c] = v; c++;` keeps it in
  declaration order.
- An `int` loop counter used as an array index gets an int-to-long conversion at each subscript; the optimizer
  makes that conversion a common subexpression which then carries the counter, so the counter is colored as a
  temporary. An `s32` counter (already `long`) stays a named local.
- A local typed `int` but used as unsigned everywhere (`new u8[size]`, a size argument) is replaced by the
  common subexpression of its unsigned conversion: a temporary. Typed `u32`, it stays a named local.
- Two loops in a row with their own counters share a register.
- Under pressure (five or more callee-saved values live together) the order rotates: the values whose live
  ranges end first are colored last and take the top registers. Replaying a captured coloring by these rules gives the
  compiler's own answer.
- Spilled values get frame slots in ascending number, so a spilled named local sits above a spilled temporary.

## Where locals sit in the frame

- A local kept in memory (a struct, a class, an array, anything whose address is taken) gets its frame slot in
  declaration order, from the top of the frame down: the first declared sits highest. A nested block's locals take
  their turn where the block is in the text, so a local declared at the head of the function sits above one
  declared in an earlier block, and one declared after that block sits below it.
- An inlined function's locals and an expression's temporaries (a class returned by value and passed on to a
  `const T &` parameter) come after every named local, at the bottom of the frame.
- So retail's frame order tells where the original declared each local: `Player::move_update` copies the
  position into `at` inside the step's branch (`VecFx32 at = *pos();`, a block copy) yet `at` sits above `delta`,
  `zero`, `held` and the action record, which are declared further down where each is used; its pick box is a
  temporary, below them all. `PlayerUser::map_forage_pick_up` declares its `ItemStack` after the reach test.

## What the optimizer does to locals

- **Expression propagation.** `local = expr` is moved into the local's single use when, in one block, the local
  is read once after the assignment and nothing in between changes an operand of `expr`. A local survives as a
  variable only when one of those conditions fails. (`game_day_index_to_date` keeps `year` because `rest %= 120`
  reassigns its operand.)
- **Copy propagation.** A local that is a plain copy of another value (`GameState *gs = GameState::instance();`,
  the inline's result) is replaced by that value at each use; the local disappears and the value is colored as a
  temporary (rule 3 above). A `const` local (`GameState *const gs = ...`) is not propagated and stays a named
  local, colored in declaration order (`AnimalManager::setup`); so does one whose initializer converts.
- **Late constants.** A local's known value reaches its uses only after the front end has folded the
  expressions, so arithmetic on it is not simplified the way the literal would be: `(32 - n) * 4 * scroll_sign` with
  `int scroll_sign = -1;` keeps a `mul` by a register holding -1, and derives the next constant from that register
  (`SubEvent::SubEvent`), while `* -1`, a `const` local and an inline function's parameter all fold to a negation.
  Where the variable meets only literals (`4 * t`, `t + 0x210`), the expression folds to one constant either way, and
  the source has the plain constant.
- **Scalarization.** A struct, class or array local's member becomes a register only when its type is an
  integer, a float or a pointer. An enum member stays in the local's stack slot, stored once and reloaded at each
  use (`FieldScene::cmd_ranking`'s `ScriptRankEntry`). A by-value class parameter is never scalarized. A
  `memset(&x, 0, sizeof(x))` of a small local is expanded inline as stores through a pointer and keeps `x` in its
  stack slot; the stores are as wide as `x`'s alignment allows (a lone two-byte `Clock`: two `strb`; one in a
  word-aligned struct: one `strh`; `Player::gauge_bars_reset`, `Player::night_stamina_drain_update`).
- **Copies.** `T x = *p;` (copy-initialization) is a block copy in the struct's alignment unit; `x = *p;` (copy
  assignment) copies member by member. Halfword moves in retail mean an initializer, byte pairs an assignment.
  A block copy in the middle of a function is therefore a declaration there, and the frame order above places
  it.
- **Loop invariants** are hoisted into new temporaries, colored with the block-local values; no source order
  moves them.
- **Narrow values.** A narrow local passed to a narrow parameter needs no extension; an `int` one costs a
  `lsl`/`asr` pair. A spilled local narrower than a word is spilled through a word-sized slot.
- **Operand order.** The front end swaps a commutative integer operator's operands when the left one costs more
  (a multiply costs one more than a shift), so `add rd, i, base` against `add rd, base, i` tells `*` from `<<`.
- **Guards.** An unsigned test against a literal (`count > 0`) folds to `!= 0`; one against a variable does not.
- **Call arguments** are generated receiver first, unless an argument is "complex" (a call, a runtime helper such
  as a float conversion), which goes first.

## What C++ produces

- Names are Itanium-mangled (`_ZN10ManageList5resetEv`); `size_t` is `unsigned long`, so the tagged `operator
  new` is `_ZnwmPKc`.
- Each function is its own `.text` section, in definition order. A constructor gets two full copies (C1
  complete, C2 base-object) and a destructor three (D1 complete, D0 deleting, D2 base-object); retail kept only the
  ones something referenced, so a class's header says which one each retail address is.
- A vtable `_ZTV<class>` is {offset-to-top 0, typeinfo 0, the slots}; the object's vptr points 8 bytes in.
- Inline functions emitted out of line, inline vtables and this-adjusting thunks (`_ZThn<N>_...`) are emitted
  "multidef"; the thunks come after every other function of the file, which marks the end of a retail file.

## Order of the functions

These rules hold for the whole game, which is built with them and matches:

- **Functions** come out in the order of the source. One that is `inline`, or a member of a template, comes later, when
  the compiler first needs it, and the linker keeps one copy of all the files'. So the place of an inline function shows
  which function was the first to use it, also where the call itself has left no trace.
- **Constructors and destructors.** A virtual destructor defined in the source gives the complete one (`D1`), the deleting one
  (`D0`) and, where a derived class needs it, the base's (`D2`). A constructor that is needed as a base's too gives that one
  (`C2`) before the complete one (`C1`). When the body uses a template, such as `Singleton<GameState>::instance()`, the order
  is another: `D2`, `D0`, `D1` and `C1`, `C2`.
- **A destructor that nobody writes** comes out at another place than one that is written and empty.
- **Code that isn't in the ROM** still counts. Nothing calls the constructor of `ResourceBankInMemory`, and the linker left
  it out, but the inline functions of that file come out in the ROM's order only when its work is in a function of its own.

Every source of the game gives its functions in the ROM's order. A few have more than one entry in `delinks.txt`, because
part of their code or data lies elsewhere, most often in the ITCM.

What the order can't show is a name. Some small inline functions are in the source only because the order asks for one at
that place: `ResourceBankInMemory::load`, `ObjectPoolList::entry`, `MotionCellSet::facing_count`,
`ModelAnmWrapper::channel_get` and `occupied_slots`. That there was a function is what the order says; what it was called, and
whether it was a member, is our reading. In the same way `FixedList` and `FixedStack` are our names. For the slots of
`BehaviorSelector` and of `ScriptActorPool`, and for the script VM's stack, only a template gives the order. The arrays of
`WildDogTargetPool`, `MilkBottleRow`, `ModelNode` and `AnimalManager` match either way; that they are the same template is
likely.

## Where a file ended

The ROM has no file names, but the rules on this page leave traces. Each was tried on the 168 files whose names are known from the
program itself.

- A file has one pool of `.data`. Two pools are two files (161 of 161 files that have one).
- Two functions that reach their variables from one common address are in one file (380 pairs, no exception).
- The vtables of two files stand in the order of their code (256 of 256 pairs). Vtables in reverse are in one file. In the
  order of the code they can be either.
- A table or variable in a file's pool is used by that file's functions first of all: of 397 functions that use one and lie
  beside a boundary, none belongs to the neighbor.
- One class with a constructor in a file is the rule (159 of 168), not a law.
- A function that only one file calls is that file's in 92% of the cases. That isn't enough to move one.
- Many files' `.bss` ends with one word that no code reads or writes (16 of the 20 files that have a `.bss`). Behind a larger
  variable, such a word was never found in the middle of a file's `.bss`.

[`evidence/edges.tsv`](../evidence/edges.tsv) has a row for each place where one of our files ends and the next begins: the
program module, the address where the second file's code starts, the two files, the verdict and the evidence.

- *Proven*: these are two files, and the functions on both sides of the cut are tied to theirs.
- *Likely*: the evidence is weaker, or a few functions beside the cut are tied to neither file.
- *Open*: nothing decides whether there are two files, or where the cut lies. The place is our choice.

What the evidence column says, strongest first:

| In the table | What it means |
| --- | --- |
| two pools of .data | the two files' tables and vtables don't lie together, as one file's would |
| two static initializers | each side has its own start-up function for its global objects; a file has at most one |
| the developers' names of both files | the program contains both files' names, in the text it gives to its memory allocator (`"model.cpp(444)"`), and each side uses its own |
| an unread word closes the first file's .bss, larger variables before it | the word described above, where only the end of a file has it |
| an unread word lies between their .bss | the same word without a larger variable before it: a hint |
| the second file begins with the constructor of another class | a hint, as most files have one class with a constructor |
| their vtables stand in the order of the code | a hint: two files always have it, but one file can have it too |
| but … | some functions beside the cut use nothing that shows which file they belong to |
| none | nothing of all this was found |

## How a file's data is laid out

How `mwccarm` 2.0/sp1p5 does it, checked with test files:

- **Sections.** A `char` array (every string literal, and a named `char x[] = "..."`) is its own section. Every
  other object of the file shares one pool per kind (`.data`, `.rodata`, `.bss`), in the order the objects are
  emitted; the pool sits where its first member was emitted. The class vtables, emitted at the end of the file,
  join the `.data` pool. `-str noreuse` (or `#pragma dont_reuse_strings on`) keeps identical literals apart.
- **The leading sort.** Data created before the first function the compiler generates is held back: each object is
  pushed onto the front of a list, so the list is in reverse creation order. When the first function is
  generated the list is sorted by size with the C library's `qsort` (`a->size -
  b->size`), which is a heapsort and not stable, then emitted in that order. Within one size the result depends on the
  whole size sequence, not on a hash or on the names. Every `mwccarm` build that was tried gave the same order for the
  same test file.
- **Creation order.** An initializer's string literals are created as the initializer is read, before the
  object itself; the first generated function's local initializers and statics are created last and still join
  the sort. Data created after that is emitted in creation order, unsorted.
- **Template statics.** A class template's static data member (`Singleton<T>::s_instance`) is created only by a
  function the compiler generates: an inline function nobody calls creates nothing, while an inline virtual
  function emitted with its class's vtable does, and that copy joins the file's `.bss` pool after the file's
  other copies (the vtable joins the `.data` pool).
- **Emission order** (test files with the game's command line). Every vtable a file emits follows all of
  its own data in `.data`, in reverse order of class definition (a template's definition point is its point of
  instantiation); the order of use, forward declarations, where the key function is defined and stack versus heap
  objects do not matter, and only classes whose vtable is referenced get one. An out-of-line inline called
  directly is emitted right after the first function that calls it (several from one function in reverse call
  order); the inlines reached only through a vtable go at the end of `.text`: template instantiations' first, in
  reverse instantiation order, then the other classes' in definition order, slot order within a class. Headers
  define the classes, so a file's include order is its class definition order and retail's `.data` / `.text` can
  fix it. The same
  rule tells two retail files apart: a base class's vtable before its derived class's in retail means two
  translation units (PoolBase before ScriptActorPool: pool_base.cpp and script_actor_pool.cpp stay two
  files).
- **`-ipa file`.** In IPA file mode (`-ipa file`, or `#pragma ipa file` before any declaration) the whole file's
  data, functions' locals included, joins one sort; only objects the file's source refers to share a pool, and
  every other object and every vtable gets a section of its own. The SDK and Wi-Fi libraries are built
  this way (`libraries.toml`); no game file needs it.
- `-gccext on` also accepts designated array initializers in C++ (`[3] = "COW_N_L"`); their literals are
  created in the written order.

## 2.0/base, the compiler of Harvest Moon DS

An earlier game of the series, Harvest Moon DS, was built with `mwccarm` 2.0/base. Measured on that game's code in the
same way:

- **Leading data sort.** Data defined before a file's first function is sorted by size ascending (the heapsort
  above; ties fall where the heapsort puts them, names do not matter, and an unused or inline declaration does not
  end the leading batch). Data defined after a function keeps definition order. So a file whose retail data is
  not size-sorted defines (or declares `extern` in its header) the objects that follow a function in retail after
  that function.
- **Preorder numbering.** Code generation numbers an expression's virtual registers in preorder: a node's result
  before its operands, the left operand's subtree before the right's (`&arr[i - k]` is `base + (i - k) * size`:
  the sum, the base, then the multiply, the subtraction, the load of `i`). Sometimes retail numbers a value below an
  earlier operand of its own expression: a load is colored as if it came first. Then it was a value of its own before: a
  named local the optimizer kept (read twice, read in another block, an operand assigned in between), a common
  subexpression, or a temporary of the optimizer's own; no reordering inside the expression gives it.
- **Declaration versus statement order.** Locals are numbered by declaration, and an initialized declaration also places
  its statement. Declaring a block's locals first and assigning them in the original statement order moves their numbers
  (so their coloring order) without moving an instruction.
