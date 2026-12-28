# action_pattern: the inhabitants' walks

A pattern is a little routine for an inhabitant who doesn't stand still: walk there, wait, walk on. The file is
`rom/schedule/action_pattern.xbb`, an [XBB file](xbb.md) with one pattern per entry, loaded by `ActionPattern::load`
(`src/game/npcs/ActionPattern.cpp`) and walked by `NpcActionPatternWalker`. A [schedule](schedule.md) step with
`behavior` -2 walks entry 0, -3 entry 1, and so on. The file names go by the behavior: `ap0002.dat`, `ap0003.dat`.

```
s8 count
step[count], 14 bytes each:
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | s32 | `x` | where to walk, in tenths of a unit of the map (kind 0) |
| 0x04 | s32 | `z` | the same for z |
| 0x08 | s8 | `facing` | the way to face; in kind 0 also the direction of the step |
| 0x09 | s8 | `kind` | 0 walk to (x, z), 1 wait `param` frames, 2 set the pace to `param` |
| 0x0A | s32 | `param` | |

```yaml
format: action_pattern
archive: {type: 0, hash_seed: 0, align: 128, tail: 0}
entries:
  - name: ap0002.dat
    steps:
      - {x: 100, z: 40, facing: 1, kind: 0, param: 0}
      - {x: 0, z: 0, facing: 1, kind: 1, param: 60}
```
