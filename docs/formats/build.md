# build: how the town grows

The conditions for the town's buildings to go up and be remodeled. The file is `rom/schedule/build/build.xbb`, an
[XBB file](xbb.md) of one entry (`BuildSchedule.bin`), read by `BuildSchedule::load`
(`src/game/development/BuildSchedule.cpp`). It has 15 schedules, a building each in the order of `BuildScheduleSlot`
(two are unused); [island development](../systems/development.md) tells when they are asked.

A schedule is three lists, each a count byte (s8) and that many conditions of 9 bytes. The first list is for building,
the other two for remodeling: the third for the Inn, the Hotel and the mansion, the second for the rest. A list holds
when all its conditions do. An empty list always holds, so a list that must never pass has one condition of a type that
doesn't exist (17).

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | s32 | `type` | what is looked at (`BuildConditionType`) |
| 0x04 | s8 | `op` | how it is compared (`ConditionOp`) |
| 0x05 | s32 | `compare_value` | what it is compared with |

```yaml
format: build
archive: {type: 0, hash_seed: 0, align: 128, tail: 0}
entries:
  - name: BuildSchedule.bin
    schedules:
      - lists: [[{type: 3, op: 1, compare_value: 10}], [], []]  # 0
```
