# Class hierarchy

Every polymorphic class in the game: 416 classes (409 in game code, 7 from the C++ runtime library), one per vtable the program carries (424 symbols that begin with `_ZTV`, the names of vtables; a file's own copy of a header class's vtable counts with its class). Classes without virtual functions have no vtable and are not listed. How the object model fits the program (pools, lists, singletons) is in [architecture.md](architecture.md).

Class names are this project's: a class often takes its original file's name, others are descriptive ([systems/README.md](systems/README.md) explains). The original file is the retail file that the class's constructor is in (failing that its destructor, then most of its functions); "(unknown)" means that code lies in a file with no name (247 of the 409 game classes).

How to read a class's virtual functions: *overrides* are the base's slots this class fills with its own function; *adds* are slots past the base's (new virtual functions); `name = 0` is a pure slot, which a subclass fills. Destructors are left out. A class with several bases lists them all; the first is the one its vtable extends.

## The main families

Arrows point from a class to its base. Each diagram holds a few boxes so it stays readable; a box marked (+N) has N more classes below it, drawn in another diagram, and "N more" counts subclasses left out of the drawing (all of them are in [the tree](#the-tree)).

### Per-frame objects and the world scenes

Every object a pool updates each frame derives from `ObjectNode`. The world scenes (the classes `SceneManager` builds) are drawn by name; the subclasses that have subclasses of their own carry their count, and the families below draw them.

```mermaid
flowchart RL
    c_ObjectNode["ObjectNode"]
    c_ConsoleBase["ConsoleBase (+5)"]
    c_EffectNode["EffectNode (+11)"]
    c_FieldEntryScene["FieldEntryScene"]
    c_FieldObject["FieldObject (+21)"]
    c_FieldScene["FieldScene"]
    c_MinigameScene["MinigameScene"]
    c_Test3DScene["Test3DScene"]
    c_TitleScene["TitleScene"]
    c_TouchButtonNode["TouchButtonNode (+2)"]
    c_WifiGame["WifiGame"]
    c_WifiSetupScene["WifiSetupScene"]
    c_ObjectNode_more["63 more"]
    c_ConsoleBase --> c_ObjectNode
    c_EffectNode --> c_ObjectNode
    c_FieldEntryScene --> c_ObjectNode
    c_FieldObject --> c_ObjectNode
    c_FieldScene --> c_ObjectNode
    c_MinigameScene --> c_ObjectNode
    c_Test3DScene --> c_ObjectNode
    c_TitleScene --> c_ObjectNode
    c_TouchButtonNode --> c_ObjectNode
    c_WifiGame --> c_ObjectNode
    c_WifiSetupScene --> c_ObjectNode
    c_ObjectNode_more --> c_ObjectNode
```

### Field actors and behaviors

`FieldObject` and its subclasses (the player, animals, inhabitants, items, structures and the other objects the field scene places), the behaviors that drive animals and the walk behaviors of inhabitants.

```mermaid
flowchart RL
    c_FieldObject["FieldObject"]
    c_FieldActor["FieldActor"]
    c_Player["Player"]
    c_Egg["Egg"]
    c_GroundObject["GroundObject"]
    c_Item["Item"]
    c_ScreenFade["ScreenFade"]
    c_Structure["Structure"]
    c_AnimalActorBase["AnimalActorBase (+11)"]
    c_Inhabitant["Inhabitant"]
    c_PlayerUser["PlayerUser"]
    c_FieldActor --> c_FieldObject
    c_Player --> c_FieldObject
    c_Egg --> c_FieldObject
    c_GroundObject --> c_FieldObject
    c_Item --> c_FieldObject
    c_ScreenFade --> c_FieldObject
    c_Structure --> c_FieldObject
    c_AnimalActorBase --> c_FieldActor
    c_Inhabitant --> c_FieldActor
    c_PlayerUser --> c_Player
```

Continued below `AnimalActorBase`:

```mermaid
flowchart RL
    c_AnimalActorBase["AnimalActorBase"]
    c_DogActorBase["DogActorBase"]
    c_AnimalActor["AnimalActor"]
    c_Butterfly["Butterfly"]
    c_Cicada["Cicada"]
    c_Dragonfly["Dragonfly"]
    c_Firefly["Firefly"]
    c_Frog["Frog"]
    c_ScriptActor["ScriptActor"]
    c_ScriptIdleActor["ScriptIdleActor"]
    c_DogActor["DogActor"]
    c_WildDogActor["WildDogActor"]
    c_DogActorBase --> c_AnimalActorBase
    c_AnimalActor --> c_AnimalActorBase
    c_Butterfly --> c_AnimalActorBase
    c_Cicada --> c_AnimalActorBase
    c_Dragonfly --> c_AnimalActorBase
    c_Firefly --> c_AnimalActorBase
    c_Frog --> c_AnimalActorBase
    c_ScriptActor --> c_AnimalActorBase
    c_ScriptIdleActor --> c_AnimalActorBase
    c_DogActor --> c_DogActorBase
    c_WildDogActor --> c_DogActorBase
```

```mermaid
flowchart RL
    c_Behavior["Behavior"]
    c_AnimalBehavior["AnimalBehavior (+10)"]
    c_ActorMove["ActorMove"]
    c_AnimalPose["AnimalPose"]
    c_BehaviorSelector["BehaviorSelector"]
    c_NpcWalkBehavior["NpcWalkBehavior"]
    c_NpcActionPatternWalker["NpcActionPatternWalker"]
    c_NpcGoto["NpcGoto"]
    c_NpcScheduleFollower["NpcScheduleFollower"]
    c_AnimalBehavior --> c_Behavior
    c_ActorMove --> c_Behavior
    c_AnimalPose --> c_Behavior
    c_BehaviorSelector --> c_Behavior
    c_NpcActionPatternWalker --> c_NpcWalkBehavior
    c_NpcGoto --> c_NpcWalkBehavior
    c_NpcScheduleFollower --> c_NpcWalkBehavior
```

Continued below `AnimalBehavior`:

```mermaid
flowchart RL
    c_AnimalBehavior["AnimalBehavior"]
    c_AnimalApproachBehavior["AnimalApproachBehavior"]
    c_AnimalFollowBehavior["AnimalFollowBehavior"]
    c_AnimalHitBehavior["AnimalHitBehavior"]
    c_AnimalIdleBehavior["AnimalIdleBehavior"]
    c_ButterflyBehavior["ButterflyBehavior"]
    c_CicadaBehavior["CicadaBehavior"]
    c_DogChasePause["DogChasePause"]
    c_DragonflyBehavior["DragonflyBehavior"]
    c_FireflyBehavior["FireflyBehavior"]
    c_FrogBehavior["FrogBehavior"]
    c_AnimalApproachBehavior --> c_AnimalBehavior
    c_AnimalFollowBehavior --> c_AnimalBehavior
    c_AnimalHitBehavior --> c_AnimalBehavior
    c_AnimalIdleBehavior --> c_AnimalBehavior
    c_ButterflyBehavior --> c_AnimalBehavior
    c_CicadaBehavior --> c_AnimalBehavior
    c_DogChasePause --> c_AnimalBehavior
    c_DragonflyBehavior --> c_AnimalBehavior
    c_FireflyBehavior --> c_AnimalBehavior
    c_FrogBehavior --> c_AnimalBehavior
```

### Widgets and console screens

Touch-screen widgets (buttons, cells, labels) and the screens built from them; a box with a count stands for its parent's subclasses that have none of their own.

```mermaid
flowchart RL
    c_MenuWidget["MenuWidget"]
    c_InputBirthdayButton["InputBirthdayButton"]
    c_ItemCell["ItemCell"]
    c_MenuWidget_more["38 more"]
    c_InputBirthdayButton_more["2 more"]
    c_CookCell["CookCell"]
    c_RuckCell["RuckCell"]
    c_StorageCell["StorageCell"]
    c_SutekiCell["SutekiCell"]
    c_ItemCell_more["3 more"]
    c_CookCell_more["3 more"]
    c_RuckCell_more["3 more"]
    c_StorageCell_more["3 more"]
    c_SutekiCell_more["2 more"]
    c_InputBirthdayButton --> c_MenuWidget
    c_ItemCell --> c_MenuWidget
    c_MenuWidget_more --> c_MenuWidget
    c_InputBirthdayButton_more --> c_InputBirthdayButton
    c_CookCell --> c_ItemCell
    c_RuckCell --> c_ItemCell
    c_StorageCell --> c_ItemCell
    c_SutekiCell --> c_ItemCell
    c_ItemCell_more --> c_ItemCell
    c_CookCell_more --> c_CookCell
    c_RuckCell_more --> c_RuckCell
    c_StorageCell_more --> c_StorageCell
    c_SutekiCell_more --> c_SutekiCell
```

```mermaid
flowchart RL
    c_MenuRegion["MenuRegion"]
    c_MenuRegion_more["2 more"]
    c_ConsoleBase["ConsoleBase"]
    c_BoxBase["BoxBase"]
    c_Ruck["Ruck"]
    c_BoxBase_more["3 more"]
    c_ConsolePage["ConsolePage"]
    c_ConsolePage_more["3 more"]
    c_ConsoleTrunk["ConsoleTrunk"]
    c_ConsoleTrunk_more["4 more"]
    c_ShisanBasePart["ShisanBasePart"]
    c_ShisanBasePart_more["9 more"]
    c_ShisanListBase["ShisanListBase"]
    c_ShisanListBase_more["7 more"]
    c_MenuRegion_more --> c_MenuRegion
    c_BoxBase --> c_ConsoleBase
    c_Ruck --> c_ConsoleBase
    c_BoxBase_more --> c_BoxBase
    c_ConsolePage_more --> c_ConsolePage
    c_ConsoleTrunk_more --> c_ConsoleTrunk
    c_ShisanBasePart_more --> c_ShisanBasePart
    c_ShisanListBase_more --> c_ShisanListBase
```

### Pools, lists and containers

The object pool, the slot pools, the managed lists and the container templates (drawn as templates: each box stands for all of its instances). A class reached through `T::instance()` derives from `Singleton<T>`; where it is a class's second base (`SceneManager`), the class is drawn under its first.

```mermaid
flowchart RL
    c_PoolBase["PoolBase"]
    c_ScriptActorPool["ScriptActorPool"]
    c_WildDogTargetPool["WildDogTargetPool"]
    c_ManageList["ManageList"]
    c_FontManager["FontManager"]
    c_TouchManager["TouchManager"]
    c_XbbArcManager["XbbArcManager"]
    c_ManageListNode["ManageListNode"]
    c_FontNode["FontNode"]
    c_TouchManagerRow["TouchManagerRow"]
    c_XbbArcEntry["XbbArcEntry"]
    c_Predicate_T_["Predicate#lt;T#gt;"]
    c_SlotPresent["SlotPresent"]
    c_ScriptActorPool --> c_PoolBase
    c_WildDogTargetPool --> c_PoolBase
    c_FontManager --> c_ManageList
    c_TouchManager --> c_ManageList
    c_XbbArcManager --> c_ManageList
    c_FontNode --> c_ManageListNode
    c_TouchManagerRow --> c_ManageListNode
    c_XbbArcEntry --> c_ManageListNode
    c_SlotPresent --> c_Predicate_T_
```

```mermaid
flowchart RL
    c_FixedArray_T_["FixedArray#lt;T#gt;"]
    c_AnimalCellList["AnimalCellList"]
    c_BehaviorSlots["BehaviorSlots"]
    c_FixedList_T__N_["FixedList#lt;T, N#gt;"]
    c_FixedPtrSet_T__N_["FixedPtrSet#lt;T, N#gt;"]
    c_HeapArray_T_["HeapArray#lt;T#gt;"]
    c_MilkBottleArray["MilkBottleArray"]
    c_ModelAnmWrapperSlots["ModelAnmWrapperSlots"]
    c_ScriptActorSlots["ScriptActorSlots"]
    c_StaticArray_T__N_["StaticArray#lt;T, N#gt;"]
    c_WildDogTargetSlots["WildDogTargetSlots"]
    c_Operation_T_["Operation#lt;T#gt;"]
    c_SlotClear["SlotClear"]
    c_AnimalCellList --> c_FixedArray_T_
    c_BehaviorSlots --> c_FixedArray_T_
    c_FixedList_T__N_ --> c_FixedArray_T_
    c_FixedPtrSet_T__N_ --> c_FixedArray_T_
    c_HeapArray_T_ --> c_FixedArray_T_
    c_MilkBottleArray --> c_FixedArray_T_
    c_ModelAnmWrapperSlots --> c_FixedArray_T_
    c_ScriptActorSlots --> c_FixedArray_T_
    c_StaticArray_T__N_ --> c_FixedArray_T_
    c_WildDogTargetSlots --> c_FixedArray_T_
    c_SlotClear --> c_Operation_T_
```

```mermaid
flowchart RL
    c_Deck_T__N_["Deck#lt;T, N#gt;"]
    c_IdDeck_T__N_["IdDeck#lt;T, N#gt;"]
    c_PositionDeck_T__N_["PositionDeck#lt;T, N#gt;"]
    c_BarnFeederDeck["BarnFeederDeck"]
    c_CoopFeederDeck["CoopFeederDeck"]
    c_PetBinDeck["PetBinDeck"]
    c_RanchGrassDeck["RanchGrassDeck"]
    c_BirthingPenDeck["BirthingPenDeck"]
    c_SpawnPositionDeck["SpawnPositionDeck"]
    c_IdDeck_T__N_ --> c_Deck_T__N_
    c_PositionDeck_T__N_ --> c_Deck_T__N_
    c_BarnFeederDeck --> c_IdDeck_T__N_
    c_CoopFeederDeck --> c_IdDeck_T__N_
    c_PetBinDeck --> c_IdDeck_T__N_
    c_RanchGrassDeck --> c_IdDeck_T__N_
    c_BirthingPenDeck --> c_PositionDeck_T__N_
    c_SpawnPositionDeck --> c_PositionDeck_T__N_
```

```mermaid
flowchart RL
    c_Singleton_T_["Singleton#lt;T#gt;"]
    c_Minigame["Minigame (+3)"]
    c_AnimalManager["AnimalManager"]
    c_BillboardDrawList["BillboardDrawList"]
    c_CellVramTrans["CellVramTrans"]
    c_EffectManager["EffectManager"]
    c_FadeOverlay["FadeOverlay"]
    c_FishDataBase["FishDataBase"]
    c_ForageManager["ForageManager"]
    c_FriendRoster["FriendRoster"]
    c_GameState["GameState"]
    c_InhabitantManager["InhabitantManager"]
    c_ItemDataBase["ItemDataBase"]
    c_Singleton_T__more["4 more"]
    c_Minigame --> c_Singleton_T_
    c_AnimalManager --> c_Singleton_T_
    c_BillboardDrawList --> c_Singleton_T_
    c_CellVramTrans --> c_Singleton_T_
    c_EffectManager --> c_Singleton_T_
    c_FadeOverlay --> c_Singleton_T_
    c_FishDataBase --> c_Singleton_T_
    c_ForageManager --> c_Singleton_T_
    c_FriendRoster --> c_Singleton_T_
    c_GameState --> c_Singleton_T_
    c_InhabitantManager --> c_Singleton_T_
    c_ItemDataBase --> c_Singleton_T_
    c_Singleton_T__more --> c_Singleton_T_
```

Continued below `Minigame`:

```mermaid
flowchart RL
    c_Minigame["Minigame"]
    c_CowMinigame["CowMinigame"]
    c_NadenadeMinigame["NadenadeMinigame"]
    c_SheepMinigame["SheepMinigame"]
    c_CowMinigame --> c_Minigame
    c_NadenadeMinigame --> c_Minigame
    c_SheepMinigame --> c_Minigame
```

Also in this family, with no subclasses: `ObjectPool`.

## The tree

Every class under its first base; classes whose base has no vtable (or that have none) are roots. Other bases follow in brackets.

- `ObjectNode`
  - `Calendar`
  - `ChatLobby`
  - `ConsoleBase`
    - `BoxBase`
      - `BoxCook`
      - `BoxSuteki`
      - `BoxTool`
    - `Ruck`
  - `Cook`
  - `CowMusicNode`
  - `DiaryScreen`
  - `Effect`
  - `EffectNode`
    - `ModelEffectNode`
      - `KemuriNode`
      - `LoopingEffectNode`
        - `HeartNode`
        - `KirakiraNode`
        - `OnpuNode`
      - `SheepWoolNode`
    - `SpriteEffectNode`
      - `IconNode`
        - `BadIconNode`
        - `GoodIconNode`
  - `EffectWeather`
  - `FieldEntryScene`
  - `FieldObject`
    - `Egg`
    - `FieldActor`
      - `AnimalActorBase`
        - `AnimalActor`
        - `Butterfly`
        - `Cicada`
        - `DogActorBase`
          - `DogActor`
          - `WildDogActor`
        - `Dragonfly`
        - `Firefly`
        - `Frog`
        - `ScriptActor`
        - `ScriptIdleActor`
      - `Inhabitant`
    - `GroundObject`
    - `Item`
    - `Player` (also `PlayerMotion`)
      - `PlayerUser`
    - `ScreenFade`
    - `Structure`
  - `FieldScene` (also `DSFarmScriptPlayer`)
  - `Friendcode`
  - `FriendList`
  - `Ground`
  - `HandNode`
  - `InputBirthday`
  - `InputScreen`
  - `LanguageMain`
  - `LicenseLogo`
  - `Map3d`
  - `MilkBottleRow`
  - `MilkingMachineNode`
  - `MinigameScene`
  - `MiniMap`
  - `MMVLogo`
  - `Msg`
  - `NadenadeAnimalNode`
  - `NadenadeClosingNode`
  - `NATLogo`
  - `OpeningScreen`
  - `Properties`
  - `RankingDisp`
  - `SceneCamera`
  - `SceneManager` (also `Singleton<SceneManager>`)
  - `SceneRequest`
  - `SheepNode`
  - `SheepWoolModelNode`
  - `ShisanMain`
  - `ShopMain`
  - `Staffroll`
  - `SubAnimal` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SubBalance` (also `SubScreenBase`, `SubFontManager`, `SubBgScroll`)
  - `SubCalendar` (also `SubScreenBase`, `SubFontManager`)
  - `SubCow` (also `SubScreenBase`, `SpriteScreen`)
  - `SubDiary` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SubEvent` (also `SubScreenBase`, `SubFontManager`)
  - `SubExtension` (also `SubScreenBase`, `SubFontManager`, `SubBgScroll`)
  - `SubFishing` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SubFriendList` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SubInhabitant` (also `SubScreenBase`, `SubFontManager`)
  - `SubItemDetail` (also `SpriteScreen`, `UnkClass_020688B0`, `SubBgScroll`, `SubFontManager`)
  - `SubMine` (also `SubScreenBase`, `SubFontManager`, `SubBgScroll`)
  - `SubNameBirth` (also `SubScreenBase`, `SubFontManager`)
  - `SubSheep` (also `SubScreenBase`, `SpriteScreen`)
  - `SubShisanMain` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SubTutorial`
  - `SubVChatRoom` (also `SubScreenBase`, `SpriteScreen`, `SubFontManager`)
  - `SummitSky`
  - `TenthLogo`
  - `Test3DScene`
  - `Test3DSheepWool`
  - `TitleMain`
  - `TitlePageLoader`
  - `TitleScene`
  - `ToolRangeGrid`
  - `TouchButtonNode`
    - `EndButtonNode`
    - `PawButtonNode`
  - `WifiGame`
  - `WifiInit`
  - `WifiSetupScene`
  - `Wifisystem`
  - `WmExchangeNode`
  - `WordsNode`
  - `WordsPawNode`
- `MenuWidget`
  - `BoxCookButton`
  - `BoxCookChange`
  - `CalendarDay`
  - `CalendarReturnButton`
  - `ConsoleArrow`
  - `ConsoleBackground`
  - `ConsoleReturnButton`
  - `CookArrow`
  - `CookButton`
  - `DiaryButton`
  - `DiaryLabel`
  - `DiaryReturnButton`
  - `InputBirthdayButton`
    - `InputBirthdayDay`
    - `InputBirthdaySeason`
  - `InputBirthdayOk`
  - `InputScreenDispChar`
  - `InputScreenKeyBoardChar`
  - `InputScreenKeyMode`
  - `InputScreenOk`
  - `ItemCell`
    - `BoxDragCell` (also `DragBlock`)
    - `BoxItemCook`
    - `BoxItemSuteki`
    - `CookCell`
      - `BoxItemCookEquip`
      - `BoxItemCookFridge`
      - `BoxItemCookRuck`
    - `RuckCell`
      - `RuckDragCell` (also `DragBlock`)
      - `RuckItem`
      - `RuckItemEquip`
    - `StorageCell`
      - `BoxItem`
      - `BoxItemEquip`
      - `BoxItemRuck`
    - `SutekiCell`
      - `BoxItemSutekiEquip`
      - `BoxItemSutekiRuck`
  - `LanguageButton`
  - `LanguageLabel`
  - `RuckButton`
  - `ShisanAnimalLabel`
  - `ShisanAnimalMenuTab`
  - `ShisanArrow`
  - `ShisanBuildCard`
  - `ShisanCookLabel`
  - `ShisanCookMenuTab`
  - `ShisanFishLabel`
  - `ShisanInhabitantLabel`
  - `ShisanMenuIcon`
  - `ShisanReturnButton`
  - `ShisanShisanIcon`
  - `ShisanSyukkaLabel`
  - `ShisanSyukkaMenuTab`
  - `ShopArrowWidget`
  - `ShopButtonWidget`
  - `ShopEnlargeRow`
  - `ShopMainMenu`
  - `TitleLabel`
- `Behavior`
  - `ActorMove`
  - `AnimalBehavior`
    - `AnimalApproachBehavior`
    - `AnimalFollowBehavior`
    - `AnimalHitBehavior`
    - `AnimalIdleBehavior`
    - `ButterflyBehavior`
    - `CicadaBehavior`
    - `DogChasePause`
    - `DragonflyBehavior`
    - `FireflyBehavior`
    - `FrogBehavior`
  - `AnimalPose`
  - `BehaviorSelector`
- `ShisanBasePart`
  - `ShisanAnimal`
  - `ShisanBuild`
  - `ShisanCook`
  - `ShisanFish`
  - `ShisanInhabitant`
  - `ShisanMineral`
  - `ShisanShisan`
  - `ShisanSyukka`
  - `ShisanSyushi`
- `ShisanListBase`
  - `ShisanAnimalList`
  - `ShisanCookList`
  - `ShisanFishList`
  - `ShisanInhabitantList`
  - `ShisanMineralList`
  - `ShisanSyukkaList`
  - `ShisanSyushiList`
- `ConsoleTrunk`
  - `BoxTrunkCook`
  - `BoxTrunkEquip`
  - `BoxTrunkRuck`
  - `BoxTrunkStorage`
- `ResourceBankInterface`
  - `ResourceBankInMemory`
  - `ResourceFileBank`
    - `ResourceBank`
    - `ResourceBankCached`
- `ResourceCacheEntry`
  - `AnimCacheEntry`
  - `CellCacheEntry`
  - `ImageCacheEntry`
  - `PaletteCacheEntry`
- `Singleton<Minigame>`
  - `Minigame`
    - `CowMinigame`
    - `NadenadeMinigame`
    - `SheepMinigame`
- `ConsolePage`
  - `BoxPage`
  - `BoxPageRuck`
  - `EquipPage`
- `Deck<int, 12>`
  - `IdDeck<int, 12>`
    - `BarnFeederDeck`
    - `CoopFeederDeck`
- `FixedArray<int>`
  - `FixedList<int, 12>`
  - `FixedList<int, 2>`
  - `FixedList<int, 58>`
- `ManageList`
  - `FontManager`
  - `TouchManager`
  - `XbbArcManager`
- `ManageListNode`
  - `FontNode`
  - `TouchManagerRow`
  - `XbbArcEntry`
- `NadenadeAnimalPart`
  - `NadenadeAnimalBody`
  - `NadenadeAnimalCheek`
  - `NadenadeAnimalFanim`
- `NpcWalkBehavior`
  - `NpcActionPatternWalker`
  - `NpcGoto`
  - `NpcScheduleFollower`
- `CowMusicPart`
  - `CowMusicAnim`
  - `CowMusicFanim`
- `Deck<AnimalPosition, 26>`
  - `PositionDeck<AnimalPosition, 26>`
    - `SpawnPositionDeck`
- `Deck<AnimalPosition, 4>`
  - `PositionDeck<AnimalPosition, 4>`
    - `BirthingPenDeck`
- `Deck<int, 2>`
  - `IdDeck<int, 2>`
    - `PetBinDeck`
- `Deck<unsigned long, 26>`
  - `IdDeck<unsigned long, 26>`
    - `RanchGrassDeck`
- `FixedArray<AnimalActorBase*>`
  - `FixedPtrSet<AnimalActorBase, 4>`
  - `FixedPtrSet<AnimalActorBase, 8>`
- `FixedArray<AnimalPosition>`
  - `FixedList<AnimalPosition, 26>`
  - `FixedList<AnimalPosition, 4>`
- `FixedArray<Slot<AnimalActorBase> >`
  - `ScriptActorSlots`
  - `WildDogTargetSlots`
- `FixedArray<unsigned long>`
  - `FixedList<unsigned long, 26>`
  - `HeapArray<unsigned long>`
- `MenuRegion`
  - `FieldMenuRowButton`
  - `FieldMenuTab`
- `PoolBase`
  - `ScriptActorPool`
  - `WildDogTargetPool`
- `__cxxabiv1::__class_type_info`
  - `__cxxabiv1::__si_class_type_info`
- `DebugAssertCtx`
  - `DebugAssertDisplayCtx`
- `FixedArray<AnimalBehavior*>`
  - `BehaviorSlots`
- `FixedArray<bool>`
  - `FixedList<bool, 4>`
- `FixedArray<CachedFile>`
  - `StaticArray<CachedFile, 64>`
- `FixedArray<Cell*>`
  - `HeapArray<Cell*>`
- `FixedArray<FieldObject*>`
  - `FixedList<FieldObject*, 50>`
- `FixedArray<long>`
  - `AnimalCellList`
- `FixedArray<MilkBottle>`
  - `MilkBottleArray`
- `FixedArray<ModelAnmChannel>`
  - `HeapArray<ModelAnmChannel>`
- `FixedArray<ModelAnmWrapper*>`
  - `ModelAnmWrapperSlots`
- `FixedArray<ObjectPoolEntry>`
  - `HeapArray<ObjectPoolEntry>`
- `FixedArray<unsigned char>`
  - `HeapArray<unsigned char>`
- `Operation<Slot<AnimalActorBase> >`
  - `SlotClear`
- `Predicate<Slot<AnimalActorBase> >`
  - `SlotPresent`
- `ScriptVm`
  - `DSFarmScriptPlayer`
- `Singleton<AnimalManager>`
  - `AnimalManager`
- `Singleton<BillboardDrawList>`
  - `BillboardDrawList`
- `Singleton<CellVramTrans>`
  - `CellVramTrans`
- `Singleton<EffectManager>`
  - `EffectManager`
- `Singleton<FadeOverlay>`
  - `FadeOverlay`
- `Singleton<FishDataBase>`
  - `FishDataBase`
- `Singleton<ForageManager>`
  - `ForageManager`
- `Singleton<FriendRoster>`
  - `FriendRoster`
- `Singleton<GameState>`
  - `GameState`
- `Singleton<InhabitantManager>`
  - `InhabitantManager`
- `Singleton<ItemDataBase>`
  - `ItemDataBase`
- `Singleton<MessageManager>`
  - `MessageManager`
- `Singleton<ModelList>`
  - `ModelList`
- `Singleton<RecordsObject>`
  - `RecordsObject`
- `Singleton<WidgetList>`
  - `WidgetList`
- `std::logic_error`
  - `std::length_error`
- `std::tr1::detail::shared_ptr_deleter_common`
  - `std::tr1::detail::shared_ptr_deleter<char, std::detail::default_delete<char [0]> >`
- `SubScreenBase`
  - `SubRecipe` (also `SubItemDetail`)
- `BoxSutekiWeapon`
- `CalendarTitle`
- `CookPane`
- `CookWindow`
- `DiaryMessageRow`
- `DragBlock`
- `File`
- `Font`
- `FontFile`
- `GameApp`
- `InputBirthdayBg`
- `InputBirthdayDate`
- `InputScreenBg`
- `InputScreenDisp`
- `InputScreenKeyboard`
- `LanguageBack`
- `LanguageWindow`
- `ModelNode`
- `MsgSelect`
- `MsgTalk`
- `ObjectPool`
- `PlayerEquipmentIcon`
- `PlayerMenuIcon`
- `PlayerMotion`
- `MotionCellSet`
- `PlayerToolSwing`
- `RegionBox`
- `ScriptStack`
- `ShisanAnimalBackground`
- `ShisanAnimalMenu`
- `ShisanBuildBackground`
- `ShisanCookBackground`
- `ShisanCookMenu`
- `ShisanCursor`
- `ShisanFishBackground`
- `ShisanInhabitantBackground`
- `ShisanMenu`
- `ShisanMineralBackground`
- `ShisanMineralLabel`
- `ShisanShisanBackground`
- `ShisanSyukkaBackground`
- `ShisanSyukkaMenu`
- `ShisanSyushiBackground`
- `ShisanSyushiLabel`
- `ShopPanel`
- `Singleton<SceneManager>`
- `Slot<AnimalActorBase>`
- `SpriteScreen`
- `std::bad_exception`
- `SubBgScroll`
- `SubFontManager`
- `SutekiBackground`
- `TextWindow`
- `TitleBack`
- `TitleLogo`
- `UnkClass_02057578`
- `UnkClass_020688B0`
- `UnkClass_020CF888`
- `XbbTable`

## Every class

| Class | Bases | Original file | Folder | Header | Virtual functions |
|---|---|---|---|---|---|
| `__cxxabiv1::__class_type_info` | `std::type_info` | (library) | `common/mw_include` | `cxxabi.h` *(made by `kiloflop setup`)* | destructor only |
| `__cxxabiv1::__si_class_type_info` | `__cxxabiv1::__class_type_info` | (library) | `common/mw_include` | `cxxabi.h` *(made by `kiloflop setup`)* | inherits all |
| `ActorMove` | `Behavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update` |
| `AnimalActor` | `AnimalActorBase` | (unknown) | `game/animals` | [`animal_actor.hpp`](../common/include/game/animals/animal_actor.hpp) | overrides `action_handler`, `brush`, `milk`, `shear`, `miracle_potion`, `medicine`, `bell_answer`, `approach_arrived`, `hit`, `can_be_pushed`, `is_not_held`, `walk_step`, `let_go` |
| `AnimalActorBase` | `FieldActor` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`, `render`, `vblank`, `set_pos`, `set_xyz`, `touched`; adds `action_handler`, `brush`, `milk`, `shear`, `miracle_potion`, `medicine`, `bell_answer`, `approach_arrived`, `hit`, `can_be_pushed`, `is_not_held`, `walk_step`, `let_go` |
| `AnimalApproachBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`, `start`, `stop`, `turn_facing_select` |
| `AnimalBehavior` | `Behavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`; adds `start`, `stop`, `turn_facing_select` |
| `AnimalCellList` | `FixedArray<long>` | (unknown) | `game/animals` | [`animal_manager.hpp`](../common/include/game/animals/animal_manager.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `AnimalFollowBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`, `start`, `stop` |
| `AnimalHitBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`, `start`, `stop` |
| `AnimalIdleBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update`, `start`, `stop` |
| `AnimalManager` | `Singleton<AnimalManager>` | (unknown) | `game/animals` | [`animal_manager.hpp`](../common/include/game/animals/animal_manager.hpp) | inherits all |
| `AnimalPose` | `Behavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update` |
| `AnimCacheEntry` | `ResourceCacheEntry` | (unknown) | `system/filesystem` | [`resource_cache.hpp`](../common/include/system/filesystem/resource_cache.hpp) | inherits all |
| `BadIconNode` | `IconNode` | (unknown) | `game/minigames` | [`icon_node.hpp`](../common/include/game/minigames/icon_node.hpp) | inherits all |
| `BarnFeederDeck` | `IdDeck<int, 12>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries` |
| `Behavior` | - | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | adds `update = 0` |
| `BehaviorSelector` | `Behavior` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `update` |
| `BehaviorSlots` | `FixedArray<AnimalBehavior*>` | (unknown) | `game/animals` | [`animal_behavior.hpp`](../common/include/game/animals/animal_behavior.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `BillboardDrawList` | `Singleton<BillboardDrawList>` | `sprite.cpp` | `system/sprite` | [`billboard_sprite.hpp`](../common/include/system/sprite/billboard_sprite.hpp) | inherits all |
| `BirthingPenDeck` | `PositionDeck<AnimalPosition, 4>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries` |
| `BoxBase` | `ConsoleBase` | `BoxBase.cpp` | `ui/rucksack` | [`BoxBase.hpp`](../common/include/ui/rucksack/BoxBase.hpp) | overrides `update`, `make_drag`; adds `handle_keys` |
| `BoxCook` | `BoxBase` | `BoxCook.cpp` | `game/cooking` | [`BoxCook.hpp`](../common/include/game/cooking/BoxCook.hpp) | overrides `update`, `render`, `detail_show`, `detail_clear`, `message_done` |
| `BoxCookButton` | `MenuWidget` | `BoxCookButton.cpp` | `game/cooking` | [`BoxCookButton.hpp`](../common/include/game/cooking/BoxCookButton.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `BoxCookChange` | `MenuWidget` | `BoxCookChange.cpp` | `game/cooking` | [`BoxCookChange.hpp`](../common/include/game/cooking/BoxCookChange.hpp) | overrides `press` |
| `BoxDragCell` | `ItemCell`, `DragBlock` | (unknown) | `ui/rucksack` | [`box_drag_cell.hpp`](../common/include/ui/rucksack/box_drag_cell.hpp) | overrides `press`, `outside`, `not_touching`, `drag_finish`, `depth`, `deselect`, `slot_x`, `slot_y`; adds `drag_refused` |
| `BoxItem` | `StorageCell` | `BoxItem.cpp` | `ui/rucksack` | [`BoxItem.hpp`](../common/include/ui/rucksack/BoxItem.hpp) | overrides `tap`, `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `depth`, `slot_x`, `slot_y`, `accepts`, `held_move_across` |
| `BoxItemCook` | `ItemCell` | `BoxItemCook.cpp` | `game/cooking` | [`BoxItemCook.hpp`](../common/include/game/cooking/BoxItemCook.hpp) | overrides `press`, `outside`, `not_touching`, `circle_create`, `slot_x`, `slot_y` |
| `BoxItemCookEquip` | `CookCell` | `BoxItemCookEquip.cpp` | `game/cooking` | [`BoxItemCookEquip.hpp`](../common/include/game/cooking/BoxItemCookEquip.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `deselect`, `on_select`, `slot_x`, `slot_y`, `ingredient_get` |
| `BoxItemCookFridge` | `CookCell` | `BoxItemCookFridge.cpp` | `game/cooking` | [`BoxItemCookFridge.hpp`](../common/include/game/cooking/BoxItemCookFridge.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `slot_x`, `slot_y`, `ingredient_get` |
| `BoxItemCookRuck` | `CookCell` | `BoxItemCookRuck.cpp` | `game/cooking` | [`BoxItemCookRuck.hpp`](../common/include/game/cooking/BoxItemCookRuck.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `slot_x`, `slot_y`, `ingredient_get` |
| `BoxItemEquip` | `StorageCell` | `BoxItemEquip.cpp` | `ui/rucksack` | [`BoxItemEquip.hpp`](../common/include/ui/rucksack/BoxItemEquip.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `deselect`, `on_select`, `slot_x`, `slot_y` |
| `BoxItemRuck` | `StorageCell` | `BoxItemRuck.cpp` | `ui/rucksack` | [`BoxItemRuck.hpp`](../common/include/ui/rucksack/BoxItemRuck.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `slot_x`, `slot_y`, `accepts` |
| `BoxItemSuteki` | `ItemCell` | `BoxItemSuteki.cpp` | `ui/rucksack` | [`BoxItemSuteki.hpp`](../common/include/ui/rucksack/BoxItemSuteki.hpp) | overrides `render`, `press`, `outside`, `not_touching`, `count_digits_are_red`, `stack_read`, `count`, `slot_x`, `slot_y` |
| `BoxItemSutekiEquip` | `SutekiCell` | `BoxItemSutekiEquip.cpp` | `ui/rucksack` | [`BoxItemSutekiEquip.hpp`](../common/include/ui/rucksack/BoxItemSutekiEquip.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `deselect`, `on_select`, `slot_x`, `slot_y` |
| `BoxItemSutekiRuck` | `SutekiCell` | `BoxItemSutekiRuck.cpp` | `ui/rucksack` | [`BoxItemSutekiRuck.hpp`](../common/include/ui/rucksack/BoxItemSutekiRuck.hpp) | overrides `stack_write`, `circle_refresh`, `circle_create`, `stack_read`, `slot_x`, `slot_y` |
| `BoxPage` | `ConsolePage` | `BoxPage.cpp` | `ui/rucksack` | [`BoxPage.hpp`](../common/include/ui/rucksack/BoxPage.hpp) | overrides `update`, `render` |
| `BoxPageRuck` | `ConsolePage` | `BoxPageRuck.cpp` | `ui/rucksack` | [`BoxPageRuck.hpp`](../common/include/ui/rucksack/BoxPageRuck.hpp) | overrides `update`, `render`, `tool_choose` |
| `BoxSuteki` | `BoxBase` | `BoxSuteki.cpp` | `ui/rucksack` | [`BoxSuteki.hpp`](../common/include/ui/rucksack/BoxSuteki.hpp) | overrides `update`, `render`, `back`, `detail_show`, `detail_clear`, `message_done`, `handle_keys` |
| `BoxSutekiWeapon` | - | `BoxSutekiWeapon.cpp` | `ui/rucksack` | [`BoxSutekiWeapon.hpp`](../common/include/ui/rucksack/BoxSutekiWeapon.hpp) | destructor only |
| `BoxTool` | `BoxBase` | `BoxTool.cpp` | `ui/rucksack` | [`BoxTool.hpp`](../common/include/ui/rucksack/BoxTool.hpp) | overrides `detail_show`, `detail_clear` |
| `BoxTrunkCook` | `ConsoleTrunk` | `BoxTrunkCook.cpp` | `game/cooking` | [`BoxTrunkCook.hpp`](../common/include/game/cooking/BoxTrunkCook.hpp) | overrides `turn`, `update` |
| `BoxTrunkEquip` | `ConsoleTrunk` | `BoxTrunkEquip.cpp` | `ui/rucksack` | [`BoxTrunkEquip.hpp`](../common/include/ui/rucksack/BoxTrunkEquip.hpp) | inherits all |
| `BoxTrunkRuck` | `ConsoleTrunk` | `BoxTrunkRuck.cpp` | `ui/rucksack` | [`BoxTrunkRuck.hpp`](../common/include/ui/rucksack/BoxTrunkRuck.hpp) | inherits all |
| `BoxTrunkStorage` | `ConsoleTrunk` | (unknown) | `ui/rucksack` | [`box_trunk_storage.hpp`](../common/include/ui/rucksack/box_trunk_storage.hpp) | overrides `accepts`, `update`, `render` |
| `Butterfly` | `AnimalActorBase` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | inherits all |
| `ButterflyBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | overrides `update`, `start`, `stop` |
| `Calendar` | `ObjectNode` | `Calendar.cpp` | `game/calendar` | [`Calendar.hpp`](../common/include/game/calendar/Calendar.hpp) | overrides `update`, `render` |
| `CalendarDay` | `MenuWidget` | `CalendarDay.cpp` | `game/calendar` | [`CalendarDay.hpp`](../common/include/game/calendar/CalendarDay.hpp) | overrides `update`, `render`, `press` |
| `CalendarReturnButton` | `MenuWidget` | (unknown) | `game/calendar` | [`calendar_return_button.hpp`](../common/include/game/calendar/calendar_return_button.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `CalendarTitle` | - | (unknown) | `game/calendar` | [`calendar_title.hpp`](../common/include/game/calendar/calendar_title.hpp) | adds `render` |
| `CellCacheEntry` | `ResourceCacheEntry` | (unknown) | `system/filesystem` | [`resource_cache.hpp`](../common/include/system/filesystem/resource_cache.hpp) | inherits all |
| `CellVramTrans` | `Singleton<CellVramTrans>` | `cellVramTrans.cpp` | `system/sprite` | [`cellVramTrans.hpp`](../common/include/system/sprite/cellVramTrans.hpp) | inherits all |
| `ChatLobby` | `ObjectNode` | `ChatLobby.cpp` | `game/wifi` | [`ChatLobby.hpp`](../common/include/game/wifi/ChatLobby.hpp) | overrides `update`, `render`, `vblank` |
| `Cicada` | `AnimalActorBase` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | inherits all |
| `CicadaBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | overrides `update`, `start`, `stop` |
| `ConsoleArrow` | `MenuWidget` | `ConsoleArrow.cpp` | `ui/rucksack` | [`ConsoleArrow.hpp`](../common/include/ui/rucksack/ConsoleArrow.hpp) | overrides `update`, `press` |
| `ConsoleBackground` | `MenuWidget` | (unknown) | `ui/rucksack` | [`console_background.hpp`](../common/include/ui/rucksack/console_background.hpp) | overrides `render`, `press` |
| `ConsoleBase` | `ObjectNode` | `ConsoleBase.cpp` | `ui/rucksack` | [`ConsoleBase.hpp`](../common/include/ui/rucksack/ConsoleBase.hpp) | overrides `update`, `render`; adds `back`, `detail_show = 0`, `detail_clear = 0`, `make_drag`, `input_enabled_set`, `message_done` |
| `ConsolePage` | - | `ConsolePage.cpp` | `ui/rucksack` | [`ConsolePage.hpp`](../common/include/ui/rucksack/ConsolePage.hpp) | adds `update`, `render`, `tool_choose` |
| `ConsoleReturnButton` | `MenuWidget` | (unknown) | `ui/rucksack` | [`console_return_button.hpp`](../common/include/ui/rucksack/console_return_button.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `ConsoleTrunk` | - | `ConsoleTrunk.cpp` | `ui/rucksack` | [`ConsoleTrunk.hpp`](../common/include/ui/rucksack/ConsoleTrunk.hpp) | adds `turn`, `accepts`, `update`, `render` |
| `Cook` | `ObjectNode` | `Cook.cpp` | `game/cooking` | [`Cook.hpp`](../common/include/game/cooking/Cook.hpp) | overrides `update`, `render` |
| `CookArrow` | `MenuWidget` | `CookArrow.cpp` | `game/cooking` | [`CookArrow.hpp`](../common/include/game/cooking/CookArrow.hpp) | overrides `update`, `press` |
| `CookButton` | `MenuWidget` | `CookButton.cpp` | `game/cooking` | [`CookButton.hpp`](../common/include/game/cooking/CookButton.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `CookCell` | `ItemCell` | (unknown) | `game/cooking` | [`cook_cell.hpp`](../common/include/game/cooking/cook_cell.hpp) | overrides `render`, `press`, `outside`, `not_touching`; adds `ingredient_get = 0` |
| `CookPane` | - | (unknown) | `game/cooking` | [`cook_pane.hpp`](../common/include/game/cooking/cook_pane.hpp) | destructor only |
| `CookWindow` | - | `CookWindow.cpp` | `game/cooking` | [`CookWindow.hpp`](../common/include/game/cooking/CookWindow.hpp) | destructor only |
| `CoopFeederDeck` | `IdDeck<int, 12>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries` |
| `CowMinigame` | `Minigame` | (unknown) | `game/minigames` | [`cow_minigame.hpp`](../common/include/game/minigames/cow_minigame.hpp) | overrides `next_step`, `pre_update`, `post_update` |
| `CowMusicAnim` | `CowMusicPart` | (unknown) | `game/minigames` | [`cow_music_node.hpp`](../common/include/game/minigames/cow_music_node.hpp) | overrides `update`, `post_update` |
| `CowMusicFanim` | `CowMusicPart` | (unknown) | `game/minigames` | [`cow_music_node.hpp`](../common/include/game/minigames/cow_music_node.hpp) | overrides `update`, `post_update` |
| `CowMusicNode` | `ObjectNode` | (unknown) | `game/minigames` | [`cow_music_node.hpp`](../common/include/game/minigames/cow_music_node.hpp) | overrides `update`, `render` |
| `CowMusicPart` | - | (unknown) | `game/minigames` | [`cow_music_node.hpp`](../common/include/game/minigames/cow_music_node.hpp) | adds `update`, `post_update` |
| `DebugAssertCtx` | - | (unknown) | `system/debug` | [`debug_assert_ctx.hpp`](../common/include/system/debug/debug_assert_ctx.hpp) | adds `report`, `install`, `is_ignored`, `ignore`, `display` |
| `DebugAssertDisplayCtx` | `DebugAssertCtx` | (unknown) | `system/debug` | [`debug_print.hpp`](../common/include/system/debug/debug_print.hpp) | overrides `display` |
| `Deck<AnimalPosition, 26>` | - | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | adds `clear_entries = 0`, `fill_entries = 0`, `shuffle_entries = 0` |
| `Deck<AnimalPosition, 4>` | - | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | adds `clear_entries = 0`, `fill_entries = 0`, `shuffle_entries = 0` |
| `Deck<int, 12>` | - | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | adds `clear_entries = 0`, `fill_entries = 0`, `shuffle_entries = 0` |
| `Deck<int, 2>` | - | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | adds `clear_entries = 0`, `fill_entries = 0`, `shuffle_entries = 0` |
| `Deck<unsigned long, 26>` | - | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | adds `clear_entries = 0`, `fill_entries = 0`, `shuffle_entries = 0` |
| `DiaryButton` | `MenuWidget` | `DiaryButton.cpp` | `ui/diary` | [`DiaryButton.hpp`](../common/include/ui/diary/DiaryButton.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `DiaryLabel` | `MenuWidget` | `DiaryLabel.cpp` | `ui/diary` | [`DiaryLabel.hpp`](../common/include/ui/diary/DiaryLabel.hpp) | overrides `update`, `press` |
| `DiaryMessageRow` | - | (unknown) | `ui/diary` | [`diary_message_row.hpp`](../common/include/ui/diary/diary_message_row.hpp) | destructor only |
| `DiaryReturnButton` | `MenuWidget` | (unknown) | `ui/diary` | [`diary_return_button.hpp`](../common/include/ui/diary/diary_return_button.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `DiaryScreen` | `ObjectNode` | `Diary.cpp` | `ui/diary` | [`Diary.hpp`](../common/include/ui/diary/Diary.hpp) | overrides `update`, `render` |
| `DogActor` | `DogActorBase` | (unknown) | `game/animals` | [`dog_actor.hpp`](../common/include/game/animals/dog_actor.hpp) | overrides `action_handler`, `medicine`, `bell_answer`, `approach_arrived`, `hit`, `can_be_pushed`, `is_not_held`, `walk_step`, `let_go`, `chase_start`, `chase_missed`, `target_reached` |
| `DogActorBase` | `AnimalActorBase` | (unknown) | `game/animals` | [`dog_actor_base.hpp`](../common/include/game/animals/dog_actor_base.hpp) | adds `chase_start`, `attack_target`, `chase_missed`, `target_reached` |
| `DogChasePause` | `AnimalBehavior` | (unknown) | `game/animals` | [`dog_actor_base.hpp`](../common/include/game/animals/dog_actor_base.hpp) | overrides `update`, `start`, `stop` |
| `DragBlock` | - | (unknown) | `ui/rucksack` | [`drag_block.hpp`](../common/include/ui/rucksack/drag_block.hpp) | adds `drag_refused = 0` |
| `Dragonfly` | `AnimalActorBase` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | inherits all |
| `DragonflyBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | overrides `update`, `start`, `stop` |
| `DSFarmScriptPlayer` | `ScriptVm` | `DSFarmScriptPlayer.cpp` | `game/script` | [`DSFarmScriptPlayer.hpp`](../common/include/game/script/DSFarmScriptPlayer.hpp) | overrides `close`, `dispatch`; adds `event_start_hook`, `closed`, `tick_hook` |
| `Effect` | `ObjectNode` | `Effect.cpp` | `system/render` | [`Effect.hpp`](../common/include/system/render/Effect.hpp) | overrides `update`, `render` |
| `EffectManager` | `Singleton<EffectManager>` | (unknown) | `system/render` | [`effect_manager.hpp`](../common/include/system/render/effect_manager.hpp) | inherits all |
| `EffectNode` | `ObjectNode` | (unknown) | `game/minigames` | [`effect_node.hpp`](../common/include/game/minigames/effect_node.hpp) | overrides `update`, `render`, `vblank`; adds `update_hook`, `render_hook`, `vblank_hook` |
| `EffectWeather` | `ObjectNode` | `EffectWeather.cpp` | `game/calendar` | [`EffectWeather.hpp`](../common/include/game/calendar/EffectWeather.hpp) | overrides `update` |
| `Egg` | `FieldObject` | `Egg.cpp` | `game/animals` | [`Egg.hpp`](../common/include/game/animals/Egg.hpp) | overrides `update`, `render` |
| `EndButtonNode` | `TouchButtonNode` | (unknown) | `game/minigames` | [`end_button_node.hpp`](../common/include/game/minigames/end_button_node.hpp) | overrides `notify` |
| `EquipPage` | `ConsolePage` | (unknown) | `ui/rucksack` | [`equip_page.hpp`](../common/include/ui/rucksack/equip_page.hpp) | overrides `render`, `tool_choose` |
| `FadeOverlay` | `Singleton<FadeOverlay>` | (unknown) | `system/sprite` | [`fade_overlay.hpp`](../common/include/system/sprite/fade_overlay.hpp) | inherits all |
| `FieldActor` | `FieldObject` | (unknown) | `game/animals` | [`field_actor.hpp`](../common/include/game/animals/field_actor.hpp) | overrides `update = 0`, `render = 0`, `vblank = 0` |
| `FieldEntryScene` | `ObjectNode` | (unknown) | `system/scene` | [`field_entry_scene.hpp`](../common/include/system/scene/field_entry_scene.hpp) | overrides `update` |
| `FieldMenuRowButton` | `MenuRegion` | `PlayerMenuIcon.cpp` | `ui/field` | [`PlayerMenuIcon.hpp`](../common/include/ui/field/PlayerMenuIcon.hpp) | inherits all |
| `FieldMenuTab` | `MenuRegion` | `PlayerMenuIcon.cpp` | `ui/field` | [`PlayerMenuIcon.hpp`](../common/include/ui/field/PlayerMenuIcon.hpp) | inherits all |
| `FieldObject` | `ObjectNode` | (unknown) | `game/field` | [`field_object.hpp`](../common/include/game/field/field_object.hpp) | adds `set_pos`, `set_xyz`, `pos`, `target_pos`, `set_facing_direction`, `in_reach`, `touched` |
| `FieldScene` | `ObjectNode`, `DSFarmScriptPlayer` | `Game.cpp` | `game/field` | [`Game.hpp`](../common/include/game/field/Game.hpp) | overrides `update`, `render`, `vblank`; adds `event_start_hook`, `closed`, `dispatch` |
| `File` | - | `File.cpp` | `system/filesystem` | [`File.hpp`](../common/include/system/filesystem/File.hpp) | destructor only |
| `Firefly` | `AnimalActorBase` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | inherits all |
| `FireflyBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | overrides `update`, `start`, `stop` |
| `FishDataBase` | `Singleton<FishDataBase>` | `FishDataBase.cpp` | `game/fishing` | [`FishDataBase.hpp`](../common/include/game/fishing/FishDataBase.hpp) | inherits all |
| `FixedArray<AnimalActorBase*>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<AnimalBehavior*>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<AnimalPosition>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<bool>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<CachedFile>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<Cell*>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<FieldObject*>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<int>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<long>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<MilkBottle>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<ModelAnmChannel>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<ModelAnmWrapper*>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<ObjectPoolEntry>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<Slot<AnimalActorBase> >` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<unsigned char>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedArray<unsigned long>` | - | (unknown) | `common` | [`fixed_array.hpp`](../common/include/common/fixed_array.hpp) | adds `begin = 0`, `begin = 0`, `end = 0`, `end = 0`, `size = 0`, `operator[] = 0`, `operator[] = 0`, `empty = 0` |
| `FixedList<AnimalPosition, 26>` | `FixedArray<AnimalPosition>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<AnimalPosition, 4>` | `FixedArray<AnimalPosition>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<bool, 4>` | `FixedArray<bool>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<FieldObject*, 50>` | `FixedArray<FieldObject*>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<int, 12>` | `FixedArray<int>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<int, 2>` | `FixedArray<int>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<int, 58>` | `FixedArray<int>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedList<unsigned long, 26>` | `FixedArray<unsigned long>` | (unknown) | `common` | [`fixed_list.hpp`](../common/include/common/fixed_list.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedPtrSet<AnimalActorBase, 4>` | `FixedArray<AnimalActorBase*>` | (unknown) | `game/animals` | [`actor_registry.hpp`](../common/include/game/animals/actor_registry.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `FixedPtrSet<AnimalActorBase, 8>` | `FixedArray<AnimalActorBase*>` | (unknown) | `game/animals` | [`actor_registry.hpp`](../common/include/game/animals/actor_registry.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `Font` | - | `Font.cpp` | `system/text` | [`Font.hpp`](../common/include/system/text/Font.hpp) | destructor only |
| `FontFile` | - | `Font.cpp` | `system/text` | [`Font.hpp`](../common/include/system/text/Font.hpp) | destructor only |
| `FontManager` | `ManageList` | `FontManager.cpp` | `system/text` | [`FontManager.hpp`](../common/include/system/text/FontManager.hpp) | inherits all |
| `FontNode` | `ManageListNode` | `FontNode.cpp` | `system/text` | [`FontNode.hpp`](../common/include/system/text/FontNode.hpp) | overrides `draw` |
| `ForageManager` | `Singleton<ForageManager>` | (unknown) | `game/field` | [`forage_manager.hpp`](../common/include/game/field/forage_manager.hpp) | inherits all |
| `Friendcode` | `ObjectNode` | `Friendcode.cpp` | `game/wifi` | [`Friendcode.hpp`](../common/include/game/wifi/Friendcode.hpp) | overrides `update`, `render`, `vblank` |
| `FriendList` | `ObjectNode` | `FriendList.cpp` | `game/wifi` | [`FriendList.hpp`](../common/include/game/wifi/FriendList.hpp) | overrides `update`, `render`, `vblank` |
| `FriendRoster` | `Singleton<FriendRoster>` | (unknown) | `game/wifi` | [`friend_roster.hpp`](../common/include/game/wifi/friend_roster.hpp) | inherits all |
| `Frog` | `AnimalActorBase` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | inherits all |
| `FrogBehavior` | `AnimalBehavior` | (unknown) | `game/animals` | [`critter.hpp`](../common/include/game/animals/critter.hpp) | overrides `update`, `start`, `stop` |
| `GameApp` | - | `FarmMain.cpp` | `main` | [`FarmMain.hpp`](../common/include/main/FarmMain.hpp) | destructor only |
| `GameState` | `Singleton<GameState>` | (unknown) | `game/game_state` | [`game_state.hpp`](../common/include/game/game_state/game_state.hpp) | inherits all |
| `GoodIconNode` | `IconNode` | (unknown) | `game/minigames` | [`icon_node.hpp`](../common/include/game/minigames/icon_node.hpp) | inherits all |
| `Ground` | `ObjectNode` | `ground.cpp` | `game/field` | [`ground.hpp`](../common/include/game/field/ground.hpp) | overrides `update`, `render` |
| `GroundObject` | `FieldObject` | (unknown) | `game/field` | [`ground_object.hpp`](../common/include/game/field/ground_object.hpp) | overrides `update`, `render` |
| `HandNode` | `ObjectNode` | (unknown) | `game/minigames` | [`hand_node.hpp`](../common/include/game/minigames/hand_node.hpp) | overrides `update`, `render` |
| `HeapArray<Cell*>` | `FixedArray<Cell*>` | (unknown) | `common` | [`heap_array.hpp`](../common/include/common/heap_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `HeapArray<ModelAnmChannel>` | `FixedArray<ModelAnmChannel>` | (unknown) | `common` | [`heap_array.hpp`](../common/include/common/heap_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `HeapArray<ObjectPoolEntry>` | `FixedArray<ObjectPoolEntry>` | (unknown) | `common` | [`heap_array.hpp`](../common/include/common/heap_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `HeapArray<unsigned char>` | `FixedArray<unsigned char>` | (unknown) | `common` | [`heap_array.hpp`](../common/include/common/heap_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `HeapArray<unsigned long>` | `FixedArray<unsigned long>` | (unknown) | `common` | [`heap_array.hpp`](../common/include/common/heap_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `HeartNode` | `LoopingEffectNode` | (unknown) | `game/minigames` | [`looping_effect_node.hpp`](../common/include/game/minigames/looping_effect_node.hpp) | inherits all |
| `IconNode` | `SpriteEffectNode` | (unknown) | `game/minigames` | [`icon_node.hpp`](../common/include/game/minigames/icon_node.hpp) | overrides `update_hook` |
| `IdDeck<int, 12>` | `Deck<int, 12>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `clear_entries`, `fill_entries`, `shuffle_entries` |
| `IdDeck<int, 2>` | `Deck<int, 2>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `clear_entries`, `fill_entries`, `shuffle_entries` |
| `IdDeck<unsigned long, 26>` | `Deck<unsigned long, 26>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `clear_entries`, `fill_entries`, `shuffle_entries` |
| `ImageCacheEntry` | `ResourceCacheEntry` | (unknown) | `system/filesystem` | [`resource_cache.hpp`](../common/include/system/filesystem/resource_cache.hpp) | inherits all |
| `Inhabitant` | `FieldActor` | `Inhabitant.cpp` | `game/npcs` | [`Inhabitant.hpp`](../common/include/game/npcs/Inhabitant.hpp) | overrides `update`, `render`, `vblank` |
| `InhabitantManager` | `Singleton<InhabitantManager>` | `InhabitantManager.cpp` | `game/npcs` | [`InhabitantManager.hpp`](../common/include/game/npcs/InhabitantManager.hpp) | inherits all |
| `InputBirthday` | `ObjectNode` | `InputBirthday.cpp` | `ui/name_entry` | [`InputBirthday.hpp`](../common/include/ui/name_entry/InputBirthday.hpp) | overrides `update`, `render` |
| `InputBirthdayBg` | - | (unknown) | `ui/name_entry` | [`input_birthday_bg.hpp`](../common/include/ui/name_entry/input_birthday_bg.hpp) | destructor only |
| `InputBirthdayButton` | `MenuWidget` | (unknown) | `ui/name_entry` | [`input_birthday_button.hpp`](../common/include/ui/name_entry/input_birthday_button.hpp) | overrides `update`, `press`; adds `apply = 0`, `cursor_sequence = 0`, `cursor_x = 0`, `cursor_y = 0` |
| `InputBirthdayDate` | - | (unknown) | `ui/name_entry` | [`input_birthday_date.hpp`](../common/include/ui/name_entry/input_birthday_date.hpp) | destructor only |
| `InputBirthdayDay` | `InputBirthdayButton` | `InputBirthdayDay.cpp` | `ui/name_entry` | [`InputBirthdayDay.hpp`](../common/include/ui/name_entry/InputBirthdayDay.hpp) | overrides `render`, `apply`, `cursor_sequence`, `cursor_x`, `cursor_y` |
| `InputBirthdayOk` | `MenuWidget` | (unknown) | `ui/name_entry` | [`input_birthday_ok.hpp`](../common/include/ui/name_entry/input_birthday_ok.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `InputBirthdaySeason` | `InputBirthdayButton` | `InputBirthdaySeason.cpp` | `ui/name_entry` | [`InputBirthdaySeason.hpp`](../common/include/ui/name_entry/InputBirthdaySeason.hpp) | overrides `render`, `apply`, `cursor_sequence`, `cursor_x`, `cursor_y` |
| `InputScreen` | `ObjectNode` | `InputScreen.cpp` | `ui/name_entry` | [`InputScreen.hpp`](../common/include/ui/name_entry/InputScreen.hpp) | overrides `update`, `render` |
| `InputScreenBg` | - | (unknown) | `ui/name_entry` | [`input_screen_bg.hpp`](../common/include/ui/name_entry/input_screen_bg.hpp) | destructor only |
| `InputScreenDisp` | - | `InputScreenDisp.cpp` | `ui/name_entry` | [`InputScreenDisp.hpp`](../common/include/ui/name_entry/InputScreenDisp.hpp) | destructor only |
| `InputScreenDispChar` | `MenuWidget` | `InputScreenDispChar.cpp` | `ui/name_entry` | [`InputScreenDispChar.hpp`](../common/include/ui/name_entry/InputScreenDispChar.hpp) | overrides `update`, `render`, `press` |
| `InputScreenKeyboard` | - | (unknown) | `ui/name_entry` | [`input_screen_keyboard.hpp`](../common/include/ui/name_entry/input_screen_keyboard.hpp) | destructor only |
| `InputScreenKeyBoardChar` | `MenuWidget` | `InputScreenKeyBoardChar.cpp` | `ui/name_entry` | [`InputScreenKeyBoardChar.hpp`](../common/include/ui/name_entry/InputScreenKeyBoardChar.hpp) | overrides `update`, `render`, `press` |
| `InputScreenKeyMode` | `MenuWidget` | `InputScreenKeyMode.cpp` | `ui/name_entry` | [`InputScreenKeyMode.hpp`](../common/include/ui/name_entry/InputScreenKeyMode.hpp) | overrides `render`, `press` |
| `InputScreenOk` | `MenuWidget` | (unknown) | `ui/name_entry` | [`input_screen_ok.hpp`](../common/include/ui/name_entry/input_screen_ok.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `Item` | `FieldObject` | `Item.cpp` | `game/items` | [`Item.hpp`](../common/include/game/items/Item.hpp) | overrides `update`, `render`, `touched` |
| `ItemCell` | `MenuWidget` | (unknown) | `ui/rucksack` | [`item_cell.hpp`](../common/include/ui/rucksack/item_cell.hpp) | overrides `update`, `render`, `press`, `outside`, `not_touching`; adds `tap`, `stack_write`, `drag_finish`, `drop_refused`, `bind_page`, `circle_refresh`, `circle_create`, `count_digits_are_red`, `contents_changed`, `stack_read`, `count`, `depth`, `deselect`, `on_select`, `slot_x = 0`, `slot_y = 0`, `accepts` |
| `ItemDataBase` | `Singleton<ItemDataBase>` | `ItemDataBase.cpp` | `game/items` | [`ItemDataBase.hpp`](../common/include/game/items/ItemDataBase.hpp) | inherits all |
| `KemuriNode` | `ModelEffectNode` | (unknown) | `game/minigames` | [`kemuri_node.hpp`](../common/include/game/minigames/kemuri_node.hpp) | overrides `pre_update_hook`, `post_update_hook` |
| `KirakiraNode` | `LoopingEffectNode` | (unknown) | `game/minigames` | [`looping_effect_node.hpp`](../common/include/game/minigames/looping_effect_node.hpp) | inherits all |
| `LanguageBack` | - | (unknown) | `ui/title` | [`language_back.hpp`](../common/include/ui/title/language_back.hpp) | destructor only |
| `LanguageButton` | `MenuWidget` | `LanguageButton.cpp` | `ui/title` | [`LanguageButton.hpp`](../common/include/ui/title/LanguageButton.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `LanguageLabel` | `MenuWidget` | `LanguageLabel.cpp` | `ui/title` | [`LanguageLabel.hpp`](../common/include/ui/title/LanguageLabel.hpp) | overrides `press`, `outside`, `not_touching` |
| `LanguageMain` | `ObjectNode` | `LanguageMain.cpp` | `ui/title` | [`LanguageMain.hpp`](../common/include/ui/title/LanguageMain.hpp) | overrides `update`, `render` |
| `LanguageWindow` | - | `LanguageWindow.cpp` | `ui/title` | [`LanguageWindow.hpp`](../common/include/ui/title/LanguageWindow.hpp) | destructor only |
| `LicenseLogo` | `ObjectNode` | `LicenseLogo.cpp` | `ui/title` | [`LicenseLogo.hpp`](../common/include/ui/title/LicenseLogo.hpp) | overrides `update`, `render`, `vblank` |
| `LoopingEffectNode` | `ModelEffectNode` | (unknown) | `game/minigames` | [`looping_effect_node.hpp`](../common/include/game/minigames/looping_effect_node.hpp) | inherits all |
| `ManageList` | - | `ManageList.cpp` | `system/objects` | [`ManageList.hpp`](../common/include/system/objects/ManageList.hpp) | adds `reset` |
| `ManageListNode` | - | `ManageList.cpp` | `system/objects` | [`ManageList.hpp`](../common/include/system/objects/ManageList.hpp) | adds `deactivate`, `update`, `draw` |
| `Map3d` | `ObjectNode` | `map3d.cpp` | `game/field` | [`map3d.hpp`](../common/include/game/field/map3d.hpp) | overrides `update`, `render` |
| `MenuRegion` | - | `PlayerMenuIcon.cpp` | `ui/field` | [`PlayerMenuIcon.hpp`](../common/include/ui/field/PlayerMenuIcon.hpp) | destructor only |
| `MenuWidget` | - | (unknown) | `ui` | [`menu_widget.hpp`](../common/include/ui/menu_widget.hpp) | adds `update`, `render`, `press`, `outside`, `not_touching` |
| `MessageManager` | `Singleton<MessageManager>` | `MessageManager.cpp` | `system/text` | [`MessageManager.hpp`](../common/include/system/text/MessageManager.hpp) | inherits all |
| `MilkBottleArray` | `FixedArray<MilkBottle>` | (unknown) | `game/minigames` | [`milk_bottle_row.hpp`](../common/include/game/minigames/milk_bottle_row.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `MilkBottleRow` | `ObjectNode` | (unknown) | `game/minigames` | [`milk_bottle_row.hpp`](../common/include/game/minigames/milk_bottle_row.hpp) | overrides `update`, `render` |
| `MilkingMachineNode` | `ObjectNode` | (unknown) | `game/minigames` | [`milking_machine_node.hpp`](../common/include/game/minigames/milking_machine_node.hpp) | overrides `update` |
| `Minigame` | `Singleton<Minigame>` | (unknown) | `game/minigames` | [`minigame.hpp`](../common/include/game/minigames/minigame.hpp) | adds `next_step`, `pre_update`, `post_update` |
| `MinigameScene` | `ObjectNode` | (unknown) | `game/minigames` | [`minigame_scene.hpp`](../common/include/game/minigames/minigame_scene.hpp) | overrides `update`, `render`, `vblank` |
| `MiniMap` | `ObjectNode` | `MiniMap.cpp` | `ui/field` | [`MiniMap.hpp`](../common/include/ui/field/MiniMap.hpp) | overrides `update`, `render`, `vblank`; adds `build_parts` |
| `MMVLogo` | `ObjectNode` | `MMVLogo.cpp` | `ui/title` | [`MMVLogo.hpp`](../common/include/ui/title/MMVLogo.hpp) | overrides `update`, `render`, `vblank` |
| `ModelAnmWrapperSlots` | `FixedArray<ModelAnmWrapper*>` | (unknown) | `game/minigames` | [`model_node.hpp`](../common/include/game/minigames/model_node.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `ModelEffectNode` | `EffectNode` | (unknown) | `game/minigames` | [`model_effect_node.hpp`](../common/include/game/minigames/model_effect_node.hpp) | overrides `update_hook`, `render_hook`; adds `pre_update_hook`, `post_update_hook` |
| `ModelList` | `Singleton<ModelList>` | `model.cpp` | `system/render` | [`model.hpp`](../common/include/system/render/model.hpp) | inherits all |
| `ModelNode` | - | (unknown) | `game/minigames` | [`model_node.hpp`](../common/include/game/minigames/model_node.hpp) | adds `update`, `render` |
| `Msg` | `ObjectNode` | `Msg.cpp` | `system/text` | [`Msg.hpp`](../common/include/system/text/Msg.hpp) | overrides `update`, `render` |
| `MsgSelect` | - | `MsgSelect.cpp` | `system/text` | [`MsgSelect.hpp`](../common/include/system/text/MsgSelect.hpp) | destructor only |
| `MsgTalk` | - | `MsgTalk.cpp` | `system/text` | [`MsgTalk.hpp`](../common/include/system/text/MsgTalk.hpp) | destructor only |
| `NadenadeAnimalBody` | `NadenadeAnimalPart` | (unknown) | `game/minigames` | [`nadenade_animal_node.hpp`](../common/include/game/minigames/nadenade_animal_node.hpp) | overrides `update`, `post_update` |
| `NadenadeAnimalCheek` | `NadenadeAnimalPart` | (unknown) | `game/minigames` | [`nadenade_animal_node.hpp`](../common/include/game/minigames/nadenade_animal_node.hpp) | overrides `update`, `post_update` |
| `NadenadeAnimalFanim` | `NadenadeAnimalPart` | (unknown) | `game/minigames` | [`nadenade_animal_node.hpp`](../common/include/game/minigames/nadenade_animal_node.hpp) | inherits all |
| `NadenadeAnimalNode` | `ObjectNode` | (unknown) | `game/minigames` | [`nadenade_animal_node.hpp`](../common/include/game/minigames/nadenade_animal_node.hpp) | overrides `update`, `render` |
| `NadenadeAnimalPart` | - | (unknown) | `game/minigames` | [`nadenade_animal_node.hpp`](../common/include/game/minigames/nadenade_animal_node.hpp) | adds `update`, `post_update` |
| `NadenadeClosingNode` | `ObjectNode` | (unknown) | `game/minigames` | [`nadenade_closing_node.hpp`](../common/include/game/minigames/nadenade_closing_node.hpp) | overrides `update` |
| `NadenadeMinigame` | `Minigame` | (unknown) | `game/minigames` | [`nadenade_minigame.hpp`](../common/include/game/minigames/nadenade_minigame.hpp) | overrides `next_step`, `pre_update`, `post_update` |
| `NATLogo` | `ObjectNode` | `NATLogo.cpp` | `ui/title` | [`NATLogo.hpp`](../common/include/ui/title/NATLogo.hpp) | overrides `update`, `render`, `vblank` |
| `NpcActionPatternWalker` | `NpcWalkBehavior` | (unknown) | `game/npcs` | [`npc_action_pattern_walker.hpp`](../common/include/game/npcs/npc_action_pattern_walker.hpp) | overrides `update`, `at_target`, `can_be_touched` |
| `NpcGoto` | `NpcWalkBehavior` | (unknown) | `game/npcs` | [`npc_goto.hpp`](../common/include/game/npcs/npc_goto.hpp) | overrides `update`, `at_target`, `can_be_touched` |
| `NpcScheduleFollower` | `NpcWalkBehavior` | (unknown) | `game/npcs` | [`npc_schedule_follower.hpp`](../common/include/game/npcs/npc_schedule_follower.hpp) | overrides `update`, `at_target`, `can_be_touched` |
| `NpcWalkBehavior` | - | (unknown) | `game/npcs` | [`npc_walk_behavior.hpp`](../common/include/game/npcs/npc_walk_behavior.hpp) | adds `update = 0`, `at_target = 0`, `can_be_touched = 0` |
| `ObjectNode` | - | (unknown) | `system/objects` | [`object_node.hpp`](../common/include/system/objects/object_node.hpp) | adds `update`, `render`, `vblank` |
| `ObjectPool` | - | (unknown) | `system/objects` | [`object_node.hpp`](../common/include/system/objects/object_node.hpp) | destructor only |
| `OnpuNode` | `LoopingEffectNode` | (unknown) | `game/minigames` | [`looping_effect_node.hpp`](../common/include/game/minigames/looping_effect_node.hpp) | inherits all |
| `OpeningScreen` | `ObjectNode` | `OpeningScreen.cpp` | `ui/title` | [`OpeningScreen.hpp`](../common/include/ui/title/OpeningScreen.hpp) | overrides `update`, `render`, `vblank` |
| `Operation<Slot<AnimalActorBase> >` | - | (unknown) | `game/animals` | [`slot_functors.hpp`](../common/include/game/animals/slot_functors.hpp) | adds `operator() = 0` |
| `PaletteCacheEntry` | `ResourceCacheEntry` | (unknown) | `system/filesystem` | [`resource_cache.hpp`](../common/include/system/filesystem/resource_cache.hpp) | inherits all |
| `PawButtonNode` | `TouchButtonNode` | (unknown) | `game/minigames` | [`paw_button_node.hpp`](../common/include/game/minigames/paw_button_node.hpp) | overrides `notify` |
| `PetBinDeck` | `IdDeck<int, 2>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries` |
| `Player` | `FieldObject`, `PlayerMotion` | (unknown) | `game/player` | [`player.hpp`](../common/include/game/player/player.hpp) | overrides `update`, `set_pos`, `set_xyz`, `pos`, `target_pos`, `set_facing_direction` |
| `PlayerEquipmentIcon` | - | `PlayerEquipmentIcon.cpp` | `ui/field` | [`PlayerEquipmentIcon.hpp`](../common/include/ui/field/PlayerEquipmentIcon.hpp) | destructor only |
| `PlayerMenuIcon` | - | `PlayerMenuIcon.cpp` | `ui/field` | [`PlayerMenuIcon.hpp`](../common/include/ui/field/PlayerMenuIcon.hpp) | destructor only |
| `PlayerMotion` | - | `PlayerMotion.cpp` | `game/player` | [`PlayerMotion.hpp`](../common/include/game/player/PlayerMotion.hpp) | destructor only |
| `MotionCellSet` | - | `motion.cpp` | `game/player` | [`motion.hpp`](../common/include/game/player/motion.hpp) | destructor only |
| `PlayerToolSwing` | - | (unknown) | `game/player` | [`player_tool_swing.hpp`](../common/include/game/player/player_tool_swing.hpp) | destructor only |
| `PlayerUser` | `Player` | `PlayerUser.cpp` | `game/player` | [`PlayerUser.hpp`](../common/include/game/player/PlayerUser.hpp) | overrides `update`, `render`, `touched` |
| `PoolBase` | - | (unknown) | `game/animals` | [`pool_base.hpp`](../common/include/game/animals/pool_base.hpp) | destructor only |
| `PositionDeck<AnimalPosition, 26>` | `Deck<AnimalPosition, 26>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `clear_entries`, `fill_entries`, `shuffle_entries` |
| `PositionDeck<AnimalPosition, 4>` | `Deck<AnimalPosition, 4>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `clear_entries`, `fill_entries`, `shuffle_entries` |
| `Predicate<Slot<AnimalActorBase> >` | - | (unknown) | `game/animals` | [`slot_functors.hpp`](../common/include/game/animals/slot_functors.hpp) | adds `operator() = 0` |
| `Properties` | `ObjectNode` | `Properties.cpp` | `game/script` | [`Properties.hpp`](../common/include/game/script/Properties.hpp) | overrides `update`, `render` |
| `RanchGrassDeck` | `IdDeck<unsigned long, 26>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries` |
| `RankingDisp` | `ObjectNode` | `RankingDisp.cpp` | `game/wifi` | [`RankingDisp.hpp`](../common/include/game/wifi/RankingDisp.hpp) | overrides `update`, `render`, `vblank` |
| `RecordsObject` | `Singleton<RecordsObject>` | (unknown) | `game/game_state` | [`records_object.hpp`](../common/include/game/game_state/records_object.hpp) | inherits all |
| `RegionBox` | - | (unknown) | `common` | [`region_box.hpp`](../common/include/common/region_box.hpp) | destructor only |
| `ResourceBank` | `ResourceFileBank` | (unknown) | `system/filesystem` | [`resource_bank.hpp`](../common/include/system/filesystem/resource_bank.hpp) | overrides `empty`, `segment_count`, `size`, `offset`, `valid` |
| `ResourceBankCached` | `ResourceFileBank` | (unknown) | `system/filesystem` | [`resource_bank.hpp`](../common/include/system/filesystem/resource_bank.hpp) | overrides `empty`, `segment_count`, `size`, `offset`, `valid` |
| `ResourceBankInMemory` | `ResourceBankInterface` | (unknown) | `system/filesystem` | [`resource_bank.hpp`](../common/include/system/filesystem/resource_bank.hpp) | overrides `empty`, `segment_count`, `size`, `read`, `offset`, `valid` |
| `ResourceBankInterface` | - | (unknown) | `system/filesystem` | [`resource_bank.hpp`](../common/include/system/filesystem/resource_bank.hpp) | adds `empty = 0`, `segment_count = 0`, `size = 0`, `read = 0`, `offset = 0`, `valid = 0` |
| `ResourceCacheEntry` | - | (unknown) | `system/filesystem` | [`resource_cache.hpp`](../common/include/system/filesystem/resource_cache.hpp) | destructor only |
| `ResourceFileBank` | `ResourceBankInterface` | (unknown) | `system/filesystem` | [`resource_bank.hpp`](../common/include/system/filesystem/resource_bank.hpp) | overrides `read` |
| `Ruck` | `ConsoleBase` | `ruck.cpp` | `ui/rucksack` | [`ruck.hpp`](../common/include/ui/rucksack/ruck.hpp) | overrides `update`, `detail_show`, `detail_clear`, `make_drag`, `input_enabled_set` |
| `RuckButton` | `MenuWidget` | `RuckButton.cpp` | `ui/rucksack` | [`RuckButton.hpp`](../common/include/ui/rucksack/RuckButton.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `RuckCell` | `ItemCell` | (unknown) | `ui/rucksack` | [`ruck_cell.hpp`](../common/include/ui/rucksack/ruck_cell.hpp) | overrides `drop_refused`; adds `held_move_across` |
| `RuckDragCell` | `RuckCell`, `DragBlock` | (unknown) | `ui/rucksack` | [`ruck_drag_cell.hpp`](../common/include/ui/rucksack/ruck_drag_cell.hpp) | overrides `press`, `outside`, `not_touching`, `drag_finish`, `depth`, `deselect`, `slot_x`, `slot_y`; adds `drag_refused` |
| `RuckItem` | `RuckCell` | `RuckItem.cpp` | `ui/rucksack` | [`RuckItem.hpp`](../common/include/ui/rucksack/RuckItem.hpp) | overrides `tap`, `stack_write`, `circle_refresh`, `circle_create`, `contents_changed`, `stack_read`, `slot_x`, `slot_y`, `accepts` |
| `RuckItemEquip` | `RuckCell` | `RuckItemEquip.cpp` | `ui/rucksack` | [`RuckItemEquip.hpp`](../common/include/ui/rucksack/RuckItemEquip.hpp) | overrides `tap`, `stack_write`, `circle_refresh`, `circle_create`, `contents_changed`, `stack_read`, `deselect`, `on_select`, `slot_x`, `slot_y`, `held_move_across` |
| `SceneCamera` | `ObjectNode` | (unknown) | `game/field` | [`scene_camera.hpp`](../common/include/game/field/scene_camera.hpp) | overrides `update`, `render` |
| `SceneManager` | `ObjectNode`, `Singleton<SceneManager>` | (unknown) | `system/scene` | [`scene_manager.hpp`](../common/include/system/scene/scene_manager.hpp) | overrides `update`, `render`, `vblank` |
| `SceneRequest` | `ObjectNode` | (unknown) | `game/field` | [`scene_request.hpp`](../common/include/game/field/scene_request.hpp) | overrides `update` |
| `ScreenFade` | `FieldObject` | (unknown) | `system/sprite` | [`screen_fade.hpp`](../common/include/system/sprite/screen_fade.hpp) | overrides `update`, `render` |
| `ScriptActor` | `AnimalActorBase` | (unknown) | `game/animals` | [`script_actor.hpp`](../common/include/game/animals/script_actor.hpp) | inherits all |
| `ScriptActorPool` | `PoolBase` | (unknown) | `game/animals` | [`script_actor_pool.hpp`](../common/include/game/animals/script_actor_pool.hpp) | inherits all |
| `ScriptActorSlots` | `FixedArray<Slot<AnimalActorBase> >` | (unknown) | `game/animals` | [`script_actor_pool.hpp`](../common/include/game/animals/script_actor_pool.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `ScriptIdleActor` | `AnimalActorBase` | (unknown) | `game/animals` | [`script_idle_actor.hpp`](../common/include/game/animals/script_idle_actor.hpp) | overrides `action_handler` |
| `ScriptStack` | - | (unknown) | `game/script` | [`script_vm.hpp`](../common/include/game/script/script_vm.hpp) | destructor only |
| `ScriptVm` | - | (unknown) | `game/script` | [`script_vm.hpp`](../common/include/game/script/script_vm.hpp) | adds `close`, `step`, `dispatch = 0` |
| `SheepMinigame` | `Minigame` | (unknown) | `game/minigames` | [`sheep_minigame.hpp`](../common/include/game/minigames/sheep_minigame.hpp) | overrides `next_step`, `pre_update`, `post_update` |
| `SheepNode` | `ObjectNode` | (unknown) | `game/minigames` | [`sheep_node.hpp`](../common/include/game/minigames/sheep_node.hpp) | overrides `update`, `render` |
| `SheepWoolModelNode` | `ObjectNode` | (unknown) | `game/minigames` | [`sheep_wool_model_node.hpp`](../common/include/game/minigames/sheep_wool_model_node.hpp) | overrides `update`, `render` |
| `SheepWoolNode` | `ModelEffectNode` | (unknown) | `game/minigames` | [`sheep_wool_node.hpp`](../common/include/game/minigames/sheep_wool_node.hpp) | overrides `pre_update_hook`, `post_update_hook` |
| `ShisanAnimal` | `ShisanBasePart` | `ShisanAnimal.cpp` | `ui/assets_book` | [`ShisanAnimal.hpp`](../common/include/ui/assets_book/ShisanAnimal.hpp) | overrides `update`, `draw`, `back` |
| `ShisanAnimalBackground` | - | (unknown) | `ui/assets_book` | [`shisan_animal_background.hpp`](../common/include/ui/assets_book/shisan_animal_background.hpp) | destructor only |
| `ShisanAnimalLabel` | `MenuWidget` | `ShisanAnimalLabel.cpp` | `ui/assets_book` | [`ShisanAnimalLabel.hpp`](../common/include/ui/assets_book/ShisanAnimalLabel.hpp) | overrides `update`, `render`, `press` |
| `ShisanAnimalList` | `ShisanListBase` | `ShisanAnimalList.cpp` | `ui/assets_book` | [`ShisanAnimalList.hpp`](../common/include/ui/assets_book/ShisanAnimalList.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanAnimalMenu` | - | `ShisanAnimalMenu.cpp` | `ui/assets_book` | [`ShisanAnimalMenu.hpp`](../common/include/ui/assets_book/ShisanAnimalMenu.hpp) | destructor only |
| `ShisanAnimalMenuTab` | `MenuWidget` | `ShisanAnimalMenuTab.cpp` | `ui/assets_book` | [`ShisanAnimalMenuTab.hpp`](../common/include/ui/assets_book/ShisanAnimalMenuTab.hpp) | overrides `render`, `press` |
| `ShisanArrow` | `MenuWidget` | `ShisanArrow.cpp` | `ui/assets_book` | [`ShisanArrow.hpp`](../common/include/ui/assets_book/ShisanArrow.hpp) | overrides `update`, `press` |
| `ShisanBasePart` | - | `ShisanBasePart.cpp` | `ui/assets_book` | [`ShisanBasePart.hpp`](../common/include/ui/assets_book/ShisanBasePart.hpp) | adds `update`, `draw = 0`, `back` |
| `ShisanBuild` | `ShisanBasePart` | `ShisanBuild.cpp` | `ui/assets_book` | [`ShisanBuild.hpp`](../common/include/ui/assets_book/ShisanBuild.hpp) | overrides `update`, `draw` |
| `ShisanBuildBackground` | - | (unknown) | `ui/assets_book` | [`shisan_build_background.hpp`](../common/include/ui/assets_book/shisan_build_background.hpp) | destructor only |
| `ShisanBuildCard` | `MenuWidget` | `ShisanBuildCard.cpp` | `ui/assets_book` | [`ShisanBuildCard.hpp`](../common/include/ui/assets_book/ShisanBuildCard.hpp) | overrides `update`, `render`, `press` |
| `ShisanCook` | `ShisanBasePart` | `ShisanCook.cpp` | `ui/assets_book` | [`ShisanCook.hpp`](../common/include/ui/assets_book/ShisanCook.hpp) | overrides `update`, `draw`, `back` |
| `ShisanCookBackground` | - | (unknown) | `ui/assets_book` | [`shisan_cook_background.hpp`](../common/include/ui/assets_book/shisan_cook_background.hpp) | destructor only |
| `ShisanCookLabel` | `MenuWidget` | `ShisanCookLabel.cpp` | `ui/assets_book` | [`ShisanCookLabel.hpp`](../common/include/ui/assets_book/ShisanCookLabel.hpp) | overrides `update`, `render`, `press` |
| `ShisanCookList` | `ShisanListBase` | `ShisanCookList.cpp` | `ui/assets_book` | [`ShisanCookList.hpp`](../common/include/ui/assets_book/ShisanCookList.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanCookMenu` | - | `ShisanCookMenu.cpp` | `ui/assets_book` | [`ShisanCookMenu.hpp`](../common/include/ui/assets_book/ShisanCookMenu.hpp) | destructor only |
| `ShisanCookMenuTab` | `MenuWidget` | `ShisanCookMenuTab.cpp` | `ui/assets_book` | [`ShisanCookMenuTab.hpp`](../common/include/ui/assets_book/ShisanCookMenuTab.hpp) | overrides `render`, `press` |
| `ShisanCursor` | - | (unknown) | `ui/assets_book` | [`shisan_cursor.hpp`](../common/include/ui/assets_book/shisan_cursor.hpp) | destructor only |
| `ShisanFish` | `ShisanBasePart` | `ShisanFish.cpp` | `ui/assets_book` | [`ShisanFish.hpp`](../common/include/ui/assets_book/ShisanFish.hpp) | overrides `update`, `draw` |
| `ShisanFishBackground` | - | (unknown) | `ui/assets_book` | [`shisan_fish_background.hpp`](../common/include/ui/assets_book/shisan_fish_background.hpp) | destructor only |
| `ShisanFishLabel` | `MenuWidget` | `ShisanFishLabel.cpp` | `ui/assets_book` | [`ShisanFishLabel.hpp`](../common/include/ui/assets_book/ShisanFishLabel.hpp) | overrides `update`, `render`, `press` |
| `ShisanFishList` | `ShisanListBase` | `ShisanFishList.cpp` | `ui/assets_book` | [`ShisanFishList.hpp`](../common/include/ui/assets_book/ShisanFishList.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanInhabitant` | `ShisanBasePart` | `ShisanInhabitant.cpp` | `ui/assets_book` | [`ShisanInhabitant.hpp`](../common/include/ui/assets_book/ShisanInhabitant.hpp) | overrides `update`, `draw` |
| `ShisanInhabitantBackground` | - | (unknown) | `ui/assets_book` | [`shisan_inhabitant_background.hpp`](../common/include/ui/assets_book/shisan_inhabitant_background.hpp) | destructor only |
| `ShisanInhabitantLabel` | `MenuWidget` | `ShisanInhabitantLabel.cpp` | `ui/assets_book` | [`ShisanInhabitantLabel.hpp`](../common/include/ui/assets_book/ShisanInhabitantLabel.hpp) | overrides `update`, `render`, `press` |
| `ShisanInhabitantList` | `ShisanListBase` | `ShisanInhabitantList.cpp` | `ui/assets_book` | [`ShisanInhabitantList.hpp`](../common/include/ui/assets_book/ShisanInhabitantList.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanListBase` | - | (unknown) | `ui/assets_book` | [`shisan_list_base.hpp`](../common/include/ui/assets_book/shisan_list_base.hpp) | adds `scroll = 0`, `update`, `touch_get = 0` |
| `ShisanMain` | `ObjectNode` | `ShisanMain.cpp` | `ui/assets_book` | [`ShisanMain.hpp`](../common/include/ui/assets_book/ShisanMain.hpp) | overrides `update`, `render` |
| `ShisanMenu` | - | `ShisanMenu.cpp` | `ui/assets_book` | [`ShisanMenu.hpp`](../common/include/ui/assets_book/ShisanMenu.hpp) | destructor only |
| `ShisanMenuIcon` | `MenuWidget` | `ShisanMenuIcon.cpp` | `ui/assets_book` | [`ShisanMenuIcon.hpp`](../common/include/ui/assets_book/ShisanMenuIcon.hpp) | overrides `render`, `press` |
| `ShisanMineral` | `ShisanBasePart` | `ShisanMineral.cpp` | `ui/assets_book` | [`ShisanMineral.hpp`](../common/include/ui/assets_book/ShisanMineral.hpp) | overrides `update`, `draw` |
| `ShisanMineralBackground` | - | (unknown) | `ui/assets_book` | [`shisan_mineral_background.hpp`](../common/include/ui/assets_book/shisan_mineral_background.hpp) | destructor only |
| `ShisanMineralLabel` | - | `ShisanMineralLabel.cpp` | `ui/assets_book` | [`ShisanMineralLabel.hpp`](../common/include/ui/assets_book/ShisanMineralLabel.hpp) | destructor only |
| `ShisanMineralList` | `ShisanListBase` | (unknown) | `ui/assets_book` | [`shisan_mineral_list.hpp`](../common/include/ui/assets_book/shisan_mineral_list.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanReturnButton` | `MenuWidget` | (unknown) | `ui/assets_book` | [`shisan_return_button.hpp`](../common/include/ui/assets_book/shisan_return_button.hpp) | overrides `update`, `press`, `outside`, `not_touching` |
| `ShisanShisan` | `ShisanBasePart` | `ShisanShisan.cpp` | `ui/assets_book` | [`ShisanShisan.hpp`](../common/include/ui/assets_book/ShisanShisan.hpp) | overrides `draw`, `back` |
| `ShisanShisanBackground` | - | (unknown) | `ui/assets_book` | [`shisan_shisan_background.hpp`](../common/include/ui/assets_book/shisan_shisan_background.hpp) | destructor only |
| `ShisanShisanIcon` | `MenuWidget` | `ShisanShisanIcon.cpp` | `ui/assets_book` | [`ShisanShisanIcon.hpp`](../common/include/ui/assets_book/ShisanShisanIcon.hpp) | overrides `render`, `press`, `outside`, `not_touching` |
| `ShisanSyukka` | `ShisanBasePart` | `ShisanSyukka.cpp` | `ui/assets_book` | [`ShisanSyukka.hpp`](../common/include/ui/assets_book/ShisanSyukka.hpp) | overrides `update`, `draw` |
| `ShisanSyukkaBackground` | - | (unknown) | `ui/assets_book` | [`shisan_syukka_background.hpp`](../common/include/ui/assets_book/shisan_syukka_background.hpp) | destructor only |
| `ShisanSyukkaLabel` | `MenuWidget` | `ShisanSyukkaLabel.cpp` | `ui/assets_book` | [`ShisanSyukkaLabel.hpp`](../common/include/ui/assets_book/ShisanSyukkaLabel.hpp) | overrides `update`, `render`, `press` |
| `ShisanSyukkaList` | `ShisanListBase` | (unknown) | `ui/assets_book` | [`shisan_syukka_list.hpp`](../common/include/ui/assets_book/shisan_syukka_list.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShisanSyukkaMenu` | - | `ShisanSyukkaMenu.cpp` | `ui/assets_book` | [`ShisanSyukkaMenu.hpp`](../common/include/ui/assets_book/ShisanSyukkaMenu.hpp) | destructor only |
| `ShisanSyukkaMenuTab` | `MenuWidget` | `ShisanSyukkaMenuTab.cpp` | `ui/assets_book` | [`ShisanSyukkaMenuTab.hpp`](../common/include/ui/assets_book/ShisanSyukkaMenuTab.hpp) | overrides `render`, `press` |
| `ShisanSyushi` | `ShisanBasePart` | `ShisanSyushi.cpp` | `ui/assets_book` | [`ShisanSyushi.hpp`](../common/include/ui/assets_book/ShisanSyushi.hpp) | overrides `update`, `draw` |
| `ShisanSyushiBackground` | - | (unknown) | `ui/assets_book` | [`shisan_syushi_background.hpp`](../common/include/ui/assets_book/shisan_syushi_background.hpp) | destructor only |
| `ShisanSyushiLabel` | - | `ShisanSyushiLabel.cpp` | `ui/assets_book` | [`ShisanSyushiLabel.hpp`](../common/include/ui/assets_book/ShisanSyushiLabel.hpp) | destructor only |
| `ShisanSyushiList` | `ShisanListBase` | (unknown) | `ui/assets_book` | [`shisan_syushi_list.hpp`](../common/include/ui/assets_book/shisan_syushi_list.hpp) | overrides `scroll`, `update`, `touch_get` |
| `ShopArrowWidget` | `MenuWidget` | (unknown) | `game/shops` | [`shop_arrow_widget.hpp`](../common/include/game/shops/shop_arrow_widget.hpp) | overrides `update`, `render`, `press`, `outside`, `not_touching` |
| `ShopButtonWidget` | `MenuWidget` | (unknown) | `game/shops` | [`shop_button_widget.hpp`](../common/include/game/shops/shop_button_widget.hpp) | overrides `update`, `render`, `press`, `outside`, `not_touching` |
| `ShopEnlargeRow` | `MenuWidget` | (unknown) | `game/shops` | [`shop_enlarge_row.hpp`](../common/include/game/shops/shop_enlarge_row.hpp) | overrides `update`, `render`, `press`, `outside`, `not_touching` |
| `ShopMain` | `ObjectNode` | `ShopMain.cpp` | `game/shops` | [`ShopMain.hpp`](../common/include/game/shops/ShopMain.hpp) | overrides `update`, `render` |
| `ShopMainMenu` | `MenuWidget` | `ShopMainMenu.cpp` | `game/shops` | [`ShopMainMenu.hpp`](../common/include/game/shops/ShopMainMenu.hpp) | overrides `update`, `render`, `press`, `outside`, `not_touching` |
| `ShopPanel` | - | (unknown) | `game/shops` | [`shop_panel.hpp`](../common/include/game/shops/shop_panel.hpp) | destructor only |
| `Singleton<AnimalManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<BillboardDrawList>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<CellVramTrans>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<EffectManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<FadeOverlay>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<FishDataBase>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<ForageManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<FriendRoster>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<GameState>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<InhabitantManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<ItemDataBase>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<MessageManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<Minigame>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<ModelList>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<RecordsObject>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<SceneManager>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Singleton<WidgetList>` | - | (unknown) | `common` | [`singleton.h`](../common/include/common/singleton.h) | destructor only |
| `Slot<AnimalActorBase>` | - | (unknown) | `game/animals` | [`slot_pool.hpp`](../common/include/game/animals/slot_pool.hpp) | adds `set`, `clear`, `has_value` |
| `SlotClear` | `Operation<Slot<AnimalActorBase> >` | (unknown) | `game/animals` | [`slot_functors.hpp`](../common/include/game/animals/slot_functors.hpp) | overrides `operator()` |
| `SlotPresent` | `Predicate<Slot<AnimalActorBase> >` | (unknown) | `game/animals` | [`slot_functors.hpp`](../common/include/game/animals/slot_functors.hpp) | overrides `operator()` |
| `SpawnPositionDeck` | `PositionDeck<AnimalPosition, 26>` | (unknown) | `game/animals` | [`animal_decks.hpp`](../common/include/game/animals/animal_decks.hpp) | overrides `fill_entries`, `shuffle_entries` |
| `SpriteEffectNode` | `EffectNode` | (unknown) | `game/minigames` | [`sprite_effect_node.hpp`](../common/include/game/minigames/sprite_effect_node.hpp) | overrides `update_hook`, `render_hook` |
| `SpriteScreen` | - | (unknown) | `ui` | [`sprite_screen.hpp`](../common/include/ui/sprite_screen.hpp) | destructor only |
| `Staffroll` | `ObjectNode` | `Staffroll.cpp` | `ui/title` | [`Staffroll.hpp`](../common/include/ui/title/Staffroll.hpp) | overrides `update`, `render` |
| `StaticArray<CachedFile, 64>` | `FixedArray<CachedFile>` | (unknown) | `common` | [`static_array.hpp`](../common/include/common/static_array.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `std::bad_exception` | `std::exception` | (library) | `common/mw_include` | `exception` *(made by `kiloflop setup`)* | adds `what` |
| `std::length_error` | `std::logic_error` | (library) | `common/mw_include` | `stdexcept` *(made by `kiloflop setup`)* | inherits all |
| `std::logic_error` | `std::exception` | (library) | `common/mw_include` | `stdexcept` *(made by `kiloflop setup`)* | adds `what` |
| `std::tr1::detail::shared_ptr_deleter<char, std::detail::default_delete<char [0]> >` | `std::tr1::detail::shared_ptr_deleter_common` | (library) | `common/mw_include` | `msl_smart_pointers` *(made by `kiloflop setup`)* | overrides `get_deleter`, `dispose` |
| `std::tr1::detail::shared_ptr_deleter_common` | - | (library) | `common/mw_include` | `msl_smart_pointers` *(made by `kiloflop setup`)* | adds `get_deleter = 0`, `dispose = 0` |
| `StorageCell` | `ItemCell` | (unknown) | `ui/rucksack` | [`storage_cell.hpp`](../common/include/ui/rucksack/storage_cell.hpp) | overrides `tap`, `drop_refused`; adds `held_move_across` |
| `Structure` | `FieldObject` | `Structure.cpp` | `game/development` | [`Structure.hpp`](../common/include/game/development/Structure.hpp) | overrides `update`, `render` |
| `SubAnimal` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubAnimal.cpp` | `ui/assets_book` | [`SubAnimal.hpp`](../common/include/ui/assets_book/SubAnimal.hpp) | overrides `update`, `render`, `vblank` |
| `SubBalance` | `ObjectNode`, `SubScreenBase`, `SubFontManager`, `SubBgScroll` | `SubBalance.cpp` | `ui/assets_book` | [`SubBalance.hpp`](../common/include/ui/assets_book/SubBalance.hpp) | overrides `update`, `render`, `vblank` |
| `SubBgScroll` | - | (unknown) | `ui` | [`sub_bg_scroll.hpp`](../common/include/ui/sub_bg_scroll.hpp) | adds `update`, `vblank` |
| `SubCalendar` | `ObjectNode`, `SubScreenBase`, `SubFontManager` | `SubCalendar.cpp` | `game/calendar` | [`SubCalendar.hpp`](../common/include/game/calendar/SubCalendar.hpp) | overrides `update`, `render`, `vblank` |
| `SubCow` | `ObjectNode`, `SubScreenBase`, `SpriteScreen` | `SubCow.cpp` | `game/minigames` | [`SubCow.hpp`](../common/include/game/minigames/SubCow.hpp) | overrides `update`, `render`, `vblank` |
| `SubDiary` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubDiary.cpp` | `ui/diary` | [`SubDiary.hpp`](../common/include/ui/diary/SubDiary.hpp) | overrides `update`, `render`, `vblank` |
| `SubEvent` | `ObjectNode`, `SubScreenBase`, `SubFontManager` | `SubEvent.cpp` | `ui/field` | [`SubEvent.hpp`](../common/include/ui/field/SubEvent.hpp) | overrides `update`, `render`, `vblank` |
| `SubExtension` | `ObjectNode`, `SubScreenBase`, `SubFontManager`, `SubBgScroll` | `SubExtension.cpp` | `game/development` | [`SubExtension.hpp`](../common/include/game/development/SubExtension.hpp) | overrides `update`, `render`, `vblank` |
| `SubFishing` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubFishing.cpp` | `ui/assets_book` | [`SubFishing.hpp`](../common/include/ui/assets_book/SubFishing.hpp) | overrides `update`, `render`, `vblank` |
| `SubFontManager` | - | `SubFontManager.cpp` | `system/text` | [`SubFontManager.hpp`](../common/include/system/text/SubFontManager.hpp) | destructor only |
| `SubFriendList` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubFriendList.cpp` | `game/wifi` | [`SubFriendList.hpp`](../common/include/game/wifi/SubFriendList.hpp) | overrides `update`, `render`, `vblank` |
| `SubInhabitant` | `ObjectNode`, `SubScreenBase`, `SubFontManager` | `SubInhabitant.cpp` | `ui/assets_book` | [`SubInhabitant.hpp`](../common/include/ui/assets_book/SubInhabitant.hpp) | overrides `update`, `render`, `vblank` |
| `SubItemDetail` | `ObjectNode`, `SpriteScreen`, `UnkClass_020688B0`, `SubBgScroll`, `SubFontManager` | `SubItemDetail.cpp` | `ui` | [`SubItemDetail.hpp`](../common/include/ui/SubItemDetail.hpp) | overrides `update`, `render`, `vblank`; adds `set_item_stack`, `build_item`, `build_shipped_item`, `set_upgrade_message`, `build_upgrade_cost`, `set_tool_stack`, `build_tool` |
| `SubMine` | `ObjectNode`, `SubScreenBase`, `SubFontManager`, `SubBgScroll` | `SubMine.cpp` | `ui/assets_book` | [`SubMine.hpp`](../common/include/ui/assets_book/SubMine.hpp) | overrides `update`, `render`, `vblank` |
| `SubNameBirth` | `ObjectNode`, `SubScreenBase`, `SubFontManager` | `SubNameBirth.cpp` | `ui/name_entry` | [`SubNameBirth.hpp`](../common/include/ui/name_entry/SubNameBirth.hpp) | overrides `update`, `render`, `vblank` |
| `SubRecipe` | `SubScreenBase`, `SubItemDetail` | `SubRecipe.cpp` | `game/cooking` | [`SubRecipe.hpp`](../common/include/game/cooking/SubRecipe.hpp) | adds `update`, `render`, `vblank`, `set_item_stack`, `show_recipe` |
| `SubScreenBase` | - | (unknown) | `ui` | [`sub_screen_base.hpp`](../common/include/ui/sub_screen_base.hpp) | adds `draw_number` |
| `SubSheep` | `ObjectNode`, `SubScreenBase`, `SpriteScreen` | `SubSheep.cpp` | `game/minigames` | [`SubSheep.hpp`](../common/include/game/minigames/SubSheep.hpp) | overrides `update`, `render`, `vblank` |
| `SubShisanMain` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubShisanMain.cpp` | `ui/assets_book` | [`SubShisanMain.hpp`](../common/include/ui/assets_book/SubShisanMain.hpp) | overrides `update`, `render`, `vblank` |
| `SubTutorial` | `ObjectNode` | `SubTutorial.cpp` | `ui/field` | [`SubTutorial.hpp`](../common/include/ui/field/SubTutorial.hpp) | overrides `update`, `render`, `vblank` |
| `SubVChatRoom` | `ObjectNode`, `SubScreenBase`, `SpriteScreen`, `SubFontManager` | `SubVChatRoom.cpp` | `game/wifi` | [`SubVChatRoom.hpp`](../common/include/game/wifi/SubVChatRoom.hpp) | overrides `update`, `render`, `vblank` |
| `SummitSky` | `ObjectNode` | (unknown) | `game/field` | [`summit_sky.hpp`](../common/include/game/field/summit_sky.hpp) | overrides `update`, `render` |
| `SutekiBackground` | - | (unknown) | `ui/rucksack` | [`suteki_background.hpp`](../common/include/ui/rucksack/suteki_background.hpp) | destructor only |
| `SutekiCell` | `ItemCell` | (unknown) | `ui/rucksack` | [`suteki_cell.hpp`](../common/include/ui/rucksack/suteki_cell.hpp) | overrides `press`, `outside`, `not_touching`, `bind_page` |
| `TenthLogo` | `ObjectNode` | `10thLogo.cpp` | `ui/title` | [`10thLogo.hpp`](../common/include/ui/title/10thLogo.hpp) | overrides `update`, `render`, `vblank` |
| `Test3DScene` | `ObjectNode` | (unknown) | `game/minigames` | [`test3d_scene.hpp`](../common/include/game/minigames/test3d_scene.hpp) | overrides `update`, `render`, `vblank` |
| `Test3DSheepWool` | `ObjectNode` | `Test3DSheepWool.cpp` | `game/minigames` | [`Test3DSheepWool.hpp`](../common/include/game/minigames/Test3DSheepWool.hpp) | overrides `update`, `render` |
| `TextWindow` | - | (unknown) | `system/text` | [`text_window.hpp`](../common/include/system/text/text_window.hpp) | destructor only |
| `TitleBack` | - | `TitleBack.cpp` | `ui/title` | [`TitleBack.hpp`](../common/include/ui/title/TitleBack.hpp) | destructor only |
| `TitleLabel` | `MenuWidget` | `TitleLabel.cpp` | `ui/title` | [`TitleLabel.hpp`](../common/include/ui/title/TitleLabel.hpp) | overrides `press`, `outside`, `not_touching` |
| `TitleLogo` | - | (unknown) | `ui/title` | [`title_logo.hpp`](../common/include/ui/title/title_logo.hpp) | destructor only |
| `TitleMain` | `ObjectNode` | `TitleMain.cpp` | `ui/title` | [`TitleMain.hpp`](../common/include/ui/title/TitleMain.hpp) | overrides `update`, `render` |
| `TitlePageLoader` | `ObjectNode` | (unknown) | `ui/title` | [`title_scene.hpp`](../common/include/ui/title/title_scene.hpp) | overrides `update` |
| `TitleScene` | `ObjectNode` | (unknown) | `ui/title` | [`title_scene.hpp`](../common/include/ui/title/title_scene.hpp) | overrides `update`, `render`, `vblank` |
| `ToolRangeGrid` | `ObjectNode` | (unknown) | `game/field` | [`tool_range_grid.hpp`](../common/include/game/field/tool_range_grid.hpp) | overrides `update`, `render` |
| `TouchButtonNode` | `ObjectNode` | (unknown) | `game/minigames` | [`touch_button_node.hpp`](../common/include/game/minigames/touch_button_node.hpp) | overrides `update`, `render`; adds `notify` |
| `TouchManager` | `ManageList` | `TouchManager.cpp` | `system/input` | [`TouchManager.hpp`](../common/include/system/input/TouchManager.hpp) | overrides `reset` |
| `TouchManagerRow` | `ManageListNode` | (unknown) | `system/input` | [`touch_manager_row.hpp`](../common/include/system/input/touch_manager_row.hpp) | overrides `deactivate`, `update` |
| `UnkClass_02057578` | - | (unknown) | `system/sprite` | [`unknown_class.hpp`](../common/include/system/sprite/unknown_class.hpp) | destructor only |
| `UnkClass_020688B0` | - | (unknown) | `ui` | [`item_detail_base.hpp`](../common/include/ui/item_detail_base.hpp) | destructor only |
| `UnkClass_020CF888` | - | (unknown) | `system/render` | [`texture_size.hpp`](../common/include/system/render/texture_size.hpp) | destructor only |
| `WidgetList` | `Singleton<WidgetList>` | (unknown) | `system/render` | [`widget_list.hpp`](../common/include/system/render/widget_list.hpp) | inherits all |
| `WifiGame` | `ObjectNode` | `WifiGame.cpp` | `game/wifi` | [`WifiGame.hpp`](../common/include/game/wifi/WifiGame.hpp) | overrides `update`, `render`, `vblank` |
| `WifiInit` | `ObjectNode` | `WifiInit.cpp` | `ui/title` | [`WifiInit.hpp`](../common/include/ui/title/WifiInit.hpp) | overrides `update`, `render`, `vblank` |
| `WifiSetupScene` | `ObjectNode` | (unknown) | `game/wifi` | [`wifi_setup_scene.hpp`](../common/include/game/wifi/wifi_setup_scene.hpp) | overrides `update` |
| `Wifisystem` | `ObjectNode` | `Wifisystem.cpp` | `game/wifi` | [`Wifisystem.hpp`](../common/include/game/wifi/Wifisystem.hpp) | overrides `update` |
| `WildDogActor` | `DogActorBase` | (unknown) | `game/animals` | [`wild_dog_actor.hpp`](../common/include/game/animals/wild_dog_actor.hpp) | overrides `approach_arrived`, `hit`, `chase_start`, `attack_target`, `chase_missed`, `target_reached` |
| `WildDogTargetPool` | `PoolBase` | (unknown) | `game/animals` | [`wild_dog_target_pool.hpp`](../common/include/game/animals/wild_dog_target_pool.hpp) | inherits all |
| `WildDogTargetSlots` | `FixedArray<Slot<AnimalActorBase> >` | (unknown) | `game/animals` | [`wild_dog_target_pool.hpp`](../common/include/game/animals/wild_dog_target_pool.hpp) | overrides `begin`, `begin`, `end`, `end`, `size`, `operator[]`, `operator[]`, `empty` |
| `WmExchangeNode` | `ObjectNode` | (unknown) | `game/wifi` | [`wm_exchange_node.hpp`](../common/include/game/wifi/wm_exchange_node.hpp) | overrides `update`, `vblank` |
| `WordsNode` | `ObjectNode` | (unknown) | `game/minigames` | [`words_node.hpp`](../common/include/game/minigames/words_node.hpp) | overrides `update`, `render` |
| `WordsPawNode` | `ObjectNode` | (unknown) | `game/minigames` | [`words_paw_node.hpp`](../common/include/game/minigames/words_paw_node.hpp) | overrides `update`, `render` |
| `XbbArcEntry` | `ManageListNode` | (unknown) | `system/filesystem` | [`xbb_arc_entry.hpp`](../common/include/system/filesystem/xbb_arc_entry.hpp) | inherits all |
| `XbbArcManager` | `ManageList` | `XbbArcManager.cpp` | `system/filesystem` | [`XbbArcManager.hpp`](../common/include/system/filesystem/XbbArcManager.hpp) | inherits all |
| `XbbTable` | - | (unknown) | `system/filesystem` | [`xbb_table.hpp`](../common/include/system/filesystem/xbb_table.hpp) | destructor only |
