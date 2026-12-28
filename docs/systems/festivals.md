# Festivals and open doors

The year has 22 festival days. Many are held only when something has happened first: a bridge, a guest, a promise. The
code decides whether today is one. What happens there, the contests, the judging, the prizes, is written in
[scripts](script-vm.md). This page also tells when the island's doors are open, because on a festival most are shut.

## The festivals

| Day | Festival | Held when |
|---|---|---|
| Spring 1 | Rice Cake Festival (New Year's Day) | from Year 2, K |
| Spring 8 | Harvest Goddess Festival | K, all residents have come, and Nathan and Alisa have planned it in their winter scene |
| Spring 14 | Spring Thanksgiving | always |
| Spring 19 | Sheep Festival | K |
| Spring 24 | Cooking Festival | K, Pierre has come |
| Spring 29 | Spring Crop Festival | K |
| Summer 7 | Chicken Festival | K |
| Summer 15 | Mining Festival | K, Regis and Sabrina have come |
| Summer 23 | Horse Festival | K |
| Summer 26 | Fireworks | K, all residents have come, Gannon has announced it the day before, this year or an earlier one |
| Summer 29 | Summer Crop Festival | K |
| Fall 8 | Harvest Festival | K |
| Fall 16 | Cow Festival | K |
| Fall 24 | Rice Festival | K, you have shipped rice this year |
| Fall 28 | Fall Crop Festival | K |
| Fall 30 | Pumpkin Festival | Charlie, Eliza or Popuri is on the island, or you are married |
| Winter 4 | Snow Festival | K, all residents have come, Gannon has announced it the day before, this year or an earlier one |
| Winter 10 | Dog Festival | K |
| Winter 14 | Winter Thanksgiving | always |
| Winter 20 | Fishing Contest | K, Denny and Lanna have come |
| Winter 24 | Starry Night | always |
| Winter 30 | New Year's Eve | K |

**K** means that you have met Kalen, the Harvest Sprite of the Meadow, by going there for the first time. For "all
residents" Karen, Popuri, Dr. Trent, Cliff and the children don't count, but the Witch Princess, Shea, Wada and the
Harvest Goddess do.

`festival_of_date` knows the days and `festival_resolve` the conditions.

## Today

The night's script sets `STAT_FESTIVAL_ACTIVE` when a festival is held on the new day. The code asks three questions:

| Function | Is today |
|---|---|
| `is_festival_date` | one of the 22 days, held or not |
| `festival_any_active` | a festival that is held |
| `festival_gathering_active` | one where people meet: all but the two Thanksgivings, the Pumpkin Festival and Starry Night |

On a day when people meet:

- the inhabitants follow their festival [schedules](npcs.md),
- all shops and houses are closed,
- from 6:00 the map on the upper screen shows the festival and nobody's place,
- the Meadow is [decorated](maps.md).

## When a door is open

`is_door_open` answers for the doors of shops and houses, in this order:

1. When people meet for a festival, all are closed.
2. On Starry Night the house to which you are invited is open from 18:00 to 21:59 only: Taro's for Natalie and Elliot,
   Mirabelle's shop for Julia and Vaughn, the mansion for Sabrina, their own for the others. Mark, Chelsea and the Witch
   Princess come to your farmhouse.
3. From 23:00 to 6:00 all are closed. The first minute they are open is 6:01.
4. The Inn, the Hotel, the Café and the Diner are open at all other hours.
5. Any other place is open while one of its people should be there by their schedule, whether or not they have arrived:

| Place | People |
|---|---|
| Church | Nathan, Alisa |
| Witch Princess's hut | the Witch Princess |
| Chen's store | Chen, Charlie |
| Taro's house | Taro, Felicia, Natalie, Elliot, Julia |
| Gannon's shop | Gannon, Eliza |
| Mirabelle's shop | Mirabelle, Julia, Elliot |
| Regis's mansion | Sabrina, Regis, Vaughn |
| Pierre's house | Pierre, Natalie |
| Lanna's house | Lanna, Denny |
| Denny's house | Denny, Lanna |
| the tent | Shea, Wada |

## The calendar's upper screen

For the marked day `SubCalendar` shows two lines: something personal (your or your child's birthday, your anniversary),
and the festival or an inhabitant's birthday.

## Edges

- The house of your Starry Night host stays open at any hour, night included, from the invitation until Spring 1,
  except on Starry Night itself (rule 2) and on a day when people meet, such as New Year's Eve (rule 1).
- If a script changes the date, the new day has no festival, because only the night starts one.
- The Inn, the Hotel and the mansion have no door before they are built.
- Someone whose stay runs over midnight doesn't count as there after midnight ([bug](../bugs.md#inhabitants)).

## For modders

The [boundary audit](../audits/festivals.md) lists each unchecked access.

- A festival's number is 0 to 21, and also the place of its name in `MSG_BANK_CALENDAR` and of its icon. The days are in
  the code (`festival_of_date`), not in a file.
- The fair weather of festivals is a list of its own ([calendar and weather](calendar-weather.md)). A new festival has
  to be added there too.

## The code

Start with `festival_resolve`, then `is_door_open`.

| File | What |
|---|---|
| `src/game/calendar/festival_calendar.cpp` | the days, the conditions, today |
| `src/game/field/door_open.cpp` | the doors |
| `src/game/calendar/SubCalendar.cpp`, `birthday.cpp` | the calendar's upper screen, the birthdays |
