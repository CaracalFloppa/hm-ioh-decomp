# game/calendar

Clock, date, weather, festivals and birthdays, and the calendar screen with its panel

Notes: docs/systems/calendar-weather.md and docs/systems/festivals.md.

Files ([how to read the list](../../README.md#original-files)):

- [`birthday.cpp`](birthday.cpp) \* — The inhabitants' birthdays: the birthday table, the per-inhabitant season and day queries (the player and the two children keep theirs in game stats), the player's and child's birthday tests, the date-to-inhabitant lookup and the store of the child's birthday
- [`Calendar.cpp`](Calendar.cpp) — Calendar screen: the month's days and the day panel
- [`calendar_return_button.cpp`](calendar_return_button.cpp) \* — The calendar screen's return button: a release inside it closes the calendar
- [`calendar_title.cpp`](calendar_title.cpp) \* — The calendar screen's month title: the background, the season's two sprites, the date line and the weekday header
- [`CalendarDay.cpp`](CalendarDay.cpp) — Calendar screen: the day buttons
- [`EffectWeather.cpp`](EffectWeather.cpp) — Weather effects
- [`festival_calendar.cpp`](festival_calendar.cpp) \* — The festival calendar: which festival a date holds and whether one is on today
- [`game_clock.cpp`](game_clock.cpp) \* — The game clock and the calendar date: the per-frame clock tick, the clock's getter and setter and the day phase it is in, the season's day-phase times, advancing the clock and the date, the month grid, and the day index
- [`SubCalendar.cpp`](SubCalendar.cpp) — Upper screen: the calendar's day panel
- [`weather.cpp`](weather.cpp) \* — The weather: the roll for a calendar date, with overrides for festivals and special dates; the forecast days; and the sun and water points today's weather gives a crop

\* our name for it: the original file's is unknown.
