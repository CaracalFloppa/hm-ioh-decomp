# Data files

What is in the game's data files, one page for each format: the items and their prices, the crops, the shops, the text,
the pictures, the sounds, the maps. [data-files.md](../data-files.md) lists every file of the ROM with its format and
the code that loads it.

`tools/rom_data.py` turns the files of your own ROM into files you can edit (YAML, PNG pictures, WAV sounds, text) and
builds them back. [Changing data](#changing-data) below tells how.

## The game's tables

| Page | What | File |
|---|---|---|
| [ItemDataBase](ItemDataBase.md) | the items: prices, what eating them does | `rom/item/ItemDataBaseU.bin` |
| [FishDataBase](FishDataBase.md) | the fish: waters, seasons, sizes, rarity | `rom/fish/FishDataBaseU.bin` |
| [shop_menus](shop_menus.md) | what the shops sell, and Gannon's upgrades | `rom/shop/ShopMainMenuU.bin`, `ShopEnlargeMenuU.bin` |
| [cooking](cooking.md) | the recipes: ingredients, toppings, values | `rom/cooking/cookstuff.bin`, `cooktopping.bin` |
| [cropData](cropData.md) | the crops: days, sun and water of each stage | `rom/crop/cropData.bin` |
| [dropData](dropData.md) | what grows wild | `rom/drop/dropData.bin` |
| [mine](mine.md) | rocks and minerals on each mine floor | `rom/mine/mine_rock.bin`, `mine_break.bin`, `mine_bury.bin` |
| [schedule](schedule.md) | where the inhabitants are | `rom/schedule/schedule.xbb` |
| [action_pattern](action_pattern.md) | how they walk about there | `rom/schedule/action_pattern.xbb` |
| [appear](appear.md) | who comes to the island, and when | `rom/schedule/appear/appear.xbb` |
| [build](build.md) | when the town's buildings go up | `rom/schedule/build/build.xbb` |
| [shisan_list](shisan_list.md) | the lists of the assets book | `rom/shisan/*.bin` |
| [MessageData](MessageData.md) | the game's text | `rom/mes/MessageDataUS.bin`, `ItemMessage.bin` |

Some of the loaders have a path for each language, but this ROM has only the English files.

## Maps, pictures and sound

| Page | What | Files |
|---|---|---|
| [atr](atr.md) | where you can walk, and the named points of a map | `rom/maps/*.atr`, `*.lot` |
| [map_bank](map_bank.md) | the objects and doors of a map | `rom/maps/*.idx`, `.bin`, `.ltr`, `.dr`, `.dra`, `.wna`, `.cha`, `.txa`, `.mta` |
| [nitro_2d](nitro_2d.md) | pictures, palettes, sprites | NCBR, NCLR, NCER, NANR, `.kncg`, `.knsc`, `.kncl`, `.knce` |
| [nitro_3d](nitro_3d.md) | models, textures, their animations | NSBMD, NSBCA, NSBTA, NSBTP, NSBMA |
| [font](font.md) | the letters | `rom/font/*` |
| [sound_files](sound_files.md) | waves, music, instruments | in the sound archive |
| [utility](utility.md) | text and fonts of the Wi-Fi settings | in `dwc/utility.bin` |

## Containers

Files with other files inside.

| Page | What | Files |
|---|---|---|
| [xbb](xbb.md) | the game's archives | every `.xbb`, many `.bin` |
| [bank](bank.md) | numbered segments | the text, the scripts, the item pictures, the map objects |
| [nitro](nitro.md) | the DS's own picture and model files | NCLR, NCBR, NCER, NANR, NSBMD and so on |
| [sdat](sdat.md) | the sound archive | `rom/sound/sound_data.sdat` |
| [fs_archive](fs_archive.md) | the files of the Wi-Fi settings | `dwc/utility.bin` |
| [lz](lz.md) | compressed files | `*.l`, some pictures |

A few C headers were left in `rom/pics/console/bin` by a drawing tool; no code reads them, and they are kept as text
(`format: text`).

## Changing data

First build the game once, as the [README](../../README.md#building-it) says, and stay in its `.venv`. The commands need the unpacked
ROM and Kiloflop from there.

```
python tools/rom_data.py decode                 # every data file -> decoded/, about 210 MB
python tools/rom_data.py rom                    # the game with your edited files -> build/ioh-data.nds
python tools/rom_data.py rom --built-code       # the same, with the code that `ninja rom` last built
python tools/rom_data.py list                   # every data file, and what kind of file it is
```

Edit a decoded file and build the ROM. Only the files you edited are built again and the rest go in as they were, so
with nothing edited the ROM is the original, byte for byte. The first two lines of a decoded file name its page here.

To undo your changes to a file, decode it again: `python tools/rom_data.py decode rom/item/ItemDataBaseU.bin --force`.
Without a path that undoes all of them.

`ninja check` proves that every file decodes and builds back to the same bytes. Everything can be edited but one file,
`move/child.srl` in the Wi-Fi settings, which is a program.

The decoded files hold the game's data and text. They stay in `decoded/` and `build/`, which git ignores; never add them
to the repository.

## How a decoded file looks

- A field has the name of the struct's member in the source, and each page names the struct. `unk_` marks one whose
  meaning isn't known.
- An id is a name (`ITEM_TURNIP`, `NPC_VAUGHN`, `CROP_WHEAT`), a set of bits a list of names. The build takes the name
  or the number.
- A row of a table is one line, with its place and the id it stands for as a comment. The build ignores the comments,
  and the order of the rows is the order in the file.
- Text has one character a byte. Where that would not come back the same, it is `{hex: ...}`.
- Raw bytes are hex up to the last one that isn't zero. `trailing:` holds bytes after the last record.
- Pictures are indexed PNG files: a pixel is a place in the palette, so edit them in indexed mode. Sounds are mono WAV
  files.
- A container is a YAML file that lists its parts and a folder `<file>.files/` with the parts. A part is decoded in its
  turn (`<part>.yaml`); when the plain part is there too, the build takes that one.
