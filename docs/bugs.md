# Known bugs

This list isn't complete, and it may never be.

These are the original game's own bugs. For each you find what a player sees and when, and then its cause: the function at fault, and
what the comment there says. Where nothing can be seen, the entry says whom it concerns, mostly people who write mods.
[bug_proofs.md](bug_proofs.md) has the proof of each.

84 bugs in the game's code, and 23 in its scripts.

To correct a cause, change the `BUG:` comment in the source and the same words here. The causes in the scripts are in
`evidence/script_bugs.toml`, those in the libraries in `evidence/library_bugs.toml`.

## Animals

- **The wild dog bites a chicken in your arms.** Carry a chicken out of the coop while the wild dog is on the Ranch, and the dog can bite it while you hold it, until you go away, the dog gives up, or the chicken is stressed or sick. Each bite costs friendship and adds stress. A chicken you pick up on the Ranch itself is safe.

  Cause, in `AnimalActor::AnimalActor` ([`animal_actor.cpp`](../src/game/animals/animal_actor.cpp)): a chicken carried out of the coop can be bitten in the farmer's arms. A new actor joins the wild dog's targets, and a held one is then picked up without being taken off them; picking up an animal on the Ranch itself does take it off (action_handler). It is bitten (bite_penalty) until the player goes away, the dog gives up or it is stressed or sick. ([proof](bug_proofs.md#animalactoranimalactor))

- **A charged swing loses Wool and Milk when your bag is nearly full.** Swing the charged Clippers at several sheep with only one free place in the Rucksack and the toolbar: every sheep is sheared, you get one Wool, and the rest is gone without a message. The charged Milker does the same with Milk.

  Cause, in `AnimalActor::shear` ([`animal_actor.cpp`](../src/game/animals/animal_actor.cpp)): a charged swing asks this for each animal before any Wool is stored. With one free place every ready sheep of the swing is shorn, one Wool is kept and the rest is lost; the Milker does the same (milk). ([proof](bug_proofs.md#animalactorshear))

- **A script can't turn an animal down-left.** The animal faces straight down instead. The game's own scripts never ask for that direction, so only a mod meets it.

  Cause, in `ActorMove::set_facing` ([`animal_behavior.cpp`](../src/game/animals/animal_behavior.cpp)): the bound is one short, so FACING_DOWN_LEFT falls back to FACING_DOWN like an out-of-range facing: a script that turns an actor down-left sees it face down. ([proof](bug_proofs.md#actormoveset_facing))

- **The dog and the horse never walk to their food.** Cows, sheep and chickens go to their feeders in the barn and the coop. In the Stable the dog and the horse stay away from their full bins. That does them no harm: the night feeds them from the bins anyway.

  Cause, in `AnimalIdleBehavior::pose_select` ([`animal_behavior.cpp`](../src/game/animals/animal_behavior.cpp)): an animal in the Stable is allowed to walk to its food, but the Stable is also `indoors`, which forbids it: unlike the barn's and the coop's animals, the dog and the horse never walk to their full feeder. The night feeds them all the same. ([proof](bug_proofs.md#animalidlebehaviorpose_select))

- **An animal never steps right around something in its way.** An animal on its way to a place straight above or below it, with something in between, turns left and never right. With the left blocked too it turns back or stands still, although the right is free. When the target is above, it even tries down before left half the time.

  Cause, in `AnimalActorBase::facing_select` ([`animal_behavior.cpp`](../src/game/animals/animal_behavior.cpp)): for a target straight above or below, right comes out one short of ANGLE_90 or left does (`~` instead of `-`), so the two get one rank and left replaces right. An animal whose way up or down is blocked then steps left, or away from the target, but never right. ([proof](bug_proofs.md#animalactorbasefacing_select))

- **The dog in the forest stands in the wrong place.** Before you own a dog, one runs about in the forest, at one of three places. One time in four it is at none of them, but near the middle of the map.

  Cause, in `AnimalManager::spawn_critters` ([`animal_manager.cpp`](../src/game/animals/animal_manager.cpp)): rand_range includes its upper bound, so one time in four the index runs past the table: the forest's dog (while the player has none) then stands near the map's origin. ([proof](bug_proofs.md#animalmanagerspawn_critters))

- **An animal on the Ranch eats a crop in the greenhouse.** Enter the greenhouse when a cow or a sheep has been outdoors for four hours: it eats its patch of grass on the Ranch, and a ripe crop in the greenhouse can disappear with it.

  Cause, in `AnimalRecord::eat` ([`animal_record.cpp`](../src/game/animals/animal_record.cpp)): food_id is a cell of the Ranch, but item_take works on the map the player is on. When the player enters the greenhouse and an animal that has been out for four hours eats, the ripe crop on the greenhouse cell of the same number is picked, too, and is lost. ([proof](bug_proofs.md#animalrecordeat))

- **A stone on an animal's grass sends your Hammer to another square.** Cut and hoe a patch of grass that a cow or a sheep outdoors is about to eat, and put a stone there. The animal eats all the same. From then on the stone can't be broken: each hit lands 16 squares further left, on whatever lies there. The same happens with a branch and the Axe.

  Cause, in `AnimalRecord::eat` ([`animal_record.cpp`](../src/game/animals/animal_record.cpp)): nothing asks whether grass is still there. If the player has cut and hoed the patch since the animal was given it, and has put a stone, a branch or a piece of lumber there, these bits belong to that object's rock.origin, which becomes 16. Each hit on it then goes to the cell 16 before it (Ground::break_hit), whatever lies there. ([proof](bug_proofs.md#animalrecordeat-2))

## Calendar

- **Your child's birthday hides your own.** When your child is born on your birthday or on your wedding anniversary, the calendar shows only the child's picture on that day.

  Cause, in `CalendarDay::build_child_birthday` ([`CalendarDay.cpp`](../src/game/calendar/CalendarDay.cpp)): tests icons[DAY_ICON_FESTIVAL] but fills icons[DAY_ICON_PERSON]: a child's birthday on the player's birthday or the wedding anniversary replaces that day's icon on the grid, and the replaced sprite is never destroyed. ([proof](bug_proofs.md#calendardaybuild_child_birthday))

- **The rain's animations are freed twice.** You won't notice this in the original game. Each time you leave a place where it rains or snows, the game gives the same memory back twice, and its heap ignores the second time. A mod with another heap has to ignore it too.

  Cause, in `EffectWeather::~EffectWeather` ([`EffectWeather.cpp`](../src/game/calendar/EffectWeather.cpp)): Cell::release deletes cell_animation too, so each cell's animation is deleted twice: harmless while the heap refuses a pointer it has no allocated chunk for, but a mod's allocator that trusts its caller, or an allocation between the two deletes, gets a live block freed. ([proof](bug_proofs.md#effectweathereffectweather))

- **Spring 1 has the wrong weekday every seventh year.** In Years 7, 14, 21 and so on, Spring 1 is a Wednesday where it should be a Saturday, and the calendar's page for that Spring is three places off.

  Cause, in `game_date_weekday` ([`game_clock.cpp`](../src/game/calendar/game_clock.cpp)): when (year + 1) % 7 is 0, `weekday - 1` wraps, and on Spring 1 the unsigned sum gives the wrong weekday: Spring 1 of Years 7, 14, 21 ... is a Wednesday, not a Saturday, and that Spring's calendar page (game_date_fill_month_table) is shifted three cells. ([proof](bug_proofs.md#game_date_weekday))

## Festivals

- **Elliot takes Pierre's place at the Snow Festival.** When Pierre was one of your helpers, Elliot stands at the ceremony in his place, ranked by Pierre's friendship. Pierre isn't there, but he does get the 800 friendship points.

  Cause, in the ceremony's script, noted in [`game_stat_ids.hpp`](../common/include/common/game_stat_ids.hpp): the ceremony ranks Pierre's help under Elliot: with Pierre helping, Elliot stands in Pierre's place with Pierre's friendship and Pierre is not at the ceremony. Pierre still gets his 800 friendship points. ([proof](bug_proofs.md#game_stat_idshpp))

## Cooking

- **"Compared to the basic recipe" compares with your own.** The line after cooking doesn't compare the dish with the basic recipe, but with the one you wrote down. If you wrote down a Salad with a Turnip added, a plain Salad is said to give less.

  Cause, in `CookWindow::dish_make_and_show` ([`CookWindow.cpp`](../src/game/cooking/CookWindow.cpp)): the result line (MSG_FIELD_COOK_COMPARED) says the dish is compared with the basic recipe, but recorded_* are the written-down recipe's sums, extras included: with Salad + Turnip written down, a plain Salad reads as less of both. ([proof](bug_proofs.md#cookwindowdish_make_and_show))

- **The cook screen counts wrongly from an empty stack.** An ingredient whose stack holds 0 pieces is still offered, and the number of dishes then comes out wrong.

  Cause, in `CookWindow::count_step` ([`CookWindow.cpp`](../src/game/cooking/CookWindow.cpp)): the wrap assumes max_count is at least 1. A pot stack of 0 (the storage screens' duplication, Player::held_item_sync_from_toolbar) makes max_count 0, and the arrows are still built (only a most of 1 hides them): DOWN goes from 1 to 0, and again from 0 to 65535 on the u16 count. Make then takes the whole of each ingredient stack and dish_make stores 65535 dishes, as many as the rucksack and the toolbar hold; the rest are lost. Without the arrows, Make at 1 still makes one dish and clears the stack of 0; after one DOWN, Make at 0 stores the dish as a stack of 0 of its own. ([proof](bug_proofs.md#cookwindowcount_step))

## Development

- **Nothing grows wild in a strip of West Town.** Weeds, stones and wild plants never appear in a strip near the middle of West Town, one of the places meant for them.

  Cause, in `MapForageRecord::spawn` ([`StructureData.cpp`](../src/game/development/StructureData.cpp)): type is set before the distance scan, so the scan also tests this slot's own old position, which clear and clear_all leave at (0, 0, 0): nothing spawns within 6 units of the map origin, a strip of West Town's fourth spawn area. ([proof](bug_proofs.md#mapforagerecordspawn))

- **Wild plants appear on top of each other.** New plants are meant to keep their distance from those that are there. After you have picked something up, one can appear right beside another, or on it.

  Cause, in `MapForageRecord::spawn` ([`StructureData.cpp`](../src/game/development/StructureData.cpp)): the scan stops at the first empty record, but picking forage up empties a record and nothing closes the gap, so records past it go unchecked and new forage can land on or right beside old. ([proof](bug_proofs.md#mapforagerecordspawn-2))

## Field

- **The mine's rocks give wrong items outside the mine.** A rock of the mine was never meant to lie on the ranch. Broken there, it gives an item that has nothing to do with it, or the game freezes.

  Cause, in `break_object_yield` ([`crop_data.cpp`](../src/game/field/crop_data.cpp)): a rock of the mine that lies on the ranch (Player::crop_plant_from_toolbar) gives a wrong item, or freezes the game. The mine's rocks (from CROP_MINE_ROCK_FIRST) are Hammer targets too, and `type` is not tested: they read past both arrays, the item from the caller's stack and the count from `items`. For CROP_MINE_COPPER that is the index of the square being hit, so one swing gives 255 of the item with that number; 255 of a tool or an animal stay one stack, whose three digits freeze the game. Nine other rocks give a number that is no item, and the game stops when it loads the picture. For four of them, among them CROP_MINE_ADAMANTITE, the number is the farmer's own place on the map. ([proof](bug_proofs.md#break_object_yield))

- **A crop without data grows like another crop.** Only with changed game data: a crop that is missing from cropData.bin isn't refused, but follows the rules of the crop that was looked up before it.

  Cause, in `crop_block_select` ([`crop_data.cpp`](../src/game/field/crop_data.cpp)): a type with no block in cropData.bin still returns true, with the previous type's stages left selected, so the caller applies that type's rules: a modded file missing a block gets the wrong rules instead of a failure. In the shipped game an item sown like a seed (Player::crop_plant_from_toolbar) does it: from Stuffed Cabbage up the type no longer fits the square's s8 and turns negative. The next night gives the square the last crop's rules, or freezes the game when it has not looked up any crop since it was started. ([proof](bug_proofs.md#crop_block_select))

- **A stone keeps you from picking the flower beside it.** Touch a flower or an herb with a big stone or a rock near the stylus, and nothing is picked: the game chose the stone, which can't be picked up. Its own tables never put such a stone on the island, so only changed data shows it.

  Cause, in `ForageManager::index_at_touch` ([`forage_manager.cpp`](../src/game/field/forage_manager.cpp)): big stones and rocks are not skipped although they cannot be picked up either: one nearer the stylus wins, item_id() answers -1, and a flower or herb beside it cannot be picked by touch. ([proof](bug_proofs.md#foragemanagerindex_at_touch))

- **Soybeans that stopped growing are divided by zero days.** You won't notice this in the original game. Soybeans that stood still at a green stage for want of sun or water, and a mushroom left on its log, get the size 200 when you pick them, as on the last day of a stage. That is what this compiler's division by zero happens to give; another compiler's may stop the game.

  Cause, in `Ground::item_take` ([`ground.cpp`](../src/game/field/ground.cpp)): no day may be left: soybeans picked at an edamame stage, whose sun or water is still short of the next stage, stand at the stage's days, and the divisor is 0. The runtime's division then gives back the dividend, so the size is 200, as on the last day. A mushroom left on its log for all its stage's days does the same. ([proof](bug_proofs.md#grounditem_take))

- **Marks at the wrong end of the field.** Stand at the right edge of the field in its first rows with a wide reach, and some of the marks for the squares you would work on are drawn at the left end of the first row. Only the picture is wrong.

  Cause, in `Ground::target_marks_show` ([`ground.cpp`](../src/game/field/ground.cpp)): a reach past the field's top starts at a negative cell, and `row` is 0 then. Cells to the right of that upper row's end are 0, 1 ... and pass as cells of row 0: with the player at the field's right edge, marks show at the left end of the first row. Nothing but the drawing reads them. ([proof](bug_proofs.md#groundtarget_marks_show))

- **A young tree that dies leaves no stump.** A fruit tree that dies of too much sun or water before it is grown disappears. It was meant to leave a stump.

  Cause, in `Ground::cell_growth_update` ([`ground.cpp`](../src/game/field/ground.cpp)): a young fruit tree that dies of too much sun or water vanishes without its stump: cell_clear has already zeroed the stage, so the test for a stage of 0 always returns before object_place. ([proof](bug_proofs.md#groundcell_growth_update))

- **A mushroom log starts over.** A log gives a certain number of mushrooms. When its last one dies on the log of too much sun or water, the log isn't used up: with the next ripe mushroom it has all its picks again. Picked by hand, the last mushroom does end the log.

  Cause, in `Ground::cell_growth_update` ([`ground.cpp`](../src/game/field/ground.cpp)): a mushroom log that loses its last mushroom to the sun or to too much water gets all its picks back. picks_left is tested before one is taken off, so 1 becomes 0 and the log stays; 0 is also what a newly planted log has, and its next ripe mushroom fills it up again (SHIITAKE_PICKS and the like). The last mushroom picked by hand ends the log (item_take). ([proof](bug_proofs.md#groundcell_growth_update-2))

- **The ladder is counted among the buried things.** You won't notice this in the original game. Loading a save on a floor of the mine writes one number past the end of a list. In the original build that place is free; in a changed one it may not be.

  Cause, in `Ground::mine_floor_reshuffle` ([`ground.cpp`](../src/game/field/ground.cpp)): the ladder's cell (MINE_FIND_LADDER) counts into buried[] one past its end. The shipped game gets away with it, since the loop that counts the ores clears what it hits; a change to these locals, or another build of this code, can corrupt the stack instead. ([proof](bug_proofs.md#groundmine_floor_reshuffle))

- **Gems turn into plain rocks when you load in the mine.** Break a floor's metal rocks, save there and load: of several Diamond or Emerald rocks one of each is left, and the others are plain.

  Cause, in `Ground::mine_floor_reshuffle` ([`ground.cpp`](../src/game/field/ground.cpp)): the rounds end when the metals are placed, and each places one rock of a kind: of the gems (MINE_MINERAL_PINK_DIAMOND and up) only as many of a kind come back as the metals needed rounds, and at least one. Break the metal rocks, save on the floor and load, and the other gem rocks are plain ones. ([proof](bug_proofs.md#groundmine_floor_reshuffle-2))

- **The ladder up is on the far side of the floor.** Arrive in a mine floor's first column, and the ladder up can be at the right edge of the floor and not beside you.

  Cause, in `Ground::mine_floor_ladder_place` ([`ground.cpp`](../src/game/field/ground.cpp)): group is not raised to the row above index, as tree_ring_update does. For an arrival cell in column 0 of row 2 or below, the window then takes the far-right cell of the two rows above and of its own row, and rejects the cells beside it: the up-ladder appears on the floor's far right edge. ([proof](bug_proofs.md#groundmine_floor_ladder_place))

- **A bell pepper plant shrinks while it flowers.** A bell pepper plant is tall at its second stage, small again while it flowers, and tall once more when it is ripe. After a picking the tall plant stays until the map is entered again. Only the picture is wrong.

  Cause, in `GroundObject::crop_sprites_create` ([`ground_object.cpp`](../src/game/field/ground_object.cpp)): stage 3 shows two sprites as well, and two stages back from it is the small plant of stage 1. The plant is tall at stage 2, small again while it flowers, and tall when it is ripe. ([proof](bug_proofs.md#groundobjectcrop_sprites_create))

## Fishing

- **The list of fish is never given back.** When the game loads its texts again because the farmer is a girl and not a boy, or the other way round, 1,392 bytes of memory are lost until the DS restarts.

  Cause, in `FishDataBase::reload` ([`FishDataBase.cpp`](../src/game/fishing/FishDataBase.cpp)): the old table is never freed (ItemDataBase::reload deletes its own first): each call, from MessageManager::text_load whenever STAT_PLAYER_IS_GIRL no longer matches the open texts, leaks 1,392 bytes of heap. ([proof](bug_proofs.md#fishdatabasereload))

## Game state

- **The bin counts things that it has no record for.** The game keeps a record of each kind of thing you can ship. Something else in the bin is counted too, in a place that belongs to other data of your save.

  Cause, in `GameState::shipping_add` ([`game_state.cpp`](../src/game/game_state/game_state.cpp)): seeds thrown into the bin can teach a recipe. `item` is not tested: the records start at ITEM_TURNIP, but the bin's script passes whatever was thrown in. A tool or a seed bag, below ITEM_TURNIP, adds its count to recipe_journal or minerals_dug in front of the records (for Turnip Seeds the byte that says Cooked Rice is known), and a number past the records adds to what follows them. A rock of the mine on the ranch can give a number far below zero (break_object_yield): three of -314 count up the words of the player's engagement, and six nights later there is a wedding with Chelsea. ([proof](bug_proofs.md#gamestateshipping_add))

- **A night without sleep is missing from the season's money.** Stay up until you fall asleep at 6:00, and what you earned and spent that day never gets into the season's total on the Balance Sheet. The day itself is listed, and your money is right. To avoid it, go to bed before 6:00.

  Cause, in `GameState::ledger_season_add` ([`game_state.cpp`](../src/game/game_state/game_state.cpp)): the day that ends is left out when the player falls asleep at 06:00 after a night up (Player::up_all_night_check): the clock is then no longer before 06:00, so the day that begins is added, which is still empty. After a season's last day the wrong season is taken, too: the new one's total of a year ago, with the ended season's first day added. ([proof](bug_proofs.md#gamestateledger_season_add))

- **Gannon announces the Fireworks and the Snow Festival in one year only.** On the mornings of Summer 25 and Winter 3 Gannon comes to tell you of the next day's festival, but only the first time. From the next year on he doesn't come. The festivals are still held.

  Cause, in `game_stats_daily_refresh` ([`game_stats_daily_refresh.cpp`](../src/game/game_state/game_stats_daily_refresh.cpp)): STAT_FIREWORKS_ANNOUNCED and STAT_SNOW_FESTIVAL_ANNOUNCED are not cleared, here or anywhere, unlike the other festivals' flags. Gannon comes to announce the two only while they are 0, so he does so in one year only. The festivals are still held. ([proof](bug_proofs.md#game_stats_daily_refresh))

- **Pierre and Natalie count the wrong nights.** The scenes between two rivals need a number of nights in between, counted from the day the one you could marry moved in. For Pierre and Natalie the other one's arrival counts. So a girl can see their scenes sooner after Pierre moves in, and a boy has to wait for Pierre.

  Cause, in `game_stats_daily_refresh` ([`game_stats_daily_refresh.cpp`](../src/game/game_state/game_stats_daily_refresh.cpp)): Pierre and Natalie are swapped when the nights between the rivals' scenes are counted. For the other three couples they count from the arrival of the one the player can marry; for this one a boy's count from Pierre's and a girl's from Natalie's. A girl, whose Natalie is there from the start, has counted her nights when Pierre moves in, and their scenes can follow one another sooner; a boy's wait for Pierre. ([proof](bug_proofs.md#game_stats_daily_refresh-2))

## Minigames

- **The big heart stays after a miss.** In the milking game a miss can take you from the big heart back to the small one. The speech bubble goes on showing the big one.

  Cause, in `SubCow::reaction_update` ([`SubCow.cpp`](../src/game/minigames/SubCow.cpp)): the step back from COW_REACTION_BIG_HEART restarts COW_REACTION_BIG_HEART's animation instead of COW_REACTION_HEART's: after a miss drops the progress back into the heart's range, the speech bubble keeps the big heart. ([proof](bug_proofs.md#subcowreaction_update))

- **The shearing game never shows ten notes.** The staff that shows your time has room for ten notes, but starts with nine, and it is empty for the last three seconds of play.

  Cause, in `SubSheep::countdown_update` ([`SubSheep.cpp`](../src/game/minigames/SubSheep.cpp)): the staff never shows all ten notes: the function returns while the countdown is still full, and the first value counted gives nine. It also rounds down, so no note is left for the last 89 frames. ([proof](bug_proofs.md#subsheepcountdown_update))

- **Tapping counts as petting.** Lift the stylus and put it down on the other side of the animal's head, and the way between counts as a stroke.

  Cause, in `HandNode::measure_stroke` ([`hand_node.cpp`](../src/game/minigames/hand_node.cpp)): near_head survives a stylus lift, so a new press near the hotspot counts the jump from the last touched point as a stroke: tapping at alternate spots by the head raises the progress without stroking. ([proof](bug_proofs.md#handnodemeasure_stroke))

## Inhabitants

- **The game looks for people in the wrong place in the evening.** When someone stays at a place until after midnight, doors and heart events look for that person somewhere else, from the moment they get there. Vaughn is at the Beach on Thursdays from 18:00 to 1:00, and his Yellow Heart event 4 doesn't play then.

  Cause, in `InhabitantManager::scheduled_map_get` ([`InhabitantManager.cpp`](../src/game/npcs/InhabitantManager.cpp)): no wrap past midnight, unlike is_step_current. A step that runs past midnight (Vaughn's Thursday Beach, 18:00 to 1:00) never matches, so a later step or the first one answers, and from 0:00 until the day's first step the first one answers too. Doors and heart events then look for the inhabitant in the wrong place: Vaughn's Yellow Heart event 4 does not play on a Thursday evening. ([proof](bug_proofs.md#inhabitantmanagerscheduled_map_get))

- **Your partner leaves the island before the wedding.** Someone you haven't spoken to for long is about to leave, and another scene comes first that morning. If you get engaged to them before the goodbye is played, they still leave. The wedding takes place, and your spouse is away from the island.

  Cause, in `InhabitantManager::appear_process` ([`InhabitantManager.cpp`](../src/game/npcs/InhabitantManager.cpp)): the engagement is asked only here, when the goodbye scene is queued, and the scene does not ask again. When another scene goes first that morning the goodbye waits a day or more, and someone who gets engaged meanwhile still leaves. The wedding is held all the same, and the player's new spouse is away from the island. ([proof](bug_proofs.md#inhabitantmanagerappear_process))

- **Pierre and Denny come home without wife and baby.** A rival couple leaves the island for the birth of their child and comes back together. Pierre can be back alone the next morning if you have cooked a dish this season, and Denny if you have shipped 50 fish.

  Cause, in `InhabitantManager::appear_process` ([`InhabitantManager.cpp`](../src/game/npcs/InhabitantManager.cpp)): only the wives of the four rival couples wait here until the couple returns with the baby. Pierre and Denny come back alone the morning after they left for the birth when their own return rule holds (a dish cooked, 50 fish shipped this season). ([proof](bug_proofs.md#inhabitantmanagerappear_process-2))

- **A Chick or a Chicken as a gift gets a wrong answer.** Nobody has an opinion about a bird as a gift. The game reads one from data that belongs to something else, changes the friendship by it, and leaves you the bird.

  Cause, in `item_reaction_get` ([`gift_reaction.cpp`](../src/game/npcs/gift_reaction.cpp)): the rows end at ITEM_PET_FOOD_2 and nothing checks the id. A held Chick or Chicken gets here too (animal_reaction_get answers GIFT_NONE for it, which starts the gift script), and the reaction is read from other data after the table: Elliot takes a Chick as a best gift, a Chicken costs Natalie's friendship 5000 points, and the bird stays in hand. ([proof](bug_proofs.md#item_reaction_get))

- **An inhabitant without a plan for the day follows any of them.** Only with changed game data: when none of an inhabitant's schedules fits the day, the game takes whichever a leftover number points to.

  Cause, in `ScheduleLoader::inhabitant_load` ([`schedule.cpp`](../src/game/npcs/schedule.cpp)): schedule_select writes sel only on a match; when no schedule of the inhabitant holds today, sel keeps an unset stack value (or the save's -1) and schedule_install copies list->entries at that index. A schedule.xbb list must end in a schedule that always holds. ([proof](bug_proofs.md#scheduleloaderinhabitant_load))

## Player

- **The farmer stands with a raised tool until morning.** Press a tool's button at the very moment an event starts, such as the one for the Pedometer's 10,000th step. When the event is over, the tool is still up, and no button, touch or menu ends it. At 6:00 the farmer is put to bed.

  Cause, in `PlayerUser::input_handler` ([`PlayerUser.cpp`](../src/game/player/PlayerUser.cpp)): letting go of the button or the stylus is what ends a tool's charge, and this function no longer looks for it once the input is off. An event that starts right after the press turns it off (event_pump starts a milestone's event without asking whether the player is busy). The tool then stays raised, and no button, touch or menu ends it; only the sleep at 06:00 does. ([proof](bug_proofs.md#playeruserinput_handler))

- **Putting an animal down can cost you an item and freeze the game.** With an animal in your arms you press the button of another slot, while the farmer isn't quite done with the last thing. The animal is put down, the item in that slot is gone, and a few seconds later the game freezes.

  Cause, in `PlayerUser::exec_mode_run` ([`PlayerUser.cpp`](../src/game/player/PlayerUser.cpp)): update() takes the new item out as soon as the farmer is free, and the farmer is free while the throw still waits (the wait of a cancelled pick-up, action_cancel). It then comes here again with the new slot selected, and the throw empties that one: its item is lost, the animal walks off, and the animal's own slot keeps it as an item. The take-out that is still to come finds the emptied slot and freezes the game, unless the menu is opened during the wait. ([proof](bug_proofs.md#playeruserexec_mode_run))

- **Part of a harvest is lost when it doesn't fit.** Cut a whole stack's worth of crops with a wide swing of the Sickle when there is room for only a part of it. You keep that part, and the rest is gone without a message.

  Cause, in `Player::action_ring_command_execute` ([`player_base.cpp`](../src/game/player/player_base.cpp)): the units that fit nowhere (picked_stack_store returns true) are dropped with no message: when the rucksack and the tool slots have room for only part of a stack, such as a wide Sickle swing's crop, the rest is lost. ([proof](bug_proofs.md#playeraction_ring_command_execute))

- **The picture of an animal stays over the farmer's head.** When an animal has become an item in a slot, its picture can stay over the farmer's empty hands.

  Cause, in `Player::held_item_toss_update` ([`player_base.cpp`](../src/game/player/player_base.cpp)): held_item_object is left as it is, since a carried animal has none. An animal that is an item (PlayerUser::exec_mode_run) has one, and is_carrying_animal takes it for a carried one while the farmer has a real animal by the stylus. Thrown then, it lets the real animal down, and its picture stays over the farmer's empty hands. ([proof](bug_proofs.md#playerheld_item_toss_update))

- **A canceled pick-up leaves the item in the hand.** The item then belongs to no slot of the toolbar, and what you do with it is charged to a slot that has nothing to do with it.

  Cause, in `Player::action_cancel` ([`player_base.cpp`](../src/game/player/player_base.cpp)): this also cancels a pick-up half-way, and with it the ACTION_PUT_IN still waiting: the item stays in the hand and belongs to no toolbar slot. (While the farmer picks something up, touch a sign, a bin or a feeder and press L or R before the stylus is lifted.) Whatever is done with the item is then charged to the slot in hand, or to the one used last: put away with the Hoe in hand, it takes the Hoe with it; put away before any slot was used on the map, it freezes the game; thrown on the ground or given to somebody with no slot in hand, it leaves a copy of the last slot's stack in the hand. The other way round, a message or an event the ring has just handed on (pending_message_bank, pending_event) is not cancelled: the Teleport Stone's then waits, and starts with the next thing the farmer does. ([proof](bug_proofs.md#playeraction_cancel))

- **A second kind of crop is lost when your bag is full.** Cut two kinds of crop with one swing of the Sickle and room for only one: the other is cut, too, and gone without a message. There is a message only when neither fits.

  Cause, in `Player::action_ring_drain_execute` ([`player_base.cpp`](../src/game/player/player_base.cpp)): a kind with no room is left out with no message (the message comes only when no kind fits): on a wide Sickle swing over two crops with room for one, the other is cut and lost silently. ([proof](bug_proofs.md#playeraction_ring_drain_execute))

- **Less than no money becomes 1,000,000,000 G.** Your income can be below zero. If you have less money than it takes away, you have as much as the game can count.

  Cause, in `Player::shipping_income_payout` ([`player_base.cpp`](../src/game/player/player_base.cpp)): with less money than a negative pending_income takes, the wallet jumps to 1,000,000,000 G: the sum is unsigned, wraps, and is then clamped. The bin takes whatever is thrown into it, and each piece of an item without a price (a seed bag) counts -1 G. The payout in night_sleep_apply does the same. ([proof](bug_proofs.md#playershipping_income_payout))

- **You get off the horse too close to a wall.** With a wall behind the horse, the farmer can end up closer to it than you can walk.

  Cause, in `Player::horse_dismount_start` ([`player_base.cpp`](../src/game/player/player_base.cpp)): only the point is asked for, without the room a walking body keeps from a wall (collision_push_out), so the rider can land closer to a wall than feet can walk. ([proof](bug_proofs.md#playerhorse_dismount_start))

- **Something that isn't a seed is sown.** Golden Lumber or a rock of the mine can lie on your field afterwards.

  Cause, in `Player::crop_plant_from_toolbar` ([`player_base.cpp`](../src/game/player/player_base.cpp)): Golden Lumber or a rock of the mine can come to lie on the ranch, sown out of a slot that holds no seeds. The slot is read when the sowing takes effect, 19 game frames after the press, and nothing asks whether it still holds seeds. The wait of a cancelled pick-up (action_cancel leaves ring_wait as it is) puts the sowing off and lets another slot be selected before it. The item's number then stands for the thing put on the farmer's own square: a Tomato gives Golden Lumber, Seaweed the mine's copper rock. ([proof](bug_proofs.md#playercrop_plant_from_toolbar))

- **The last warning before you collapse of hunger is missing.** The farmer shows tiredness when Fullness falls to 50%, 20% and 10%. After you have eaten and are still between 10% and 20%, the one at 10% doesn't come: the next thing that happens is the collapse.

  Cause, in `Player::fullness_gauge_reset` ([`player_base.cpp`](../src/game/player/player_base.cpp)): no 0.1 level, unlike stamina_gauge_reset: with Fullness between 10 % and 20 % here (after eating, or when the bars are reset) the bar starts at 0.0, so the Fullness 10 % tired step (ACTION_TIRED_10) never plays before the collapse. ([proof](bug_proofs.md#playerfullness_gauge_reset))

- **The hand takes the number of another stack.** After a storage screen closes, the item in the farmer's hand can have the number of pieces of whatever lies in its slot by then.

  Cause, in `Player::held_item_sync_from_toolbar` ([`player_base.cpp`](../src/game/player/player_base.cpp)): only the count comes from the slot; the item and its grades stay the hand's, and nothing checks that the slot still holds them. A storage screen (Tool Box, Refrigerator, Cabinet, Beauty Box, Quality Improver) can close with the selected slot emptied (its equipment cell deselects only while its page is shown, BoxItemEquip::deselect): move the held stack by hand from the equipment page into the rucksack, and whatever lies in the slot at the close lends the hand its count. With the rucksack full, key A sends N seeds from the Tool Box into that emptied slot (ConsoleTrunk::first_empty_cell): the hand holds N of its own item, up to 99 from two. Put away, they are real, and the seeds are used up. If the slot stays empty, the hand has the item with a count of 0 (known to speedrunners). N goods bought into the slot ("Equipped" at Chen's) and the Rucksack opened and closed make N of it. Put into the rucksack as it is, the stack of 0 is a free copy of one: Charlie fits it as one Wonderful, and the cook screen makes up to 65535 of a dish from it (CookWindow::count_step); both are known to speedrunners. Thrown, eaten or given, it wraps to 65535 and the toolbar's count digits freeze the game (PlayerEquipmentIcon::count_digits_place). The cook screen cannot leave the hand a stack of 0 this way: the kitchen opens only with the hand empty. ([proof](bug_proofs.md#playerheld_item_sync_from_toolbar))

- **The charged Hoe reaches over the rice field's banks.** In the rice field, a charged swing with a Yellow Wonderful and two or more Blue ones tills past the bank into the next paddy. A grown plant, a branch or a stone in the way stops the Hoe on that side; the bank doesn't. It only helps you.

  Cause, in `PlayerToolSwing::row_setup` ([`player_tool_swing.cpp`](../src/game/player/player_tool_swing.cpp)): ground that can't be worked is tested for, but doesn't close the side: only a breakable object or a crop past its first stage does, and the rice field's banks have neither. The Hoe tills the paddy behind the bank, too. ([proof](bug_proofs.md#playertoolswingrow_setup))

- **A swing over five kinds of crop loses one.** A wide charged swing of the Sickle can carry four kinds of item. Over Fodder grass, wheat, buckwheat and soybeans both green and ripe, the last kind it reaches is cut and gone.

  Cause, in `PlayerToolSwing::yield_merge` ([`player_tool_swing.cpp`](../src/game/player/player_tool_swing.cpp)): a fifth kind of item in one swing finds no free stack and is dropped, though its cell has already given it up: a wide charged Sickle swing over Fodder grass, wheat, buckwheat and soybeans at both the edamame and the ripe stage loses the last kind it reaches. ([proof](bug_proofs.md#playertoolswingyield_merge))

## Script commands

- **Loading during the Cooking Festival forgets your dish.** Hand in a dish, but don't start the judging yet. If you leave, save, and load before you come back to start it, the game no longer knows the dish, and it stops when the dish should be on the table.

  Cause, in `DSFarmScriptPlayer::dispatch` ([`DSFarmScriptPlayer.cpp`](../src/game/script/DSFarmScriptPlayer.cpp)): the stack lives in this player, and every new FieldScene starts with it reset (item -1). The Cooking Festival keeps the player's entry only here, and a later talk to the host starts the judging without setting it again: with a diary load between the hand-in and that talk, the judging puts item -1 on the table and the game stops. ([proof](bug_proofs.md#dsfarmscriptplayerdispatch))

- **A fifth prop replaces the first.** Only with a changed script: a scene has room for four props. A fifth takes the first one's place, and the first one's picture stays in memory. The game's own scripts never have more than two.

  Cause, in `Properties::add` ([`Properties.cpp`](../src/game/script/Properties.cpp)): with all four rows taken free_slot() returns 0, and row 0 is overwritten without remove(): the old prop's row and cell are never freed and both adds return index 0. Shipped scripts never hold more than two props. ([proof](bug_proofs.md#propertiesadd))

- **People stand a little beside their place in a scene.** Scripts give places in tenths of a unit, and the tenths are lost for inhabitants: 266 is meant as 26.6 and becomes 26. Many of the game's scenes have such places, so people stand up to one unit off.

  Cause, in `FieldScene::cmd_npc_actor` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): `pop() / 10` divides as an int, so the tenths digit is lost: an inhabitant placed at x 266 stands at 26.0, not 26.6. SCRIPT_CMD_NPC_SET_Z_OFFSET, SCRIPT_CMD_NPC_PLACE and the SCRIPT_CMD_NPC_WALK_* commands do the same, while SCRIPT_CMD_NPC_GET_X and SCRIPT_CMD_NPC_GET_Z report true tenths. ([proof](bug_proofs.md#fieldscenecmd_npc_actor))

- **The wrong slot is selected after a catch.** Your Rucksack is full, and the fish joins a stack of the same kind on the toolbar. The game may not notice that, and selects the first empty slot as if the fish were there.

  Cause, in `FieldScene::cmd_fishing` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): compares slot i, not the slot the finder returned (found_slot), so a matching stack is missed unless it sits in slot i: the catch still joins that stack, but the toolbar selection moves to the first empty slot as if the catch were a new stack. ([proof](bug_proofs.md#fieldscenecmd_fishing))

- **The camera stands a little beside its place in a scene.** As with the inhabitants above, the tenths of a unit are lost. Many scenes ask for -0.5 and get 0.

  Cause, in `FieldScene::cmd_camera` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): an integer division, so the tenths digit is dropped (toward 0) before the float: x -5 places the camera at 0, not -0.5. SCRIPT_CMD_CAMERA_MOVE_TO and SCRIPT_CMD_CAMERA_SHAKE's amplitude lose it too. ([proof](bug_proofs.md#fieldscenecmd_camera))

- **A script that takes too much money makes you rich.** Only with a changed script: money taken with an entry in the balance sheet doesn't stop at 0. The game's own scripts look first whether you have enough.

  Cause, in `FieldScene::cmd_money_shipping` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): the clamp compares unsigned, so a delta below -money makes the money GAME_COUNTER_MAX (1,000,000,000) instead of 0. ([proof](bug_proofs.md#fieldscenecmd_money_shipping))

- **The same without an entry in the balance sheet.** The command that changes only the money has the same fault.

  Cause, in `FieldScene::cmd_money_shipping` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): as in SCRIPT_CMD_MONEY_ADD_LEDGER, a negative total compares unsigned and becomes GAME_COUNTER_MAX. ([proof](bug_proofs.md#fieldscenecmd_money_shipping-2))

- **Animals stand a little beside their place in a scene.** The tenths of a unit are lost here, too: 225 is meant as 22.5 and becomes 22.

  Cause, in `FieldScene::cmd_animals` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): `pop() / 10` divides as an int, so the tenths digit is dropped (toward 0): x 225 puts the actor at 22.0, not 22.5. SCRIPT_CMD_ACTOR_CREATE_STILL, SCRIPT_CMD_ACTOR_SET_POSITION and SCRIPT_CMD_ACTOR_WALK_* do the same; SCRIPT_CMD_ACTOR_GET_X and SCRIPT_CMD_ACTOR_GET_Z push true tenths. ([proof](bug_proofs.md#fieldscenecmd_animals))

- **The animations of some things on the map can't be stopped.** Only with a changed script: stopping the animation of one of the last things in the list looks for a part by a name that isn't one. The game's own scripts only ever stop one kind of door.

  Cause, in `FieldScene::cmd_animation` ([`field_scene_commands.cpp`](../src/game/script/field_scene_commands.cpp)): names stops at MAP_OBJECT_ANIM_BDOOR though SCRIPT_CMD_MAP_OBJECT_ANIM_PLAY takes every object: a stop for MAP_OBJECT_ANIM_DUSTBOX .. MAP_OBJECT_ANIM_ICEBOX reads past it and hands anim_stop a stray word as the node name. ([proof](bug_proofs.md#fieldscenecmd_animation))

- **A choice that a script has no answer for freezes the game.** Only with a changed script: a `switch` that has neither a case for the value nor a default is run again and again. In the game's own scripts every value has its case.

  Cause, in `ScriptVm::execute` ([`script_vm.cpp`](../src/game/script/script_vm.cpp)): a value that matches no case, in a switch without a default, leaves pc on the switch: it runs again on the next value down the stack and, once the stack is empty, loops forever and the game freezes. Every shipped switch without a default only sees values it has cases for. ([proof](bug_proofs.md#scriptvmexecute))

## Shops

- **The store sells a second Blue Feather.** You can only have one Blue Feather, and the store doesn't offer it while you do. It doesn't look into the Quality Improver, though: with the feather in there, it sells you another.

  Cause, in `ShopMain::stock_general_store_build` ([`ShopMain.cpp`](../src/game/shops/ShopMain.cpp)): the player may own one Blue Feather, but the Quality Improver is not searched: with the feather in there the store sells another, and the second can be given to somebody else after the wedding. ([proof](bug_proofs.md#shopmainstock_general_store_build))

- **On some days everything in the shops is of the lowest quality.** The quality, size and freshness of food and goods in a shop change from day to day. On Summer 1 of Year 1, and every 31 days from then on, all of them are at the lowest, 150.

  Cause, in `ShopMainMenu::ShopMainMenu` ([`ShopMainMenu.cpp`](../src/game/shops/ShopMainMenu.cpp)): the rescue covers only the line's factor. When day + 1 is a multiple of 31 (day index 30, 61, 92 ...: Summer 1 of Year 1, then every 31 days), so is the seed, and every food and goods row grades 150 / 150 / 150, the lowest, that day. ([proof](bug_proofs.md#shopmainmenushopmainmenu))

## Wi-Fi library

- **An empty download reports a wrong progress.** The game never asks for the progress. A mod that does, for a download with nothing in it, gets the number of bytes received and not a share.

  Cause, in `DWC_Http_GetRecvProgress` (`src/lib/wifi/nitro-dwc/libraries/auth/src/dwc_http.c`, which `kiloflop setup` makes): the progress divides the body bytes received by the Content-Length, and a reply with `Content-Length: 0` passes the `< 0` test, so it divides by zero. IoH's link dead-strips the function, so retail never runs it; a mod that calls it on such a reply gets the bytes received back (the runtime's divide returns the dividend), not a fraction. ([proof](bug_proofs.md#dwc_http_getrecvprogress))

## Start of the game

- **Many starts have the same random numbers.** What happens by chance follows from the time on the DS's clock when the game starts. Many different times count as the same one, so two starts can have the same luck.

  Cause, in `GameApp::GameApp` ([`FarmMain.cpp`](../src/main/FarmMain.cpp)): the product is 0 for the whole first hour after midnight, the first minute of every hour and the first second of every minute (one power-on in fourteen), and many other times share a product. Nothing seeds the generator again until the next soft reset, so all these starts draw the same random numbers. (hour * 60 + minute) * 60 + second would tell every time of the day apart. ([proof](bug_proofs.md#gameappgameapp))

## Input

- **A touch can be missed for a moment.** The touch screen is read four times for each picture, and now and then the game takes something else in its memory for one of the readings. It makes up for it with the last one, so you would notice at most a touch that ends for one picture, or a lift that is a little off its place.

  Cause, in `input_update` ([`input.cpp`](../src/system/input/input.cpp)): the touch is tested before an index below 0 is wrapped round, so while the ring's newest sample is one of its first three, the early passes read the touch word of a sample before the ring: a halfword of the statics in front of it (the key-repeat word, the released keys, the archive table's pointer). When that is 0 the pass clears the touch and skips the sample it meant. The last pass (the newest sample, j >= 0) always reads right, so the frame's touch is wrong only when the newest sample is down but not valid: it is then "up" where an older valid sample was down. A skipped sample is not calibrated either, so on a lift frame (the newest sample up) the position kept can be an older frame's, not the frame's last valid sample's. ([proof](bug_proofs.md#input_update))

## Text

- **A letter is missing in four of the game's texts.** Three texts lose a question mark, and one the "s" after an apostrophe. A gap is shown there. The texts have characters that the font lacks.

  Cause, in `Font::glyph16_lookup` ([`Font.cpp`](../src/system/text/Font.cpp)): size is the table's byte count but p steps 2 bytes, so a code missing from the table is searched for through twice the table, past its end; a match out there gives a glyph past FontIndex.bin. Four of the shipped texts have such a code, two codes in all: a stray 0x81 before a "?" in three (message bank 38 entry 0, bank 97 entry 11, bank 98 entry 102), and a Windows-1252 apostrophe (0x92) before an "s" in one (bank 121 entry 5700). The stray byte takes the character after it into its code. In the field neither code finds a match, so each shows glyph 0, a blank, and the "?" or the "s" is lost. ([proof](bug_proofs.md#fontglyph16_lookup))

- **Long Rancher Titles are too long for their place in memory.** You won't notice this in the original game. A title of 16 letters or more, such as "Advanced Rancher Lv. 1", is written up to seven bytes past the end of its place. In the original build nothing needs those bytes any more; in a changed one something may.

  Cause, in `MessageManager::copy_text` ([`MessageManager.cpp`](../src/system/text/MessageManager.cpp)): the size is not read, and GameState::rancher_title_format passes a 16-byte name for rancher titles of up to 22 bytes: the title and its 0 run up to seven bytes past it. ([proof](bug_proofs.md#messagemanagercopy_text))

- **A text that doesn't exist can be empty.** Only for a mod: for a number that has no text, the game shows "No Message". By chance it can be an empty text instead.

  Cause, in `MessageManager::text_load` ([`MessageManager.cpp`](../src/system/text/MessageManager.cpp)): the search reads one past ids (index <= count): an id the subfile lacks still matches when the two bytes after the array happen to equal it, and the text then starts at the end of the strings (an empty text, or whatever follows them) instead of s_no_message. ([proof](bug_proofs.md#messagemanagertext_load))

- **Stray letters in a name of question marks.** In one scene the speakers' name is shown as three question marks. Behind each stands a letter that doesn't belong there, half covered by the next.

  Cause, in `MsgCharacter::glyphs_build` ([`MsgCharacter.cpp`](../src/system/text/MsgCharacter.cpp)): text steps one byte per glyph, so a two-byte character also draws its second byte as a glyph of its own: s_default_name (name 0xFF, under Taro's and Felicia's faces in one scene) shows six overlapping glyphs, a stray letter after each question mark. ([proof](bug_proofs.md#msgcharacterglyphs_build))

## Assets book

- **The Supply Shed is complete with a storage missing.** Enlarge the Supply Shed and build the Gold Lumber storage before the Material Stone storage, and the assets book already shows it at 100%. The second storage then adds nothing.

  Cause, in `ShisanBuildCard::building_level` ([`ShisanBuildCard.cpp`](../src/ui/assets_book/ShisanBuildCard.cpp)): the Gold Lumber storage alone scores 60, as much as both storages: built first, it puts the Supply Shed's card at 100% with the Material Stone storage still missing, and that storage then adds nothing. ([proof](bug_proofs.md#shisanbuildcardbuilding_level))

## Diary

- **Each save loses a little memory.** Two small pieces of memory are lost with every save, until the DS restarts. That is too little to notice in play.

  Cause, in `DiaryScreen::save_update` ([`Diary.cpp`](../src/ui/diary/Diary.cpp)): both records are replaced without deleting the old ones (the branch below for no open label deletes first), so every finished save leaks two slot records of heap until the game restarts. ([proof](bug_proofs.md#diaryscreensave_update))

- **A slow save freezes the game.** A save normally takes six seconds. With a cartridge that needs more than ten, the game stops on "Saving.." for good. Don't switch off at once: the cartridge is still being written to for a few seconds, and if you cut it off, the save file can be left as "Data is corrupted".

  Cause, in `DiaryScreen::save_update` ([`Diary.cpp`](../src/ui/diary/Diary.cpp)): a save that takes longer than ten seconds freezes the game on "Saving..". The job is given up at step DIARY_SAVE_FRAMES while a page is still being written; the text of MSG_DIARY_SAVED is then read from the card, and that read waits forever for the backup lock, which only the next save_backup_poll would release. A save normally takes six seconds, so only a card that needs more than about 40 ms for each 256 bytes meets it. Switching the console off at once can leave the slot's main page half written: "Data is corrupted". ([proof](bug_proofs.md#diaryscreensave_update-2))

- **Each look at a damaged save file loses a little memory.** For a save file with "Data is corrupted" the text is loaded and never freed. Each time the file's row is built a few bytes of heap are gone until the game restarts, too little to notice.

  Cause, in `DiaryLabel::build` ([`DiaryLabel.cpp`](../src/ui/diary/DiaryLabel.cpp)): diary_text_load returns a copy that its caller has to delete, and add_text makes one of its own. The first is never freed: each time a damaged file's row is built, a few bytes of heap are gone until the game restarts. ([proof](bug_proofs.md#diarylabelbuild))

## Field menu

- **The menu's tab is used after it is gone.** You won't notice this in the original game. When the field menu's tab goes away, one value is written to memory that has just been given back. A mod that takes memory in between finds it changed.

  Cause, in `PlayerMenuIcon::~PlayerMenuIcon` ([`PlayerMenuIcon.cpp`](../src/ui/field/PlayerMenuIcon.cpp)): the tab is deleted before it is deactivated, so deactivate writes its active flag into freed heap: harmless while only frees run in between, but an allocation added before it gets that block corrupted. ([proof](bug_proofs.md#playermenuiconplayermenuicon))

## Name entry

- **Backspace deletes the wrong letter of a full name.** Type as many letters as fit and press Backspace: the last letter but one goes. ABCDEF becomes ABCDF. Delete removes the last one, as it should.

  Cause, in `InputScreenDisp::backspace` ([`InputScreenDisp.cpp`](../src/ui/name_entry/InputScreenDisp.cpp)): on a full name Backspace deletes the letter before the last, not the last: ABCDEF becomes ABCDF, then ABCF. char_insert leaves the last cell selected once it is filled, and backspace always takes the cell before the selected one. Delete removes the last letter. ([proof](bug_proofs.md#inputscreendispbackspace))

- **A name is cut off at a space.** Type a name with a space in it, then delete a letter in front of the space. The screen still shows the whole name, but the game keeps only what is before the space. That can be nothing at all.

  Cause, in `InputScreenDispChar::copy_state` ([`InputScreenDispChar.cpp`](../src/ui/name_entry/InputScreenDispChar.cpp)): a blank copied here keeps INPUT_CHAR_BLANK but clear() has zeroed its text, so name_build ends the name at this cell. When delete or backspace shifts a typed space left, the row still shows the whole name but the saved one stops before the space (empty when the space lands in the first cell). ([proof](bug_proofs.md#inputscreendispcharcopy_state))

## Wi-Fi

- **Each look at your friend code loses a little memory.** One picture stays in memory each time you leave the screen.

  Cause, in `Friendcode::~Friendcode` ([`Friendcode.cpp`](../src/game/wifi/Friendcode.cpp)): the error frame's sprite is not destroyed, so each visit to this screen leaves one sprite in the heap. ([proof](bug_proofs.md#friendcodefriendcode))

- **"Rank:" without a rank.** A record without a place in the ranking should show "Rank:-----". The dashes are missing.

  Cause, in `RankingDisp::detail_text_build` ([`RankingDisp.cpp`](../src/game/wifi/RankingDisp.cpp)): the "-----" of a record without a rank is not counted in the length, so the next line overwrites it and the row reads "Rank:" alone. ([proof](bug_proofs.md#rankingdispdetail_text_build))

- **The question marks of an unknown record are never shown.** A record whose place is 0 should show "? ? ?" behind the player's name. It shows only the name.

  Cause, in `RankingDisp::detail_text_build` ([`RankingDisp.cpp`](../src/game/wifi/RankingDisp.cpp)): never reached, as the block around it already asks for a place other than 0: a record whose place is 0 shows the player's name alone and not its "? ? ?". ([proof](bug_proofs.md#rankingdispdetail_text_build-2))

- **A prize is lost when your bags are full.** With no free place in the Rucksack or on the toolbar, the game says that you received the prize, and you don't get it.

  Cause, in `WifiGame::update` ([`WifiGame.cpp`](../src/game/wifi/WifiGame.cpp)): with the toolbar and the Rucksack full the prize is lost, though the message says it was received: what fits neither is stored nowhere. ([proof](bug_proofs.md#wifigameupdate))

- **An accent ends your name on Wi-Fi.** A name with a letter such as Á is cut off in front of it when the game logs in.

  Cause, in `wifi_login_name_build` ([`Wifisystem.cpp`](../src/game/wifi/Wifisystem.cpp)): the lookup never finds the letter, as `code` is unsigned and the table's letters are signed. The letter stays 0 and ends the login name there. ([proof](bug_proofs.md#wifi_login_name_build))

## Bugs in the scripts

The scenes and the shops' talks are scripts (`Script.bin`), not code. [systems/script-commands.md](systems/script-commands.md)
explains what they can do. The number after a title is the script's.

- **The Starry Night date you turned down comes anyway.** (script 20) On Winter 23 Chelsea, Mark or the Witch Princess asks whether there is someone you want to spend the Starry Night with. Answer "Is there." and you hear "Oh, of course. Well, never mind." Come home the next evening between 18:00 and 22:00 and the same person is at your door for dinner. You gain 2000 friendship points, and the dinner ends the day.

  Cause: The door's script tests the stat that says the question was asked, which either answer sets, and not the stat that holds the accepted host. ([proof](bug_proofs.md#the-starry-night-date-you-turned-down-comes-anyway))

- **A rival marries while away from the island.** (script 886) Someone proposes to their rival partner, says goodbye the next morning and leaves the island. About a week later the wedding is held in the church with both of them there, and the day after it that person is gone again. It takes two people who fall due to leave on one morning (30 days without a word from you): the second goodbye waits a day, and on that day you walk into the couple's fourth scene.

  Cause: The morning script holds the wedding by the couple's counter of days and its flags, and never asks whether bride and groom are on the island. ([proof](bug_proofs.md#a-rival-marries-while-away-from-the-island))

- **Your spouse marries the rival, with you as a guest.** (scripts 3, 12, 27, 32, 886) Neglect Lanna, Natalie, Sabrina, Elliot or Pierre after you marry them, until they fall under 60000 friendship points (50000 for Sabrina), and walk into the couple's fourth scene: they get engaged to their rival partner. A week later at the earliest the two marry in the church and you stand among the guests. They are still married to you as well, and still live in your house. It can't happen with Vaughn, Denny or Julia: once you are married to them, the two are never where their scene looks for them.

  Cause: The scripts that start the fourth scenes let it play when the person is under that limit and never ask whether the player is married to them; the morning script then holds the wedding by its counter. They do ask where the schedule puts the couple. A husband Vaughn is never in the Forest and a husband Denny never on the Beach. A wife Julia is in Mirabelle's shop only from 10:00 to 15:00, and once you have met Ben and Neil, which the proposal asks for, Elliot is never at home in those hours. Script 12 also compares a girl's spouse with Sabrina instead of Vaughn, which changes nothing, as a husband Vaughn is never in the Forest. ([proof](bug_proofs.md#your-spouse-marries-the-rival-with-you-as-a-guest))

- **The Goddess Festival: the wrong person complains.** (scripts 112, 120) On Spring 7 you turn one candidate down and accept another. On the morning of the festival your partner waits at your table; touch the bed, and the one you turned down, who is not there, says: "What? Now you don't want to go to the Harvest Goddess Festival?"

  Cause: The bed's script takes the first candidate who was asked, in its own order, and not the accepted partner. Event 120 has the same tests. ([proof](bug_proofs.md#the-goddess-festival-the-wrong-person-complains))

- **Regis can be gone for good.** (scripts 411, 422, 687) Sabrina and Regis leave the island together. When Sabrina marries Vaughn while away and the two come back with their baby, Regis does not come with them, and never comes back.

  Cause: Event 411 sends both away and event 687 brings back only Sabrina, Vaughn and the baby. Regis has no scene for a return: event 422 brings both back, and it needs Sabrina to be away, which no longer happens once the couple has had its child. ([proof](bug_proofs.md#regis-can-be-gone-for-good))

- **Mark's birthday stands in for your child's.** (script 886) The big morning scenes of the rival couples wait a day when it is your birthday, your spouse's or your child's. The child's birthday is not kept: a rival wedding can fall on it. Once you have a child the scenes wait on Mark's birthday (Winter 27) instead.

  Cause: The script asks for the birthday of the inhabitant whose number is in the stat for the Kid's Bed. The stat is 1 when the bed is there, and inhabitant 1 is Mark. ([proof](bug_proofs.md#marks-birthday-stands-in-for-your-childs))

- **Another couple's wedding pushes back your own.** (script 886) Your wedding is due this morning, and that of another couple too: they marry, and you wait for the next free morning. When a couple leaves to have their child, or comes back, that pushes back the news of your own child and the birth in the same way. Nothing is lost: your scene comes later.

  Cause: The morning script notes your scene as the morning's event, and then notes the other couple's in the same place without asking whether it is taken. ([proof](bug_proofs.md#another-couples-wedding-pushes-back-your-own))

- **Feed and building material: you pay for 99 and get what fits.** (scripts 820, 821) Buy more feed than your bags have room for and you pay for all of it: what does not fit is lost, and Mirabelle says "Thank you very much." Gannon's Lumber, Material Stone and Gold Lumber are sold the same way.

  Cause: The scripts only ask whether there is any room at all, where the other goods ask whether there is room for the number bought. ([proof](bug_proofs.md#feed-and-building-material-you-pay-for-99-and-get-what-fits))

- **Gannon upgrades a Mythic Stone Cabinet for nothing.** (script 821) With a large Cabinet made of Mythic Stone and 300 Mythic Stone inside it, order its upgrade and choose "Use my own materials." The card asks for 300 stones and 0 G, Gannon accepts, and the 300 stones are still in the Cabinet.

  Cause: The script counts the material in the Cabinet too, but takes it from there only when that material's own storage has been built. Mythic Stone has no such storage. ([proof](bug_proofs.md#gannon-upgrades-a-mythic-stone-cabinet-for-nothing))

- **No animal dies on a busy morning.** (script 886) Hens far past their old age live on as long as an order with Gannon is pending every night. Any other morning with something to show spares the animals, too: a festival that is announced, a wedding or another scene, a typhoon or a blizzard, a birth or a chick. And when one dies of old age, the sick ones live on that day.

  Cause: The night draws the deaths, and the morning script plays them only when nothing else comes first. It does not keep them for the next morning; the next night draws again. Deaths by illness come last of all. ([proof](bug_proofs.md#no-animal-dies-on-a-busy-morning))

- **Chicks that hatch on one morning all take after one egg.** (script 815) When eggs hatch in two or more incubators on the same morning, every chick starts with the friendship points that one of the eggs gives: the one in the first of these incubators. A poor egg there spoils the good ones, and a good one lifts the rest.

  Cause: For each chick the script looks for the first incubator that hatched that morning, and never crosses it off when its chick has a name. ([proof](bug_proofs.md#chicks-that-hatch-on-one-morning-all-take-after-one-egg))

- **The animals live one night when you collapse after midnight.** (scripts 835, 886) Collapse after midnight and you sleep through the day that has begun. That is meant: the date and the crops go on by two nights. The animals go on by only one, though: there is no second night for a pregnancy, for growing wool or for an egg in an incubator, and nobody goes hungry on the day you missed. The scene of the missed morning is lost, too. If that was Gannon's first visit about the Fireworks or the Snow Festival, the festival isn't held that year.

  Cause: After such a collapse the night's script starts itself again to pass the second night, and does so before it reaches the animals' night and the morning's event. ([proof](bug_proofs.md#the-animals-live-one-night-when-you-collapse-after-midnight))

- **A ticket sold back still counts as money spent at Chen's.** (script 818) Gannon makes Chen's store bigger once you have spent 1,000,000 G there. Buy one 1000000G Ticket and sell it straight back to Chen for 1,000,000 G: you have all your money, and the store is remodeled the next morning.

  Cause: The shop's script adds the price of every purchase to the gold spent at Chen's, tickets included, and takes nothing off when a ticket is sold back at its full price. ([proof](bug_proofs.md#a-ticket-sold-back-still-counts-as-money-spent-at-chens))

- **Lumber from Taro's Hammer and Axe lesson stays in the Supply Shed.** (scripts 181, 830) During the lesson your own things are put aside. Taro gives them back at the end and takes the lesson's away, but Lumber that was put into the Supply Shed during the lesson stays there.

  Cause: The lesson saves and restores the rucksack and the tool slots, not the shed's stores, and the shed's script does not ask whether a lesson is running, as the ranch's exits do. ([proof](bug_proofs.md#lumber-from-taros-hammer-and-axe-lesson-stays-in-the-supply-shed))

- **You can marry again while you are married.** (scripts 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 886) Give a second Blue Feather to somebody else who would say yes, while you are married. They say yes, and the wedding comes on the first free morning instead of a week later. The new spouse moves in. The first one is back at their old home, talks as before the wedding, and can fall in love with their rival partner.

  Cause: The scripts that take the feather ask whether this person is engaged or married, not whether the player is. The number of nights since the proposal is never set back, so at the second proposal it still stands at seven. ([proof](bug_proofs.md#you-can-marry-again-while-you-are-married))

- **Chen takes the money for a Blue Feather or a Wonderful that has no room in the Cabinet.** (script 818) Buy one as the first thing on your visit and have it put into a Cabinet that is full: Chen takes the money and thanks you, and you get nothing. The Blue Feather is still on his list. The Wonderful is gone from it until another winter day brings one. The Rucksack and the tool slots are safe: he tells you when they are full.

  Cause: For these two the script asks whether the Cabinet has room for the number of the last purchase or sale, not for one. At the start of a visit that number is 0, and there is always room for 0. ([proof](bug_proofs.md#chen-takes-the-money-for-a-blue-feather-or-a-wonderful-that-has-no-room-in-the-cabinet))

- **The Harvest Goddess promises a Wonderful and doesn't keep it.** (script 844) Reach the mine's floor 255 when a Wonderful is due, with your bags full, and she says "I'll give you wonderful when your hands are free!" Make room and come back the same day, and she only says that she has already congratulated you. On another day a recipe is due and not the Wonderful, unless you did come back that same day: then it is a Wonderful again. Have a place free before you take the last stairs.

  Cause: The script marks the day's reward as given and passes the turn on before it asks for room. Her second greeting on the same day passes the turn on as well. A recipe that she can't give for want of a Kitchen passes the turn in the same way; the recipe itself comes later. ([proof](bug_proofs.md#the-harvest-goddess-promises-a-wonderful-and-doesnt-keep-it))

- **Your birthday with Sabrina or Denny takes the place of theirs.** (scripts 467, 468) Married to Sabrina or Denny, you spend the evening of your birthday with them, and later in the year theirs passes without a word: no scene when you come home in the evening. It happens every year if your birthday comes before Sabrina's (Winter 12) or Denny's (Fall 26). With the other ten, both birthdays are celebrated. To celebrate Sabrina's or Denny's, stay out from 18:00 to 22:00 on your own.

  Cause: The scenes of your birthday with these two mark the spouse's birthday as celebrated this year, and not yours. The door's script then finds nothing left to celebrate. ([proof](bug_proofs.md#your-birthday-with-sabrina-or-denny-takes-the-place-of-theirs))

- **Mark's or Chelsea's birthday takes the place of your child's.** (scripts 462, 463) Married to Mark or Chelsea, you celebrate their birthday at home, and your child's isn't celebrated that year if it comes later. With Chelsea (Spring 20) that is most of the year, with Mark (Winter 27) only Winter 28 to 30. To celebrate the child's, stay out from 18:00 to 22:00 on Mark's or Chelsea's.

  Cause: The scenes of these two mark the child's birthday as celebrated, too. Those of the other spouses mark only the spouse's. ([proof](bug_proofs.md#marks-or-chelseas-birthday-takes-the-place-of-your-childs))

- **Your spouse shares a birthday that is only yours.** (scripts 467, 468, 469, 470, 471, 472, 473, 474, 475, 476, 477, 478) A boy born on Winter 27 or a girl born on Spring 20 shares it with none of those they can marry. All the same, on its evening the answers are "Our anniversary." and "It's our birthday!", and the spouse believes it, too. Sabrina says: "We share the same birthday..." Only the words are wrong, and they are right for a birthday that you do share.

  Cause: The scripts compare the spouse's birthday with that of Mark (Winter 27) if you are a boy and of Chelsea (Spring 20) if you are a girl, because those are the two you play as, and not with your own. ([proof](bug_proofs.md#your-spouse-shares-a-birthday-that-is-only-yours))

- **Married to Natalie, the Witch Princess thanks you as if you were single.** (script 303) Give the Witch Princess a Cookie or a Chocolate Cookie on Spring 14. A boy who is married to somebody else hears "Okay, you're doing this out of duty. Thanks, I guess." Married to Natalie, he hears "Well, well, well! Thanksgiving, right?! Thank you!!!" Only the words are wrong.

  Cause: The question whether you are married to somebody else leaves out Natalie, not the Witch Princess: it is the one from Natalie's own script. ([proof](bug_proofs.md#married-to-natalie-the-witch-princess-thanks-you-as-if-you-were-single))

- **Julia's Orange Heart scene counts as a talk with Lanna.** (script 538) After the scene the game thinks that you have talked to Lanna today, if she is on the island, and not to Julia. Talk to both of them that day all the same.

  Cause: The script marks Lanna as spoken to. The other eleven scenes of this heart mark the one whose scene it is. ([proof](bug_proofs.md#julias-orange-heart-scene-counts-as-a-talk-with-lanna))

- **Some rivals of the contests come from the wrong town.** (scripts 715, 723, 730, 733, 741, 747, 754, 762, 768) Wayne, Raquel, Nima and Tyler are from Green Village when they compete in Years 1, 5, 6, 10 and so on. In Years 2, 7, 12 and so on the announcer says that Wayne, Raquel and Nima come from Hill Valley, and in Years 4, 9 and so on that Raquel, Nima and Tyler do. Only the words are wrong.

  Cause: The lists of these years in the scripts name the wrong town beside the rival. The Chicken Festival has the right one. ([proof](bug_proofs.md#some-rivals-of-the-contests-come-from-the-wrong-town))
