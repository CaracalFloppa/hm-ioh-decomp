# ItemDataBase: the items

Every item of the game, with its price, its shipping value and what eating it does. The file is
`rom/item/ItemDataBaseU.bin`; `ItemDataBase` (`src/game/items/ItemDataBase.cpp`) loads all of it, one `ItemRecord` an
item. A record's place in the file is the item's id, and `common/include/common/item_ids.hpp` names the ids
`ITEM_<name>`.

```
u32 count
ItemRecord records[count]      0x34 bytes each
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | char[0x1F] | `name` | the item's name in this file; the game shows the one in the messages |
| 0x1F | u8 | `decay_class` | how fast it loses freshness in storage, 0: never (`freshness_daily_loss`) |
| 0x20 | s32 | `sell_price` | what Chen pays for one from your toolbar |
| 0x24 | s32 | `ship_value` | what the shipping bin pays when quality, size and freshness add up to 100; -1: can't be shipped |
| 0x28 | s32 | `stamina` | the Stamina one restores (a cooked dish takes its [cooking](cooking.md) sums instead) |
| 0x2C | s32 | `fullness` | the Fullness one restores (the same for a dish) |
| 0x30 | u8 | `discardable` | 1: may be thrown away |
| 0x31 | u8 | `eat_kind` | 0 not eaten, 1 eaten, 2 drunk |
| 0x32 | u8 | `dish` | 1: a cooked dish |
| 0x33 | u8 | `unk_33` | read by no code |

```yaml
format: ItemDataBase
records:
  - {name: Example, decay_class: 0, sell_price: 10, ship_value: -1, stamina: 0, fullness: 0, discardable: 1, eat_kind: 0, dish: 0, unk_33: 0}  # 0 ITEM_SICKLE
```

What is not here: the name and the description on the screen are in the [messages](MessageData.md) (the names in
subfile 91, by item id), and the price a shop asks is in the shop's [stock line](shop_menus.md).
