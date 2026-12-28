# Untested: Fishing

What the tests of [Fishing](../systems/fishing.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/assets_book/ShisanFish.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanFish::ShisanFish` | a number one higher (4 places) |
| `ShisanFish::~ShisanFish` | a number one higher (4 places) |
| `ShisanFish::update` | the call to `ManageList::remove_inactive` left out |

No session enters the destructor of `ShisanFish`.

## `src/ui/assets_book/ShisanFishLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanFishLabel::ShisanFishLabel` | the call to `MenuWidget::MenuWidget` left out; a number one higher; a condition reversed |
| `ShisanFishLabel::~ShisanFishLabel` | a condition reversed (2 places); a call left out |
| `ShisanFishLabel::update` | the call to `ShisanCursor::y_set` left out |
| `ShisanFishLabel::set_fish` | a call left out; a value not stored; the call to `CellSprite::destroy` left out |
| `ShisanFishLabel::y_below_set` | a value not stored |

No session enters the destructor of `ShisanFishLabel`.

## `src/ui/assets_book/ShisanFishList.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanFishList::ShisanFishList` | the call to `ShisanListBase::ShisanListBase` left out |
| `ShisanFishList::scroll_back` | a number one higher |
| `ShisanFishList::scroll_forward` | the call to `ShisanFishLabel::y_below_set` left out; a number one lower |
| `ShisanFishList::slide_end` | a condition reversed |

No session enters the destructor of `ShisanFishList`.

## `src/ui/assets_book/SubFishing.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubFishing::SubFishing` | a value not stored (2 places) |
| `SubFishing::~SubFishing` | a value not stored; a number that becomes 0; the call to `SpriteScreen::~SpriteScreen` left out |
| `SubFishing::show_fish` | a number one higher; a large constant one higher |
| `SubFishing::render` | a number one higher |
| `SubFishing::load_habitat_icon` | a number one higher; a value not stored |

No session enters the destructor of `SubFishing`.

## `src/game/fishing/fish_catch.cpp`

Every one of the 150 sampled mutants is noticed or explained. One change outside the sample isn't noticed:

- `fish_catch_roll` with a limit one higher: the first kind of trash (number 51) then counts as a fish.

## `src/game/fishing/FishDataBase.cpp`

| Function | What can change unnoticed |
|---|---|
| `FishDataBase::FishDataBase` | a value not stored (2 places); the call to `File::init` left out; a number one higher; the call to `File::close` left out (2 places) |
| `FishDataBase::species_name` | a number one higher; a number one lower; a number that becomes 0 |
| `FishDataBase::species_item_id` | a number one higher |

No session enters `FishDataBase::reload` or the destructors of `FishDataBase` and `Singleton<FishDataBase>`.

## `src/game/milestones/fish_book_milestone_check.cpp`

| Function | What can change unnoticed |
|---|---|
| `fish_book_milestone_check` | a number one higher |
