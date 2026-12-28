# Menus, screens and widgets

The lower screen shows the island and takes the touches; the upper screen shows the map, the clock and how tired and
hungry you are. When you open a menu, both screens change together. This page is about the parts that all menus share
and about the field's own: the map above, the four tool slots and the menu at the edge.

Menus with a page of their own: [assets book](assets-book.md), [rucksack and boxes](items-and-rucksack.md),
[shops](shops.md), [cooking](cooking.md), [diary](game-state-and-saves.md), [calendar](calendar-weather.md),
[names](name-entry.md), [title](title-and-opening.md).

## The upper screen on the field

`MiniMap` draws all of it:

- **The map** with the buildings, bridges and [roads](development.md) as far as they are built, you, and the face of
  each resident on the part of the island where they should be by their [schedule](npcs.md). The faces are placed when
  you enter a map or close a menu, and don't move in between. Visitors aren't shown.
- **The clock** shows the minutes in steps of ten. It has no 12: noon is PM 0:00 and midnight AM 0:00. The colon goes
  and comes back with each game minute.
- **The date**: season, day, weekday and weather.
- **The gauges** of stamina and fullness. A higher limit makes them longer. They move toward the true value by one point
  at a time.

While a festival with a gathering is on, a badge stands on the map and only your own face is left
([festivals](festivals.md)).

## The tool slots

The four slots lie like the four buttons: top, right, bottom, left (`PlayerEquipmentIcon`). You can touch them, or press
them on the +Control Pad or with A, B, X and Y. Hold one and press another, and the two change places. What a tool does
then is on the page about the [player](player-condition.md) and the [field tools](field-tools.md).

## The menu at the edge

Touch the tab, and four rows slide in (`PlayerMenuIcon`):

| Row | Opens |
|---|---|
| Diary | saving and loading; not while a script has the field, as at a festival, or while you hold something |
| Rucksack | the rucksack |
| Assets | the assets book |
| Side | nothing: menu and tool slots change sides, for left-handed players |

These three are the only screens the code opens on the field by itself. All others are opened by a script with
`SCRIPT_CMD_SCENE_REQUEST_BEGIN` and a `SceneId`: shops, boxes, kitchen, calendar, names, tutorials.

## How a screen opens

`SceneRequest` changes one screen for another in steps, one per frame: it removes the old one, builds the new one and
fades in ([main loop and scenes](main-loop-and-scenes.md)). Only a few screens keep the map loaded and let it be seen
(`SceneRequest::keeps_world`). For all others it is released and loaded again afterward; people, animals and the ground
stay in memory. When the screen closes, the map comes back, or the title card if a script has
shown one.

The title card (`SubEvent`) is a picture on the upper screen with a line of text. There are seven: one for each season,
love, wedding, and a plain one.

## What screens are made of

| Part | What |
|---|---|
| `MenuWidget` | a rectangle to touch: every button, tab and row. `press_gate` is true when the stylus comes down in it, `release_gate` when it is lifted in it, `repeat_gate` again and again while it is held |
| `TouchManager` | knows which row lies under the stylus |
| `WidgetList` | the animated pictures of this frame |
| `FontManager`, `SubFontManager` | text below and above ([text and fonts](text-and-fonts.md)) |
| `SubScreenBase` | the base of the upper screens; it clears them before and after |
| `SubBgScroll` | a background that moves by one pixel a frame |

The touch and the buttons are read once a frame ([input](input.md)).

## Edges

- If your limit falls below what the gauge shows, the gauge jumps to the true value.
- A tool slot is hit up to 12 pixels from its center. Between the slots there is room for a touch that hits none.
- The Alexandrite has two pictures, one for outdoors and one for indoors.
- A year above 255 is shown as 255 everywhere.

## For modders

The [boundary audit](../audits/menus.md) lists each unchecked access.

- **Date and weather.** The season is 0 to 3, the weekday 0 to 6, the minute 0 to 59, the weather 0 to 7. The screens
  take their pictures from tables by these numbers.
- **Tool slots** are 0 to 3.
- **Numbers.** `SubScreenBase::draw_number` draws up to three digits.
- **Hearts.** A row in the diary has at most 10 and begins at column 22 or before.
- **Season names** have at most 12 letters, or the day in the diary moves to the wrong place.
- **More of something.** A ninth road needs a color in `road_palette_offsets`, a fifth row of the field menu a place in
  `label_x`, a third diary button a text.
- **Names.** A new kind of name needs its type and pictures in `SubNameBirth`, which has ten.

## The code

Start with `SceneRequest::screen_create`, then `MenuWidget`.

| File | What |
|---|---|
| `src/game/field/scene_request.cpp` | opening and closing screens |
| `src/ui/menu_widget.cpp` | the rectangle to touch |
| `src/ui/sub_screen_base.cpp`, `sprite_screen.cpp`, `sub_bg_scroll.cpp` | the upper screen's bases |
| `src/ui/field/MiniMap.cpp` | map, clock and gauges |
| `src/ui/field/PlayerEquipmentIcon.cpp`, `PlayerMenuIcon.cpp` | tool slots, the menu at the edge |
| `src/ui/field/SubEvent.cpp` | the title card |
| `src/system/render/widget_list.cpp` | the list of pictures |
| `src/ui/SubItemDetail.cpp` | the upper screen for one item |
