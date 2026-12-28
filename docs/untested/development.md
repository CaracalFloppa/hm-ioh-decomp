# Untested: Island development

What the tests of [Island development](../systems/development.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/assets_book/ShisanBuild.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanBuild::ShisanBuild` | a value not stored (2 places); a number one higher |
| `ShisanBuild::~ShisanBuild` | a number one lower; a number one higher |
| `ShisanBuild::cursor_move` | the call to `ShisanBuildCard::cursor_clear` left out |
| `ShisanBuild::level_average` | a large constant one higher |

No session enters the destructor of `ShisanBuild`.

## `src/ui/assets_book/ShisanBuildCard.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanBuildCard::ShisanBuildCard` | the call to `MenuWidget::MenuWidget` left out |
| `ShisanBuildCard::~ShisanBuildCard` | a value not stored |
| `ShisanBuildCard::update` | a number that becomes 0 |
| `ShisanBuildCard::state_update` | a condition reversed |
| `ShisanBuildCard::building_level` | the number 531 one higher; the number 531 that becomes 0; the number 549 one higher |
| `ShisanBuildCard::cursor_clear` | a value not stored |
| `ShisanBuildCard::extension_page` | a number one lower |

No session enters `ShisanBuildCard::press` or the destructor of `ShisanBuildCard`.

## `src/game/development/build_schedule_conditions.cpp`

| Function | What can change unnoticed |
|---|---|
| `BuildSchedule::build_conditions_hold` | a number one higher (2 places) |
| `BuildSchedule::condition_holds` | a condition reversed |

## `src/game/development/BuildSchedule.cpp`

- BuildSchedule::load() asks for 0xF1 bytes for its table instead of 0xF0, so the heap chunk is 4 bytes longer; no check sees it.

| Function | What can change unnoticed |
|---|---|
| `BuildSchedule::load` | the call to `XbbTable::size_at` left out; a number one lower; the call to `MI_CpuCopy8` left out; a number one higher |
| `BuildSchedule::free` | a number one higher (2 places) |

No session enters `BuildSchedule::BuildSchedule` or the destructor of `BuildSchedule`.

## `src/game/development/build_schedule_stats.cpp`

| Function | What can change unnoticed |
|---|---|
| `BuildSchedule::update_stats` | a number one higher |
| `BuildSchedule::list_for_stage` | a condition reversed (4 places); a number one higher (3 places); a number that becomes 0; a number one lower |

## `src/game/development/Structure.cpp`

| Function | What can change unnoticed |
|---|---|
| `Structure::Structure` | a value not stored (2 places) |
| `Structure::free` | a number one higher (3 places) |
| `Structure::load` | a number one higher (2 places); a number one lower (2 places); a number that becomes 0 |
| `Structure::render` | a condition reversed |

No session enters the destructor of `Structure`.

## `src/game/development/StructureData.cpp`

| Function | What can change unnoticed |
|---|---|
| `MapForageRecord::spawn` | a value not stored (2 places) |
| `map_forage_type_cap` | the call to `MI_CpuCopy8` left out |
| `forage_weather_column` | the call to `game_date_get` left out; a number one higher (2 places) |
| `map_forage_record` | the call to `map_forage_record_count` left out |
| `MapForageRecord::clear_all` | a value not stored (2 places) |
| `forage_filename` | a number one higher |
| `map_forage_random_position` | a large constant one higher |
| `map_forage_quota_roll` | a number one lower |

No session enters `MapForageRecord::grow` or `MapForageRecord::clear`.

## `src/game/development/SubExtension.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubExtension::open` | a number one higher |

No session enters `SubExtension::vblank`, `SubExtension::update` or the destructor of `SubExtension`.

## `src/game/npcs/AppearData.cpp`

**In the game:** with a number that becomes 0 in `AppearData::condition_eval`, whether Brook comes to the island no longer depends on whether Robin is there, and the save keeps the result.

| Function | What can change unnoticed |
|---|---|
| `AppearData::free` | a number one higher; a value not stored (3 places); a number one lower |
| `AppearData::table_load` | the call to `XbbTable::size_at` left out |
| `AppearData::condition_eval` | a condition reversed; a number one higher; the number 473 one lower; a number that becomes 0 |
