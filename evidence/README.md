# Evidence

That the game matches is checked by the build. This folder is mostly about something else: does the project *understand* a file?
Its answer is a test. Change the code a little, play the game, and see whether anyone notices. If a check notices most of
the changes, the page about that system, the comments and the names rest on something.

| File | What it holds |
| --- | --- |
| `tiers.toml` | Which files are understood (tier 4 of [five](../docs/NAMING_VOCABULARY.md)), who reviewed each one, against which page and tests, and a hash of the code at that time. When the code changes, the hash doesn't fit any more and the file counts as not reviewed |
| [`sessions/`](sessions/README.md) | The sessions that play the game in an emulator: buttons and touches, and what has to be in memory afterwards. A file for each, in the folders of `src/` |
| `fingerprints.toml` | What the game had given to the display hardware at chosen moments of those sessions, as hashes |
| `mutant_marks.toml` | Changes to the code that no test could ever notice, each with the reason |
| `library_bugs.toml` | Bugs of the libraries, whose files take no comments of ours |
| `script_bugs.toml` | Bugs of the game's event scripts, which are data and have no source for a comment |
| [`edges.tsv`](edges.tsv) | Where one of our source files ends and the next begins, and how sure it is that the original's files were divided there: 177 of the 362 places are proven, 92 likely and 93 open. [docs/mwcc.md](../docs/mwcc.md#where-a-file-ended) explains the evidence |
| `host_tests/` | Tests that run the game's sources on a PC. The program that builds and runs them isn't in this repository ([below](#the-programs)) |

## What "understood" takes

A program makes small changes in the compiled code of a file: a condition turned around, a number one higher, a store or
a call left out. Each such change is a *mutant*. For each file a sample is drawn, out of those that the
sessions reach, and [docs/untested/](../docs/untested/README.md) says how. Each mutant of the sample is played. A file is understood when

- the sessions notice at least 80% of its sample, counting one that is marked as changing nothing;
- the page of its system in docs/untested/ lists the rest;
- its page in `docs/systems/` and its list in `docs/audits/` were checked against the code by a different AI session than
  the one that last changed it.

The reviewers and editors in these files are sessions of an AI model, not people: `agent-review-13`, or "review 13" in a
comment, is one that checked files it had not changed, and `agent-edit-6` or `release` one that changed them. The programs
check their results: the hash, the number of mutants noticed, the sessions that pass. A person's review is tier 5,
"polished", and no file has it yet.

Of the game's 369 source files, 352 are tested this way: 349 by mutants, and three that have none to try, but whose tables or variables
a session checks. Of the other 17, twelve belong to the Wi-Fi mode, which needs a service that has closed or a second DS, and
five never run in the game or have nothing in them that could change.

At most 60 mutants are drawn for a file. The sessions reach 127,573 mutants, in 349 files, and 18,754 of those
were drawn. A few files were tried with more, so 21,118 were played. 268 of the files have more than 60 that a
session reaches: for those the 80% is an estimate for the whole file. Mutants that no session reaches don't count against
a file. `mutants` in a file's entry in `tiers.toml` has its own figures, and `no_mutants` says why a file has none.

[docs/NAMING_VOCABULARY.md](../docs/NAMING_VOCABULARY.md) has all five tiers, from "matched" to "polished".

## The programs

The programs that play the sessions, make the mutants and write these files are the project's own analysis tools and not
in this repository. The files name some of them (`tools/mutants.py`, `tools/emu_tests.py`,
`tools/maturation_report.py` and others). They are not needed to build the game, to change it or to run `ninja check`.
The same goes for `tools/test_host_systems.py` and `tools/kit/test_host_semantics.py`, which build and run
`host_tests/`: Kiloflop doesn't have them either, so here those tests can only be read. The first line of each names the
sources that it runs. Some of those are library files, which are here only after `kiloflop setup`.

The sessions can't be repeated from here either. Two of them, `title-opening` and `seed-zero-week`, begin with an empty
cartridge memory. The others start a new game or continue one of two farms made up for these tests. Those saved games
hold the game's own data, so they aren't in this repository.
