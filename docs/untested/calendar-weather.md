# Untested: Calendar, clock and weather

What the tests of [Calendar, clock and weather](../systems/calendar-weather.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/calendar/festival_calendar.cpp`

| Function | What can change unnoticed |
|---|---|
| `festival_any_active` | a condition reversed |
| `festival_of_date` | a condition reversed |

## `src/game/calendar/CalendarDay.cpp`

| Function | What can change unnoticed |
|---|---|
| `CalendarDay::CalendarDay` | the call to `MenuWidget::MenuWidget` left out |
| `CalendarDay::~CalendarDay` | a value not stored |
| `CalendarDay::array_create` | the number 1,208 one lower |
| `CalendarDay::init` | a large constant one higher |

No session enters the destructor of `CalendarDay`.

## `src/game/calendar/Calendar.cpp`

| Function | What can change unnoticed |
|---|---|
| `Calendar::Calendar` | the call to `File::close` left out |
| `Calendar::~Calendar` | a value not stored; a number one higher |
| `Calendar::cursor_create` | the call to `Cell::sequence_set` left out; a value not stored |

No session enters the destructor of `Calendar`.

## `src/game/calendar/calendar_return_button.cpp`

| Function | What can change unnoticed |
|---|---|
| `CalendarReturnButton::CalendarReturnButton` | the call to `MenuWidget::MenuWidget` left out; a value not stored; a number one higher (2 places) |
| `CalendarReturnButton::press` | a condition reversed |
| `CalendarReturnButton::not_touching` | the call to `Cell::sequence_set` left out; a value not stored |

No session enters the destructor of `CalendarReturnButton`.

## `src/game/calendar/calendar_title.cpp`

| Function | What can change unnoticed |
|---|---|
| `CalendarTitle::CalendarTitle` | the call to `CellSprite::set_depth` left out |
| `CalendarTitle::weekday_header` | a number one lower |
| `CalendarTitle::season_sprites_create` | a condition reversed |

No session enters the destructor of `CalendarTitle`.

## `src/game/calendar/EffectWeather.cpp`

| Function | What can change unnoticed |
|---|---|
| `EffectWeather::EffectWeather` | the call to `File::close` left out (2 places); a number one higher |
| `EffectWeather::~EffectWeather` | a number one lower; a number that becomes 0; the call to `operator delete` left out |
| `EffectWeather::update` | a value not stored (3 places) |

No session enters the destructor of `EffectWeather`.

## `src/game/calendar/SubCalendar.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubCalendar::SubCalendar` | a value not stored (3 places) |
| `SubCalendar::~SubCalendar` | a value not stored (2 places); a number that becomes 0 |
| `SubCalendar::vblank` | a number one lower; a number that becomes 0; a condition reversed |

No session enters the destructor of `SubCalendar`.

## `src/game/calendar/game_clock.cpp`

| Function | What can change unnoticed |
|---|---|
| `game_clock_advance_minutes` | the number 86,400 one lower |
| `game_day_index_add_clamped` | a condition reversed (4 places); the call to `_dls` left out; a number one lower; a large constant one higher; a large constant one lower; a number one higher (3 places); a number that becomes 0 |
| `game_clock_seconds_to_hhmm` | a large constant one higher |
| `game_clock_day_phase` | a condition reversed (4 places); a number one higher |
| `game_day_index_to_date` | a value not stored |
| `game_date_fill_month_table` | a number one higher |

## `src/game/calendar/birthday.cpp`

| Function | What can change unnoticed |
|---|---|
| `is_child_birthday` | a condition reversed; a number one higher |
| `is_player_birthday` | a condition reversed; a number one higher |
| `birthday_inhabitant_get` | a number one higher (2 places); a number that becomes 0 |
