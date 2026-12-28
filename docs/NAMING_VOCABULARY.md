# Names, comments and the five tiers

How code is named and commented here, and the five tiers that say how far a file has come from matching bytes to
readable source. The rules hold for every source file of the game (`src/` without the libraries in `src/lib/`).

## 1. The five tiers

A tier belongs to a translation unit: one of the game's original source files, with its header. A file has the highest
tier of which it meets everything, and each tier takes in the ones below it. Tiers 1 to 3 can be measured in the code.
Tier 4 also takes tests and a second reviewer (an AI session), and tier 5 a person.

### Tier 1: Matched

The bytes are right, and nothing was forced to get them right.

- Every function is C or C++ that compiles to exactly the game's bytes. No function is written in assembly, is marked as
  not matching yet, or matches only by a trick.
- The file has its place among the game's original files, and the constants and variables that belong to it alone are
  defined in it.
- It also compiles with a present-day compiler (GCC 15 or later).

### Tier 2: Typed

The source says what the data is, not where it lies in memory.

- A field is reached by its name, never by its distance from the start of the object.
- What works on an object is a member function of a real C++ class. No function takes the object as a `void *self`, no
  code stores a vtable pointer by hand or keeps one as a field, and none calls a function through a cast. No C idiom
  stands in for the C++ one, and no made-up member fills a gap that the compiler leaves by itself.
- Each class has its fields' offsets and its size checked while it compiles (`IOH_CHECK_OFFSET`, `IOH_CHECK_SIZE`).
- An ID, a flag bit or any other number that needs an explanation has a name, in the code and in the tables. A constant
  has the unit of the value it is used with.
- What belongs to another file comes from that file's header; it isn't declared a second time.
- An object is copied as what it is. Where only a copy through another type matches, a comment says so.

### Tier 3: Named

Everything whose role is understood has a name that says it.

- No placeholders are left: no `func_` or `data_` with an address, no `argN`, `field_XX`, `v0` or `tmp`, and no name
  that would fit anything, such as `value` or `flags`.
- What nobody has understood yet keeps a name that says so, and is on a list of its own (`evidence/tiers.toml
  [honest_unknowns]`).
- No name begins with the number of the overlay that the code is loaded in (`ov00N_`), once its system is understood.
- What the player can see has its name from the US English game.
- Each function does what its verb promises (section 2).

### Tier 4: Understood

Somebody else can rely on what the project says about the file.

- Its system has a page in `docs/systems/` that is right, and no comment in the file misleads.
- Six questions are answered wherever the file meets another system. What does a return value say, and what does the
  call change besides? When does an error or a timeout show? What happens at the limits, and where a counter starts
  over? Is this the state of the running game or a fixed table? Which layer has to come first? Can a player really reach
  the bug?
- Tests that follow from the source, on a PC or in an emulator, check its behavior. [untested/](untested/README.md) says
  how they are measured, and lists what they are known to miss. A fixed sample of small changes is tried on the file.
  At least 80% of it is noticed by the tests or explained (a reviewer, which is an AI session, or a rule showed that the
  change makes no difference), or the record says why there is nothing to try. For the whole file the share is usually
  lower. 273 of the 349 files with a score reach 80% by what the tests notice alone; 76 pass only together with their
  explained changes.
- The one who checked it isn't the one who changed it last. The record in `evidence/tiers.toml` holds a hash of the
  code: when the code changes, the file goes back to tier 3 until it has been checked again.

Files that are to stay at tier 3 are listed by name, with the reason, in `evidence/tiers.toml [exceptions]`.

### Tier 5: Polished

The file is enough by itself: a modder can change it safely with its code and its comments alone, without opening
`docs/`.

- **Blind reading:** a reader who gets only the file and its header, with the comments and without the docs, describes
  what every function does. The answers are compared with `docs/systems/`.
- Every comment is one of the kinds in section 4, and none does a job that a name, a type or a constant could do.
- Where functions meet, the types say what is passed: IDs and flags have their enums, a yes or no is a `bool`, and a
  parameter's name has its unit.
- No variable stands where the plain constant is meant, no statement has a shape that is there only for the compiler's
  sake, and no comment uses the project's private shorthand.
- The header compiles by itself.
- **A person signs it**, for a whole system at once, after reading its files, the blind reader's answers and every
  disagreement. AI sessions gather the evidence for it but can't sign. Nor can the person who changed the file last. When
  the code changes, the file goes back to tier 4 until it is signed again.
- The eight **code conventions** below are kept. None of them changes the compiled bytes. Each is decided by how the
  code uses the thing, never by a guess at the original source, because access labels and `const` leave no trace in the
  ROM.

The conventions:

- **Access from evidence:** every class member has the narrowest access its uses allow: `private` when only its own
  class's functions use it, `protected` when subclasses use it too, `public` only when outside code does. Save-layout
  structs (GameState and its records) stay public where outside code uses them.
- **const from use:** a member function that never changes its object is `const`, and so is a pointer / reference
  parameter never written through; a virtual function is `const` only if every override can be.
- **`explicit`** on a one-argument constructor, unless the code relies on the implicit conversion.
- **Named casts** (`static_cast`, `reinterpret_cast`, `const_cast`), never a C-style cast, and no cast the types make
  unneeded.
- **`IOH_OVERRIDE`** on every overriding virtual function: empty in the DS build (C++98), `override` in the GCC and
  clang builds, which then check each one against its base.
- **Internal linkage** (`static` or an unnamed namespace) for a function or data that one file alone uses, where the
  build still matches byte for byte.
- **Include what you use:** each file includes exactly the headers it uses.
- **One set of parameter names:** a declaration and its definition name their parameters alike.

Ruled out, because they change the bytes: `static` on a member function that never uses `this`, virtual destructors,
constructor assignments moved into initializer lists, and `const` on data that is written.

## 2. Verbs

A function's name begins or ends with a verb, and the verb is a promise. Somebody who reads a call shouldn't have to open the function to
know whether it changes anything. So choose the verb by what the function does, and when a function does more than its verb says,
change the verb.

| What it does | Verbs | What the reader may rely on | Not for |
|---|---|---|---|
| Asks for a value | `get`, `count`, `size`, `len`, `index_of` | it reads and changes nothing | anything that also changes a value, takes memory or plays a sound |
| Asks yes or no | `is_`, `has_`, `can_`, `should_`, `contains_` | the same, and the answer is a `bool`. The name says the positive: `is_open`, not `is_not_closed` | a question about a table of fixed data, if the name sounds as if it were about the animal or person in front of you |
| Looks for something | `find`, `lookup`, `search`, `peek` | it returns what it found, or a value that says "nothing" (0 or -1) | a function that makes the thing when it isn't there |
| Works something out | `calc`, `compute`, `convert`, `to_`, `from_`, `format`, `encode`, `decode` | the result depends on what you pass, and goes to the return value or to the `out` you pass | changing the game besides |
| Writes one thing | `set`, `assign`, `put`, `store` | that field or slot has the value afterwards | a rule of the game that changes several systems: that is `apply` |
| Adds and takes away | `add` / `remove`, `insert` / `erase`, `push` / `pop`, `enqueue` / `dequeue`, `register` / `unregister` | the two of a pair belong together, and undo each other | one word from each of two pairs |
| Begins or ends an object's life | `init` / `term`, `open` / `close`, `enter` / `leave`, `alloc` / `free`, `create` / `destroy`, `spawn` / `despawn`, `load` / `unload` | it runs once, at the beginning or the end | something that is called in every frame |
| Empties | `clear`, `reset`, `flush`, `release` | `clear` sets fields to 0 or empty. `reset` brings the whole object back to its beginning | a `reset` that leaves something as it was, unless a comment says what |
| Work over several frames | `start`, `begin`, `stop`, `end`, `cancel`, `pause`, `resume`, `poll` | `start` only starts it: it isn't done when the function returns. `poll` looks how far it is and doesn't wait | |
| Every frame | `update`, `step`, `tick`, `advance`, `vblank` | `update` is called once a frame, `step` is a part of it, `advance` only goes forward, `vblank` copies to the display hardware | something that happens once |
| A rule of the game | `apply`, `dispatch`, `handle`, `resolve`, `process`, `trigger`, `check` | it changes the game, or hands on to what does. `check` may do so too: `shipping_milestone_check` starts the scene for what you have shipped | |
| Draws | `draw`, `render`, `blit`, `show`, `hide`, `refresh` | something on a screen changes | arithmetic that only prepares it |

## 3. Names, units and what isn't known

**Where the subject goes.** A member function doesn't repeat its class: `AnimalRecord::stress_get()`,
`InhabitantManager::litter_penalty_apply()`. A function outside a class begins with its system: `save_job_update()`,
`game_clock_advance_minutes()`.

**Say the unit.** `delay` can be frames or minutes; `delay_frames` can't. Whenever a reader could wonder, the name ends with `_px`, `_fx`
(a fixed-point number), `_frames`, `_sec`, `_min`, `_hours`, `_days`, `_bytes`, `_idx`, `_slot`, `_count`, `_mask` or `_id`. `_x10` is a
number that is kept ten times as large.

**Parameters and variables** get names as good as the functions'. Don't use `arg0`, `v0`, `tmp`, `work1` or a bare `flag`: say what it is
a flag of. A parameter points the same way as its function: `visible_set(bool visible)`, never `hidden`. And a thing keeps its name
from one function to the next: what was turned from a `MapDoor` into a `MapId` is a `map` from then on.

**What isn't known stays unknown.** Don't guess. `unk_1C` tells the next person that there is something to find out, and a wrong name
tells them that there isn't. So a class without a known role is `UnkClass_` with its address, a field `unk_` with its place, until you
can show what it does.

**The game's own words win,** even where they surprise. `COOK_POT_RANDOM` is called so because the game's menu calls it random, though nothing about
it is random; one sentence beside it says so.

**English and Japanese.** What a player can see has its name from the US English game. The developers' own file names stay as
they are, and many of them are Japanese: [`src/GLOSSARY.md`](../src/GLOSSARY.md) translates them.

## 4. Comments

First make the code say it. Give the number a name, make the 0 and 1 a `bool`, take a long expression apart. Then read the function without
its comments: where you get lost, either a better name helps, or there is something the code can't say. That is what a comment is for, and
it is one of six things:

1. **What a caller has to know.** The work goes on over several frames; a failure leaves half of it done; a reset doesn't reset
   everything; the return value doesn't say what one would think.
2. **What has to happen first.** One function counts on another having run, perhaps in a script or while the screen is redrawn.
3. **A bug of the original,** marked `BUG:`, with what goes wrong and when. The bug stays, because the build has to match.
4. **What only the compiler needs:** a pragma for the optimizer (`#pragma optimization_level`, `#pragma opt_...`), or `#include` lines whose order decides the bytes.
5. **Where a name or a number comes from,** when it can be looked up: the words on the screen, a sound's label, the number of a message.
6. **What the hardware or Nintendo's library does** that the code relies on, and where that is written down, such as a section of GBATEK.

A comment that only says again what the line does is deleted.

## 5. Words for the game's things

One word for each thing, in names, comments and docs alike. "From" says whose word it is: **D** the original developers'
(a class, a file, a picture), **G** the game's own text, **O** ours, **S** the SDK's. The last column has the words that
people reach for and that mean something else here, or nothing. A reviewer looks for them. `config/words.toml` has only
the British spellings, which Kiloflop's `names` check stops. A line that has to have one (a quotation, a file of the
game's) says so with `word-ok: the reason`.

### Input and touch

| Concept | Write | From | Not |
|---|---|---|---|
| The buttons and the stylus as a whole, and whether the game reads them | **input** (`input_enabled`) | O | action window, controls, menu lock |
| The hardware buttons themselves | **key, PAD** (`g_keys_*`) | S | |
| A field menu being open, which stops animals and inhabitants | **menu lock** | O | |
| Typing a name, a birthday, a code | **entry** | O | input (InputScreen, INPUT_MODE_* are D and stay) |
| A screen's TouchManager; one touchable area | **touch; touch_row** | O | visual, rect |
| A button in its touched look | **pressed** | O | held, lit, flash, blink |
| Holding an item picked up by a tap | **held, hold** | O | drag, selected |
| Moving an item with the stylus | **drag** | O | hold |
| The mark on the chosen row, cell or slot | **cursor** | D | highlight, selection, selector, choice |
| The button that leaves a screen | **return_button** | O | back, cancel |
| The button that accepts | **ok** (InputScreenOk) | D | decision, accept |

### Screens and pictures

| Concept | Write | From | Not |
|---|---|---|---|
| The full-screen menu a request opens | **screen** | D (InputScreen, OpeningScreen) | widget |
| One page of a book or a title | **page** | O | screen, frame |
| The upper-screen object beside a page | **panel** | O (their class word: Sub*) | pane, preview, sub_screen, window |
| The lower-screen object with trunks | **console** | D (rom/console) | pane |
| The picture behind a page or a list | **background** | D (*_bg) | frame, board, backdrop, strip, layer |
| A picture border the developers call frame | **frame**, with its noun | D (inhabitant_frame, suteki_frame, ranking_frame) | |
| The disc behind a slot; the ring on a held one | **circle; hold_circle** | D (rucksack_circle) | icon, frame |
| A .bin of pictures; its table; its paths | **gfx; gfx_table; gfx_paths** | O | text, bin, archive, resource, handle |
| An archive of named files; its reader | **XbbFile; XbbTable** | D (.xbb) | object table |
| .NCBR data; .NCER data | **tiles; cells** | S | cells, chr, chars for .NCBR |
| Which animation of a cell | **sequence** | S | color, frame, status |
| Which picture set something shows | **look** | O | mode, visual state |
| Is it drawn; is it updated | **visible; active** | O | shown for either |
| The whole draw depth; an offset added to it | **depth, set_depth; z_offset** | O | z_fx, z_base |
| A sprite in the 3D world | **in_world_scene** | O | dirty |
| The FONT object; the FontManager | **font; fonts** | S | renderer, text, frame |
| The talk text box | **text_box** | D (tbox) | text |
| A person speaking in it | **message character** | D (MsgCharacter) | text row |
| Showing a message, a question, an item's details | **message_show, question_show, detail_show / detail_clear** | O | message_open, report, attach / cancel |
| Building an array of widgets | **array_create** | O | array_new, build, rows_create |
| Color | **color** | G | colour |
| The Stamina and Fullness displays | **gauge** | D (ps_gauge) | bar |
| The upper screen of the field; its map part; its class | **HUD; minimap; MiniMap** | O; O; D | |
| A building or natural feature on it | **landmark** | O | house, slot |
| The brightness of a whole screen; the colored fade | **brightness fade; ScreenFade** | O; D | fade layer, ui layer |
| Queueing something to be drawn | **submit** | O | draw |

### The assets book

| Concept | Write | From | Not |
|---|---|---|---|
| The book | **assets book** | D (Shisan) | records book |
| Its first page | **asset list** | G | front page |
| Its money page | **balance sheet** (SYUSHI) | G, D | income page |
| Its shipping page | **shipping** (SYUKKA) | G, D | shipping log |
| Saved income and expense | **ledger entry** | O | game stat record |
| Kinds of shipped item; the open tab | **category; tab** | O | kind; selector |
| One line of a list | **row** | O (their class word: Label) | label, entry, line |
| A kind of fish; its fixed data | **FishSpecies, species** | O | fish record |

### Items

| Concept | Write | From | Not |
|---|---|---|---|
| Some units of one item | **stack** (ItemStack) | O | record |
| An item's fixed data | **record** (ItemRecord) | O | |
| What holds stacks; a place in it | **container; page, slot** | O | grid, bank, mode; row, column, col |
| The four storage pieces, without the Quality Improver | **storage** | O | item bank |
| One of quality, size, freshness (0 to 200); all three | **grade; grades** | O | metrics, stats, visual byte, identity key |
| The letter S to D | **quality rank** | D (item_up_rank) | grade, tier |
| A Wonderful; the class words | **wonderful; Suteki** | G; D | |
| Putting a Wonderful on a tool | **fit, fitted** | O | feed, level |
| The tool on Charlie's bench | **tool** (weapon in BoxSutekiWeapon) | G | card |
| What is cooked, as an id; the ItemStack made | **recipe; dish** | G | dish for the id |
| The ingredients about to be cooked | **pot** | O | metrics |
| The Stamina and Fullness a dish gives | **restore** | G | effect, metrics |
| A shop's stock line; the upgrades window; the count window | **stock_entry; enlarge; quantity** | O; D; O | code, class; info, grid; spinner, info |

### People and animals

| Concept | Write | From | Not |
|---|---|---|---|
| Anyone of the 102 | **inhabitant** | D | villager, resident |
| The 30 who live here, against the others | **resident, visitor** | G | islander, extended |
| The married partner | **spouse** | O | partner, family |
| How much someone likes the player: an animal 0 to 1,000, a resident 0 to 65,535, a visitor 0 to 255 | **friendship**, counted in points ("10 friendship points") | G | points alone; affection, but for the Wi-Fi ranking "Animal Affection Rank" |
| The same in an animal's record, which counts tenths of a point: 0 to 10,000 | **friendship_x10** | O | score |
| Where a schedule sends someone | **npc_place**; its parts: **schedule, step** | O | type; entry, value |
| How someone moves; the speed; the body | **behavior; pace; pose** | O | behaviour; flag, mode; stage, mode |
| An animal's saved record | **AnimalRecord, animal** | O | map object, model |
| The dog that raids the ranch | **wild dog** | G (their file: STRAYDOG) | stray dog |
| How much more it will take | **patience** | O | countdown |

### Field and world

| Concept | Write | From | Not |
|---|---|---|---|
| The player's land | **ranch** | G (DSFarm is D: file names) | farm |
| The points behind the Rancher Title; the title | **rancher points; rancher title** | G | farm points; rank title |
| One of the ten areas; any map; a field's cells | **area; map; grid** | O | area for a map or a grid |
| The soil and what is on it; one square; what stands there | **Ground; cell; ground object** | D (ground.cpp, GROUND_OBJECT) | field item; tile, record; field item |
| The squares a tool will work on | **target_mark** | O | record |
| Ores, jewels, stones, lithographs | **mineral**; ore is one kind | D | ore, loot, class |
| Wild plants on a map; weeds and storm damage on the ranch | **forage; debris** | O | structure |
| Taking a crop; a tool hitting a cell (a rock, stump or tree) | **harvest; break_hit** | O | harvest_hit |
| What a festival puts on a map | **festival decoration** | O | record variant |
| A drawn effect; one that never ends; one whose animation repeats | **effect; endless; loop** | D; O; O | billboard, mode, flag |
| A script's call into the game | **command** | O | opcode (only the VM's own) |
| The feeds stored | **pet food, fodder, bird feed** | G | stable / barn / coop feed |

### Minigames, title, saves, Wi-Fi

| Concept | Write | From | Not |
|---|---|---|---|
| One of the three games; a row of its pool table; its progress | **minigame; step; stage** | D; O; O | scene, scene2; stage; submode |
| The petting minigame; what the ranking counts | **nadenade; petting** | D; G | |
| The line of words that crosses the screen | **words** (WORDS_*) | D | banner, text row |
| The point by an animal's body; what the milk goes into | **hotspot; bottle** | O | target; can |
| The islanders on the title picture | **inhabitants_01, inhabitants_02** | D (zyunin) | logo |
| The language page's part behind the choices | **LanguageBack** | D | LanguagePanel |
| The Wi-Fi half of a save | **Wi-Fi page** | D (DSFARM2_WI-FIDATA) | world page |
| The GameState object | **game_state** | O | gs, game, world |
| The players' list of friends | **friend roster** | G | |
| Opening a room; entering a friend's | **host; join** | G; S | call, match anybody |
| The position in a ranking | **place** | G | order, type |
| Usual rankings; last week's; this week's | **regular; last week; this week** | D (itumono, zensyuu, konsyuu) | grid A, grid B, base |

### Small words

| Concept | Write | From | Not |
|---|---|---|---|
| Whether a door is open; the same for the animals' doors | **is_door_open; is_animal_door_open** | O | |
| The square an inhabitant or animal wanders in | **wander range** | O | wander area |
| Agreeing in a function | **confirm** | O | accept |
| Yes and No as a pair of buttons | **yes_no** | O | |

### Words with more than one meaning

These stay, each with the noun that says which one it is.

| Word | Meanings | How to tell them apart |
|---|---|---|
| cell | a square of the ground; .NCER data and the class Cell | names for a square always say `ground` or `Ground`, or are in the ground's own files |
| frame | a tick of time; a step of an animation; a drawn border | alone it is time; the other two carry a noun |
| page | book, title, container, save, Wi-Fi mode | noun in front, except inside the class that owns the pages |
| slot | container, toolbar, save, text, recipe | noun in front |
| record | item table; animal, fish and inhabitant saves; ranking | class name says which; never an ItemStack or a ground cell |
| row | list line; touch row; minigame bottles | `touch_row` for the second |
| state, step, stage | a machine's state; one part of a sequence; how far something has grown or got | always with its noun; a screen's machine has `state` |
| kind, type, class | an enum's value | the name of the enum's concept instead, where there is one (`container`, `category`) |
| bank | NNS and sound banks; message banks; the rice field's strips | not for storage, saved fields or files |
| target | where a camera looks; what a throw, a fish or the wild dog aims at; ground marks | noun in front |
| scene | a world scene; an event's scene in comments; SCENE_* of the scripts | never a minigame or a map's models |
| roster | the friend roster; who has come to the island | `friend_roster` |
| release | free; the stylus lifted | `release` frees; the stylus's is `released`, a state |
| message, text, label | a Msg; a string; the developers' row classes and the title's choices | never a table of pictures |
