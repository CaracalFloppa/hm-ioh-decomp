# Data file map

Every file in the ROM's file system: 2,957 files, 42.5 MiB. The files of one folder that are of one kind and that the same code loads share a row.

- **Holds**: the format `tools/rom_data.py` reads the files with (its page in [formats/](formats/README.md)), else the kind the extension names.
- **Members** (archives): the files inside, by kind (the member's extension, else its first bytes). BAT and SVN-BASE are no
  mistake: the developers packed a few batch files and two leftovers of their version control along with the pictures.
- **Loaded by**: the code whose string literals name the files: the function the literal is in, or a table and the functions that read it. A literal is a path, a printf pattern (`face_%03d_%02d.NCBR`), a folder or a path the code completes with a season and an extension (the maps). A file a full path names is credited to that path only; a pattern or a folder counts for the files no full path names. 2,750 of the 2,957 files are named this way; the rest are reached through names the code builds some other way, or not at all.
- **When**: the module that code is in. ARM9 code is always loaded; an overlay is loaded while its world scene runs ([systems/main-loop-and-scenes.md](systems/main-loop-and-scenes.md)).

## `dwc/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `utility.bin` | 1 | 908 KiB | [File archive (the Wi-Fi utility's): the files under their paths](formats/fs_archive.md) | 391 L, 1 CHAR, 1 PLT, 1 SRL | - | - |

## `rom/console/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `BoxSuteki.bin` | 1 | 16 KiB | [archive (XBB)](formats/xbb.md) | 11 NCBR, 10 NCLR | `BoxSuteki::BoxSuteki` (BoxSuteki.cpp); `BoxSuteki::from_weapon` (BoxSuteki.cpp); `BoxSuteki::to_weapon` (BoxSuteki.cpp) | ov002 (FieldScene) |
| `BoxTool.bin` | 1 | 46 KiB | [archive (XBB)](formats/xbb.md) | 7 NANR, 7 NCBR, 7 NCER, 7 NCLR | `BoxTool::BoxTool` (BoxTool.cpp) | ov002 (FieldScene) |
| `Cook01_Eng.bin` | 1 | 13 KiB | [archive (XBB)](formats/xbb.md) | 4 NCBR, 3 NANR, 3 NCER, 2 NCLR | `Cook::Cook` (Cook.cpp) | ov002 (FieldScene) |
| `Cook02_Eng.bin` | 1 | 38 KiB | [archive (XBB)](formats/xbb.md) | 9 NCBR, 7 NCLR, 6 NANR, 6 NCER | `s_paths` (BoxCook.cpp), read by `BoxCook::BoxCook` | ov002 (FieldScene) |
| `Diary_Eng.bin` | 1 | 24 KiB | [archive (XBB)](formats/xbb.md) | 5 NCBR, 5 NCLR, 4 NANR, 4 NCER | `DiaryScreen::DiaryScreen` (Diary.cpp) | ARM9 (always loaded) |
| `InputBirthday_US.bin` | 1 | 45 KiB | [archive (XBB)](formats/xbb.md) | 9 NCBR, 8 NCLR, 2 NANR, 2 NCER | `s_gfx_paths` (InputBirthday.cpp), read by `InputBirthday::InputBirthday` | ov002 (FieldScene) |
| `InputScreen_US.bin` | 1 | 90 KiB | [archive (XBB)](formats/xbb.md) | 12 NCBR, 3 NANR, 3 NCER, 3 NCLR | `InputScreen::InputScreen` (InputScreen.cpp) | ARM9 (always loaded) |
| `MiniLowerCow_Eng.bin` | 1 | 45 KiB | [archive (XBB)](formats/xbb.md) | 15 NCBR, 10 NCLR, 7 NANR, 7 NCER | `CowMinigame::load_gfx` (cow_minigame.cpp) | ARM9 (always loaded) |
| `MiniLowerNadenade_Eng.bin` | 1 | 19 KiB | [archive (XBB)](formats/xbb.md) | 5 NCBR, 5 NCLR, 3 NANR, 3 NCER | `NadenadeMinigame::load_gfx` (nadenade_minigame.cpp) | ARM9 (always loaded) |
| `MiniLowerSheep_Eng.bin` | 1 | 33 KiB | [archive (XBB)](formats/xbb.md) | 3 NCBR, 3 NCLR, 2 NANR, 2 NCER | `SheepMinigame::load_gfx` (sheep_minigame.cpp) | ov003 (MinigameScene) |
| `MiniMap0_US.bin`, `MiniMap1.bin` | 2 | 49 KiB | [archive (XBB)](formats/xbb.md) | 77 KNSC, 4 KNCH, 4 KNCL, 4 other, 1 KNCG | `MiniMap::load_gfx` (MiniMap.cpp) | ARM9 (always loaded) |
| `Opening.bin` | 1 | 49 KiB | [archive (XBB)](formats/xbb.md) | 1 NANR, 1 NCBR, 1 NCER, 1 NCLR, 1 XBB | `OpeningScreen::OpeningScreen` (OpeningScreen.cpp) | ARM9 (always loaded) |
| `ShisanAnimal_Eng.bin` | 1 | 74 KiB | [archive (XBB)](formats/xbb.md) | 39 NCBR, 22 NCLR, 1 NANR, 1 NCER | `s_gfx_paths` (ShisanAnimal.cpp), read by `ShisanAnimal::ShisanAnimal` | ov002 (FieldScene) |
| `ShisanCook_Eng.bin` | 1 | 51 KiB | [archive (XBB)](formats/xbb.md) | 27 NCBR, 14 NCLR, 1 NANR, 1 NCER | `s_gfx_paths` (ShisanCook.cpp), read by `ShisanCook::ShisanCook` | ov002 (FieldScene) |
| `ShisanFish_Eng.bin` | 1 | 44 KiB | [archive (XBB)](formats/xbb.md) | 6 NCBR, 3 NCLR, 1 NANR, 1 NCER | `s_gfx_paths` (ShisanFish.cpp), read by `ShisanFish::ShisanFish` | ov002 (FieldScene) |
| `ShisanInhabitant_Eng.bin` | 1 | 65 KiB | [archive (XBB)](formats/xbb.md) | 41 NCBR, 35 NCLR, 2 NANR, 2 NCER | `s_gfx_paths` (ShisanInhabitant.cpp), read by `ShisanInhabitant::ShisanInhabitant` | ov002 (FieldScene) |
| `ShisanMenu.bin` | 1 | 19 KiB | [archive (XBB)](formats/xbb.md) | 16 NCBR, 10 NCLR | `ShisanMenu::ShisanMenu` (ShisanMenu.cpp) | ov002 (FieldScene) |
| `ShisanMineral_Eng.bin` | 1 | 23 KiB | [archive (XBB)](formats/xbb.md) | 4 NCBR, 3 NCLR | `s_gfx_paths` (ShisanMineral.cpp), read by `ShisanMineral::ShisanMineral` | ov002 (FieldScene) |
| `ShisanShisan_Eng.bin` | 1 | 48 KiB | [archive (XBB)](formats/xbb.md) | 19 NCBR, 19 NCLR | `s_gfx_paths` (ShisanShisan.cpp), read by `ShisanShisan::ShisanShisan` | ov002 (FieldScene) |
| `ShisanSyukka_Eng.bin` | 1 | 71 KiB | [archive (XBB)](formats/xbb.md) | 23 NCBR, 10 NCLR, 1 NANR, 1 NCER | `s_gfx_paths` (ShisanSyukka.cpp), read by `ShisanSyukka::ShisanSyukka` | ov002 (FieldScene) |
| `*.bin` | 9 | 443 KiB | [archive (XBB)](formats/xbb.md) | 13 NCBR, 12 KNSC, 10 KNCL, 10 NCLR, 9 KNCG, 4 NANR, 4 NCER, 1 KNCE, 1 KNCH | `SubTutorial::SubTutorial` (SubTutorial.cpp) | ARM9 (always loaded) |
| `ShisanSyushi_US.bin` | 1 | 32 KiB | [archive (XBB)](formats/xbb.md) | 6 NCBR, 4 NCLR, 3 NANR, 3 NCER | `s_gfx_paths` (ShisanSyushi.cpp), read by `ShisanSyushi::ShisanSyushi` | ov002 (FieldScene) |
| `ShisanZouchiku_Eng.bin` | 1 | 31 KiB | [archive (XBB)](formats/xbb.md) | 6 NCBR, 3 NCLR, 2 NANR, 2 NCER | `s_gfx_paths` (ShisanBuild.cpp), read by `ShisanBuild::ShisanBuild` | ov002 (FieldScene) |
| `Shop_Eng.bin` | 1 | 67 KiB | [archive (XBB)](formats/xbb.md) | 11 NCBR, 8 NCLR, 7 NANR, 7 NCER | `shop_console_files` (ShopMain.cpp), read by `ShopMain::ShopMain` | ARM9 (always loaded) |
| `SubAnimal_Eng.bin` | 1 | 41 KiB | [archive (XBB)](formats/xbb.md) | 11 KNSC, 5 KNCL, 4 KNCE, 4 KNCH, 1 BAT, 1 KNCG, 1 XBB | `s_gfx_paths` (SubAnimal.cpp), read by `SubAnimal::SubAnimal` | ARM9 (always loaded) |
| `SubBalance_US.bin` | 1 | 40 KiB | [archive (XBB)](formats/xbb.md) | 9 KNSC, 1 BAT, 1 KNCG, 1 KNCL | `s_gfx_paths` (SubBalance.cpp), read by `SubBalance::SubBalance` | ARM9 (always loaded) |
| `SubCalendar.bin` | 1 | 34 KiB | [archive (XBB)](formats/xbb.md) | 1 KNCG, 1 KNCL, 1 KNSC | `SubCalendar::SubCalendar` (SubCalendar.cpp); `SubInhabitant::SubInhabitant` (SubInhabitant.cpp) | ARM9 (always loaded) |
| `SubDiary_Eng.bin` | 1 | 48 KiB | [archive (XBB)](formats/xbb.md) | 20 KNSC, 3 KNCE, 3 KNCH, 2 KNCL, 1 BAT, 1 KNCG | `sub_diary_language_files` (SubDiary.cpp), read by `SubDiary::SubDiary` | ARM9 (always loaded) |
| `SubEvent_Love.bin`, `SubEvent_Wedding.bin`, `SubEvent_YearAutumn.bin`, `SubEvent_YearSpring.bin`, `SubEvent_YearSummer.bin`, `SubEvent_YearWinter.bin` | 6 | 351 KiB | [archive (XBB)](formats/xbb.md) | 102 MAK, 12 KNCG, 12 KNSC, 6 BAT, 6 KNCL | `card_paths` (SubEvent.cpp), read by `SubEvent::SubEvent` | ARM9 (always loaded) |
| `SubEvent_Normal.bin` | 1 | 59 KiB | [archive (XBB)](formats/xbb.md) | 17 MAK, 3 KNSC, 2 KNCG, 1 BAT, 1 KNCL | `SubNameBirth::SubNameBirth` (SubNameBirth.cpp); `card_paths` (SubEvent.cpp), read by `SubEvent::SubEvent` | ARM9 (always loaded) |
| `SubExtension_Eng.bin` | 1 | 37 KiB | [archive (XBB)](formats/xbb.md) | 16 KNSC, 1 BAT, 1 KNCG, 1 KNCL | `s_gfx_paths` (SubExtension.cpp), read by `SubExtension::SubExtension` | ARM9 (always loaded) |
| `SubFishing_Eng.bin` | 1 | 37 KiB | [archive (XBB)](formats/xbb.md) | 2 KNCL, 2 KNSC, 1 BAT, 1 KNCE, 1 KNCG, 1 KNCH | `sub_fishing_resource_table` (SubFishing.cpp), read by `SubFishing::SubFishing` | ARM9 (always loaded) |
| `SubFriendList_Eng.bin` | 1 | 41 KiB | [archive (XBB)](formats/xbb.md) | 5 KNSC, 2 KNCL, 2 SVN-BASE, 1 BAT, 1 KNCE, 1 KNCG, 1 KNCH, 1 XBB | `s_paths` (SubFriendList.cpp), read by `SubFriendList::SubFriendList` | ov005 (WifiGame) |
| `SubItemDetail_Eng.bin`, `SubSuteki_Eng.bin` | 2 | 62 KiB | [archive (XBB)](formats/xbb.md) | 35 KNSC, 11 KNCL, 3 KNCE, 3 KNCH, 2 BAT, 2 KNCG | `SubItemDetail::SubItemDetail` (SubItemDetail.cpp) | ARM9 (always loaded) |
| `SubMineral_Eng.bin` | 1 | 37 KiB | [archive (XBB)](formats/xbb.md) | 2 KNSC, 1 BAT, 1 KNCG, 1 KNCL | `s_gfx_paths` (SubMine.cpp), read by `SubMine::SubMine` | ARM9 (always loaded) |
| `SubMiniCow.bin` | 1 | 201 KiB | [archive (XBB)](formats/xbb.md) | 47 KNSC, 13 KNCL, 4 KNCG, 2 MAK, 1 KNCE, 1 KNCH, 1 XBB | `gfx_paths` (SubCow.cpp), read by `SubCow::SubCow` | ARM9 (always loaded) |
| `SubMiniSheep.bin` | 1 | 193 KiB | [archive (XBB)](formats/xbb.md) | 20 KNSC, 9 KNCL, 4 KNCG, 2 MAK, 1 KNCE, 1 KNCH | `gfx_paths` (SubSheep.cpp), read by `SubSheep::SubSheep` | ARM9 (always loaded) |
| `SubNameBirth_*.bin` | 10 | 772 KiB | [archive (XBB)](formats/xbb.md) | 170 MAK, 66 KNSC, 10 BAT, 10 KNCG, 10 KNCL, 10 NCG, 3 XBB | `picture_files` (SubNameBirth.cpp), read by `SubNameBirth::SubNameBirth` | ARM9 (always loaded) |
| `SubShisan_Eng.bin` | 1 | 41 KiB | [archive (XBB)](formats/xbb.md) | 25 KNSC, 3 KNCL, 2 KNCE, 2 KNCH, 1 BAT, 1 KNCG | `asset_paths` (SubShisanMain.cpp), read by `SubShisanMain::SubShisanMain` | ARM9 (always loaded) |
| `SubVChatRoom_Eng.bin` | 1 | 55 KiB | [archive (XBB)](formats/xbb.md) | 8 KNSC, 3 KNCL, 2 KNCE, 2 KNCH, 2 SVN-BASE, 1 BAT, 1 KNCG, 1 XBB | `s_paths` (SubVChatRoom.cpp), read by `SubVChatRoom::SubVChatRoom` | ov005 (WifiGame) |
| `Title_10th.bin` | 1 | 35 KiB | [archive (XBB)](formats/xbb.md) | 1 KNCG, 1 KNCL, 1 KNSC | `TenthLogo::TenthLogo` (10thLogo.cpp) | ov004 (TitleScene) |
| `Title_Eng.bin` | 1 | 196 KiB | [archive (XBB)](formats/xbb.md) | 6 NCBR, 6 NCLR, 4 NANR, 4 NCER, 3 KNSC, 2 KNCG, 1 KNCL | `staffroll_gfx_paths` (Staffroll.cpp), read by `Staffroll::Staffroll`; `title_main_gfx_paths` (TitleMain.cpp), read by `TitleMain::TitleMain` | ARM9 (always loaded), ov004 (TitleScene) |
| `Title_Lan.bin` | 1 | 326 KiB | [archive (XBB)](formats/xbb.md) | 11 NCBR, 9 NANR, 9 NCER, 4 NCLR, 1 KNCG, 1 KNCL, 1 KNSC | `LanguageMain::LanguageMain` (LanguageMain.cpp) | ARM9 (always loaded) |
| `Title_Lic.bin` | 1 | 35 KiB | [archive (XBB)](formats/xbb.md) | 1 KNCG, 1 KNCL, 1 KNSC | `LicenseLogo::LicenseLogo` (LicenseLogo.cpp) | ARM9 (always loaded) |
| `Title_MMV.bin` | 1 | 35 KiB | [archive (XBB)](formats/xbb.md) | 1 KNCG, 1 KNCL, 1 KNSC | `MMVLogo::MMVLogo` (MMVLogo.cpp) | ov004 (TitleScene) |
| `Title_Nat.bin` | 1 | 35 KiB | [archive (XBB)](formats/xbb.md) | 1 KNCG, 1 KNCL, 1 KNSC | `NATLogo::NATLogo` (NATLogo.cpp) | ARM9 (always loaded) |
| `UpperFontPlt.bin` | 1 | 1,264 B | [archive (XBB)](formats/xbb.md) | 16 KNCL | `SubEvent::SubEvent` (SubEvent.cpp); `SubFontManager::SubFontManager` (SubFontManager.cpp) | ARM9 (always loaded) |
| `calendar.bin` | 1 | 80 KiB | [archive (XBB)](formats/xbb.md) | 46 NCBR, 36 NCLR, 1 NANR, 1 NCER | `Calendar::Calendar` (Calendar.cpp) | ov002 (FieldScene) |
| `communication_Eng.bin` | 1 | 43 KiB | [archive (XBB)](formats/xbb.md) | 6 NCBR, 5 NANR, 5 NCER, 4 NCLR | `console_bins` (WifiGame.cpp), read by `WifiGame::WifiGame`; `s_gfx_paths` (WifiInit.cpp), read by `WifiInit::WifiInit` | ov004 (TitleScene), ov005 (WifiGame) |
| `friendcode_Eng.bin` | 1 | 48 KiB | [archive (XBB)](formats/xbb.md) | 9 NCBR, 2 NCLR, 1 NANR, 1 NCER | `s_paths` (Friendcode.cpp), read by `Friendcode::Friendcode` | ov005 (WifiGame) |
| `friendlist_Eng.bin` | 1 | 33 KiB | [archive (XBB)](formats/xbb.md) | 9 NCBR, 6 NCLR, 5 NANR, 5 NCER | `s_paths` (FriendList.cpp), read by `FriendList::FriendList` | ov005 (WifiGame) |
| `ranking_Eng.bin` | 1 | 83 KiB | [archive (XBB)](formats/xbb.md) | 17 NCBR, 7 NANR, 7 NCER, 6 NCLR | `s_paths` (RankingDisp.cpp), read by `RankingDisp::RankingDisp` | ARM9 (always loaded) |
| `vchatlobby_Eng.bin` | 1 | 21 KiB | [archive (XBB)](formats/xbb.md) | 9 NCBR, 6 NCLR, 4 NANR, 4 NCER | `s_paths` (ChatLobby.cpp), read by `ChatLobby::ChatLobby` | ov005 (WifiGame) |

## `rom/cooking/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `cookstuff.bin` | 1 | 2,744 B | [Cooking: the recipes' base ingredients](formats/cooking.md) | - | `s_cookstuff_path` (CookUtil.cpp), read by `cook_recipe_slots_read` | ov002 (FieldScene) |
| `cooktopping.bin` | 1 | 11 KiB | [Cooking: the dishes' base effects and toppings](formats/cooking.md) | - | `s_cooktopping_path` (CookUtil.cpp), read by `cook_toppings_load` | ov002 (FieldScene) |

## `rom/crop/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `cropData.bin` | 1 | 962 B | [Crops: growth stages](formats/cropData.md) | - | `crop_data_load` (crop_data.cpp) | ARM9 (always loaded) |

## `rom/drop/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `dropData.bin` | 1 | 17 KiB | [Forage: what grows back on each area](formats/dropData.md) | - | `map_drop_data_load` (StructureData.cpp) | ARM9 (always loaded) |

## `rom/effect/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `*.NANR`, `*.NCBR`, `*.NCER`, `*.NCLR` | 271 | 537 KiB | [2D graphics: 69 NANR, 69 NCBR, 69 NCER, 64 NCLR](formats/nitro.md) | - | `EffectManager::build` (effect_manager.cpp); `EffectManager::create_mentalicon` (effect_manager.cpp); `EffectManager::create_water_effects` (effect_manager.cpp) | ARM9 (always loaded) |
| `FADE.*` | 2 | 666 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `FadeOverlay::create_sprite` (fade_overlay.cpp) | ARM9 (always loaded) |
| `GLITTER.*` | 4 | 1,752 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `BoxSutekiWeapon::BoxSutekiWeapon` (BoxSutekiWeapon.cpp) | ov002 (FieldScene) |
| `weather.bin` | 1 | 1,408 B | [archive (XBB)](formats/xbb.md) | 2 NANR, 2 NCER, 2 NCGR/NCBR, 2 NCLR | `EffectWeather::EffectWeather` (EffectWeather.cpp) | ARM9 (always loaded) |
| `glitter.bin` | 1 | 1,876 B | [archive (XBB)](formats/xbb.md) | 1 NANR, 1 NCBR, 1 NCER, 1 NCLR | - | - |

## `rom/face/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `face_0*.NANR`, `face_0*.NCBR`, `face_0*.NCER`, `face_0*.NCLR` | 897 | 3,244 KiB | [2D graphics: 289 NANR, 289 NCBR, 289 NCER, 30 NCLR](formats/nitro.md) | - | `s_parts` (MsgCharacter.cpp), read by `MsgCharacter::MsgCharacter`, `MsgCharacter::face_show`, `MsgCharacter::set_depth` | ARM9 (always loaded) |

## `rom/fish/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `FishDataBaseU.bin` | 1 | 1,396 B | [Fishing: the fish table](formats/FishDataBase.md) | - | `fish_database_paths` (FishDataBase.cpp), read by `FishDataBase::FishDataBase`, `FishDataBase::reload` | ARM9 (always loaded) |

## `rom/font/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `FontIndex.bin` | 1 | 177 KiB | [Font: the glyphs as a picture](formats/font.md) | - | `font_index_path` (Font.cpp), read by `font_load_index_streamed`, `font_load_index` | ARM9 (always loaded) |
| `FontIndex2.bin` | 1 | 10 KiB | [Font: the glyphs as a picture](formats/font.md) | - | `font_index2_path` (Font.cpp), read by `font_load_common` | ARM9 (always loaded) |
| `font1x2.bin`, `font2x2.bin` | 2 | 2,998 B | [Font: the glyphs' character codes](formats/font.md) | - | `font_load_common` (Font.cpp) | ARM9 (always loaded) |
| `*.NCLR` | 11 | 1,452 B | [2D graphics: 11 NCLR](formats/nitro.md) | - | `font_palette_paths` (Font.cpp), read by `font_load_common` | ARM9 (always loaded) |
| `FontIndex.bin_huff`, `FontIndex2.bin_huff` | 2 | 138 KiB | [Font: the compressed glyphs as a picture](formats/font.md) | - | - | - |
| `font_blackback_gold.*`, `font_menu_orange.*`, `font_menu_white_red.*`, `font_menu_yellow_pale.*`, `font_menu_yellow_red.*` | 5 | 450 B | [2D graphics: 5 NCLR](formats/nitro.md) | - | - | - |
| `window.kncl` | 1 | 32 B | [Palette: the colors](formats/nitro_2d.md) | - | - | - |

## `rom/item/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `ItemDataBaseU.bin` | 1 | 20 KiB | [Items: the item catalog](formats/ItemDataBase.md) | - | `item_database_filenames` (ItemDataBase.cpp), read by `ItemDataBase::ItemDataBase`, `ItemDataBase::reload` | ARM9 (always loaded) |

## `rom/maps/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `*.nsbmd`, `*.nsbta`, `*.NSBMD`, `*.NSBTA`, `*.nsbma`, `*.nsbca`, `*.NSBCA` | 130 | 3,492 KiB | [3D model and animations: 4 NSBCA, 4 NSBMA, 89 NSBMD, 33 NSBTA](formats/nitro.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.atr` | 88 | 469 KiB | [Maps: collision triangles and locators](formats/atr.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.bin` | 89 | 9,817 KiB | [map object bank](formats/map_bank.md) | 1,093 NSBMD | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.cha` | 89 | 36 KiB | [map object bank](formats/map_bank.md) | 102 NSBCA | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.dr` | 89 | 503 KiB | [map object bank](formats/map_bank.md) | 180 NSBMD | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.dra` | 89 | 72 KiB | [map object bank](formats/map_bank.md) | 180 NSBCA | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.idx` | 89 | 1,086 B | [Maps: the map objects' index](formats/map_bank.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.lot` | 88 | 250 KiB | [Maps: collision triangles and locators](formats/atr.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.ltr` | 89 | 678 KiB | [map object bank](formats/map_bank.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.mta` | 89 | 4,268 B | [map object bank](formats/map_bank.md) | - | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.txa` | 89 | 6,308 B | [map object bank](formats/map_bank.md) | 5 NSBTA | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `*.wna` | 89 | 80 KiB | [map object bank](formats/map_bank.md) | 330 NSBTP | `map_names` (map3d.cpp), read by `Map3d::Map3d` | ov002 (FieldScene) |
| `summit_area_sky_cloud.*`, `summit_area_sky_fine.*` | 2 | 231 KiB | [3D model and animations: 2 NSBMD](formats/nitro.md) | - | `SummitSky::SummitSky` (summit_sky.cpp) | ARM9 (always loaded) |
| `summit_area_sky_clouda.*`, `summit_area_sky_cloudb.*`, `summit_area_sky_cloudc.*` | 3 | 87 KiB | [3D model and animations: 3 NSBMD](formats/nitro.md) | - | `s_cloud_layers` (summit_sky.cpp), read by `SummitSky::load_layers` | ARM9 (always loaded) |
| `summit_area_sky_finea.*`, `summit_area_sky_fineb.*`, `summit_area_sky_finec.*` | 3 | 78 KiB | [3D model and animations: 3 NSBMD](formats/nitro.md) | - | `s_fine_layers` (summit_sky.cpp), read by `SummitSky::load_layers` | ARM9 (always loaded) |
| `*.nsbmd` | 88 | 161 KiB | [3D model and animations: 88 NSBMD](formats/nitro.md) | - | - | - |

## `rom/mdls/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `COW_music/COW_music_fanim.*` | 1 | 196 B | [3D model and animations: NSBTA](formats/nitro.md) | - | `fanim_path` (cow_music_node.cpp), read by `CowMusicFanim::load` | ov003 (MinigameScene) |
| `COW_music/COW_music_kanjyo.*`, `COW_music/COW_music_l.*`, `COW_music/COW_music_m.*`, `COW_music/COW_music_s.*`, `COW_music/COW_music_stop.*` | 5 | 29 KiB | [3D model and animations: 5 NSBCA](formats/nitro.md) | - | `anim_names` (cow_music_node.cpp), read by `CowMusicAnim::load` | ov003 (MinigameScene) |
| `COW_music/COW_music_model.*` | 1 | 47 KiB | [3D model and animations: NSBMD](formats/nitro.md) | - | `model_path` (cow_music_node.cpp), read by `CowMusicNode::load_model` | ov003 (MinigameScene) |
| `EFFECT/KEMURI/KEMURI.*` | 3 | 20 KiB | [3D model and animations: NSBCA, NSBMA, NSBMD](formats/nitro.md) | - | `KemuriNode::KemuriNode` (kemuri_node.cpp) | ov003 (MinigameScene) |
| `EFFECT/KIRAKIRA/KIRAKIRA.*` | 3 | 11 KiB | [3D model and animations: NSBCA, NSBMA, NSBMD](formats/nitro.md) | - | `kirakira_files` (looping_effect_node.cpp), read by `KirakiraNode::KirakiraNode` | ov003 (MinigameScene) |
| `EFFECT/ONPU_HEART/ONPU_blue.*`, `EFFECT/ONPU_HEART/ONPU_green.*`, `EFFECT/ONPU_HEART/ONPU_orange.*`, `EFFECT/ONPU_HEART/ONPU_pink.*`, `EFFECT/ONPU_HEART/ONPU_purple.*`, `EFFECT/ONPU_HEART/ONPU_yellow.*` | 6 | 28 KiB | [3D model and animations: 6 NSBMD](formats/nitro.md) | - | `onpu_models` (looping_effect_node.cpp), read by `OnpuNode::OnpuNode` | ov003 (MinigameScene) |
| `EFFECT/ONPU_HEART/ONPU_green_a.*` | 1 | 368 B | [3D model and animations: NSBCA](formats/nitro.md) | - | `onpu_anm` (looping_effect_node.cpp), read by `OnpuNode::OnpuNode` | ov003 (MinigameScene) |
| `EFFECT/ONPU_HEART/heart_an.*` | 3 | 5,296 B | [3D model and animations: NSBCA, NSBMA, NSBMD](formats/nitro.md) | - | `heart_files` (looping_effect_node.cpp), read by `HeartNode::HeartNode` | ov003 (MinigameScene) |
| `SHEEP_wool/SHEEP_wool_model.*`, `SHEEP_wool/SHEEP_wool_run.*`, `SHEEP_wool/fanim.*` | 3 | 71 KiB | [3D model and animations: NSBCA, NSBMD, NSBTA](formats/nitro.md) | - | `SheepNode::load_model` (sheep_node.cpp) | ov003 (MinigameScene) |
| `SHEEP_wool/SHEEP_wool_wool.*` | 1 | 2,708 B | [3D model and animations: NSBMD](formats/nitro.md) | - | `SheepWoolNode::SheepWoolNode` (sheep_wool_node.cpp) | ov003 (MinigameScene) |
| `EFFECT/KEMURI/test_kemuri.*` | 3 | 20 KiB | [3D model and animations: NSBCA, NSBMA, NSBMD](formats/nitro.md) | - | - | - |
| `EFFECT/KIRAKIRA/star_test.*` | 3 | 15 KiB | [3D model and animations: NSBCA, NSBMA, NSBMD](formats/nitro.md) | - | - | - |
| `EFFECT/ONPU_HEART/ONPU_green_a.*`, `EFFECT/ONPU_HEART/heart.*` | 2 | 9,544 B | [3D model and animations: 2 NSBMD](formats/nitro.md) | - | - | - |
| `NADENADE/COW/cheek.*`, `NADENADE/COW/fanim.*`, `NADENADE/COW/kanjyo.*`, `NADENADE/COW/model.*`, `NADENADE/COW/naki.*`, `NADENADE/COW/sitdown.*`, `NADENADE/COW/sitdown_stop.*`, `NADENADE/COW/stop.*` | 8 | 89 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/COW_S/cheek.*`, `NADENADE/COW_S/fanim.*`, `NADENADE/COW_S/kanjyo.*`, `NADENADE/COW_S/model.*`, `NADENADE/COW_S/naki.*`, `NADENADE/COW_S/sitdown.*`, `NADENADE/COW_S/sitdown_stop.*`, `NADENADE/COW_S/stop.*` | 8 | 71 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/DOG/cheek.*`, `NADENADE/DOG/fanim.*`, `NADENADE/DOG/kanjyo.*`, `NADENADE/DOG/mimitare.*`, `NADENADE/DOG/model.*`, `NADENADE/DOG/sitdown.*`, `NADENADE/DOG/sitdown_stop.*`, `NADENADE/DOG/stop.*` | 8 | 88 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/HIYOKO/cheek.*`, `NADENADE/HIYOKO/fanim.*`, `NADENADE/HIYOKO/habataki.*`, `NADENADE/HIYOKO/model.*`, `NADENADE/HIYOKO/naki.*`, `NADENADE/HIYOKO/sitdown.*`, `NADENADE/HIYOKO/sitdown_stop.*`, `NADENADE/HIYOKO/stop.*` | 8 | 45 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/HORSE/buruburu.*`, `NADENADE/HORSE/cheek.*`, `NADENADE/HORSE/fanim.*`, `NADENADE/HORSE/furimuki.*`, `NADENADE/HORSE/kanjyo.*`, `NADENADE/HORSE/model.*`, `NADENADE/HORSE/stop.*` | 7 | 93 KiB | [3D model and animations: 4 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/LAMB/cheek.*`, `NADENADE/LAMB/fanim.*`, `NADENADE/LAMB/kanjyo.*`, `NADENADE/LAMB/model.*`, `NADENADE/LAMB/naki.*`, `NADENADE/LAMB/sitdown.*`, `NADENADE/LAMB/sitdown_stop.*`, `NADENADE/LAMB/stop.*` | 8 | 49 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/NIWA/cheek.*`, `NADENADE/NIWA/fanim.*`, `NADENADE/NIWA/habataki.*`, `NADENADE/NIWA/model.*`, `NADENADE/NIWA/naki.*`, `NADENADE/NIWA/sitdown.*`, `NADENADE/NIWA/sitdown_stop.*`, `NADENADE/NIWA/stop.*` | 8 | 46 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/SHEEP_a/cheek.*`, `NADENADE/SHEEP_a/fanim.*`, `NADENADE/SHEEP_a/kanjyo.*`, `NADENADE/SHEEP_a/model.*`, `NADENADE/SHEEP_a/naki.*`, `NADENADE/SHEEP_a/sitdown.*`, `NADENADE/SHEEP_a/sitdown_stop.*`, `NADENADE/SHEEP_a/stop.*` | 8 | 53 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |
| `NADENADE/SHEEP_b/cheek.*`, `NADENADE/SHEEP_b/fanim.*`, `NADENADE/SHEEP_b/kanjyo.*`, `NADENADE/SHEEP_b/model.*`, `NADENADE/SHEEP_b/naki.*`, `NADENADE/SHEEP_b/sitdown.*`, `NADENADE/SHEEP_b/sitdown_stop.*`, `NADENADE/SHEEP_b/stop.*` | 8 | 55 KiB | [3D model and animations: 5 NSBCA, NSBMA, NSBMD, NSBTA](formats/nitro.md) | - | - | - |

## `rom/mes/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `Choice_window.*`, `Choice_window_red.*` | 2 | 1,104 B | [2D graphics: 2 NCLR](formats/nitro.md) | - | `s_window_palettes` (MsgSelect.cpp), read by `MsgSelect::frame_create` | ARM9 (always loaded) |
| `Choice_window00.*`, `Choice_window01.*` | 2 | 8,320 B | [2D graphics: 2 NCBR](formats/nitro.md) | - | `s_window_cells` (MsgSelect.cpp), read by `MsgSelect::frame_create` | ARM9 (always loaded) |
| `MessageDataUS.bin` | 1 | 705 KiB | [Text: the message bank](formats/MessageData.md) | - | `s_message_file_paths` (MessageManager.cpp), read by `MessageManager::MessageManager`, `MessageManager::reload_language` | ARM9 (always loaded) |
| `heart.*`, `name_window.*` | 7 | 15 KiB | [2D graphics: 2 NANR, 2 NCBR, 2 NCER, NCLR](formats/nitro.md) | - | `s_parts` (MsgCharacter.cpp), read by `MsgCharacter::MsgCharacter`, `MsgCharacter::face_show`, `MsgCharacter::set_depth` | ARM9 (always loaded) |
| `messe_window00.*`, `messe_window01.*`, `messe_window_skip.*` | 6 | 9,534 B | [2D graphics: NANR, 3 NCBR, NCER, NCLR](formats/nitro.md) | - | `s_parts` (text_window.cpp), read by `TextWindow::TextWindow`, `TextWindow::set_depth`, `TextWindow::tail_side_set` | ARM9 (always loaded) |
| `window.*` | 1 | 552 B | [2D graphics: NCLR](formats/nitro.md) | - | `s_parts` (MsgCharacter.cpp), read by `MsgCharacter::MsgCharacter`, `MsgCharacter::face_show`, `MsgCharacter::set_depth`; `s_parts` (text_window.cpp), read by `TextWindow::TextWindow`, `TextWindow::set_depth`, `TextWindow::tail_side_set` | ARM9 (always loaded) |
| `ItemMessage.bin` | 1 | 19 KiB | [Text: the Japanese item text](formats/MessageData.md) | - | - | - |

## `rom/mine/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `mine_break.bin` | 1 | 1,120 B | [Mine: the floor rolls](formats/mine.md) | - | `mine_table_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `mine_bury.bin` | 1 | 368 B | [Mine: the floor rolls](formats/mine.md) | - | `mine_table_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `mine_rock.bin` | 1 | 56 B | [Mine: the floor rolls](formats/mine.md) | - | `mine_table_load` (mine_tables.cpp) | ARM9 (always loaded) |

## `rom/pics/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `GROUND_OBJECT/BUD.*`, `GROUND_OBJECT/FRUIT_TREE_1.*`, `GROUND_OBJECT/FRUIT_TREE_2.*`, `GROUND_OBJECT/SNOW_BUD.*`, `GROUND_OBJECT/SNOW_FRUIT_TREE_1.*`, `GROUND_OBJECT/SNOW_FRUIT_TREE_2.*` | 6 | 21 KiB | [2D graphics: 6 NCBR](formats/nitro.md) | - | `tree_growth_ncbr_paths` (crop_data.cpp), read by `tree_growth_sprite_create` | ARM9 (always loaded) |
| `GROUND_OBJECT/BUD.*`, `GROUND_OBJECT/FRUIT_TREE.*`, `GROUND_OBJECT/SNOW_BUD.*`, `GROUND_OBJECT/SNOW_FRUIT_TREE.*` | 4 | 2,208 B | [2D graphics: 4 NCLR](formats/nitro.md) | - | `tree_growth_nclr_paths` (crop_data.cpp), read by `tree_growth_sprite_create` | ARM9 (always loaded) |
| `GROUND_OBJECT/CROPS_DEAD.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `dead_crop_sprite_create` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/GRASS_GROWTH.*`, `GROUND_OBJECT/GRASS_GROWTH1.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `grass_sprite_create` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/ITA.*`, `GROUND_OBJECT/PLOW_GROUND.*`, `GROUND_OBJECT/PLOW_RICE_FIELD.*`, `GROUND_OBJECT/PLOW_WATER_GROUND.*` | 8 | 4,512 B | [2D graphics: 4 NCBR, 4 NCLR](formats/nitro.md) | - | `Ground::Ground` (ground.cpp) | ov002 (FieldScene) |
| `GROUND_OBJECT/ITA2.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `ToolRangeGrid::ToolRangeGrid` (tool_range_grid.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/MUSHROOM_S_TIMBER_MATERIAL.*`, `GROUND_OBJECT/MUSHROOM_S_W_TIMBER_MATERIAL.*`, `GROUND_OBJECT/MUSHROOM_TIMBER_MATERIAL.*`, `GROUND_OBJECT/MUSHROOM_W_TIMBER_MATERIAL.*` | 8 | 4,512 B | [2D graphics: 4 NCBR, 4 NCLR](formats/nitro.md) | - | `Ground::ground_init` (ground.cpp) | ov002 (FieldScene) |
| `GROUND_OBJECT/ORE_DIG_GROUND.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `mine_ore_dig_sprite_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/ORE_HOLE.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `mine_ore_hole_sprite_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/ORE_LADDER.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `mine_ore_ladder_sprite_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/ORE_STEP.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `mine_ore_step_sprite_load` (mine_tables.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/ORE_STONE.*` | 1 | 576 B | [2D graphics: NCBR](formats/nitro.md) | - | `ore_stone_ncbr_path` (ground_object.cpp), read by `GroundObject::mine_rock_sprite_create` | ARM9 (always loaded) |
| `GROUND_OBJECT/ORE_STONE.*` | 1 | 552 B | [2D graphics: NCLR](formats/nitro.md) | - | `ore_stone_nclr_path` (ground_object.cpp), read by `GroundObject::mine_rock_sprite_create` | ARM9 (always loaded) |
| `GROUND_OBJECT/RICE_DEAD.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `dead_rice_sprite_create` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/RICE_SEED.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `rice_seed_sprite_create` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/SEED.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `seed_sprite_create` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/autumnNCBR.xbb`, `GROUND_OBJECT/springNCBR.xbb`, `GROUND_OBJECT/summerNCBR.xbb` | 3 | 31 KiB | [archive (XBB)](formats/xbb.md) | 44 NCBR | `crop_season_ncbr_paths` (crop_data.cpp), read by `crop_season_gfx_load` | ARM9 (always loaded) |
| `GROUND_OBJECT/autumnNCLR.xbb`, `GROUND_OBJECT/springNCLR.xbb`, `GROUND_OBJECT/summerNCLR.xbb` | 3 | 15 KiB | [archive (XBB)](formats/xbb.md) | 44 NCLR | `crop_season_nclr_paths` (crop_data.cpp), read by `crop_season_gfx_load` | ARM9 (always loaded) |
| `GROUND_OBJECT/breakNCBR.xbb`, `GROUND_OBJECT/breakNCLR.xbb` | 2 | 30 KiB | [archive (XBB)](formats/xbb.md) | 22 NCBR, 22 NCLR | `ground_object_break_gfx_load` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/kinokoNCBR.xbb`, `GROUND_OBJECT/kinokoNCLR.xbb` | 2 | 7,968 B | [archive (XBB)](formats/xbb.md) | 9 NCBR, 9 NCLR | `ground_object_mushroom_gfx_load` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/othersNCBR.xbb`, `GROUND_OBJECT/othersNCLR.xbb` | 2 | 51 KiB | [archive (XBB)](formats/xbb.md) | 46 NCBR, 46 NCLR | `ground_object_others_gfx_load` (crop_data.cpp) | ARM9 (always loaded) |
| `GROUND_OBJECT/treeNCBR.xbb`, `GROUND_OBJECT/treeNCLR.xbb` | 2 | 35 KiB | [archive (XBB)](formats/xbb.md) | 35 NCBR, 35 NCLR | `ground_object_tree_gfx_load` (crop_data.cpp) | ARM9 (always loaded) |
| `char/animal/*.xbb` | 32 | 477 KiB | [archive (XBB)](formats/xbb.md) | 78 NANR, 78 NCBR, 78 NCER, 34 NCLR | `animal_sprite_dir` (actor_shadow.cpp), read by `AnimalActorBase::sprite_load` (animal_behavior.cpp), `AnimalActorBase::shadow_load` (animal_behavior.cpp) | ARM9 (always loaded) |
| `char/boy/boy*.xbb` | 18 | 750 KiB | [archive (XBB)](formats/xbb.md) | 61 LZ-compressed, 61 NANR, 61 NCER, 19 NCLR | `player_motion_boy_paths` (PlayerMotion.cpp), read by `PlayerMotion::PlayerMotion`, `PlayerMotion::motion_file_open` | ARM9 (always loaded) |
| `char/category/*.xbb` | 10 | 272 KiB | [archive (XBB)](formats/xbb.md) | 70 NCLR, 20 NANR, 20 NCBR, 20 NCER | `s_npc_dirs` (Inhabitant.cpp), read by `Inhabitant::build_model` | ov002 (FieldScene) |
| `char/girl/girl*.xbb` | 18 | 724 KiB | [archive (XBB)](formats/xbb.md) | 61 LZ-compressed, 61 NANR, 61 NCER, 18 NCLR | `player_motion_girl_paths` (PlayerMotion.cpp), read by `PlayerMotion::PlayerMotion`, `PlayerMotion::motion_file_open` | ARM9 (always loaded) |
| `char/inhabitant/*.xbb` | 86 | 2,982 KiB | [archive (XBB)](formats/xbb.md) | 234 NANR, 234 NCBR, 234 NCER, 98 NCLR | `s_npc_dirs` (Inhabitant.cpp), read by `Inhabitant::build_model` | ov002 (FieldScene) |
| `console/bin/bg00.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `WifiGame::WifiGame` (WifiGame.cpp); `console_bg_sprite_create` (console_sprites.cpp) | ARM9 (always loaded), ov005 (WifiGame) |
| `console/bin/bg10.*` | 2 | 1,128 B | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `ConsoleBackground::ConsoleBackground` (console_background.cpp) | ov002 (FieldScene) |
| `console/bin/button_dustbox.*`, `console/bin/button_eat.*` | 7 | 3,256 B | [2D graphics: 2 NANR, 2 NCBR, 2 NCER, NCLR](formats/nitro.md) | - | `RuckButton::init` (RuckButton.cpp) | ov002 (FieldScene) |
| `console/bin/choice_circle.*` | 4 | 1,928 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `ConsoleBase::ConsoleBase` (ConsoleBase.cpp) | ov002 (FieldScene) |
| `console/bin/count_00.*` | 4 | 2,940 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `console_page_digit_sprite` (console_sprites.cpp) | ARM9 (always loaded) |
| `console/bin/count_01.*` | 4 | 4,756 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `console_count_digit_sprite` (console_sprites.cpp) | ARM9 (always loaded) |
| `console/bin/equip_circle.*` | 4 | 3,478 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `equip_circle_create` (item_circle.cpp) | ov002 (FieldScene) |
| `console/bin/equip_rucksack00.*`, `console/bin/equip_rucksack00_Eng.*` | 2 | 17 KiB | [2D graphics: NCBR, NCLR](formats/nitro.md) | - | `equip_rucksack_sprite_create` (console_sprites.cpp) | ARM9 (always loaded) |
| `console/bin/page_skip.*` | 4 | 1,536 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `ConsoleArrow::init` (ConsoleArrow.cpp) | ov002 (FieldScene) |
| `console/bin/page_skip_tate.*` | 4 | 1,536 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `console_page_skip_sprite_create` (console_sprites.cpp) | ARM9 (always loaded) |
| `console/bin/return_button.*` | 1 | 552 B | [2D graphics: NCLR](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `WifiGame::WifiGame` (WifiGame.cpp); `console_return_button_sprite_create` (console_sprites.cpp) | ARM9 (always loaded), ov005 (WifiGame) |
| `console/bin/return_button_Eng.*` | 1 | 162 B | [2D graphics: NANR](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `console_return_button_sprite_create` (console_sprites.cpp); `return_button_anims` (WifiGame.cpp), read by `WifiGame::WifiGame` | ARM9 (always loaded), ov005 (WifiGame) |
| `console/bin/return_button_Eng.*` | 1 | 816 B | [2D graphics: NCBR](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `console_return_button_sprite_create` (console_sprites.cpp); `return_button_tiles` (WifiGame.cpp), read by `WifiGame::WifiGame` | ARM9 (always loaded), ov005 (WifiGame) |
| `console/bin/return_button_Eng.*` | 1 | 138 B | [2D graphics: NCER](formats/nitro.md) | - | `ShopMain::widgets_create` (ShopMain.cpp); `console_return_button_sprite_create` (console_sprites.cpp); `return_button_cells` (WifiGame.cpp), read by `WifiGame::WifiGame` | ARM9 (always loaded), ov005 (WifiGame) |
| `console/bin/rucksack_circle.*` | 4 | 1,976 B | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | `rucksack_circle_create` (item_circle.cpp) | ov002 (FieldScene) |
| `console/bin/title_reizouko_Eng.*` | 1 | 2,112 B | [2D graphics: NCBR](formats/nitro.md) | - | `s_titles` (BoxTrunkCook.cpp), read by `BoxTrunkCook::BoxTrunkCook` | ov002 (FieldScene) |
| `console/bin/title_soubi_Eng.*` | 1 | 2,112 B | [2D graphics: NCBR](formats/nitro.md) | - | `console_equip_title_sprite_create` (console_sprites.cpp) | ARM9 (always loaded) |
| `console/bin/under_title00.*` | 1 | 552 B | [2D graphics: NCLR](formats/nitro.md) | - | `BoxTrunkCook::BoxTrunkCook` (BoxTrunkCook.cpp); `BoxTrunkStorage::BoxTrunkStorage` (box_trunk_storage.cpp); `SutekiBackground::SutekiBackground` (suteki_background.cpp); `console_equip_title_sprite_create` (console_sprites.cpp); `console_under_title_sprite_create` (console_sprites.cpp) | ARM9 (always loaded), ov002 (FieldScene) |
| `console/bin/under_title00_Eng.*` | 1 | 2,112 B | [2D graphics: NCBR](formats/nitro.md) | - | `BoxTrunkStorage::title_name` (box_trunk_storage.cpp); `console_under_title_sprite_create` (console_sprites.cpp) | ARM9 (always loaded), ov002 (FieldScene) |
| `console/bin/under_title06_Eng.*` | 1 | 2,112 B | [2D graphics: NCBR](formats/nitro.md) | - | `s_titles` (suteki_background.cpp), read by `SutekiBackground::SutekiBackground` | ov002 (FieldScene) |
| `equipment_icon/equipment_icon.bin` | 1 | 7,752 B | [archive (XBB)](formats/xbb.md) | 2 NANR, 2 NCER, 2 NCGR/NCBR, 2 NCLR | `PlayerEquipmentIcon::cells_create` (PlayerEquipmentIcon.cpp) | ARM9 (always loaded) |
| `item/item.bin` | 1 | 442 KiB | [resource bank](formats/bank.md) | 398 NCGR/NCBR, 398 NCLR | `ConsoleBase::ConsoleBase` (ConsoleBase.cpp); `Egg::load` (Egg.cpp); `Item::Item` (Item.cpp); `PlayerEquipmentIcon::slot_install` (PlayerEquipmentIcon.cpp); `ShisanAnimal::ShisanAnimal` (ShisanAnimal.cpp); `ShisanCook::ShisanCook` (ShisanCook.cpp); `ShisanCookMenu::ShisanCookMenu` (ShisanCookMenu.cpp); `ShisanFish::ShisanFish` (ShisanFish.cpp); `ShisanMineral::ShisanMineral` (ShisanMineral.cpp); `ShisanSyukkaMenu::ShisanSyukkaMenu` (ShisanSyukkaMenu.cpp); `ShopMain::widgets_create` (ShopMain.cpp); `ShopMainMenu::ShopMainMenu` (ShopMainMenu.cpp); `Structure::load` (Structure.cpp); `SubRecipe::show_recipe` (SubRecipe.cpp) | ARM9 (always loaded), ov002 (FieldScene) |
| `menu_icon/menu_icon_Eng.bin` | 1 | 17 KiB | [archive (XBB)](formats/xbb.md) | 4 NANR, 4 NCER, 4 NCGR/NCBR, 4 NCLR | `PlayerMenuIcon::load_gfx` (PlayerMenuIcon.cpp) | ARM9 (always loaded) |
| `char/MENTALICON.*` | 4 | 15 KiB | [2D graphics: NANR, NCBR, NCER, NCLR](formats/nitro.md) | - | - | - |
| `console/bin/*.NCBR`, `console/bin/*.NANR`, `console/bin/*.NCER`, `console/bin/*.NCLR` | 16 | 31 KiB | [2D graphics: 3 NANR, 9 NCBR, 3 NCER, NCLR](formats/nitro.md) | - | - | - |
| `console/bin/*.h` | 9 | 5,758 B | [Text: the file as it is](formats/README.md) | - | - | - |

## `rom/properties/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `BIG_ROCK.*`, `GOSHINTAI.*`, `TURIZAO.*` | 12 | 6,018 B | [2D graphics: 3 NANR, 3 NCBR, 3 NCER, 3 NCLR](formats/nitro.md) | - | `Properties::create_row` (Properties.cpp) | ARM9 (always loaded) |

## `rom/schedule/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `action_pattern.xbb` | 1 | 3,072 B | [Inhabitants: action patterns](formats/action_pattern.md) | - | `s_archive` (ActionPattern.cpp), read by `ActionPattern::load` | ARM9 (always loaded) |
| `schedule.xbb` | 1 | 42 KiB | [Inhabitants: daily schedules](formats/schedule.md) | - | `npc_schedule_archive_path` (schedule.cpp), read by `ScheduleLoader::schedules_load` | ARM9 (always loaded) |
| `appear/appear.xbb` | 1 | 4,096 B | [Inhabitants: when they appear](formats/appear.md) | - | `appear_schedule_archive_path` (AppearData.cpp), read by `AppearData::load` | ARM9 (always loaded) |
| `build/build.xbb` | 1 | 768 B | [Development: the building schedule](formats/build.md) | - | `s_build_path` (BuildSchedule.cpp), read by `BuildSchedule::load` | ARM9 (always loaded) |

## `rom/script/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `Script.bin` | 1 | 1,769 KiB | [resource bank](formats/bank.md) | 889 RIFF chunk, 1 other | `DSFarmScriptPlayer::DSFarmScriptPlayer` (DSFarmScriptPlayer.cpp) | ARM9 (always loaded) |

## `rom/shisan/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `cookdessert.bin`, `cookhorsdoeuvre.bin`, `cookmain.bin`, `cookother.bin`, `cooksalad.bin`, `cooksoup.bin` | 6 | 402 B | [Assets book: its lists](formats/shisan_list.md) | - | `s_course_files` (ShisanCookMenu.cpp), read by `ShisanCookMenu::course_known_recipe_check`, `ShisanCookMenu::course_path_get` | ov002 (FieldScene) |
| `inhabitant.bin` | 1 | 198 B | [Assets book: its lists](formats/shisan_list.md) | - | `ShisanInhabitantList::ShisanInhabitantList` (ShisanInhabitantList.cpp) | ov002 (FieldScene) |
| `mineral.bin` | 1 | 44 B | [Assets book: its lists](formats/shisan_list.md) | - | `ShisanMineralList::ShisanMineralList` (shisan_mineral_list.cpp) | ov002 (FieldScene) |
| `syukkaanimal.bin`, `syukkacook.bin`, `syukkacrop.bin`, `syukkafish.bin`, `syukkaore.bin`, `syukkaother.bin` | 6 | 636 B | [Assets book: its lists](formats/shisan_list.md) | - | `s_files` (shisan_syukka_list.cpp), read by `ShisanSyukkaList::ShisanSyukkaList` | ov002 (FieldScene) |

## `rom/shop/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `ShopEnlargeMenuU.bin` | 1 | 2,704 B | [Shops: the enlargements](formats/shop_menus.md) | - | `shop_enlarge_menu_files` (ShopMain.cpp), read by `ShopMain::ShopMain` | ARM9 (always loaded) |
| `ShopMainMenuU.bin` | 1 | 9,172 B | [Shops: the stock lines](formats/shop_menus.md) | - | `shop_main_menu_files` (ShopMain.cpp), read by `ShopMain::ShopMain` | ARM9 (always loaded) |

## `rom/sound/`

| Files | Count | Size | Holds | Members | Loaded by | When |
|---|---|---|---|---|---|---|
| `sound_data.sdat` | 1 | 8,612 KiB | [Sound archive: the sequences, banks, wave archives and streams, by label](formats/sdat.md) | 70 SSEQ, 59 STRM, 32 SBNK, 32 SWAR | `GameApp::GameApp` (FarmMain.cpp) | ARM9 (always loaded) |

## Files the code names that this ROM does not carry

Most are other languages' versions of a file: the code keeps one path per language.

| Folder | Count | Files |
|---|---|---|
| `rom/console/` | 148 | `Cook01_Fre.bin`, `Cook01_Ger.bin`, `Cook01_Ita.bin`, `Cook01_Spa.bin`, `Cook02_Fre.bin`, `Cook02_Ger.bin`, `Cook02_Ita.bin`, `Cook02_Spa.bin`, `Diary_Fre.bin`, `Diary_Ger.bin`, `Diary_Ita.bin`, `Diary_Spa.bin`, `InputBirthday_Fre.bin`, `InputBirthday_Ger.bin`, `InputBirthday_Ita.bin`, `InputBirthday_Spa.bin`, `MiniLowerCow_Fre.bin`, `MiniLowerCow_Ger.bin`, `MiniLowerCow_Ita.bin`, `MiniLowerCow_Spa.bin`, `MiniLowerNadenade_Fre.bin`, `MiniLowerNadenade_Ger.bin`, `MiniLowerNadenade_Ita.bin`, `MiniLowerNadenade_Spa.bin`, `MiniLowerSheep_Fre.bin`, `MiniLowerSheep_Ger.bin`, `MiniLowerSheep_Ita.bin`, `MiniLowerSheep_Spa.bin`, `MiniMap0_Fre.bin`, `MiniMap0_Ger.bin`, `MiniMap0_Ita.bin`, `MiniMap0_Spa.bin`, `ShisanAnimal_Fre.bin`, `ShisanAnimal_Ger.bin`, `ShisanAnimal_Ita.bin`, `ShisanAnimal_Spa.bin`, `ShisanCook_Fre.bin`, `ShisanCook_Ger.bin`, `ShisanCook_Ita.bin`, `ShisanCook_Spa.bin`, `ShisanFish_Fre.bin`, `ShisanFish_Ger.bin`, `ShisanFish_Ita.bin`, `ShisanFish_Spa.bin`, `ShisanInhabitant_Fre.bin`, `ShisanInhabitant_Ger.bin`, `ShisanInhabitant_Ita.bin`, `ShisanInhabitant_Spa.bin`, `ShisanMineral_Fre.bin`, `ShisanMineral_Ger.bin`, `ShisanMineral_Ita.bin`, `ShisanMineral_Spa.bin`, `ShisanShisan_Fre.bin`, `ShisanShisan_Ger.bin`, `ShisanShisan_Ita.bin`, `ShisanShisan_Spa.bin`, `ShisanSyukka_Fre.bin`, `ShisanSyukka_Ger.bin`, `ShisanSyukka_Ita.bin`, `ShisanSyukka_Spa.bin`, `ShisanSyushi_Fre.bin`, `ShisanSyushi_Ger.bin`, `ShisanSyushi_Ita.bin`, `ShisanSyushi_Spa.bin`, `ShisanZouchiku_Fre.bin`, `ShisanZouchiku_Ger.bin`, `ShisanZouchiku_Ita.bin`, `ShisanZouchiku_Spa.bin`, `Shop_Fre.bin`, `Shop_Ger.bin`, `Shop_Ita.bin`, `Shop_Spa.bin`, `SubAnimal_Fre.bin`, `SubAnimal_Ger.bin`, `SubAnimal_Ita.bin`, `SubAnimal_Spa.bin`, `SubBalance_Fre.bin`, `SubBalance_Ger.bin`, `SubBalance_Ita.bin`, `SubBalance_Spa.bin`, `SubDiary_Fre.bin`, `SubDiary_Ger.bin`, `SubDiary_Ita.bin`, `SubDiary_Spa.bin`, `SubExtension_Fre.bin`, `SubExtension_Ger.bin`, `SubExtension_Ita.bin`, `SubExtension_Spa.bin`, `SubFishing_Fre.bin`, `SubFishing_Ger.bin`, `SubFishing_Ita.bin`, `SubFishing_Spa.bin`, `SubFriendList_Fre.bin`, `SubFriendList_Ger.bin`, `SubFriendList_Ita.bin`, `SubFriendList_Spa.bin`, `SubItemDetail_Fre.bin`, `SubItemDetail_Ger.bin`, `SubItemDetail_Ita.bin`, `SubItemDetail_Spa.bin`, `SubMineral_Fre.bin`, `SubMineral_Ger.bin`, `SubMineral_Ita.bin`, `SubMineral_Spa.bin`, `SubMiniCow_Fre.bin`, `SubMiniCow_Ger.bin`, `SubMiniCow_Ita.bin`, `SubMiniCow_Spa.bin`, `SubMiniSheep_Fre.bin`, `SubMiniSheep_Ger.bin`, `SubMiniSheep_Ita.bin`, `SubMiniSheep_Spa.bin`, `SubShisan_Fre.bin`, `SubShisan_Ger.bin`, `SubShisan_Ita.bin`, `SubShisan_Spa.bin`, `SubSuteki_Fre.bin`, `SubSuteki_Ger.bin`, `SubSuteki_Ita.bin`, `SubSuteki_Spa.bin`, `SubVChatRoom_Fre.bin`, `SubVChatRoom_Ger.bin`, `SubVChatRoom_Ita.bin`, `SubVChatRoom_Spa.bin`, `Title_Fre.bin`, `Title_Ger.bin`, `Title_Ita.bin`, `Title_Spa.bin`, `communication_Fre.bin`, `communication_Ger.bin`, `communication_Ita.bin`, `communication_Spa.bin`, `friendcode_Fre.bin`, `friendcode_Ger.bin`, `friendcode_Ita.bin`, `friendcode_Spa.bin`, `friendlist_Fre.bin`, `friendlist_Ger.bin`, `friendlist_Ita.bin`, `friendlist_Spa.bin`, `ranking_Fre.bin`, `ranking_Ger.bin`, `ranking_Ita.bin`, `ranking_Spa.bin`, `vchatlobby_Fre.bin`, `vchatlobby_Ger.bin`, `vchatlobby_Ita.bin`, `vchatlobby_Spa.bin` |
| `rom/fish/` | 4 | `FishDataBaseF.bin`, `FishDataBaseG.bin`, `FishDataBaseI.bin`, `FishDataBaseS.bin` |
| `rom/item/` | 4 | `ItemDataBaseF.bin`, `ItemDataBaseG.bin`, `ItemDataBaseI.bin`, `ItemDataBaseS.bin` |
| `rom/mdls/` | 3 | `HITUJI_wool.nsbmd`, `SHEEP_wool_model.nsbmd`, `SHEEP_wool_run.nsbca` |
| `rom/mes/` | 8 | `MessageDataFB.bin`, `MessageDataFG.bin`, `MessageDataGB.bin`, `MessageDataGG.bin`, `MessageDataIB.bin`, `MessageDataIG.bin`, `MessageDataSB.bin`, `MessageDataSG.bin` |
| `rom/pics/console/bin/` | 32 | `equip_rucksack00_Fre.NCBR`, `equip_rucksack00_Ger.NCBR`, `equip_rucksack00_Ita.NCBR`, `equip_rucksack00_Spa.NCBR`, `return_button_Fre.NANR`, `return_button_Fre.NCBR`, `return_button_Fre.NCER`, `return_button_Ger.NANR`, `return_button_Ger.NCBR`, `return_button_Ger.NCER`, `return_button_Ita.NANR`, `return_button_Ita.NCBR`, `return_button_Ita.NCER`, `return_button_Spa.NANR`, `return_button_Spa.NCBR`, `return_button_Spa.NCER`, `title_reizouko_Fre.NCBR`, `title_reizouko_Ger.NCBR`, `title_reizouko_Ita.NCBR`, `title_reizouko_Spa.NCBR`, `title_soubi_Fre.NCBR`, `title_soubi_Ger.NCBR`, `title_soubi_Ita.NCBR`, `title_soubi_Spa.NCBR`, `under_title00_Fre.NCBR`, `under_title00_Ger.NCBR`, `under_title00_Ita.NCBR`, `under_title00_Spa.NCBR`, `under_title06_Fre.NCBR`, `under_title06_Ger.NCBR`, `under_title06_Ita.NCBR`, `under_title06_Spa.NCBR` |
| `rom/pics/menu_icon/` | 4 | `menu_icon_Fre.bin`, `menu_icon_Ger.bin`, `menu_icon_Ita.bin`, `menu_icon_Spa.bin` |
| `rom/shop/` | 8 | `ShopEnlargeMenuF.bin`, `ShopEnlargeMenuG.bin`, `ShopEnlargeMenuI.bin`, `ShopEnlargeMenuS.bin`, `ShopMainMenuF.bin`, `ShopMainMenuG.bin`, `ShopMainMenuI.bin`, `ShopMainMenuS.bin` |
