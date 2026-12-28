# mine: what is on a mine floor

How many rocks a floor of the mine gets, what they hide and what is buried in the ground. Three files, read by
`src/game/mines/mine_tables.cpp`; [mines](../systems/mines.md) tells how a floor is made from them.

| File | A row for each | The number |
|---|---|---|
| `rom/mine/mine_rock.bin` | (one row) | the rocks on the floor |
| `rom/mine/mine_break.bin` | mineral that rocks hide | the rocks that hide it |
| `rom/mine/mine_bury.bin` | find | the pieces buried in the ground |

A row is a pair of bytes {base, spread} for each group of floors. The number drawn is base plus a random 0 to spread, both
ends included: {base: 5, spread: 2} gives 5, 6 or 7. The groups are in the code, not in the files: 28 for rocks (`mine_break_range_table`: floor 0, 1-3, 4-7, 8-11,
12-15, 16-20, 21-24, 25, 26-49 and so on) and 23 for what is buried (`mine_bury_range_table`: floor 0, 1-24, 25, 26-49
and so on). Both end with 250, 251-254 and 255.

```yaml
format: mine_rock
rows:
  # rocks 0
  - floor 0: {base: 0, spread: 0}
    floors 1-3: {base: 5, spread: 2}
    ...
    floor 255: {base: 0, spread: 0}
```
