# The assets book

The assets book is the ranch's record: what you own, earned, shipped, cooked, caught and dug, and whom you know. It
opens from the menu on the field. `ShisanMain` ("shisan" is Japanese for assets) is the whole book and holds one page at
a time. The game also uses it for two other things: a script lets you pick an animal on the animal page, and the kitchen
shows its recipes on the cooking page.

## The pages

| Page | Lower screen | Upper screen | Opens when |
|---|---|---|---|
| Asset list | 18 icons with a number each | island and development, you, your title, festival prizes, spouse and child | always |
| Balance sheet | income and expenses for each day of the season, newest first | the same for the last four seasons; today is added when you go to bed | always |
| Animals | chickens, cows, sheep, dog and horse on four tabs: hearts, health, stress, today's food and products | the chosen animal, its class, its festival prizes, its birthday | you have an animal |
| Cooking | recipes on six tabs | the recipe | you have a kitchen |
| Fish | 58 catches | the largest one, and where it lives | you have caught something |
| Shipping | every item on six tabs, with the number shipped | the item and the best stack of it you shipped | you have shipped something |
| Inhabitants | 98 rows for all people | a few lines about them | always |
| Minerals | the mine's 21 finds | rocks smashed, falls, floors dug, the lowest floor | you know mining |
| Buildings | seven cards | the building ([development](development.md)) | something is built or bought |

A row stays empty until you have, know or met what belongs there. The shipping, cooking, fish, inhabitant and mineral
lists open at the first row that isn't empty. All lists scroll by one row, and by more if you hold the arrow. The book
has no buttons: everything is touched.

The dog's and the horse's icons are hidden until you have the animal. Twelve icons of the asset list open a page. The
six for fodder, bird feed, pet food and the three materials only count.

## Numbers worth knowing

- **Money** earned or spent before 6:00 belongs to the day before. On the first night of a season it belongs to the last
  season.
- **The best stack** is the one with the largest sum of quality, size and freshness.
- **"New"** stands beside an inhabitant until you touch the row, or for 15 days.
- **Festival prizes** of the five animal festivals are added up, to 255 at most.
- **Hearts** are explained with the [family](romance-and-family.md). Here Shea and the Witch Princess have them too.
- **The largest fish** is golden when no larger one of its kind exists.

## Lists that come from files

The rows of the shipping, cooking, inhabitants and mineral pages are lists of ids in `rom/shisan/`
([shisan_list](../formats/shisan_list.md)). Pictures and frames are in `rom/console/Shisan*_Eng.bin`, the English ones
in any language.

## Picking an animal, cooking

| Opened as | By | A press on a row |
|---|---|---|
| `SHISAN_MODE_CHICKENS`, `_COWS`, `_SHEEP` | a script | gives the script the animal's record (`SCRIPT_CMD_ASSETS_BOOK_ROW`) |
| `SHISAN_MODE_COOK` | the [kitchen](cooking.md) | the second press on a recipe takes it |

In both the page menu is gone, and the return button ends the choice.

## Edges

- Someone who has left the island stays in the list, on a gray row, and you can still read about them.
- Opening the inhabitants page can change the save: from the 16th day on it takes the "new" away without a touch.

## For modders

The [boundary audit](../audits/assets-book.md) lists each unchecked access.

- Pages, tabs, icons and arrows have fixed numbers. For one more, all tables of its class have to grow with the count.
- An animal's health is 0 to 2. With any other value the book stops the game when it draws the row
  (`ShisanAnimalLabel::build_mental_icon`).
- The seasons of your birthday, the wedding and the child's birthday are 0 to 3.
- A row of hearts has at most 10.
- The lists in `rom/shisan/` begin with their length, which nobody checks. The minerals need at least the three that the
  page shows at once.

## The code

Start with `ShisanMain.hpp` and `ShisanMain::page_build`, then read the fish page, the smallest whole one. A page is
made of five kinds of classes, all in `src/ui/assets_book/`:

| Class | What |
|---|---|
| `Shisan<Page>` | the page, on `ShisanBasePart` |
| `Shisan<Page>List` | the rows and the scrolling, on `ShisanListBase` |
| `Shisan<Page>Label` | one row |
| `Shisan<Page>Menu`, `Shisan<Page>MenuTab` | the tabs |
| `Sub<Page>` | the upper screen |

Three pages have Japanese names in the code: Shisan is the asset list, Syushi the balance sheet and Syukka shipping. The
others are English, such as Build for the buildings. `SubRecipe`, `SubExtension` and `SubItemDetail` are shared with the
kitchen, Gannon's shop and the rucksack.
