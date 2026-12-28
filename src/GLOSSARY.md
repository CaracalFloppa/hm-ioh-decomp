# Glossary

The original source files keep the names the developers gave them (recovered from the game's heap tags). Many are
romanized Japanese, or use the developers' own words for parts of the UI.
This page explains those words. Each folder's `README.md` describes every original file in one line.

## Japanese words

| Word | Japanese | Meaning | In the source |
|---|---|---|---|
| Shisan | 資産 | assets, property | the assets book: the menu that lists what the player has (animals, fish, cooking, shipments, income, buildings, minerals, residents). `ShisanMain.cpp` holds it; each page is a `Shisan*.cpp`. `ShisanShisan.cpp` is the assets page itself. |
| Syukka | 出荷 | shipping | the shipping page of the assets book (`ShisanSyukka*.cpp`) |
| Syushi | 収支 | income and expenses | the income and expenses page of the assets book (`ShisanSyushi*.cpp`) |
| Suteki | 素敵 | lovely, wonderful | the Wonderfuls (below): the screen where Charlie fits them to a tool, with the rucksack and the tool slots beside it (`BoxSuteki*.cpp`, `BoxItemSuteki*.cpp`; assets `SubSuteki_*.bin`, effects `GLITTER_SUTEKI_*`) |
| Zouchiku | 増築 | building extension | the house and building upgrades: the assets book's building page (`ShisanBuild.cpp`) and its upper screen (`SubExtension.cpp`); the assets are `ShisanZouchiku_*.bin` and `menu_i_zouchiku.*` |
| Nadenade, nade | 撫で撫で | petting, stroking | the petting minigame (`nadenade_*.cpp`, `MiniLowerNadenade_*.bin`) |
| Kanjyo | 感情 | emotion | an animal's animation in the milking and petting minigames (`COW_music_kanjyo.nsbca`) |

The romanization is the developers' own and not consistent: `syu` (Kunrei style, Hepburn would write `shu`) next to `chi` (Hepburn, Kunrei would write `ti`).

## The developers' words

| Word | Meaning |
|---|---|
| Sub | an upper-screen panel: `Sub*.cpp` draw the DS's upper screen beside the touch screen they belong to |
| Console | an item menu screen: a frame with a return button and one or more trunks (`Console*.cpp`) |
| Trunk | a console's set of item pages, with arrows to page through them (`BoxTrunk*.cpp`, `ConsoleTrunk.cpp`) |
| Box | an item storage or selection screen built on a console (`Box*.cpp`) |
| Ruck | the rucksack (`ruck.cpp`, `Ruck*.cpp`) |
| Page | one page of item cells in a trunk |
| Label | a row of a list, or a text widget |
| Tab, Icon, Arrow, Button | touch-screen widgets of those kinds |
| Disp | display (`InputScreenDisp.cpp`, `RankingDisp.cpp`) |
| Inhabitant | a person of the game: one of the 30 residents (`is_resident`) or a visitor |
| Structure | a piece of forage on the field map (the developers' file name), never a building |
| Staffroll | the credits |
| Xbb | the game's resource archive format (`XbbArcManager.cpp`) |
| VChat | voice chat (Wi-Fi) |
| NAT, MMV | Natsume and Marvelous, the companies whose logos the title shows (`NATLogo.cpp`, `MMVLogo.cpp`) |

## Words of the game and of this project

| Word | Meaning |
|---|---|
| Wonderful | a colored stone (red, blue, yellow, orange, green, purple, indigo) that Charlie fits to a tool to make it better. What each color does is on [field tools](../docs/systems/field-tools.md#wonderfuls). "Three Yellow Wonderfuls" are three yellow stones on one tool |
| G | the game's money |
| king fish | the six fish from `FISH_SPECIES_KING_FIRST` to `FISH_SPECIES_KING_LAST`. All but the Huchen bite only under a condition of their own |
| month | in the calendar's names and comments a season, which has 30 days |
| untill | to turn tilled soil back into untilled soil (`Ground::untill`) |
| retail | the game as it was sold, and its code |
| session | in the documents and in `evidence/`: a test that plays a piece of the game in an emulator ([evidence](../evidence/README.md)). In the Wi-Fi code: a wireless connection |
