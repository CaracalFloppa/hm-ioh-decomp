# Calendar, clock and weather

A year has four seasons of 30 days, and an hour passes in 24 seconds. The weather is decided six days ahead, and nothing
you do changes those days. Loading a save doesn't either, if you saved after the day was decided.

## The clock

A minute passes every 12 frames, 0.4 seconds. The Time Slowing Ring makes that 24 frames and the Time Quickening Ring 6;
both together change nothing.

The clock stands still inside buildings and mines, while people talk, in every menu and at a festival. It runs on while
you fish. `game_clock_paused` holds it, and [the field](field.md) decides that in each frame.

The day has four phases. The light, the music and the wild animals follow them.

| Season | Morning from | Daytime from | Evening from | Night from |
|---|---|---|---|---|
| Spring, Fall | 5:00 | 11:00 | 16:00 | 18:00 |
| Summer | 4:00 | 10:00 | 17:00 | 20:00 |
| Winter | 6:00 | 12:00 | 15:00 | 17:00 |

## The date

The date changes at midnight, or when you go to bed before that. After midnight much of the game still counts the hours
until 6:00 as the day before: the look of the map, for one. These pages write dates as the game shows them. The code
counts years, seasons and days from 0: Spring 1 of Year 1 is 0, 0, 0. A date can also be one number
(`game_date_to_day_index`): the year x 120 + the season x 30 + the day.

The calendar shows a month. A day has room for two icons: one for your birthday, your child's or your wedding
anniversary, and one for a festival that will be held or the birthday of an inhabitant who has come. Where two want
the same place, one is shown:

| Two on one day | You see |
|---|---|
| a festival and an inhabitant's birthday | the birthday; so the Harvest Goddess Festival shows the Goddess. The upper screen names the festival |
| your birthday and the anniversary | your birthday |
| your child's birthday and your own, or the anniversary | only the child's ([bug](../bugs.md#calendar)) |

Mark's birthday shows only to a girl, and Chelsea's only to a boy.

## The weather

| Weather | A crop gets | How often: Spring | Summer | Fall | Winter |
|---|---|---|---|---|---|
| Sunny | 3 sun | 16% | 50% | 17% | 10% |
| Clear | 1 sun | 36% | 28% | 42% | 16% |
| Cloudy | - | 20% | 12% | 20% | 24% |
| Rain | 2 water | 12% | 4% | 12% | - |
| Drizzle | 1 water | 16% | 1% | 9% | - |
| Snow | 2 water | - | - | - | 40% |
| Typhoon | 3 water | - | 5% | - | - |
| Blizzard | 3 water | - | - | - | 10% |

Where the other pages say *storm*, they mean a typhoon or a blizzard. Some days are different:

| Day | Weather |
|---|---|
| 16 of the festival days (`weather_festival_dates`) | sunny, clear or cloudy, one in three each, even in a year without the festival |
| Summer 26, the fireworks | sunny |
| Winter 4, the Snow Festival | sunny or snow, one in two |
| Spring 2 of Year 1, the first day of the game | clear |
| Summer 6, 8, 14, 22, 24, 25 and 28 | never a typhoon: it becomes sunny |
| Winter 3, 9, 11, 14, 19, 23 and 24 | never a blizzard: it becomes snow |

Each night `weather_forecast_shift_day` moves the forecast on by a day and rolls the one six days ahead. Taro's forecast
reads it, so he is always right.

In a typhoon or a blizzard you can't leave the house. The night before such a day scatters far more weeds and stones
over your ranch than any other ([crops](crops-and-fields.md)). The weather also changes what [work
costs](player-condition.md) and [which fish bite](fishing.md).

Rain and snow on the screen are sprites that fall again and again (`EffectWeather`): ten for rain, four for a drizzle,
seven for snow.

## Edges

- On Spring 1 of Years 7, 14, 21 and so on, the calendar gives the wrong weekday ([bug](../bugs.md#calendar)).
- The clock can be put forward over midnight, and the date goes along. Put back, it stops at 0:00 of the same day.
- Moving the clock changes the time that the animals outside have been out, forward and back.
- The calendar's year stops at 255.

## For modders

The [boundary audit](../audits/calendar-weather.md) lists each unchecked access.

- A season is 0 to 3, a phase of the day 0 to 3 and a weather 0 to 7. Nothing checks them, in a script's command either,
  and the tables end there.
- The numbers of a season in `weather_weight_by_season` add up to 100. What is missing becomes clear days; what is too
  much cuts off the last kinds of weather.
- `birthday_season_get` and `birthday_day_get` know the inhabitants, the player and the children. For any number above
  100 they read outside their table. The script command first turns the extra models (102 to 155) into the people they
  show; 156 is read past that table.
- The wedding anniversary has two sentences, one for a boy and one for a girl (`MSG_CALENDAR_ANNIVERSARY_M` and `_W`).
  In retail they are the same, letter for letter, so no test sees which one the calendar takes. If you make them
  different, look at both.
- `EffectWeather` deletes each animation twice ([bug](../bugs.md#calendar)). The game's heap ignores the second time; a
  new one must do so too.

## The code

Start with `weather_roll` and `game_clock_tick`.

| File | What |
|---|---|
| `src/game/calendar/game_clock.cpp` | the clock, the phases of the day, the date, the weekday |
| `src/game/calendar/weather.cpp` | the weather and the forecast |
| `src/game/calendar/EffectWeather.cpp` | rain and snow on the screen |
| `src/game/calendar/Calendar.cpp`, `CalendarDay.cpp`, `calendar_title.cpp`, `calendar_return_button.cpp` | the calendar |
| `src/game/calendar/SubCalendar.cpp`, `birthday.cpp`, `festival_calendar.cpp` | its upper screen, birthdays, [festivals](festivals.md) |
