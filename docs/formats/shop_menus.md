# shop_menus: what the shops sell

Two files hold the text and the prices of the shop screens. `ShopMain` (`src/game/shops/ShopMain.cpp`) loads both.
Which shop lists which line, and the item a line gives, is in the code: the entry tables in `ShopMain.cpp`
([shops](../systems/shops.md)).

## Stock lines (ShopMainMenuU.bin)

`rom/shop/ShopMainMenuU.bin` is one line for each thing a shop sells or buys (`ShopStockEntry`). The code and the
script name a line by its place in the file; `ShopStockIndex` has the names (`SHOP_STOCK_REFRIGERATOR`).

```
u32 count
ShopStockEntry lines[count]    0x30 bytes each
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | char[0x20] | `name` | the line's text, at most 31 letters and a 0 |
| 0x20 | u8[3] | `unk_20` | read by no code |
| 0x23 | u8 | `category` | what kind of line it is, below |
| 0x24 | s32 | `price` | the price in G; -1 for an accessory, for a line that opens upgrades and for one that sells something of yours. A tool's is multiplied by its Wonderful slots |
| 0x28 | s32 | `material_count` | the materials it takes: Lumber for buildings and bridges, Adamantite for the makers, Orichalc for an accessory |
| 0x2C | s32 | `materials_price` | the price when Gannon brings the materials; 0: he doesn't |

| `category` | What | On the screen |
|---|---|---|
| 0 | seeds, tools, animals, medicine, rucksacks, the Teleport Stone, and the lines for selling | the price |
| 1, 2 | food; feed, lumber and stone, tickets, the four Suns, the Blue Feather, Wonderfuls | the price; quality, size and freshness change with the day and the weather, except for lumber and stone |
| 3 | accessories | the Orichalc in place of the price |
| 4 | buildings | no price, blue text |
| 5 | roads and bridges | no price, green text |
| 6 | furniture | the price, green text |

```yaml
format: ShopMainMenu
records:
  - {name: Example, unk_20: [0, 0, 0], category: 0, price: 100, material_count: 0, materials_price: 0}  # 0
```

## Upgrades (ShopEnlargeMenuU.bin)

The labels of the last 16 records (Tool Box, Refrigerator, Cabinet and Beauty Box) decode as `{hex: ...}`, because their last
byte is 1. The text ends before that byte, so you can also write the label as plain text.

`rom/shop/ShopEnlargeMenuU.bin` is one record for each upgrade Gannon sells (`ShopEnlargeRecord`), in the order of
`ShopEnlargeEntry` (`SHOP_ENLARGE_HOUSE_1`).

```
u32 count
ShopEnlargeRecord records[count]   0x3C bytes each
```

| Offset | Type | Field | Meaning |
|---|---|---|---|
| 0x00 | char[0x24] | `label` | the row's text, at most 35 letters and a 0 |
| 0x24 | s32 | `material_count` | the materials it takes |
| 0x28 | s32[5] | `prices` | the price with Gannon's Lumber, Material Stone, Gold Lumber or Mythic Stone, then with your own materials (`ShopEnlargeColumn`) |

```yaml
format: ShopEnlargeMenu
records:
  - {label: Example, material_count: 100, prices: [1000, 0, 0, 0, 0]}  # 0 SHOP_ENLARGE_HOUSE_1
```
