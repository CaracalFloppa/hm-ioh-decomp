# Untested: Menus, screens and widgets

What the tests of [Menus, screens and widgets](../systems/menus.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/ui/diary/DiaryLabel.cpp`

50 of 60 sampled mutants are noticed or explained. With each of these changes the tests
still pass:

- `DiaryLabel::DiaryLabel`: the pair's labels skip `MenuWidget`'s constructor.
- `DiaryLabel::DiaryLabel`: the single label skips `MenuWidget`'s
  constructor.
- `clear` leaves the row cell unset.
- `clear` leaves the record pointer unset.
- `DiaryLabel::~DiaryLabel`: the destructor deactivates eight texts, one past the seven.
- `DiaryLabel::~DiaryLabel`: the deleting destructor does not store the vtable pointer.
- `DiaryLabel::~DiaryLabel`: the deleting destructor releases the row cell with `keep_buffers` 2 instead of
  1 (still set).
- `update` returns 0 instead of 1.
- `DiaryLabel::press`: the first press's `SEQ_TOUCH` plays on voice 3 instead of 2.
- `DiaryLabel::press`: a confirming press plays no `SEQ_DECIDE`.
- `DiaryLabel::slot_record_is_valid`: the player name's length check measures from
  the byte before the name.
- `is_saved` returns the status byte itself, the same for statuses 0 and 1.
- Every function is entered.

## `src/system/render/widget_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `WidgetList::draw_cell` | the call to `NNS_G2dPushMtx` left out; the call to `NNS_G2dScale` left out; the call to `NNS_G2dEndRendering` left out; the number 1,843 one lower; a large constant one higher; a large constant one lower; the number 1,434 one higher; a large constant that becomes 0 |
| `WidgetList::update` | a number one higher |
| `WidgetList::render` | a number one lower; a value not stored (2 places) |

No session enters the destructors of `WidgetList` and `Singleton<WidgetList>`.

## `src/ui/assets_book/ShisanMain.cpp`

| Function | What can change unnoticed |
|---|---|
| `ShisanMain::ShisanMain` | a number one lower; a value not stored (2 places) |
| `ShisanMain::~ShisanMain` | a condition reversed |
| `ShisanMain::update` | the call to `ShisanMenu::active_set` left out |
| `ShisanMain::page_build` | a number one higher; a value not stored (2 places) |
| `ShisanMain::back` | a number one higher; the call to `ShisanMenu::active_set` left out |

No session enters `ShisanMain::row_value_set`, `ShisanMain::touch_enabled_set`, `ShisanMain::request_get`,
`ShisanMain::row_index_get`, `ShisanMain::row_value_get`, `ShisanMain::panel_set`, `ShisanMain::page_arg_make` or the destructor
of `ShisanMain`.

## `src/ui/assets_book/SubBalance.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubBalance::SubBalance` | a value not stored; a condition reversed |
| `SubBalance::~SubBalance` | a number one higher; the call to `SubScreenBase::~SubScreenBase` left out |

No session enters `SubBalance::vblank`, `SubBalance::update` or the destructor of `SubBalance`.

## `src/ui/assets_book/SubMine.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubMine::SubMine` | a value not stored; a number one higher |
| `SubMine::~SubMine` | the call to `SubBgScroll::~SubBgScroll` left out; a number one lower; the call to `SubScreenBase::~SubScreenBase` left out |

No session enters `SubMine::vblank`, `SubMine::update` or the destructor of `SubMine`.

## `src/ui/diary/DiaryButton.cpp`

| Function | What can change unnoticed |
|---|---|
| `DiaryButton::DiaryButton` | the call to `MenuWidget::MenuWidget` left out |
| `DiaryButton::~DiaryButton` | a number one higher |
| `DiaryButton::update` | a number one lower |
| `DiaryButton::press` | a number that becomes 0 |
| `DiaryButton::not_touching` | a value not stored; the call to `Cell::sequence_set` left out |
| `DiaryButton::init` | a number that becomes 0 |
| `DiaryButton::text_x` | a number one lower |

No session enters the destructor of `DiaryButton`.

## `src/ui/diary/diary_message_row.cpp`

| Function | What can change unnoticed |
|---|---|
| `DiaryMessageRow::DiaryMessageRow` | the call to `Cell::sequence_set` left out; a number one higher; a number one lower; a number that becomes 0 |
| `DiaryMessageRow::~DiaryMessageRow` | a number one higher; a number one lower; a number that becomes 0 |
| `DiaryMessageRow::update` | a number one higher; a number one lower; a number that becomes 0 |
| `DiaryMessageRow::text_x` | a number one lower |

No session enters the destructor of `DiaryMessageRow`.

## `src/ui/diary/SubDiary.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubDiary::SubDiary` | a value not stored (4 places); a number one higher; the call to `File::close` left out |
| `SubDiary::~SubDiary` | a value not stored (3 places); a number one higher; the call to `SpriteScreen::~SpriteScreen` left out |
| `SubDiary::render` | a number that becomes 0; a number one lower |
| `SubDiary::build_family_icons` | a number one higher; a value not stored; the call to `sprite_obj_vram_offset_set` left out |
| `SubDiary::draw_spouse_row` | a value not stored; the number 65,535 that becomes 0 |
| `SubDiary::draw` | the call to `SubDiary::draw_horse_row` left out; a value not stored; the call to `MIi_CpuClearFast` left out; the call to `SubDiary::draw_dog_row` left out |
| `SubDiary::clear` | a number that becomes 0; the call to `MIi_CpuClearFast` left out; a value not stored |
| `SubDiary::submit_family_icons` | the call to `ObjStream::init` left out; a number that becomes 0 |
| `SubDiary::draw_child_row` | a value not stored; a condition reversed |
| `SubDiary::vblank` | a number one higher |
| `SubDiary::draw_live_save` | a number one lower |

No session enters the destructor of `SubDiary`.

## `src/ui/field/MiniMap.cpp`

| Function | What can change unnoticed |
|---|---|
| `MiniMap::draw_gauge` | a large constant one higher |
| `MiniMap::release_bg` | a number one lower |
| `MiniMap::hide_sprites` | a number one higher; the call to `MIi_CpuClearFast` left out |
| `MiniMap::init_sprites` | the call to `sprite_layer_reset` left out; a number one higher; a number one lower |
| `MiniMap::release_gfx0` | a number one higher |
| `MiniMap::update_landmarks` | a number one higher |
| `MiniMap::place_inhabitant_icons` | a number one higher |
| `MiniMap::open` | the call to `GX_SetBankForSubBG` left out; a number one lower (2 places) |
| `MiniMap::load_bg` | a number one higher (2 places) |
| `MiniMap::load_gfx` | a number one higher |

No session enters the destructor of `MiniMap`.

## `src/ui/field/PlayerEquipmentIcon.cpp`

| Function | What can change unnoticed |
|---|---|
| `PlayerEquipmentIcon::PlayerEquipmentIcon` | a value not stored |
| `PlayerEquipmentIcon::~PlayerEquipmentIcon` | the call to `PlayerEquipmentIcon::slot_teardown` left out |
| `PlayerEquipmentIcon::cells_create` | the call to `NNS_G2dSetCellAnimationSequence` left out (2 places) |
| `PlayerEquipmentIcon::slots_clear` | a value not stored; a condition reversed |
| `PlayerEquipmentIcon::slot_hit_test` | a condition reversed; a value not stored |
| `PlayerEquipmentIcon::slot_install` | a number one higher |

No session enters `PlayerEquipmentIcon::first_empty_slot` or the destructor of `PlayerEquipmentIcon`.

## `src/ui/field/PlayerMenuIcon.cpp`

Every change that a session reaches was tried here, not only a sample.

- `FieldMenuTab::FieldMenuTab(unsigned char const*)` without the comparison that chooses how the tab's place is rounded; the tab stands in the same place, at either edge.
- `PlayerMenuIcon::update()`, at the change of sides, with the condition of the new side's flag inverted; the flag then keeps what the caller left in the register, which only matters if that is 0.
- `PlayerMenuIcon::PlayerMenuIcon(FieldScene*, PlayerUser*)` with a row's memory one byte larger; the heap gives it four bytes more, for as long as the menu lives.
- `MenuRegion::~MenuRegion()`, both versions: no session enters them. Nothing calls them: the game makes only tabs and rows, whose destructors have the empty base destructor compiled in.
- `FieldMenuTab::~FieldMenuTab()` and `FieldMenuRowButton::~FieldMenuRowButton()` that destroy without deleting: only
  the test calls them. The game deletes both parts through their class, which takes the version that also frees the
  memory.
- The rounding of a part's place (`TO_FX`) has a branch for places above 0 and one for the others. At the right edge a part is always above 0 and at the left edge never, so in most of these places one of the two never runs.

## `src/ui/field/SubEvent.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubEvent::SubEvent` | a number that becomes 0; a value not stored; the call to `File::close` left out (2 places); a number one lower; a number one higher |
| `SubEvent::~SubEvent` | a number one higher; a value not stored (2 places) |

No session enters the destructor of `SubEvent`.

## `src/ui/name_entry/SubNameBirth.cpp`

- `SubNameBirth::SubNameBirth` (1 place) and `SubNameBirth::vblank` (2 places): a copy to video memory starts one byte too far.
  The copy moves two bytes at a time, and the emulator rounds the odd address down, so the picture is the same. What a DS does with
  it hasn't been tried.

No session enters the destructor of `SubNameBirth`.

## `src/ui/sprite_screen.cpp`

| Function | What can change unnoticed |
|---|---|
| `SpriteScreen::SpriteScreen` | the call to `sprite_layer_reset` left out; a number one higher (2 places); a number one lower; a number that becomes 0; the call to `MIi_CpuClearFast` left out |

No session enters the destructor of `SpriteScreen`.

## `src/ui/sub_bg_scroll.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubBgScroll::~SubBgScroll` | a number one higher; a value not stored |

No session enters the destructor of `SubBgScroll`.

## `src/ui/sub_screen_base.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubScreenBase::SubScreenBase` | the call to `GX_DisableBankForSubBG` left out; a number one higher |
| `SubScreenBase::~SubScreenBase` | a number that becomes 0; a number one higher (2 places) |
| `SubScreenBase::draw_number` | a number one lower |

No session enters the destructor of `SubScreenBase`.

## `src/ui/diary/Diary.cpp`

| Function | What can change unnoticed |
|---|---|
| `DiaryScreen::slot_load` | a value not stored |
| `DiaryScreen::field_return_request` | the call to `FieldScene::player_toolbar_rebuild` left out |
| `DiaryScreen::slot_rows_build` | a value not stored |
| `DiaryScreen::slot_header_load` | the call to `MI_CpuFill8` left out |

No session enters the destructor of `DiaryScreen`.

## `src/ui/menu_widget.cpp`

| Function | What can change unnoticed |
|---|---|
| `MenuWidget::update` | a call left out |
| `MenuWidget::release_gate` | a number one lower; a number that becomes 0 |
| `MenuWidget::touch_released` | a condition reversed (2 places); a number one lower |

No session enters `MenuWidget::render` or the destructor of `MenuWidget`.

## `src/ui/diary/diary_return_button.cpp`

| Function | What can change unnoticed |
|---|---|
| `DiaryReturnButton::DiaryReturnButton` | the call to `MenuWidget::MenuWidget` left out |
| `DiaryReturnButton::not_touching` | a number one higher; a value not stored; the call to `Cell::sequence_set` left out |

No session enters the destructor of `DiaryReturnButton`.
