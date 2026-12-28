# Untested: Text and fonts

What the tests of [Text and fonts](../systems/text-and-fonts.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/text/SubFontManager.cpp`

| Function | What can change unnoticed |
|---|---|
| `SubFontManager::SubFontManager` | a number one higher; the call to `File::close` left out |

## `src/system/text/Font.cpp`

| Function | What can change unnoticed |
|---|---|
| `Font::glyph8_lookup` | a number one higher |
| `FontFile::FontFile` | the call to `File::close` left out |
| `Font::glyph_sprite_create` | the call to `DC_FlushRange` left out; a value not stored |
| `Font::glyph_blit` | a condition reversed |
| `font_load_common` | the call to `File::close` left out |
| `font_load_index_streamed` | a value not stored |
| `font_load_index` | the call to `DC_FlushRange` left out |
| `font_unload_streamed` | the call to `File::close` left out |

No session enters the destructors of `Font` and `FontFile`.

## `src/system/text/Msg.cpp`

| Function | What can change unnoticed |
|---|---|
| `Msg::Msg` | the call to `MI_CpuFill8` left out |
| `Msg::set_waiting` | a number one higher |
| `Msg::glyph_add` | a value not stored |
| `Msg::insert_text` | a value not stored; the call to `MI_CpuFill8` left out |

No session enters the destructor of `Msg`.

## `src/system/text/MsgTalk.cpp`

| Function | What can change unnoticed |
|---|---|
| `MsgTalk::~MsgTalk` | the call to `MsgCharacter::stop` left out; a condition reversed; a value not stored |
| `MsgTalk::destroy` | a condition reversed; the call to `TextWindow::release` left out |
| `MsgTalk::stop` | the call to `TextWindow::tail_side_set` left out |
| `MsgTalk::show_window` | a number that becomes 0 |
| `MsgTalk::set_choices` | the call to `MsgSelect::reset` left out |
| `MsgTalk::show_string` | a number one higher |

## `src/system/text/MsgCharacter.cpp`

| Function | What can change unnoticed |
|---|---|
| `MsgCharacter::stop` | a condition reversed |
| `MsgCharacter::name_set` | a number one higher |
| `MsgCharacter::glyphs_free` | a number one higher |

## `src/system/text/MessageManager.cpp`

| Function | What can change unnoticed |
|---|---|
| `MessageManager::MessageManager` | a value not stored; a number one higher; the call to `MI_CpuFill8` left out |
| `MessageManager::reload_language` | a value not stored |
| `MessageManager::release_texts` | a number one higher |
| `MessageManager::create_text` | a number one higher |
| `MessageManager::slot_set` | a number one higher; a number that becomes 0 |
| `MessageManager::text_load` | a condition reversed |

No session enters the destructors of `MessageManager` and `Singleton<MessageManager>`.

## `src/system/text/MsgSelect.cpp`

| Function | What can change unnoticed |
|---|---|
| `MsgSelect::MsgSelect` | a number one lower |
| `MsgSelect::reset` | a value not stored |
| `MsgSelect::clear_items` | a value not stored |
| `MsgSelect::run` | a number that becomes 0 |
| `MsgSelect::layout` | a value not stored |
| `MsgSelect::item_hit_test` | a value not stored |
| `MsgSelect::open` | a number that becomes 0 |
| `MsgSelect::touch_update` | the call to `sound_play` left out |
| `MsgSelect::finish` | a number one higher |
| `MsgSelect::item_select` | the call to `Msg::set_visible` left out |

No session enters `MsgSelect::item_x_get` or the destructor of `MsgSelect`.

## `src/system/text/FontNode.cpp`

| Function | What can change unnoticed |
|---|---|
| `FontNode::y_move` | a condition reversed |
| `FontNode::FontNode` | a large constant one higher; a value not stored |
| `FontNode::init` | a number one higher |
| `FontNode::y_set` | a condition reversed |

## `src/system/text/text_window.cpp`

| Function | What can change unnoticed |
|---|---|
| `TextWindow::tail_visible` | a number one higher |
| `TextWindow::TextWindow` | the call to `CellSprite::set_depth` left out (2 places); a value not stored (3 places); the call to `Cell::set_depth` left out |
| `TextWindow::~TextWindow` | the call to `TextWindow::release` left out |
