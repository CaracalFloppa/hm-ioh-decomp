# Boundary audit: calendar-weather

The checklist of the known bug classes for the files of [calendar-weather](../systems/calendar-weather.md). Each row is a site whose shape matches a class; its verdict is the reviewer's: `safe:` and why the value stays in range, or `bug:` and what goes wrong (the function at fault has a `BUG:` comment). A `safe:` verdict names its kind: `guarded` (the code checks), `data` (retail's data never reaches it) or `callers` (retail's callers never pass it); each `data` / `callers` one is an invariant in the system page's "For modders" section.

Classes: unsigned-sub (an unsigned subtraction compared, divided or used as an index), calendar-wrap (a date or time moved with no wrap), small-counter (an 8 / 16-bit counter with no cap), table-index (a table indexed by an unchecked value), divide (by a value that may be zero), count-index (a pointer table indexed by a value never compared with the count kept beside it), zero-wrap (an unsigned count taken down and then tested for 0: from 0 it wraps to its maximum).

## `src/game/calendar/Calendar.cpp`

No sites.

## `src/game/calendar/CalendarDay.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `calendar_icon_file` | small-counter | `case FESTIVAL_SPRING_CROP: case FESTIVAL_SUMMER_CROP: case FESTIVAL_FALL_CROP: digit += CALENDAR_ICON_CROP` | digit is signed char | safe: guarded: digit is '0' plus one CalendarIcon constant (2), once per call, so '2' |
| `calendar_icon_file` | small-counter | `case FESTIVAL_SHEEP: case FESTIVAL_CHICKEN: case FESTIVAL_HORSE: case FESTIVAL_COW: case FESTIVAL_DOG: digit += CALENDAR_ICON_ANIMAL` | digit is signed char | safe: guarded: digit is '0' plus one CalendarIcon constant (3), once per call, so '3' |
| `calendar_icon_file` | small-counter | `case FESTIVAL_COOKING: digit += CALENDAR_ICON_COOKING` | digit is signed char | safe: guarded: digit is '0' plus one CalendarIcon constant (4), once per call, so '4' |
| `calendar_icon_file` | table-index | `name[strlen("calendar_icon0")] = digit` | name[strlen ( " " )]: strlen unchecked | safe: guarded: the index is the length of the literal "calendar_icon0", 14, inside the 21-byte name |
| `calendar_chara_file` | table-index | `case CELL_FILE_TILES: tiles[strlen("calendar_chara0")] = low_digit` | tiles[strlen ( " " )]: strlen unchecked | safe: guarded: the index is the length of the literal "calendar_chara0", 15, inside the 22-byte name |
| `calendar_chara_file` | table-index | `tiles[strlen("calendar_chara")] = high_digit` | tiles[strlen ( " " )]: strlen unchecked | safe: guarded: the index is the length of the literal "calendar_chara", 14, inside the 22-byte name |
| `calendar_chara_file` | table-index | `case CELL_FILE_PALETTE: palette[strlen("calendar_chara0")] = low_digit` | palette[strlen ( " " )]: strlen unchecked | safe: guarded: the index is the length of the literal "calendar_chara0", 15, inside the 22-byte name |
| `calendar_chara_file` | table-index | `palette[strlen("calendar_chara")] = high_digit` | palette[strlen ( " " )]: strlen unchecked | safe: guarded: the index is the length of the literal "calendar_chara", 14, inside the 22-byte name |
| `CalendarDay::array_create` | table-index | `while (month[first] == -1)` | month[first]: first counted up in a loop that only the data ends | safe: guarded: game_date_fill_month_table writes day 0 into the cell of the first day's weekday (game_date_weekday, % 7: 0..6), so the scan stops by cell 6 of the 36 |

## `src/game/calendar/EffectWeather.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `EffectWeather::update` | small-counter | `elements[i].sway_angle += elements[i].sway_step` | sway_angle is u16 | safe: guarded: a wrap by design: sway_angle is a full turn in 0x10000 parts (FX_SinIdx), so passing 0xFFFF comes round to the same place on the sine |
| `EffectWeather::element_reset` | table-index | `elements[index].pos.x = x` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `elements[index].pos.y = y` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `NNS_G2dRestartCellAnimation(elements[index].cell->cell_animation)` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `elements[index].sway_angle = (unsigned short)rand_up_to(0xffff)` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `elements[index].sway_step = (unsigned short)rand_range(500, 1000)` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `elements[index].fall_speed = FX_F32_TO_FX32((float)rand_range(25, 35) / 10.0f)` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |
| `EffectWeather::element_reset` | table-index | `elements[index].sway_width = FX_F32_TO_FX32((float)rand_range(5, 10) / 10.0f)` | elements[index]: index unchecked | safe: guarded: its callers are the constructor's and update's loops over i < count; count is 10, or 7 (snow) or 4 (drizzle), and elements has 10 |

## `src/game/calendar/birthday.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `birthday_season_get` | table-index | `return birthday_table[id].season` | birthday_table[id]: id unchecked | safe: callers: every caller passes an inhabitant id 0..30, or a visitor's (31..100, answered -1 first): Script.bin's 115 INHABITANT_BIRTHDAY_TODAY calls (through inhabitant_of_model, which maps the special models 102..156 to their character) take the constants 0..30, a talk chunk's inhabitant (a constant 1..29), the player's gender (0 / 1) or STAT_SPOUSE, which only the wedding scripts set, to a bachelor or bachelorette; SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN passes 0 and STAT_SPOUSE; RecordsObject::birthday_gift_add the inhabitant given a gift. An id of 101 (NPC_HORSE) or past 156 reads past the 31-entry birthday_table (calendar-weather.md For modders) |
| `birthday_day_get` | table-index | `return (s8)(birthday_table[id].day - 1)` | birthday_table[id]: id unchecked | safe: callers: every caller passes an inhabitant id 0..30, or a visitor's (31..100, answered -1 first): Script.bin's 115 INHABITANT_BIRTHDAY_TODAY calls (through inhabitant_of_model, which maps the special models 102..156 to their character) take the constants 0..30, a talk chunk's inhabitant (a constant 1..29), the player's gender (0 / 1) or STAT_SPOUSE, which only the wedding scripts set, to a bachelor or bachelorette; SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN passes 0 and STAT_SPOUSE; RecordsObject::birthday_gift_add the inhabitant given a gift. An id of 101 (NPC_HORSE) or past 156 reads past the 31-entry birthday_table (calendar-weather.md For modders) |

## `src/game/calendar/calendar_return_button.cpp`

No sites.

## `src/game/calendar/calendar_title.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `CalendarTitle::date_line` | table-index | `fonts->add_text(season_name_table[date->season], 80, 2, 1, 1, FONT_MENU_YELLOW)` | season_name_table[date -> season]: season unchecked | safe: data: the season's name: date is the calendar's (game_date_get: season 0..3, which game_date_advance_days and the night keep); a save edited past winter, or SCRIPT_CMD_DATE_SET given a season past winter (game_date_set stores it unchecked), reads past the table (season_name_table has 20 entries) |

## `src/game/calendar/game_clock.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `game_clock_season_time` | table-index | `return &game_clock_season_times[date.season][phase]` | game_clock_season_times[date . season]: season unchecked; game_clock_season_times[phase]: phase unchecked | safe: data: the season: date is the calendar's (game_date_get: season 0..3, which game_date_advance_days and the night keep); a save edited past winter, or SCRIPT_CMD_DATE_SET given a season past winter (game_date_set stores it unchecked), reads past the table; phase comes from game_clock_day_phase's four DAY_PHASE_* constants and Game.cpp's (current + 1) % DAY_PHASE_COUNT (retail's callers), inside the row's four |
| `game_clock_advance_minutes` | calendar-wrap | `days++` | days moves with no wrap | safe: guarded: days counts the whole days in total (the loop takes 86,400 s off until less is left); it is a count, not a date: game_date_advance_days moves the date by it through the day index, which wraps the season and the year |
| `game_date_fill_month_table` | calendar-wrap | `day++` | day moves with no wrap | safe: guarded: the loop runs SEASON_DAY_COUNT (30) times from day 0, so day is 0..29 |
| `game_date_fill_month_table` | small-counter | `day++` | day is s8 | safe: guarded: the loop runs SEASON_DAY_COUNT (30) times from day 0, so day is 0..29, far inside an s8 |
| `game_date_weekday` | unsigned-sub | `weekday = (date->day + ((weekday - 1) + (date->season << 1))) % DAYS_PER_WEEK` | weekday is 32-bit unsigned | bug: when (year + 1) % 7 is 0, weekday - 1 wraps and Spring 1 of Years 7, 14, 21 ... comes out a Wednesday, not a Saturday (the function's BUG comment; docs/bugs.md; evidence/host_tests/calendar_dates.cpp) |

## `src/game/calendar/weather.cpp`

| Function | Check | Code | Detail | Verdict |
|---|---|---|---|---|
| `weather_roll` | table-index | `acc += weather_weight_by_season[date->season][index]` | weather_weight_by_season[date -> season]: season unchecked | safe: data: the season: date is the calendar's (game_date_get: season 0..3, which game_date_advance_days and the night keep); a save edited past winter, or SCRIPT_CMD_DATE_SET given a season past winter (game_date_set stores it unchecked), reads past the table; index is the loop's, below WEATHER_COUNT |
| `weather_sun_points` | table-index | `return weather_sun_points_table[GameState::instance()->weather_day_get(0)]` | weather_sun_points_table[GameState :: instance ( ) -> weather_day_get ( 0 )]: instance, weather_day_get unchecked | safe: data: today's weather is weather_roll's (0..7) or a save's, moved along by weather_forecast_shift_day; a save or a mod that stores a weather past 7 reads past the 8-entry table |
| `weather_water_points` | table-index | `return weather_water_points_table[GameState::instance()->weather_day_get(0)]` | weather_water_points_table[GameState :: instance ( ) -> weather_day_get ( 0 )]: instance, weather_day_get unchecked | safe: data: today's weather is weather_roll's (0..7) or a save's, moved along by weather_forecast_shift_day; a save or a mod that stores a weather past 7 reads past the 8-entry table |

