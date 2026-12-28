# cooking: the recipes

Two files say what goes into a dish and what the dish restores; `src/game/cooking/CookUtil.cpp` reads both. A recipe
is numbered the same way in both (`GameState::recipe_index`): the item id less 99 for the dishes 99 to 290, then 192
Mayonnaise, 193 Yogurt and 194 Butter. [cooking](../systems/cooking.md) tells how a dish is made.

## Base ingredients (cookstuff.bin)

`rom/cooking/cookstuff.bin` is 14 bytes a recipe, with no count (`cook_recipe_slots_read`):

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | u16 | `item` | the dish's item id; the code skips it |
| 0x02 | s16[6] | `slots` | the ingredients the dish must have, as item ids; -1 after the last |

```yaml
format: cookstuff
records:
  - {item: ITEM_SALAD, slots: [ITEM_CUCUMBER, -1, -1, -1, -1, -1]}  # 0
```

## Values and toppings (cooktopping.bin)

`rom/cooking/cooktopping.bin` holds a list for each recipe (`CookTopping`, `cook_toppings_load`):

```
u16 count
u16 offsets[count + 1]     dish i's records run from offsets[i] to offsets[i + 1], counted from the file's start
CookTopping records[]      6 bytes each
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | s16 | `item` | in a dish's first record the dish; in the others a topping it takes |
| 0x02 | s16 | `stamina` | the Stamina of the dish, or what the topping adds |
| 0x04 | s16 | `fullness` | the same for Fullness |

```yaml
format: cooktopping
dishes:
  # 0 ITEM_SALAD
  - records:
      - {item: ITEM_SALAD, stamina: 10, fullness: 1}
      - {item: ITEM_TOMATO, stamina: 2, fullness: 0}
```

The game reads the offsets as signed numbers, so the file can hold 32 KiB at most.
