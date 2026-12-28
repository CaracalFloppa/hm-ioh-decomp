# Shops, shipping and money

You earn money with the shipping bin, which is paid at 17:00, and spend it in the shops. In the shops you talk to the
owner, and a list opens: goods at Chen's, animals and feed at Mirabelle's, tools, materials and buildings at Gannon's,
meals in the Diner and the Café. `ShopMain` shows every one of these lists; who sells when, and what happens when you
say yes, is in [scripts](script-vm.md).

## Shipping

The bin takes everything that has a shipping value. The price is on the page about
[items](items-and-rucksack.md#what-a-stack-is-worth). Each item also gives one [rancher
point](game-state-and-saves.md#rancher-points-and-your-title).

The money waits in `GameState::pending_income`:

| You ship | You are paid (`Player::shipping_income_payout`) |
|---|---|
| before 17:00 | at 17:00, or when you go to bed before that |
| after 17:00 | at 17:00 on the next day |

The clock stands still indoors, so 17:00 may take a while to come. You can own 1,000,000,000 G; what is above it is
lost.

For each item the game remembers how many you shipped, the best stack, and a rank ([milestones](milestones.md)). It also
counts each season's crops, fruit, fish, ore and products, because [visitors](npcs.md) come for them.

## Money

Everything you earn and spend goes into the ledger (`GameState::ledger_day_add`), 30 days and four seasons, which the
[assets book](assets-book.md) shows as the balance sheet. Only Chen's tickets for 10,000 G and 1,000,000 G are left out,
both when you buy and when you sell one.

## The lists

| `SceneId` | List | Sells |
|---|---|---|
| `SCENE_SHOP_GENERAL_STORE` | `stock_general_store_build` | seeds, ingredients, rucksacks, furniture |
| `SCENE_SHOP_ACCESSORIES` | `stock_accessories_build` | Charlie's accessories, for Orichalc |
| `SCENE_SHOP_ANIMAL_GOODS` | `stock_animal_goods_build` | animals, feed, animal tools |
| `SCENE_SHOP_LUMBER_TOOLS` | `stock_lumber_build` | materials, field tools |
| `SCENE_SHOP_BUILD_LIST` | `stock_buildings_build` | buildings, boxes, makers |
| `SCENE_SHOP_NOODLE_RICE_MENU` | `stock_diner_build` | the Diner's meals |
| `SCENE_SHOP_BREAD_MENU` | `stock_cafe_build` | the Café's meals |

Each function goes through its goods and adds a row when its condition holds: a season, a building, somebody on the
island, a recipe you know (`row_append`). Chen has the seeds of a season from the last day of the season before. Names
and prices are in `rom/shop/ShopMainMenuU.bin`, the enlargements of buildings and boxes in `ShopEnlargeMenuU.bin` ([shop
menus](../formats/shop_menus.md)).

Prices never change, except for the eight tools: 1,000 G for each slot for Wonderfuls. The slots are rolled every night,
from 1 to 3 in the first year, and to one more each year, at most 10.

Ingredients, feed, tickets and Wonderfuls have a quality, size and freshness from 150 to 180. They follow from the item,
the day and the weather, so they are the same all day. Every 31st day all are 150 ([bug](../bugs.md#shops)).

## Buying

The list only shows and lets you choose: goods, how many (up to 99, or what you can pay), or an enlargement. The script
that opened it asks what you chose, takes the money and hands over the goods.

## The records for the Wi-Fi rankings

`RecordsObject` counts 55 things for the [rankings](wifi.md): income, steps, dishes, the longest day of fishing. It is
scrambled with a key that changes at each write, and each new key takes one of the game's random numbers.

## Edges

- What you throw into the bin is taken even without a shipping value, and then counts -1 G. If you own less than you owe
  when the bin is paid, you get 1,000,000,000 G ([bug](../bugs.md#player)). Seeds shipped twice can teach you a recipe
  ([bug](../bugs.md#game-state)).
- In the restaurants you pay and are served even when you are full, and a meal gives the same whatever its quality. What
  it gives is a table in the restaurant's script, not the dish's own values.
- When a ranking is closed, and when you can send again, is on the page about [Wi-Fi](wifi.md).
- `ShopMainMenuU.bin` has a Cheese Steamed Bread that no list sells.

## For modders

The [boundary audit](../audits/shops.md) lists each unchecked access.

**Goods**

- A row names a line that `ShopMainMenuU.bin` has (191), and so does a line that a script gives to a `SHOP_` command. A
  list has at most 64; the general store's has 57.
- `SCRIPT_CMD_SHOP_QUANTITY_DIALOG` needs a price above 0, because it divides by it.
- `ShopEnlargeMenuU.bin` has 45 lines. A page shows five of them, and the pages of the coop and the barn have no line
  left.
- `SCRIPT_CMD_SHOP_SHOW_MATERIAL_ORDER` takes a material and a level, each 0 to 3.
- A shop's script ends with a word about its owner (`SCRIPT_CMD_NPC_RECORD_TALK`) and stops the game when nobody is
  there.

**Records**

- A stat is below 55, a ranking 0 to 4, a place 0 to 9.
- In `records_rank_stat_id_table`, a shipping or quality stat is one of the first five of its ten: every other block of
  ten weeks moves them by five.
- The totals of a day don't fall below 0. Food with a fullness below 0 could do that; the game has none.
- Call `RecordsObject::rank_week_reset` only when `is_ranking_open` and `week_index` allow it.

## The code

Start with `ShopMain::stock_general_store_build`.

| File | What |
|---|---|
| `src/game/shops/ShopMain.cpp` | the screen and all lists |
| `src/game/shops/ShopMainMenu.cpp` | one row, tool prices |
| `src/game/shops/shop_enlarge_row.cpp`, `shop_panel.cpp` | enlargements, the upper screen |
| `src/game/player/player_base.cpp` | the payment at 17:00 |
| `src/game/game_state/game_state.cpp` | what was shipped, the ledger |
| `src/game/game_state/records_object.cpp` | the records for the rankings |
