# shisan_list: the lists of the assets book

What the pages of the [assets book](../systems/assets-book.md) list, in the order they show it. The files are in
`rom/shisan/`, one for each list, and the page loads its own.

```
s16 count
s16 ids[count]
```

| File | Lists | Read by |
|---|---|---|
| `syukkacrop.bin`, `syukkacook.bin`, `syukkaore.bin`, `syukkafish.bin`, `syukkaanimal.bin`, `syukkaother.bin` | the items of the shipping page, a file for each category | `shisan_syukka_list.cpp` |
| `cooksalad.bin`, `cooksoup.bin`, `cookhorsdoeuvre.bin`, `cookmain.bin`, `cookdessert.bin`, `cookother.bin` | the dishes of the recipe page, a file for each course | `ShisanCookMenu.cpp` |
| `mineral.bin` | the minerals | `shisan_mineral_list.cpp` |
| `inhabitant.bin` | the inhabitants | `ShisanInhabitantList.cpp` |

`inhabitant.bin` holds npc ids and is decoded as `npcs:`; the others hold item ids.

```yaml
format: shisan_list
items: [ITEM_TURNIP, ITEM_POTATO, ITEM_CUCUMBER]
```
