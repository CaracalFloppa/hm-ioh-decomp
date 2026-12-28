# Untested: Tutorials

What the tests of [Tutorials](../systems/tutorials.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/field/SubTutorial.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubTutorial::SubTutorial` | a number one higher (7 places); a number one lower (2 places); a number that becomes 0; the call to `File::close` left out |

No session enters the destructor of `SubTutorial`.
