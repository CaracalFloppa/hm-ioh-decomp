# appear: who comes to the island, and when

The conditions under which each inhabitant comes to the island, leaves and comes back. The file is
`rom/schedule/appear/appear.xbb`, an [XBB file](xbb.md) of two entries read by `AppearData::table_load`
(`src/game/npcs/AppearData.cpp`): `AppearMain.bin` holds inhabitants 1 to 30, the residents, and `AppearCategory.bin`
31 to 100, in order of npc id. [inhabitants](../systems/npcs.md) tells what the morning does with it.

| List | Asked while the inhabitant | When all its conditions hold |
|---|---|---|
| `arrive_conds` | has never come | comes, or the arrival event is queued |
| `leave_conds` | is on the island, neither engaged nor married | leaves, or the departure event is queued |
| `return_conds` | is away | comes back |

An empty list always holds. An inhabitant is three lists, one after the other, each a count byte (s8) and that many
conditions of 6 bytes:

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | s8 | `kind` | what is looked at: a date, a building, somebody's friendship, a shipping total and so on (`AppearCondKind`) |
| 0x01 | s8 | `op` | how it is compared (`ConditionOp`) |
| 0x02 | s32 | `operand` | what it is compared with |

A few kinds are fixed tests and use neither `op` nor `operand`.

```yaml
format: appear
archive: {type: 0, hash_seed: 0, align: 128, tail: 0}
entries:
  - name: AppearCategory.bin
    inhabitants:
      - {arrive_conds: [{kind: 1, op: 2, operand: 5}], leave_conds: [], return_conds: []}  # 31
```
