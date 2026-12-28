# Untested: The assets book

What the tests of [The assets book](../systems/assets-book.md) don't notice, for each source. [README.md](README.md)
says how to read it. The files have the developers' name for the book, Shisan (property).

## `src/ui/assets_book/ShisanSyukka.cpp`

No session enters the destructor of `ShisanSyukka`.

## `src/ui/assets_book/ShisanSyushi.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyushi::ShisanSyushi` | a value not stored |

No session enters the destructor of `ShisanSyushi`.

## `src/ui/assets_book/shisan_list_base.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanListBase::~ShisanListBase` | a value not stored |

No session enters the destructor of `ShisanListBase`.

## `src/ui/assets_book/ShisanBasePart.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanBasePart::ShisanBasePart` | a value not stored (2 places); a number one higher (2 places); the call to `File::close` left out |
| `ShisanBasePart::~ShisanBasePart` | a value not stored |

No session enters the destructor of `ShisanBasePart`.

## `src/ui/assets_book/ShisanAnimal.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanAnimal::ShisanAnimal` | a condition reversed |
| `ShisanAnimal::~ShisanAnimal` | a number one higher (2 places) |
| `ShisanAnimal::release_selection` | a number one higher |

No session enters the destructor of `ShisanAnimal`.

## `src/ui/assets_book/ShisanAnimalList.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanAnimalList::slide_end` | a condition reversed |
| `ShisanAnimalList::type_in_category` | a number one higher |

No session enters the destructor of `ShisanAnimalList`.

## `src/ui/assets_book/ShisanAnimalMenuTab.cpp`

**In the game:** with a number one higher in `ShisanAnimalMenuTab::init`, the touch area of the animal tabs is a pixel taller.

| Function | What can change unnoticed |
|---|---|
| `ShisanAnimalMenuTab::ShisanAnimalMenuTab` | the call to `MenuWidget::MenuWidget` left out; a number one higher; a condition reversed |
| `ShisanAnimalMenuTab::~ShisanAnimalMenuTab` | a value not stored; a number one higher |
| `ShisanAnimalMenuTab::press` | a number one higher (2 places) |
| `ShisanAnimalMenuTab::init` | a number one higher |

No session enters the destructor of `ShisanAnimalMenuTab`.

## `src/ui/assets_book/ShisanArrow.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanArrow::ShisanArrow` | the call to `MenuWidget::MenuWidget` left out; a value not stored |
| `ShisanArrow::~ShisanArrow` | a value not stored |
| `ShisanArrow::press` | the call to `Cell::sequence_set` left out |
| `ShisanArrow::array_create` | a number one lower |
| `ShisanArrow::init` | a number one lower; a condition reversed |
| `ShisanArrow::active_set` | a condition reversed |

No session enters the destructor of `ShisanArrow`.

## `src/ui/assets_book/ShisanCook.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCook::~ShisanCook` | a number one higher |
| `ShisanCook::ShisanCook` | a value not stored |

No session enters `ShisanCook::recipe_choose`, `ShisanCook::back`, `ShisanCook::release_selection`, `ShisanCook::page_arg_make`,
`ShisanCook::screen_mode_get`, `ShisanCook::panel_set` or the destructor of `ShisanCook`.

## `src/ui/assets_book/ShisanCookList.cpp`

**In the game:** with a number one lower in `ShisanCookList::ShisanCookList`, the cooking list, opened at its end, shows an active down arrow with nothing below.

| Function | What can change unnoticed |
|---|---|
| `ShisanCookList::ShisanCookList` | a value not stored; a number one lower |
| `ShisanCookList::scroll_back` | a number one lower; a number one higher |
| `ShisanCookList::slide_end` | a condition reversed |
| `ShisanCookList::cursor_clear` | a number one higher; a value not stored |

No session enters `ShisanCookList::first_get` or the destructor of `ShisanCookList`.

## `src/ui/assets_book/ShisanCookMenuTab.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCookMenuTab::tab_y` | a number one lower |
| `ShisanCookMenuTab::ShisanCookMenuTab` | the call to `MenuWidget::MenuWidget` left out |
| `ShisanCookMenuTab::~ShisanCookMenuTab` | a value not stored; a number one higher |
| `ShisanCookMenuTab::press` | a condition reversed |
| `ShisanCookMenuTab::init` | a number that becomes 0 (2 places); a number one lower |

No session enters the destructor of `ShisanCookMenuTab`.

## `src/ui/assets_book/ShisanInhabitantLabel.cpp`

**In the game:** with a number one lower in `ShisanInhabitantLabel::icon_build`, the Harvest Goddess has no portrait in the list.

| Function | What can change unnoticed |
|---|---|
| `ShisanInhabitantLabel::ShisanInhabitantLabel` | the call to `MenuWidget::MenuWidget` left out; a condition reversed; a value not stored |
| `ShisanInhabitantLabel::~ShisanInhabitantLabel` | a value not stored; a condition reversed; a call left out |
| `ShisanInhabitantLabel::new_icon_create` | the call to `GameState::inhabitant_new_icon_clear` left out |
| `ShisanInhabitantLabel::inhabitant_resolve` | a number that becomes 0 |
| `ShisanInhabitantLabel::icon_build` | a number one lower |

No session enters the destructor of `ShisanInhabitantLabel`.

## `src/ui/assets_book/ShisanInhabitantList.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanInhabitantList::ShisanInhabitantList` | the call to `File::close` left out; a value not stored |
| `ShisanInhabitantList::scroll_back` | the call to `ShisanInhabitantLabel::cursor_show` left out |
| `ShisanInhabitantList::slide_end` | a condition reversed |
| `ShisanInhabitantList::first_arrived` | a number one higher; a condition reversed (2 places) |

No session enters the destructor of `ShisanInhabitantList`.

## `src/ui/assets_book/ShisanMenu.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMenu::ShisanMenu` | a number one higher (2 places); a value not stored; the call to `File::close` left out |
| `ShisanMenu::~ShisanMenu` | a number one higher |
| `ShisanMenu::update` | a number that becomes 0; a number one higher |
| `ShisanMenu::page_select` | a number one higher |
| `ShisanMenu::request_page` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `ShisanMenu`.

## `src/ui/assets_book/ShisanShisanIcon.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanShisanIcon::ShisanShisanIcon` | the call to `MenuWidget::MenuWidget` left out |
| `ShisanShisanIcon::~ShisanShisanIcon` | a value not stored |
| `ShisanShisanIcon::press` | a condition reversed |
| `ShisanShisanIcon::not_touching` | a number one higher; a value not stored (2 places) |
| `ShisanShisanIcon::number_draw` | the call to `ShisanBasePart::screen_get` left out |

No session enters the destructor of `ShisanShisanIcon`.

## `src/ui/assets_book/ShisanSyukkaLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyukkaLabel::ShisanSyukkaLabel` | the call to `MenuWidget::MenuWidget` left out; a condition reversed |
| `ShisanSyukkaLabel::~ShisanSyukkaLabel` | a value not stored |
| `ShisanSyukkaLabel::update` | the call to `ShisanCursor::y_set` left out |
| `ShisanSyukkaLabel::init` | a number one higher |
| `ShisanSyukkaLabel::set_item` | the number 313 one higher; the number 313 one lower; the number 313 that becomes 0 |
| `ShisanSyukkaLabel::reset` | the call to `MenuWidget::set_y` left out; a value not stored |

No session enters the destructor of `ShisanSyukkaLabel`.

## `src/ui/assets_book/ShisanSyukkaMenu.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyukkaMenu::ShisanSyukkaMenu` | a number one higher; a value not stored |
| `ShisanSyukkaMenu::~ShisanSyukkaMenu` | a number one higher |
| `ShisanSyukkaMenu::update` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `ShisanSyukkaMenu`.

## `src/ui/assets_book/ShisanSyukkaMenuTab.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyukkaMenuTab::tab_y` | a number one lower |
| `ShisanSyukkaMenuTab::ShisanSyukkaMenuTab` | the call to `MenuWidget::MenuWidget` left out; a value not stored |
| `ShisanSyukkaMenuTab::~ShisanSyukkaMenuTab` | a value not stored |
| `ShisanSyukkaMenuTab::init` | a number that becomes 0 |
| `ShisanSyukkaMenuTab::title_release` | a number one higher (2 places); a value not stored |

No session enters the destructor of `ShisanSyukkaMenuTab`.

## `src/ui/assets_book/shisan_cursor.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCursor::ShisanCursor` | a number one higher; a value not stored; the call to `Cell::sequence_set` left out |
| `ShisanCursor::~ShisanCursor` | a value not stored; a number one higher |
| `ShisanCursor::draw` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `ShisanCursor`.

## `src/ui/assets_book/shisan_mineral_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMineralList::ShisanMineralList` | a number one lower; a condition reversed; a value not stored |
| `ShisanMineralList::scroll_forward` | a number one lower |
| `ShisanMineralList::slide_end` | a condition reversed |

No session enters the destructor of `ShisanMineralList`.

## `src/ui/assets_book/shisan_return_button.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanReturnButton::ShisanReturnButton` | the call to `MenuWidget::MenuWidget` left out; a number one higher; a number one lower; a number that becomes 0 |
| `ShisanReturnButton::not_touching` | a number one higher; a value not stored |

No session enters the destructor of `ShisanReturnButton`.

## `src/ui/assets_book/shisan_syushi_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyushiBackground::ShisanSyushiBackground` | the call to `CellSprite::set_depth` left out |
| `ShisanSyushiBackground::~ShisanSyushiBackground` | a value not stored; a number one higher |
| `ShisanSyushiBackground::update` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `ShisanSyushiBackground`.

## `src/ui/assets_book/shisan_syushi_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyushiList::ShisanSyushiList` | a value not stored |
| `ShisanSyushiList::scroll_back` | a large constant one higher |
| `ShisanSyushiList::scroll_forward` | a large constant one higher |

No session enters the destructor of `ShisanSyushiList`.

## `src/ui/assets_book/SubInhabitant.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubInhabitant::SubInhabitant` | a number that becomes 0; a value not stored; the call to `File::close` left out |
| `SubInhabitant::~SubInhabitant` | the call to `SubScreenBase::~SubScreenBase` left out |
| `SubInhabitant::vblank` | a number one higher; a condition reversed |

No session enters the destructor of `SubInhabitant`.

## `src/ui/assets_book/ShisanCookMenu.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCookMenu::ShisanCookMenu` | a number one higher |
| `ShisanCookMenu::update` | a number one higher; a number one lower; a number that becomes 0 |
| `ShisanCookMenu::course_known_recipe_check` | a number one higher (2 places); the call to `File::close` left out (2 places) |
| `ShisanCookMenu::page_arg_make` | a number one higher |

No session enters `ShisanCookMenu::cursor_clear` or the destructor of `ShisanCookMenu`.

## `src/ui/assets_book/ShisanMineralLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMineralLabel::ShisanMineralLabel` | a condition reversed; a value not stored |
| `ShisanMineralLabel::~ShisanMineralLabel` | a value not stored; a number one higher; a condition reversed |
| `ShisanMineralLabel::update` | a value not stored |
| `ShisanMineralLabel::init` | a value not stored |
| `ShisanMineralLabel::set_mineral` | a condition reversed |
| `ShisanMineralLabel::y_below_set` | a value not stored |

No session enters `ShisanMineralLabel::slide_down_begin`, `ShisanMineralLabel::y_above_set` or the destructor of
`ShisanMineralLabel`.

## `src/ui/assets_book/ShisanSyushiLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyushiLabel::~ShisanSyushiLabel` | a value not stored; a condition reversed |
| `ShisanSyushiLabel::update` | a condition reversed |
| `ShisanSyushiLabel::set_day` | a value not stored; a condition reversed (2 places); a large constant one higher; a large constant one lower |
| `ShisanSyushiLabel::y_above_set` | a value not stored |
| `ShisanSyushiLabel::y_below_set` | a value not stored |

No session enters the destructor of `ShisanSyushiLabel`.

## `src/ui/assets_book/ShisanAnimalMenu.cpp`

No session enters the destructor of `ShisanAnimalMenu`.

## `src/ui/assets_book/ShisanInhabitant.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanInhabitant::~ShisanInhabitant` | a number one higher; a number one lower; a number that becomes 0 |

No session enters the destructor of `ShisanInhabitant`.

## `src/ui/assets_book/ShisanMenuIcon.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMenuIcon::ShisanMenuIcon` | the call to `MenuWidget::MenuWidget` left out; a value not stored; a condition reversed |
| `ShisanMenuIcon::~ShisanMenuIcon` | a value not stored |
| `ShisanMenuIcon::init` | the call to `MI_CpuCopy8` left out |
| `ShisanMenuIcon::sprite_release` | a value not stored |

No session enters the destructor of `ShisanMenuIcon`.

## `src/ui/assets_book/ShisanShisan.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanShisan::ShisanShisan` | a number one higher |
| `ShisanShisan::~ShisanShisan` | a number one higher (2 places) |
| `ShisanShisan::icon_has_no_page` | a number one lower |
| `ShisanShisan::icon_page_available` | a number one lower |

No session enters the destructor of `ShisanShisan`.

## `src/ui/assets_book/SubShisanMain.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubShisanMain::SubShisanMain` | a value not stored; a condition reversed |
| `SubShisanMain::~SubShisanMain` | a value not stored (3 places); a number one higher |
| `SubShisanMain::render` | a number one lower |
| `SubShisanMain::vblank` | a condition reversed |
| `SubShisanMain::load_portraits` | a value not stored |

No session enters the destructor of `SubShisanMain`.

## `src/ui/assets_book/shisan_animal_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanAnimalBackground::ShisanAnimalBackground` | a number one higher |

## `src/ui/assets_book/ShisanAnimalLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanAnimalLabel::build_stress` | a large constant one lower; a large constant one higher |
| `ShisanAnimalLabel::y_above_set` | a value not stored |
| `ShisanAnimalLabel::set_animal` | a large constant one lower; a large constant one higher |
| `ShisanAnimalLabel::press` | the call to `sound_play` left out |
| `ShisanAnimalLabel::ShisanAnimalLabel` | the call to `MenuWidget::MenuWidget` left out; a condition reversed |
| `ShisanAnimalLabel::~ShisanAnimalLabel` | a value not stored |
| `ShisanAnimalLabel::build_pregnancy_icon` | a number one higher |

## `src/ui/assets_book/shisan_build_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanBuildBackground::ShisanBuildBackground` | the call to `CellSprite::set_depth` left out; a value not stored |

## `src/ui/assets_book/shisan_cook_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCookBackground::ShisanCookBackground` | a number one higher |

## `src/ui/assets_book/ShisanCookLabel.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanCookLabel::y_below_set` | a value not stored |
| `ShisanCookLabel::ShisanCookLabel` | the call to `MenuWidget::MenuWidget` left out; a condition reversed; a number that becomes 0 |
| `ShisanCookLabel::init` | a number that becomes 0; a number one lower |
| `ShisanCookLabel::~ShisanCookLabel` | a value not stored |
| `ShisanCookLabel::update` | a number one lower |
| `ShisanCookLabel::set_recipe` | a condition reversed |

## `src/ui/assets_book/shisan_fish_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanFishBackground::ShisanFishBackground` | a value not stored; the call to `CellSprite::set_depth` left out |

## `src/ui/assets_book/shisan_inhabitant_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanInhabitantBackground::ShisanInhabitantBackground` | the call to `CellSprite::set_depth` left out; a value not stored |

## `src/ui/assets_book/shisan_mineral_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMineralBackground::ShisanMineralBackground` | the call to `CellSprite::set_depth` left out; a value not stored |

## `src/ui/assets_book/shisan_shisan_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanShisanBackground::build_name` | a number one lower |

## `src/ui/assets_book/shisan_syukka_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyukkaBackground::init` | a number one higher |

## `src/ui/assets_book/shisan_syukka_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanSyukkaList::scroll` | a value not stored; a number one lower |
| `ShisanSyukkaList::ShisanSyukkaList` | a condition reversed; the call to `File::close` left out; the call to `ShisanListBase::ShisanListBase` left out |
| `ShisanSyukkaList::slide_end` | a value not stored; a number one higher; a condition reversed |
| `ShisanSyukkaList::scroll_forward` | the call to `ShisanSyukkaLabel::y_below_set` left out |
| `ShisanSyukkaList::first_shipped` | a number one higher |
