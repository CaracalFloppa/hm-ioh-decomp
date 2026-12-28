# Untested: Items, the rucksack and storage

What the tests of [Items, the rucksack and storage](../systems/items-and-rucksack.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/game/items/Item.cpp`

| Function | What can change unnoticed |
|---|---|
| `Item::update` | a number one higher; a large constant one lower |
| `Item::load_picture` | a number one lower |
| `Item::toss` | a value not stored; a large constant one higher |
| `Item::toss_onto` | the call to `_fgr` left out; a large constant one lower (2 places); a large constant one higher; a number one higher |
| `Item::touched` | a number one higher |
| `Item::land` | a number one higher; a value not stored |

No session enters `Item::world_depth_set` or the destructor of `Item`.

## `src/ui/rucksack/BoxBase.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxBase::BoxBase` | a value not stored (2 places) |
| `BoxBase::~BoxBase` | a value not stored; a number one higher (2 places) |
| `BoxBase::update` | a number one higher |
| `BoxBase::question_show` | a number one higher |
| `BoxBase::make_drag` | a number one higher |
| `BoxBase::gfx_load` | a number one higher (4 places) |
| `BoxBase::handle_keys` | a number one higher (3 places) |

No session enters the destructor of `BoxBase`.

## `src/ui/rucksack/BoxItem.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItem::tap` | a number one higher |
| `BoxItem::held_move_across` | a number one higher |
| `BoxItem::slot_x` | a large constant one higher |
| `BoxItem::circle_refresh` | a condition reversed; a number one higher |

No session enters the destructor of `BoxItem`.

## `src/ui/rucksack/BoxPage.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxPage::BoxPage` | the call to `ConsolePage::ConsolePage` left out |
| `BoxPage::~BoxPage` | a value not stored |
| `BoxPage::update` | a number one higher |
| `BoxPage::array_create` | a number one higher |
| `BoxPage::stack_read` | a number one higher |
| `BoxPage::stack_write` | a number one lower |

No session enters the destructor of `BoxPage`.

## `src/ui/rucksack/BoxTool.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxTool::BoxTool` | a number one higher (3 places) |
| `BoxTool::~BoxTool` | a number one higher |

No session enters the destructor of `BoxTool`.

## `src/ui/rucksack/box_trunk_storage.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxTrunkStorage::~BoxTrunkStorage` | a value not stored |
| `BoxTrunkStorage::update` | a large constant one higher; a large constant one lower |
| `BoxTrunkStorage::page_digits_create` | the call to `Cell::sequence_set` left out; a large constant one higher; a large constant one lower |
| `BoxTrunkStorage::page_digit_x` | a number one higher |

No session enters the destructor of `BoxTrunkStorage`.

## `src/ui/rucksack/BoxItemSuteki.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemSuteki::BoxItemSuteki` | a number one higher; a value not stored |
| `BoxItemSuteki::press` | a number one higher |
| `BoxItemSuteki::remove_request` | a number that becomes 0 |
| `BoxItemSuteki::bind` | a number one lower |
| `BoxItemSuteki::stack_read` | the call to `ItemStack::reset` left out; a number one higher; a number one lower; a value not stored |

No session enters the destructor of `BoxItemSuteki`.

## `src/ui/rucksack/suteki_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `SutekiBackground::~SutekiBackground` | a value not stored |

No session enters the destructor of `SutekiBackground`.

## `src/ui/rucksack/RuckItemEquip.cpp`

| Function | What can change unnoticed |
|---|---|
| `RuckItemEquip::tap` | a number one higher |
| `RuckItemEquip::held_move_across` | a number one higher (2 places); a number that becomes 0 |

No session enters the destructor of `RuckItemEquip`.

## `src/ui/rucksack/RuckButton.cpp`

| Function | What can change unnoticed |
|---|---|
| `RuckButton::RuckButton` | the call to `MenuWidget::MenuWidget` left out; a value not stored |
| `RuckButton::~RuckButton` | a value not stored |
| `RuckButton::update` | a number one lower; a number that becomes 0 |
| `RuckButton::init` | the call to `Cell::sequence_set` left out |
| `RuckButton::drop` | the call to `Cell::sequence_set` left out |
| `RuckButton::press` | a value not stored; a condition reversed |

No session enters the destructor of `RuckButton`.

## `src/ui/rucksack/ruck_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `RuckCell::RuckCell` | a value not stored |
| `RuckCell::discard` | a number one higher (4 places); a number that becomes 0 |
| `RuckCell::eat` | a number that becomes 0; a number one lower |

No session enters `RuckCell::held_move_across` or the destructor of `RuckCell`.

## `src/ui/rucksack/BoxTrunkEquip.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxTrunkEquip::BoxTrunkEquip` | a number one higher |
| `BoxTrunkEquip::~BoxTrunkEquip` | a number one higher |

No session enters the destructor of `BoxTrunkEquip`.

## `src/ui/rucksack/ruck_drag_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `RuckDragCell::RuckDragCell` | a number that becomes 0 |
| `RuckDragCell::~RuckDragCell` | a number one lower; a number that becomes 0 |
| `RuckDragCell::drag_finish` | the call to `RuckButton::drag_over` left out; a number one higher; a condition reversed |

No session enters the destructor of `RuckDragCell`.

## `src/ui/rucksack/box_drag_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxDragCell::BoxDragCell` | a number one higher (2 places); a number one lower; a number that becomes 0 |
| `BoxDragCell::~BoxDragCell` | a number one lower; a number that becomes 0 |
| `BoxDragCell::press` | a number that becomes 0 |

No session enters the destructor of `BoxDragCell`.

## `src/ui/rucksack/console_background.cpp`

| Function | What can change unnoticed |
|---|---|
| `ConsoleBackground::ConsoleBackground` | the call to `MenuWidget::MenuWidget` left out; a number one higher (2 places); the call to `CellSprite::set_depth` left out |
| `ConsoleBackground::press` | a number one higher (2 places); a number one lower; a number that becomes 0 |
| `ConsoleBackground::touch_register` | a number one higher (2 places); a number one lower |

No session enters the destructor of `ConsoleBackground`.

## `src/ui/rucksack/console_sprites.cpp`

| Function | What can change unnoticed |
|---|---|
| `console_page_skip_sprite_create` | the call to `Cell::sequence_set` left out |

## `src/ui/item_detail_base.cpp`

No session enters the destructor of `UnkClass_020688B0`.

## `src/ui/rucksack/BoxPageRuck.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxPageRuck::BoxPageRuck` | the call to `ConsolePage::ConsolePage` left out; a number one higher; a value not stored |
| `BoxPageRuck::~BoxPageRuck` | a value not stored |
| `BoxPageRuck::update` | a number one lower; a number one higher |
| `BoxPageRuck::render` | a number one higher |
| `BoxPageRuck::build_cells` | a number one lower |

No session enters the destructor of `BoxPageRuck`.

## `src/ui/rucksack/BoxTrunkRuck.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxTrunkRuck::BoxTrunkRuck` | a value not stored; a number one higher |

No session enters the destructor of `BoxTrunkRuck`.

## `src/ui/rucksack/ConsoleBase.cpp`

| Function | What can change unnoticed |
|---|---|
| `ConsoleBase::ConsoleBase` | a value not stored (2 places) |
| `ConsoleBase::~ConsoleBase` | a value not stored; a number one higher |
| `ConsoleBase::hold_all` | a condition reversed |
| `ConsoleBase::leave` | a call left out |
| `ConsoleBase::trunk_set` | a condition reversed |
| `ConsoleBase::partner_trunk_set` | a condition reversed |
| `ConsoleBase::ready_set` | a value not stored |

No session enters `ConsoleBase::make_drag` or the destructor of `ConsoleBase`.

## `src/ui/rucksack/ConsolePage.cpp`

No session enters `ConsolePage::tool_choose` or the destructor of `ConsolePage`.

## `src/ui/rucksack/ConsoleTrunk.cpp`

| Function | What can change unnoticed |
|---|---|
| `ConsoleTrunk::ConsoleTrunk` | a value not stored |
| `ConsoleTrunk::~ConsoleTrunk` | a value not stored |
| `ConsoleTrunk::find_advance` | a value not stored |
| `ConsoleTrunk::turn` | a number one higher; a value not stored |
| `ConsoleTrunk::page_select` | a number one lower |

No session enters the destructor of `ConsoleTrunk`.

## `src/ui/rucksack/console_return_button.cpp`

| Function | What can change unnoticed |
|---|---|
| `ConsoleReturnButton::ConsoleReturnButton` | the call to `MenuWidget::MenuWidget` left out |

No session enters the destructor of `ConsoleReturnButton`.

## `src/ui/rucksack/item_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `ItemCell::ItemCell` | the call to `MenuWidget::MenuWidget` left out; a value not stored; a number one lower; a condition reversed |
| `ItemCell::~ItemCell` | a value not stored |
| `ItemCell::outside` | a number one higher; a value not stored |
| `ItemCell::held_stack_drop` | a number one higher |
| `ItemCell::move_from` | a number one higher |
| `ItemCell::swap_with` | a number one higher; a call left out |
| `ItemCell::stacks_swap` | a value not stored |
| `ItemCell::take_one` | a value not stored |
| `ItemCell::take_all` | a value not stored (2 places) |
| `ItemCell::hold_end` | a number one higher |
| `ItemCell::stack_merge` | a number that becomes 0; the call to `ItemCell::count_digits_refresh` left out |
| `ItemCell::icon_build` | the call to `ItemCell::icon_release` left out; a number that becomes 0; the number 313 one higher; the number 313 one lower; the number 313 that becomes 0 |
| `ItemCell::icon_release` | a value not stored |
| `ItemCell::count_digits_are_red` | a condition reversed |
| `ItemCell::item_class_get` | a number one higher |
| `ItemCell::touch_row_create` | a number one lower |

No session enters `ItemCell::circle_set`, `ItemCell::stack_read`, `ItemCell::circle_create`, `ItemCell::stack_write`,
`ItemCell::drag_finish`, `ItemCell::tap`, `ItemCell::drop_refused` or the destructor of `ItemCell`.

## `src/ui/SubItemDetail.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubItemDetail::set_item_stack` | a value not stored |
| `SubItemDetail::build_item` | a number one higher |
| `SubItemDetail::build_upgrade_cost` | a value not stored |
| `SubItemDetail::grade_bar_draw` | a large constant one higher |
| `SubItemDetail::animal_icon_init` | a value not stored |
| `SubItemDetail::icons_submit` | a number one higher |

No session enters `SubItemDetail::vblank`, `SubItemDetail::update` or the destructor of `SubItemDetail`.

## `src/ui/rucksack/BoxSuteki.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxSuteki::BoxSuteki` | a value not stored (2 places) |
| `BoxSuteki::~BoxSuteki` | the call to `ObjectNode::operator delete` left out |
| `BoxSuteki::message_done` | the call to `brightness_fade_start` left out; a value not stored; a number one higher |
| `BoxSuteki::to_weapon` | a number one lower |
| `BoxSuteki::from_weapon` | a number one lower; a value not stored |
| `BoxSuteki::back` | a call left out |

No session enters the destructor of `BoxSuteki`.

## `src/ui/rucksack/BoxSutekiWeapon.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxSutekiWeapon::~BoxSutekiWeapon` | the call to `BoxSutekiWeapon::release` left out |
| `BoxSutekiWeapon::stack_read` | a condition reversed |
| `BoxSutekiWeapon::fitted_digits_refresh` | a large constant one higher; a large constant one lower |
| `BoxSutekiWeapon::wonderful_add` | a condition reversed; a value not stored |
| `BoxSutekiWeapon::picture_index` | a condition reversed |

No session enters the destructor of `BoxSutekiWeapon`.

## `src/ui/rucksack/suteki_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `SutekiCell::press` | a number one higher (2 places); the call to `ConsoleBase::hold_all` left out; the number 350 one lower |
| `SutekiCell::count_consume` | a number one higher |

No session enters the destructor of `SutekiCell`.

## `src/ui/rucksack/ruck.cpp`

| Function | What can change unnoticed |
|---|---|
| `Ruck::Ruck` | a number one lower |
| `Ruck::~Ruck` | a number one higher |
| `Ruck::input_enabled_set` | a number one lower (2 places); a condition reversed |
| `Ruck::discard_drop` | a number one higher; a number one lower; the call to `sound_play` left out |
| `Ruck::eat_drop` | a number one lower; the call to `sound_play` left out |

No session enters the destructor of `Ruck`.

## `src/ui/rucksack/equip_page.cpp`

| Function | What can change unnoticed |
|---|---|
| `EquipPage::EquipPage` | the call to `ConsolePage::ConsolePage` left out; a value not stored (2 places); a number one lower |
| `EquipPage::~EquipPage` | a number one higher; a number one lower; a number that becomes 0 |

No session enters `EquipPage::tool_choose` or the destructor of `EquipPage`.

## `src/ui/rucksack/item_circle.cpp`

| Function | What can change unnoticed |
|---|---|
| `Cell::rucksack_circle_play` | a condition reversed; a number one higher |
| `rucksack_slot_x` | a large constant one higher |
| `Cell::equip_circle_play` | a condition reversed; a number one higher |
| `equip_circle_sequence` | a number one lower |

## `src/ui/rucksack/ConsoleArrow.cpp`

| Function | What can change unnoticed |
|---|---|
| `ConsoleArrow::ConsoleArrow` | the call to `MenuWidget::MenuWidget` left out; a number one higher |
| `ConsoleArrow::~ConsoleArrow` | a value not stored; a call left out |
| `ConsoleArrow::update` | a number one lower |
| `ConsoleArrow::array_create` | a number one lower |
| `ConsoleArrow::init` | a condition reversed (2 places); a number one lower; the call to `Cell::sequence_set` left out |

No session enters the destructor of `ConsoleArrow`.

## `src/ui/rucksack/drag_block.cpp`

| Function | What can change unnoticed |
|---|---|
| `DragBlock::DragBlock` | the call to `ConsoleBase::hold_all` left out |
| `DragBlock::drop` | the call to `ConsoleBase::drop_held` left out; a number one higher |

No session enters the destructor of `DragBlock`.

## `src/game/items/ItemDataBase.cpp`

| Function | What can change unnoticed |
|---|---|
| `ItemDataBase::ItemDataBase` | a value not stored; the call to `File::close` left out |
| `ItemDataBase::reload` | a number one higher; the call to `File::close` left out |
| `ItemDataBase::~ItemDataBase` | the call to `Singleton<ItemDataBase>::~Singleton` left out |
| `ItemDataBase::ship_value_scaled` | a large constant one lower |
| `ItemDataBase::stamina_scaled` | a large constant one lower |
| `ItemDataBase::fullness_scaled` | a large constant one lower |
| `ItemDataBase::is_discardable` | a condition reversed |
| `Singleton<ItemDataBase>::~Singleton` | a value not stored |

No session enters the destructors of `ItemDataBase` and `Singleton<ItemDataBase>`.

## `src/game/items/item_helpers.cpp`

| Function | What can change unnoticed |
|---|---|
| `item_grade_weighted_average` | a condition reversed |

## `src/game/items/container_slots.cpp`

| Function | What can change unnoticed |
|---|---|
| `stacks_find_next` | a large constant one higher |
| `stacks_find_or_reset` | a condition reversed |

## `src/game/items/item_containers.cpp`

| Function | What can change unnoticed |
|---|---|
| `container_stack_read` | a number that becomes 0 |
| `container_stack_write` | a number that becomes 0 |
| `container_stack_clear` | a number one lower |
| `item_count_owned` | the call to `ItemStack::reset` left out |
| `item_find_in_rucksack` | the number 514 one higher; the number 514 one lower |
| `item_find_in_tool_box` | a number one higher |
| `item_find_in_toolbar` | a number one higher |

## `src/ui/rucksack/BoxItemEquip.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemEquip::~BoxItemEquip` | the call to `StorageCell::~StorageCell` left out |
| `BoxItemEquip::array_create` | a number one higher; a number one lower |

## `src/ui/rucksack/BoxItemRuck.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemRuck::~BoxItemRuck` | the call to `StorageCell::~StorageCell` left out |
| `BoxItemRuck::array_create` | a number one lower; a number one higher |

## `src/ui/rucksack/BoxItemSutekiEquip.cpp`

| Function | What can change unnoticed |
|---|---|
| `BoxItemSutekiEquip::deselect` | a number one higher; a condition reversed |

## `src/ui/rucksack/RuckItem.cpp`

| Function | What can change unnoticed |
|---|---|
| `RuckItem::tap` | a number one lower (2 places); a condition reversed; a number that becomes 0; a number one higher (6 places) |

## `src/ui/rucksack/storage_cell.cpp`

| Function | What can change unnoticed |
|---|---|
| `StorageCell::tap` | a number one higher (4 places); a number one lower (2 places) |
| `StorageCell::held_move_across` | a number that becomes 0; a number one lower; a number one higher (2 places) |
