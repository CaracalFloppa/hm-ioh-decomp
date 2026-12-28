# schedule: where the inhabitants are

Where each inhabitant is at each hour, by weekday, weather and story. The file is `rom/schedule/schedule.xbb`, an [XBB
file](xbb.md) read by `ScheduleLoader` (`src/game/npcs/schedule.cpp`). Entry i belongs to the inhabitant with npc id i
(`NPC_<name>`); your child has three entries, for lying in bed, crawling and walking (103 to 105, or 106 to 108 for
`NPC_CHILD_B`). An empty entry is an inhabitant without a schedule.

In the morning the game takes the first schedule of the list whose day, weather, marriage and conditions all hold. Each
list ends with one that always holds, or with two of which one does. When none does, the game installs whatever lies in
memory ([bugs](../bugs.md)).

```
s8 count
per schedule:
  s8 day_type               0 to 6 that weekday, 7 a day of a festival gathering, 8 not come to the island yet, 9 away,
                            10 any day
  s8 weather                0 fair, 1 rain or snow, 2 storm, 3 any
  s8 marriage               0 single, 1 married to you, 2 married to the rival, 3 any
  s8 condition_count
  s32 conditions[condition_count]   all must hold (ScheduleLoader::conditions_ok has the list)
  s8 step_count
  step[step_count], 16 bytes each:
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | s8 | `hour` | when the step starts |
| 0x01 | s8 | `minute` | |
| 0x02 | s32 | `place` | the map or room (`NpcPlace`); 0x25: your house, where your spouse or child lies in bed |
| 0x06 | s32 | `x` | where, in tenths of a unit of the map (a cell of the ranch is 4.5 by 6.4 units); the game drops the last digit |
| 0x0A | s32 | `z` | |
| 0x0E | s8 | `facing` | 0 down, 2 right, 4 up, 6 left; the odd numbers are the diagonals between (`Facing`) |
| 0x0F | s8 | `behavior` | 0 or more: stand for that many times 60 frames, then wander nearby; -1 or -100: stand still; -2: walk [action pattern](action_pattern.md) 0; -3: pattern 1, and so on |

```yaml
format: schedule
archive: {type: 0, hash_seed: 0, align: 128, tail: 0}
entries:
  # 3 NPC_VAUGHN
  - name: "0003.dat"
    schedules:
      - day_type: 0
        weather: 3
        marriage: 3
        conditions: []
        steps:
          - {hour: 6, minute: 0, place: 1, x: 100, z: -20, facing: 2, behavior: -1}
```
