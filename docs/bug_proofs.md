# Bug proofs

Why each bug is one: the way the data goes, with the addresses of the code (`symbols.txt` names them), or a test in the
game. A *session* is such a test, written down in [evidence/sessions/](../evidence/sessions/README.md). The `BUG:`
comment in the source says what goes wrong. [bugs.md](bugs.md) lists the bugs and links each to its proof here.

One section per bug, headed by the function the comment sits in (a second bug in the same function is
`<function> (2)`, in source order; a bug at file scope is headed by its file's name). The bugs in the event scripts
come last, headed by their titles. Every bug has a proof here.

## ActorMove::set_facing

set_facing (arm9 0x020604FC) keeps `facing` only when it is below 7 (`cmp r1, #7; movcc r2, r1`), else passes 0 to
FieldActor::set_facing. Seven is FACING_DOWN_LEFT, a facing actors have: eight_facing_sequences and
four_facing_sequences have a row for it, set_facing_from_player passes it and facing_toward_point_for_pose returns it.
Its only caller is ScriptActorPool::set_facing, from the ACTOR_CREATE, ACTOR_CREATE_STILL and ACTOR_SET_FACING script
commands. Every shipped script passes a constant facing of 0, 2, 4 or 6 to those commands, so the game never reaches the
fallback with 7; a modded script that asks for 7 gets FACING_DOWN.

## AnimalActor::shear

shear (arm9 0x020A9778) and milk (0x020A965C) test rucksack_has_free_slot and container_free_slots(CONTAINER_TOOLBAR) once
for each animal of the swing, then hand it to the script's actors (`script_actors.adopt`). Nothing is stored until
EVENT_SHEAR_CHARGED (Script.bin 871) or EVENT_MILK_CHARGED (877) runs over those actors. 871 first gives every one of them the
shorn sheep's type; then both, one animal at a time, call STACK_ADD only while RUCKSACK_HAS_FREE_SLOT or
STACK_FREE_SLOTS finds a place, and call ANIMAL_CLEAR_MARK with ANIMAL_MARK_PRODUCT_READY whether it was stored or not. No
branch shows a message. In the game (bag, toolbar and animals written to memory: one free place, a tool with five Red, Blue and
Yellow Wonderfuls, three ready animals close together, one full swing): three sheep shorn, one Wool; three cows milked, one Milk.

## AnimalActor::AnimalActor

The constructor (arm9 0x020A9268) calls wild_dog_target_add (0x020A9D54) and then, for a record with ANIMAL_MARK_HELD,
pick_up, but not wild_dog_target_remove (0x020A9DC4), which the touch's own pick-up calls right after pick_up. The
dog's attack_target (0x020ACBA0) does not ask whether its target is held.
In the game (written to memory: a small coop, one chicken in it, 20:10, and the wild dog put near the coop's door
instead of its 20:00 roll): the chicken picked up in the coop and carried out through the door was the dog's one
target, and it was bitten three times in 200 frames, each time 2 friendship points down and 10 stress up, while it sat
on the farmer's head. The same chicken picked up on the Ranch left the target list at once, and the dog did nothing to
it until it left.

## AnimalActorBase::facing_select

facing_select (arm9 0x0205EC08) gives each direction a rank by how far it is from the bearing to the target. The
angles are 0 for right, 0x4000 down, 0x8000 left, 0xC000 up. For a target straight below, right is 0x4000 off, and
left is 0x4000 - 0x8000 = 0xC000, which is over ANGLE_180 and so becomes `~0xC000` = 0x3FFF, one short of ANGLE_90.
For one straight above it is right that becomes 0x3FFF and left that is 0x4000. One of the two therefore takes the
branch `off < ANGLE_90` and the other the branch `off == ANGLE_90` with `tie` still false, and both store to
ranked[RANK_WITHIN_90]. The loop goes down, right, up, left, so left stays and right is in no rank.
ranked[RANK_WITHIN_135] keeps its 0, FACING_DOWN, and the coin flip swaps that with left. For a target to the left or
right the same happens to down and up, but there the empty rank's 0 is the lost direction itself, so nothing is wrong.
FX_Atan2Idx looks its angle up in 128 steps, so "straight" is any target less than 1/128 of the distance to the side.
In the game (a cow on the Ranch, the function called 30 times for each case): the cow faces up, may not turn back and
has right and left free; toward a target straight below it chooses left 30 times out of 30. With a rock on its left
and the right still free it chooses up, away from the target, 30 times out of 30.

## AnimalIdleBehavior::pose_select

pose_select (arm9 0x02060AA4) clears `walk_to_eat` for a dog or a horse whose map is not MAP_STABLE_ROOM, a test that only makes
sense if the walk is meant for the Stable. The switch before it lists MAP_STABLE_ROOM among the maps that set `indoors`, and the
next test clears `walk_to_eat` for `indoors`. So the choice IDLE_WALK_TO_FOOD never sends either to its feeder.
In the game (a dog and a horse put in the Stable, both pet bins full, 90 seconds): AnimalRecord::can_eat held for both all the time,
`walking_to_food` was never set and both stayed unfed. Two cows in the barn with
full feeders, for the same time, walked to theirs in 29 of the 360 samples taken.

## AnimalManager::spawn_critters

spawn_critters (arm9 0x0206E7AC) indexes forest_dog_positions with `rand_range(0, FOREST_DOG_POSITIONS)`.
rand_range (0x02049C08) returns min + rand_up_to(max - min), and rand_up_to (0x02049BEC) returns
rand_u32() % (max + 1), so the index is 0..3 with 3 one time in four. forest_dog_positions has three
entries; index 3 reads the two words after the table, which as fx32 are about (0.07, 0.07).

## AnimalRecord::eat

eat (arm9 0x020A4D38) hands `food_id`, for an animal on the Ranch a cell of the Ranch, to Ground::item_take (ov002
0x02198FCC) of the field scene's `ground`, which holds the cells of the map the player is on. AnimalRecord::map_changed
(0x020A41CC) calls outdoor_feed on every map load, so an animal that has been out for four hours eats while another map
is there. item_take picks a ripe crop on that cell; eat then drops the stack. The Ranch's own patch is cut by eat itself.
In the game (`animals-map-change`, crops and the sheep's hours written to memory): the player enters the small greenhouse,
the sheep's patch on the Ranch, cell 130, goes back to its first stage, and the ripe turnip on the greenhouse's cell 130
is gone. The turnip beside it still stands.

## AnimalRecord::eat (2)

eat writes 1, the stage that grass grows back from, into `GroundCell::stage` of the cell `food_id`, and never reads the
cell's type. The stage is bits 20 to 22 of the cell's word. In a cell with a stone, a branch or lumber they are bits 4
to 6 of `rock.origin`, the way back to the first cell of a 2 x 2 object, which is 0 for a single one: it becomes 16.
Ground::break_hit takes the origin off the cell's index and tests neither the result nor the type of the cell it gets
to. For the first 16 cells of the field it is below 0, in front of the cells, where the Quality Improver's stacks are.
In the game, on Spring 3 with the ripe grass and the tools set in memory: a sheep outdoors was given cell 12. The grass
was cut with the Sickle, the soil hoed and a stone thrown there. Four hours later, at the door, the sheep was fed and
the stone's origin 16. The Hammer then left the stone as it was, and a stack in the Quality Improver, 1 before, was 129.

## game_stats_daily_refresh

Script 886, the morning, starts Gannon's visits (736 on Summer 25, 758 on Winter 3) only while
STAT_FIREWORKS_ANNOUNCED (0x17C) or STAT_SNOW_FESTIVAL_ANNOUNCED (0x193) is 0, and the visits set them to 1. Nothing
else writes them: no other script names them, and in the code only festival_resolve reads them. The refresh on Spring
1 clears the other festivals' ANNOUNCED flags. It also clears STAT_FIREWORKS_HELD and STAT_SNOW_FESTIVAL_HELD, and
festival_resolve and script 16 want the ANNOUNCED flag to be 1, so both festivals are held every year.
Played from a new game, with the residents, Kalen and the dates set in memory: in Year 1 Gannon came on Summer 25 and
on Winter 3, and each visit set its flag. The night into Spring 1 of Year 2 cleared the flags of the Horse and the Dog
Festival, set by hand before, and left these two at 1. In Year 2 he came on neither morning, and festival_resolve
still named both festivals for Summer 26 and Winter 4. With the two flags cleared by hand he came on both again.

## game_stats_daily_refresh (2)

Four tests in game_stats_daily_refresh (arm9 0x02064B20) add a night to STAT_RIVAL_NIGHTS_*. For a boy they ask for
Sabrina, Julia, Lanna and Pierre, for a girl for Vaughn, Elliot, Denny and Natalie: only the last pair is the other
way round.
In the game (one night slept, the arrivals written to memory): a boy with Natalie on the island and without Pierre
counts no night, with Pierre and without Natalie one. A girl with Natalie and without Pierre counts one, with Pierre
and without Natalie none. The scenes' limits (120 nights for the second, 360 for the fourth) are read from the
scripts; the scenes were not played.

## CalendarDay::build_child_birthday

build_child_birthday (ov002 0x0216CA50) returns when icons[DAY_ICON_FESTIVAL] is set, then creates the child's sprite
and stores it to icons[DAY_ICON_PERSON]. The player's birthday and the wedding anniversary fill icons[DAY_ICON_PERSON]
first, so on such a day the child's sprite replaces that pointer, and the sprite it held is never destroyed. Shown in
the emulator (`calendar-screen`: a son born with his birthday on the player's, Summer 13's icons[DAY_ICON_PERSON]
carries calendar_chara0C's key where calendar_chara00's was) and on the host
(`evidence/host_tests/calendar_weather.cpp`,
test_calendar_icons: three sprites made for two icons).

## EffectWeather::~EffectWeather

~EffectWeather (arm9 0x02063BE4, the deleting one 0x02063C54), for each cell: `ldr r0, [r0, #0x50]; bl operator
delete` on cell_animation, the pointer left in the cell, then `Cell::release(cell, 1)`. Cell::release (0x0203EB0C)
tests cell_animation only against null and deletes it again; its keep_buffers argument (1 here) spares the file
buffers, not the animation. The cells always have one: cell_create_data_animated allocates it ("cell.cpp(668)").
Between the two deletes only the cell's transfer state and its cell bank's cache entry are released, nothing is
allocated, so the pointer is still free the second time. heap_free_core looks for the pointer in the list of
allocated chunks, does not find it, stores HEAP_ERROR_NOT_ALLOCATED in last_error and returns; nothing reads that
error, and the next free sets it back to HEAP_OK. So the shipped game only does the search in vain, each time a rain
or snow effect goes.

Emulator test (`evidence/sessions/`): calendar-screen, with the snow falling, calls
heap_free_core twice on flake 0's cell_animation, as the destructor does: 0 (HEAP_OK), then 4
(HEAP_ERROR_NOT_ALLOCATED). The same session leaves a rain effect for the snow one, which runs the destructor, and
the game goes on.

## game_date_weekday

game_date_weekday (arm9 0x02049A9C) computes `v = (year + 1) % 7` in a u32, then
`(day + ((v - 1) + (season << 1))) % 7`. With v = 0 on Spring 1 (season 0, day 0) the sum is 0xFFFFFFFF, and
0xFFFFFFFF % 7 is 3 (2^32 - 1 = 7 x 613,566,756 + 3), where -1 mod 7 would be 6. year + 1 is a multiple of 7 in
Years 7, 14, 21 ...; game_date_fill_month_table lays out that Spring's page from the same weekday.

## CookWindow::dish_make_and_show

dish_make_and_show (ov002 0x0216EF78) fills recorded_stamina / recorded_fullness through
cook_restore_sums from `recipe`'s written-down ingredient list, extras included, and the pot's
from `pot`. MSG_FIELD_COOK_COMPARED, the line it shows, speaks of the basic recipe. Writing down Salad + Turnip
and then cooking a plain Salad gives lower stamina and fullness than the record on both counts.

## MapForageRecord::spawn

spawn (arm9 0x020A066C) stores `slot->type = type` before the distance scan, and the scan walks
records[0 .. count) until the first record whose type is -1: it reaches the slot itself, whose type is no longer
-1, and compares the new position with slot->pos. MapForageRecord::clear and clear_all leave pos at (0, 0, 0),
so every candidate within FX32_CONST(6) of the origin is rejected. West Town's fourth spawn area
(map_forage_random_position) crosses that circle.

## MapForageRecord::spawn (2)

The scan's `if (other->type == -1) break;` ends at the first empty record. Picking forage up sets its record's
type to -1 and nothing compacts the table, so a gap early in the table hides every later record from the
distance test.

## crop_block_select

crop_block_select (arm9 0x0205C130) walks cropData.bin's blocks for `type`; when none matches, the loop ends with
crop_stage_rows, s_crop_block and s_regrow_stage still holding the last selected type's, sets s_cached_type =
type and returns true. The shipped cropData.bin has a block for each of the 28 types. A type below 0 has none
and passes the test at the top, which only stops types above CROP_BUCKWHEAT.

An item's number less 13 is the type (`Player::crop_plant_from_toolbar`), so Stuffed Cabbage (141) to Ice Cream (267)
give -128 to -2. The night's `Ground::cell_growth_update` asks crop_stage_days for each such square.

- `odd-type-night`: Stuffed Cabbage sown by stylus and buttons on Spring 3 of a new game, the seeds and the Stuffed
  Cabbage set in their slots. `crop_stage_rows` is still empty then. After a look at the Turnip's rules the square's
  night runs through and its word goes from 1 to 2.
- The same without the look at the Turnip: cell_growth_update stops in crop_stage_days with a data abort. Also played
  as a whole night with the type set in memory, on a ranch with no crops.

## GameApp::GameApp

The constructor (`src/main/FarmMain.cpp`) hands rand_seed_set (arm9 0x02049BC4) the product hour x minute x second of the
clock's time, and nothing but the constructor, which a soft reset runs again, sets the seed. The product is 0 for 6,337 of
the day's 86,400 seconds (7.3%), and the whole day has only 7,410 different products.
Shown in the emulator with the retail ROM, one save and the same touches: two starts at different times with the same product
drew as many random numbers as each other and had the same state each time, and starts with another product didn't.

## GroundObject::crop_sprites_create

Where a stage has two sprites, crop_sprites_create draws the plant of an earlier stage and the stage's own sprite on
it: one stage back for every vegetable, two for CROP_BELL_PEPPER. In rom/crop/cropData.bin the other vegetables with
two sprites have them only at the ripe stage; the bell pepper has them at stages 3 and 4. The pictures of the fall
bank are, by stage, the small plant (32 x 32), the tall plant (32 x 64), the flower and the pepper (16 x 16 each). Two
back from stage 4 is the tall plant, as meant. Two back from stage 3 is the small one. In the game (four cells side by
side on the Ranch in Fall, at stages 1 to 4): the first sprite is 32, 64, 32 and 64 high, stage 3's has the same
picture as stage 1's, and the plant with the flower stands small between two tall ones.

## Ground::item_take

item_take (ov002 0x02198FCC) sets a picked crop's size to `100u / (crop_stage_days(id, stage) - days) + 100`, the
division a call to _u32_div_f (arm9 0x02038B78) at 0x021992F0. cell_growth_update (ov002 0x0219B67C) adds a day each
night and then caps days at crop_stage_days (0x0205BAA8), the stage row's days; the stage moves on only when
crop_stage_can_grow also finds the row's sun and water minimums reached, and crop_stage_withers ends a crop at its days
only at its last stage. item_take lets soybeans be picked before their last stage (the edamame stages 3 and 4;
cropData.bin's soybean rows 3 and 4 need 8 days, sun 10 and water 14 / 12). A soybean kept at an edamame stage with too
little water therefore stands at days 8 of 8, and picking it divides by 0. So does a mushroom left on its log for all
the days of its ripe stage, where it doesn't wither. _u32_div_f returns at once when the divisor is 0 (`cmp r1, #0; bxeq
lr`), leaving the dividend 100 in r0, so the size is 200: the value of the stage's last day, so nothing shows in the
game; a build with another runtime may not.

## Ground::cell_growth_update

cell_growth_update (ov002 0x0219B67C): for a fruit tree below its last stage that withers, cell_clear(index, -1)
zeroes the record, rec->growth.stage included, and the next line returns when that stage is 0, so
object_place(index, CROP_STUMP, 0) never runs.

## Ground::cell_growth_update (2)

In cell_growth_update (ov002 0x0219B67C) a withered mushroom clears the log when picks_left is 0, else it goes back to
MUSHROOM_STAGE_REGROW with one pick fewer. A log with one pick left therefore keeps growing with 0, and the ripening
branch fills a log that has 0 with SHIITAKE_PICKS, TOADSTOOL_PICKS or MATSUTAKE_PICKS. The hand's path (item_take)
tests for 1 and ends the log.
In the game (two Shiitake logs written to memory, ripe with one pick left, the first with 29 of the 30 sun points it
can bear; the can full): the second log's mushroom picked by hand left an empty log. After one night the first was
back at the regrowing stage with 0 picks. Watered with the can on three days, it was ripe on the fourth morning with
50 picks, and 49 after the pick. Left dry instead, it ended by itself ten nights later.

## Ground::target_marks_show

target_marks_show (ov002 0x0219A96C) starts its scan at `index - (length - 1) * grid_w` facing up, and at `index - width *
grid_w` facing left or right. When that is negative it sets row = 0, but the scan still begins at the negative cell. The
test `candidate < row * grid_w || candidate > grid_w * next_row - 1` is to keep a candidate in its row. With row 0 it lets
through what the upper row's scan reaches past that row's right end, the cells from 0 on. In the game (`ground-rules`,
called with the player's place written): in the Ranch's top right corner, cell 52 of a row of 53, the seeds' three by
three square puts a mark on cell 0. target_marks is read only where the marks are drawn.

## Ground::mine_floor_reshuffle

mine_floor_reshuffle (ov002 0x0219CCD0) counts `buried[cells[i].buried_find]++` for every buried record that is not
a surplus step. buried has MINE_FIND_BURY_COUNT (8) entries, and the up-ladder, MINE_FIND_LADDER, is 8.
In the shipped build ores[0] follows buried[] on the stack and the next loop zeroes ores[], so the stray
increment is overwritten before anything reads it.

## Ground::mine_floor_reshuffle (2)

The Ground's constructor calls it when a mine floor's cells are already in the save. Each round of the loop places at
most one rock of each kind, and `ore_done` asks only for the kinds below `MINE_MINERAL_PINK_DIAMOND`. The rocks not
placed yet were made `CROP_MINE_ROCK` by the loop before.

In the game: floor 12 of the mine with 5 Diamond rocks, 4 Emerald rocks, 4 plain ones and no metal (the cells
written by hand). Saved with the field menu's Diary and loaded again there: 1 Diamond, 1 Emerald and 11 plain ones.

## Ground::mine_floor_ladder_place

mine_floor_ladder_place (ov002 0x0219D0E0) starts its 3 x 3 window at `current = (index - grid_w) - 1`, with
`group = current / grid_w` and no raise to the row above, which tree_ring_update does. For index in column 0,
index - grid_w - 1 is the last cell of the row two above, so the window's row tests take that row's (and the
next rows') far-right cells and reject the neighbors of the arrival cell.

## ForageManager::index_at_touch

index_at_touch (arm9 0x020A1CD0) skips only records of type -1 and FORAGE_STUMP before measuring the stylus distance.
A big stone or rock record is measured too; when it is the nearest, the selection's item_id() is -1 and nothing
is picked, so a flower or herb beside it cannot be taken by touch.

## FishDataBase::reload

reload (arm9 0x020982E4) assigns `species = new FishSpecies[count]` without deleting the old table; ItemDataBase::reload
deletes its own first. MessageManager::text_load calls it whenever STAT_PLAYER_IS_GIRL no longer matches the open texts.
The shipped fish file holds 58 records of 0x18 bytes: 1,392 bytes per call.

## SubCow::reaction_update

reaction_update (arm9 0x020B9580): in the default case (COW_REACTION_BIG_HEART), a progress at or below
COW_REACTION_PROGRESS_4 (0x4C) re-initializes the speech bubble's stream with COW_REACTION_BIG_HEART and steps back to
COW_REACTION_HEART, which has its own animation. A miss that leaves the progress in 0x39..0x4C (above
COW_REACTION_PROGRESS_3, 0x38) shows the big heart while the reaction is the heart.

## SubSheep::countdown_update

countdown_update (arm9 0x020B678C) returns while countdown == countdown_start (900), so the first value it
divides is 899: 899 / (900 / SUB_SHEEP_TIME_NOTES) = 899 / 90 = 9 notes. The division truncates, so values
1..89 give none.

## HandNode::measure_stroke

measure_stroke (ov003 0x0216C32C) resets last_x / last_y to the touch point only while `near_head` is 0, and nothing
clears near_head when the stylus lifts. The next press near the hotspot measures its distance from the last point of
the previous stroke and adds it to the progress.

## InhabitantManager::appear_process

The INHABITANT_PRESENT case returns for engagement_state(id) != 0 and marriage_state(id) != 0, then queues
npc_departure_event_ids[id - 1] with morning_event_add. The goodbye scenes (Script.bin 414 Denny, 417 Lanna, 418
Pierre, 411 Sabrina and Regis) call INHABITANT_LEAVE without a test. Seen in the game, from a new game whose date,
points and days without contact were set in memory: Denny and Lanna at 30 days, Denny's goodbye played and Lanna's
queued; Lanna accepts the Blue Feather that day; the next morning Lanna leaves; the wedding is held a week after the
proposal with Lanna's state still INHABITANT_AWAY and Lanna on no map at any hour. The session goodbye-asks-once
checks the queue.

## InhabitantManager::appear_process (2)

The INHABITANT_AWAY case tests RIVAL_LEFT_FOR_BIRTH and the RETURNED stat for NPC_JULIA, NPC_NATALIE, NPC_LANNA and
NPC_SABRINA only. The leaving scenes (Script.bin 683, 685) set both partners to INHABITANT_AWAY and leave
away_days_left as it is, so return_conds_hold(NPC_PIERRE) needs one dish this season and
return_conds_hold(NPC_DENNY) 50 fish. Seen in the game, from a new game with the couple's story set in memory: 685
plays, Pierre and Natalie leave, and the next morning 429 brings Pierre back while Natalie stays away. Denny is by the
code. The session husband-returns-alone checks the queue.

## item_reaction_get

item_reactions (arm9 0x020C7C03) has 305 rows of 51 bytes, ITEM_TURNIP to ITEM_PET_FOOD_2. ITEM_CHICK is row 354 and ITEM_CHICKEN row
355, at 0x020CC289 and 0x020CC2BC: other data. InhabitantManager::touch_update asks animal_reaction_get about a held bird, which
knows only the dog and answers GIFT_NONE; that is not GIFT_TALK_INSTEAD, so the gift event starts, and its script asks
NPC_ITEM_REACTION with the bird's item id. In the game: item_reaction_get gives Elliot 0 for a Chick and Natalie 6 for a Chicken; with
the bird put in the player's hand, Elliot's gift event adds 800 friendship points, Natalie's takes 5000, and the bird is still in the hand after it.

## InhabitantManager::scheduled_map_get

scheduled_map_get (arm9 0x020630AC) tests `start <= now && now < end` with no wrap; is_step_current handles
an end below its start. Vaughn's Thursday step Beach 18:00 to 1:00 has end 60 < start 1080, so it never
matches. Before the day's first step, no step matches and the first one answers.

## ScheduleLoader::inhabitant_load

inhabitant_load (arm9 0x02059BD4) passes &sel to schedule_select, which writes it only when one of the inhabitant's
schedules holds today; sel is otherwise the uninitialized local (or the save's -1 in the load path), and
schedule_install(index, list, sel) indexes list->entries with it.

## Player::action_ring_command_execute

action_ring_drain_execute (arm9 0x0207B5BC) hands a picked-up stack to the hand when the rucksack or the toolbar
has room for at least one unit (`room_in(..., 1) > 0`) and queues ACTION_PUT_IN.
action_ring_command_execute's ACTION_PUT_IN (arm9 0x02079FC8) passes a copy of the held stack to
picked_stack_store (0x02083EE0), which stores what fits through ItemStack::store_units (that tops up matching
stacks to ITEM_STACK_MAX, then fills empty slots, and leaves the rest in the stack) and returns true when units
are left. The result is not read: hand_clear empties the hand, and yield_flush has
already reset the swing, so the units that did not fit exist nowhere. No message is queued on this path,
while a stack that does not fit at all gets a MSG_FIELD_RUCKSACK_FULL_* message in the drain.

## Player::action_ring_drain_execute

For a swing that gathered several kinds (the Sickle's `count > 1`), action_ring_drain_execute (arm9 0x0207B5BC)
copies into picked_stacks only the stacks with room for a unit (`room_in(..., 1) > 0`) and pushes
MSG_FIELD_RUCKSACK_FULL_CARRY only when none has room (`picked_count == 0`). yield_flush has already reset the
bank and sickle_update has already cut the cells, so a kind left out is gone with no message. The single-kind
path and the Axe, Hammer and Hoe path push a MSG_FIELD_RUCKSACK_FULL_* message for a stack that does not fit.

## Player::action_cancel

A pick-up from the ground (`PLAYER_EXEC_PICK_UP`) puts five commands on the ring, the last of them `ACTION_PUT_IN`, and
copies the item into `GameState::held_item`; no toolbar slot is involved. `PlayerUser::touch_press_handler` does not ask
`action_busy` before `interact_event_find`, so a sign touched during the pick-up sets `PLAYER_TAP_INTERACT`, and L or R
then finds a tap to drop and returns `PLAYER_EXEC_CANCEL`. `action_ring_queue_command` calls `action_cancel` before it
tests `action_in_progress`.

In the game (new game, Spring 3, the weed at the farmer's feet and a sign beside it; the same pick-up without the sign
and L puts the weed into the rucksack):

- With the Hoe selected, the weed dragged onto the farmer goes into the rucksack and the Hoe is in no container any
  more: `PLAYER_EXEC_PUT_IN` clears `toolbar_ctx.equipped_slot`, the Hoe's. The emulator session `stuck-item` plays it.
- With no slot used since the map was built, `equipped_slot` is 0xFF. The same drag makes `slot_teardown` read
  `slots[-1]` and delete what it finds there: a data abort at arm9 0x0207491C. Thrown
  into a bin before any slot was used, the item freezes the game the same way.
- With 99 Diamonds in the slot used last and nothing in hand, the weed is thrown on the ground: the farmer holds 99
  Diamonds and the slot still has its 99. The slot changed for an empty one and the copy put away, there are 198. The
  throw worked on `toolbar_slot(0xFF)`, which is the Refrigerator's page 9 slot 12, and that place has to hold two or
  more units. (The Refrigerator's place and the rucksack were filled by hand; the rest is stylus and buttons.)
- Given to somebody when nothing is selected, right after the last seeds of a slot are gone, the weed is charged to the
  same place of the Refrigerator. Played with nothing set: the Hoe was put into the emptied slot, a flower given to
  Taro, and the farmer held a copy of the Hoe. The empty place held no item 65,535 times from then on, in the save too.
  From the code only: with something in that place each such gift takes one away.
- The Teleport Stone's key puts ACTION_EVENT on the ring, and running it only stores the event in `pending_event` for
  the next update. With the stylus on the shipping bin and L in that one update, the ring is emptied and the event
  stays stored. Played with the stone set in a slot. From the code: the next command on the ring lets
  `action_ring_drain_execute` start it first. A change of map builds a new Player and drops it.

## Player::fullness_gauge_reset

fullness_gauge_reset (arm9 0x02081398) compares the Fullness ratio with 0.5 and 0.2 only and otherwise stores 0.0
(`movcs r0, #0` and `strcs`); stamina_gauge_reset (0x020812FC) has a third compare for 0.1.
fullness_gauge_step_down steps the bar 0.5 -> 0.2 (ACTION_TIRED_50), 0.2 -> 0.1 (ACTION_TIRED_20) and 0.1 -> 0.0
(ACTION_TIRED_10) when the ratio falls to the bar; from 0.0 no step comes until Fullness is 0 (ACTION_COLLAPSE).
eat_item_apply, gauge_bars_reset and SCRIPT_CMD_FULLNESS_ADD call fullness_gauge_reset; with the ratio in
(0.1, 0.2] there the bar is set to 0.0 and the 10 % step never plays.

## Player::held_item_toss_update

`is_carrying_animal` asks two things: whether the held number is a Dog's, a Chick's or a Chicken's (395 to 397), and
whether `animal` is set. The branch for a carried animal resets the hand and clears the slot, but only `hand_clear`
and `held_item_toss_commit` let `held_item_object` go.

Played on the ranch with a Dog and with a Chicken as an item in a tool slot (see `PlayerUser::exec_mode_run`), first
with the animal set, later with nothing set, from a new game with a bought Chicken:

1. Leave a pick-up over at the sign, for its wait (`Player::action_cancel`), and close the Rucksack again.
2. Press a tool's key and at once hold the stylus on the real animal until the tool is up. The animal is now the one
   being handled, and the hands are empty.
3. Touch the animal's slot on the screen: the item comes out over the head. Drag it off the farmer.

The real animal lands, hand and slot are empty, and the picture stays over the head, also with a Hammer taken out
under it.

## Player::horse_dismount_start

The point behind the horse is tested once by `is_point_blocked`; `horse_dismount_step` then moves the player there with
`set_pos` and asks nothing. Walking feet are kept away from a wall by `collision_push_out`, which isn't asked here.

In the game, at the ranch's edge (the horse was given by a call; the ride and the dismount are stylus input), horse and
feet both stop at the same line, and the rider landed past it.

## PlayerUser::exec_mode_run

With an animal in the arms, a key for another slot queues ACTION_THROW and sets `pending_take_out`. `action_busy` tests
`action_in_progress`, which `action_ring_drain_execute` sets only when it runs a command, and it runs none while
`ring_wait` counts down. So `update` clears `pending_take_out`, selects the new slot and calls this again, and
`held_item_toss_update` clears the selected slot: the new one.

Played on the ranch with a branch in slot X and a Dog or a Chicken set, later with nothing set and a bought Chicken.
Leave a weed over at the sign and close the Rucksack again, which leaves up to 10 game frames of wait; touch the
animal, and press X in that time: the animal is let go, the branch is gone, and the animal's slot holds a Dog (395) or a
Chicken (397) as an item.

- About four seconds later the take-out runs for slot X, which is empty: item -1 has no picture, a data abort in
  image_cache_load_transfer.
- With a touch on the Menu tab two frames after X the game goes on: `update` clears `pending_take_out` first, and this
  function returns at once while the menu is open.

## PlayerUser::input_handler

`FieldScene::update` runs `event_pump`, then the script, then the player. The Hoe's button is pressed on the walk, in the
frame of the Pedometer's 10,000th step, and `PLAYER_ANIM_HOE_RAISE` starts. In the next frame `pedometer_milestone_check`
finds the count reached, and `EVENT_PEDOMETER_MILESTONE` starts and turns the player's input off. `input_handler` returns
there, so `slot_key_release` never sees the button let go, and `ACTION_CHARGE_RELEASE` is never put on the ring.

In the game (the emulator session `stuck-charge`; the Pedometer's count set just short of 10,000): after the text the
farmer stands with the Hoe raised (`PLAYER_ANIM_HOE_CHARGE`). A slot's button, L and the menu's tab do nothing, and the
clock runs on. At 06:00 the farmer is put to bed (`up_all_night_check`; `action_busy` is 0 while a tool charges).

## PlayerToolSwing::row_setup

Swung in the rice field from a new game, with the Hoe, its Wonderfuls (3 Blue, 2 Red, 4 Yellow) and the squares set in
memory and the swing started by its function, then the squares read back: from the second paddy the rows go over the
bank and till two columns of the first. With a grown crop put on the bank, that side stays as it was. Everything else
on the bank's side is the same in both.

## PlayerToolSwing::yield_merge

yield_merge (arm9 0x02095014) adds the yield to the stack of the same item_id, else stores it in the first
stack whose item_id is -1. yield_stacks has TOOL_SWING_YIELD_STACKS (4) entries; for a fifth item_id the second loop
finds none and the function returns with the yield unrecorded, after the cell's harvest has emptied it. Fodder
grass, wheat, buckwheat, edamame and soybeans are five item ids in one wide charged Sickle swing.

## Properties::add

add (arm9 0x020AA1A4) stores create_row's result to rows[free_slot()]. free_slot (0x020AA514) starts from slot 0
and stops at the first empty row, so with all four rows taken it returns 0; add then overwrites rows[0] without
remove(0). The old PropertyRow and its Cell lose their only reference: update() and render() never reach them
again and remove() / remove_all() never free them. SCRIPT_CMD_PROP_ADD pushes 0 for the new prop, the index the
old one also had. The shipped scripts add five props in all, never more than two at once, each removed again.

## ScriptVm::execute

execute's SCRIPT_OP_SWITCH (arm9 0x0204279C) pops the value, binary-searches the JUMP table and sets pc to the
case's target, or to default_target when that is positive; the no-match path (`ldr r0, [r4, #4]; cmp r0, #0;
strgt r0, [r5, #12]`, then `mov r0, #0`) returns SCRIPT_RESULT_CONTINUE with pc unchanged, never adding the
instruction's 5 bytes. step() calls execute again while it returns SCRIPT_RESULT_CONTINUE, so the switch runs
again on the next stack value; ScriptStack::pop stops at depth 0, where top() reads entries[-1], the stack's own
vtable pointer, which no case key equals. step() never returns and the frame never ends. The shipped scripts have
35 switch tables without a default, and each is reached only with values its cases cover (a cooking-pot result
stat set to 0, 1 or 2 only, menu choices with a case per entry, item reactions tested for 1..3 first).

## FieldScene::cmd_npc_actor

NPC_SPAWN in cmd_npc_actor (arm9 0x0204A6CC) divides each popped coordinate by 10 as an int (`smull` by
0x66666667 and `asr #2` at 0x0204A790, truncating toward 0) and only then converts it to float (`bl _fflt` at
0x0204A798; x at 0x0204A7B0 / 0x0204A7B8). NPC_SET_Z_OFFSET, NPC_PLACE and the four NPC_WALK_* cases divide the same
way, while NPC_GET_X / _Z push `(int)(10.0f * x)`, real tenths, and PLAYER_PLACE, EFFECT_SPAWN_*, ITEM_PLACE and
the PROP_* commands divide as float. The shipped scripts pass coordinates that are not multiples of 10 in 789 of
2,614 NPC_SPAWN calls, 52 of 150 NPC_PLACE calls and over 300 walks; eleven scenes walk one inhabitant to z 125 and
another to z 120, and both stop at z 12.

## FieldScene::cmd_camera

cmd_camera (arm9 0x02051F84) converts its tenths with `static_cast<float>(pop() / 10)`: CAMERA_PLACE divides as an int
(`smull` by 0x66666667 and `asr #2` at 0x02052030, truncating toward 0) and converts afterwards (`bl _fflt` at
0x02052038). 178 of the shipped scripts' 649 CAMERA_PLACE calls pass a value that is not a multiple of 10 (x = -5
seventy-two times, which places the camera at 0), and 4 of 55 CAMERA_MOVE_TO calls.

## FieldScene::cmd_fishing

FISH_CATCH_TO_TOOLBAR in cmd_fishing (arm9 0x02051534) looks for a toolbar stack the catch can join: each pass
calls item_find_next, which writes the next slot holding the item to `found_slot`, but the grade test reads
`toolbar_slot(i)`, the loop counter (`and r1, sl, #0xff` at 0x02051D9C); `found_slot` is never read. Pass k so compares
slot k with the k-th stack of that fish. With the fishing rod in slot 0 and a stack of the same fish and grades
in slot 1, pass 0 compares the rod and pass 1 finds no second stack, so `found` stays false:
toolbar_slot_selected_set selects the first empty slot as for a new stack, and store_units, which tops up matching
stacks first, adds the catch to slot 1. The shipped scripts call this command when the rucksack is full.

## FieldScene::cmd_money_shipping

MONEY_ADD_LEDGER in cmd_money_shipping (arm9 0x020532B0) clamps `money + delta` with an unsigned compare
(`cmp r2, r0` at 0x02053364 against 1,000,000,000, `movhi r2, r0` at 0x02053368): a negative sum is a large
unsigned value and becomes GAME_COUNTER_MAX. The shipped scripts test MONEY_GET before they spend, so only a
script that takes more than the player has meets it.

## FieldScene::cmd_money_shipping (2)

MONEY_ADD clamps the same way (`cmp r0, r1` at 0x020533A0, `movhi r0, r1` at 0x020533A4): a delta that takes
the money below 0 leaves GAME_COUNTER_MAX.

## FieldScene::cmd_animals

ACTOR_CREATE in cmd_animals (arm9 0x02053524) divides each coordinate by 10 as an int (`smull` by
0x66666667 and `asr #2` at 0x02053690) before converting it (`bl _fflt` at 0x02053698); ACTOR_CREATE_STILL,
ACTOR_SET_POSITION and the ACTOR_WALK_* cases do the same, while ACTOR_GET_X / _Z push
`(int)(10.0f * pos / 4096.0f)` and ANIMAL_SET_POSITION in the same function divides by 10.0f. The shipped
scripts pass values that are not multiples of 10 to ACTOR_CREATE 12 times in 20, ACTOR_CREATE_STILL
11 in 60 and ACTOR_SET_POSITION 20 in 54.

## FieldScene::cmd_animation

MAP_OBJECT_ANIM_STOP in cmd_animation (arm9 0x02056974) copies an 11-entry name table (MAP_OBJECT_ANIM_MAKECHEE ..
MAP_OBJECT_ANIM_BDOOR) to the stack and indexes it with the popped building (`ldr r1, [r4, r6, lsl #2]` at
0x02056BC0) after testing only for MAP_OBJECT_ANIM_NORIROCK; MAP_OBJECT_ANIM_PLAY's table has all MAP_OBJECT_ANIM_COUNT
entries. A stop for MAP_OBJECT_ANIM_DUSTBOX or a later building reads the words past the table as a node name. The
shipped scripts stop only MAP_OBJECT_ANIM_BDOOR.

## ShopMainMenu::ShopMainMenu

The constructor (arm9 0x020A2458) seeds the food and goods rows' daily grade with
n = (index + 1) x (day + 1) x (weather + 1), rescuing only the first factor (index + SHOP_DAILY_SEED_RESCUE when
index + 1 is a multiple of SHOP_DAILY_GRADE_SPAN, 31). When day + 1 is a multiple of 31, n is too, and each
grade, SHOP_DAILY_GRADE_MIN + (n x its multiplier) % 31, is 150. Day index 30 is Summer 1 of Year 1.

## ShopMain::stock_general_store_build

The Blue Feather's row asks for item_find_in_toolbar, item_find_in_rucksack and, with STAT_CABINET_OWNED,
item_find_in_cabinet. The Quality Improver takes the feather too (item_class_is_graded: food and goods), and nothing
looks there. In the game (the first feather, the Improver as owned, 50,000 friendship points with Julia and the money were written
to memory): the feather put into the Improver by stylus, the store's list with the Blue Feather in it, a second one
bought for 1000 G. The session feather-hidden (evidence/sessions/) plays it, with both screens opened by their
scripts. With a feather in the rucksack the row is missing. What a second feather does after the wedding is in the last
section of bugs.md; the chain from here to the second wedding was not played in one piece.

## MsgCharacter::glyphs_build

glyphs_build (arm9 0x0208FB30) makes strlen(text) glyphs and advances `text` by one byte a pass (`add fp, fp,
#1`), whatever the decoded token's length. s_default_name is three two-byte full-width question marks
(`\x81\x48` x 3, 6 bytes): Font::text_token_size reads 0x81 as a two-byte lead and 0x48 as a one-byte token, so
the six passes decode a question mark, a letter, a question mark, a letter, a question mark and a letter, each
glyph 8 pixels on from the last. name_set picks s_default_name for name 0xFF; one shipped scene calls
TEXT_CHARACTER_PLACE_LEFT six times with the faces of NPC_TARO and NPC_FELICIA and name 255. A test in the game
(MsgCharacter::place with face 22 and name 0xFF) read the name's glyph count back as 6.

## ShisanBuildCard::building_level

building_level (ov002 0x021752A8), SHISAN_BUILD_SUPPLY_SHED: STAT_SUPPLY_SHED_ENLARGED adds 40, then the switch
on STAT_STORAGES_BUILT sends STORAGES_BUILT_STONE (1) to `add r4, r4, #30` and both STORAGES_BUILT_GOLD (2) and
STORAGES_BUILT_BOTH (3) to `add r4, r4, #60` (the jump table at 0x0217559C). The stat is one bit per storage and
the shop offers the Gold Lumber storage while the stat is STORAGES_BUILT_NONE, so it can be built first; the
script that finishes it sets the stat to 2. 40 + 60 = 100, the card's maximum: with the gold storage alone the
card already reads 100%, and the stone storage added later changes nothing. Seen in the game: the Supply Shed's
card at 100% with only the Gold Lumber storage built. The card's figure also feeds ShisanBuild::level_average.

## DiaryLabel::build

In the case SAVE_SLOT_CORRUPTED the text of diary_text_load goes straight into FontManager::add_text. text_load
(MessageManager.cpp) returns a new char array; FontNode's constructor allocates its own copy of what it is given and
frees only that one. Nothing keeps the first pointer. DiaryMessageRow, which loads its text the same way, deletes it.

## DiaryScreen::save_update

save_update (arm9 0x020ABDD8), the SAVE_JOB_RESULT_WRITTEN case (0x020ABEA8..): a loop over both slots calls
slot_header_load(i) and stores the result in slots[i] (`bl slot_header_load; add r1, r5, r4, lsl #2`) with no
delete. slot_header_load (0x020AC86C) always allocates a new SaveSlotRecord ("Diary.cpp(1044)", 0x70 bytes) and
returns it (it frees it only on a card error). Both slots[] entries are already set: the constructor loads them
(slot_header_load for each slot), and question_answer reloads a missing one before the save starts. The
completion path below (open_label == 0) and question_answer delete or test the old record before they load
a new one; the destructor deletes only the records slots[] holds at the end. The allocations come from the game
heap (operator new(size, tag) -> heap_alloc_tagged on g_heap_base), which nothing resets while the game runs.
So every save that the job finishes leaks two 0x70-byte records plus their block headers; saving is the diary's
normal path.

## DiaryScreen::save_update (2)

save_update (arm9 0x020ABDD8) steps the job once every two frames, 30 times a second, and stops calling it when
save_frames reaches DIARY_SAVE_FRAMES (300), about ten seconds. A whole save writes 222 pages of 256 bytes.
save_backup_program_async (0x0205C598) takes the backup lock for each piece and save_backup_poll gives it back, so a job
that is given up between the two keeps it. The function then calls message_show(text_box, MSG_DIARY_SAVED), whose text
is read from the card: File::open_fast, CARD_LockRom, CARDi_LockResource, OS_SleepThread. Nobody wakes the thread. (On
an empty file slot_header_load comes before that. It reads the backup under the lock's own id, so CARDi_LockResource
lets it in; it waits only until the page in the works is written, and the thread stops in message_show here too.) In the
game (the diary's own Save; the library's wait after each page changed in memory, 25 ms by default): 25 ms needs 185
steps, 35 ms 252, 40 ms 285, and all three end with "Saved". At 45 ms the job reaches step 300 unfinished. At 60 ms the
picture stops on "Saving.." at the tenth second, no button or touch does anything, and the main thread sleeps in the
calls above. The card library's own thread goes on writing for about three seconds. Switched off at the freeze (60 ms),
11008 bytes of the main page were missing, its checksum was wrong, and the title screen offered only New Game and "Data
is corrupted" for that file. Switched off after the writing had ended, the file loaded normally. On an empty file (a new
game's first save) even waiting is not enough: the main page is whole, the Wi-Fi page is never begun, and Load answers
"Couldn't read data". A card that does not answer at all is no danger (by the code, not played): the library gives up
after 300 ms and the diary says that the save failed.

## PlayerMenuIcon::~PlayerMenuIcon

~PlayerMenuIcon (arm9 0x020888C8): `delete tab` (the virtual deleting destructor, back to the heap), then the
rows' deletes and release_gfx, then `tab->deactivate()` through the same pointer (reloaded from the object).
FieldMenuTab::deactivate stores `active = 0` into the deleted tab and clears GameState::menu_lock. Nothing
allocates between the delete and the store, and the heap's free keeps its bookkeeping in the block headers, so
the store lands in free space as shipped; a change that allocates in between has the store hit the new block.

## InputScreenDispChar::copy_state

copy_state (arm9 0x020697B0), for a source cell below INPUT_CHAR_GLYPH: it calls clear(), which also zeroes the
cell's text (`MI_CpuFill8(text, 0, 3)`), then copies only text_state. A blank source (INPUT_CHAR_BLANK: set_text
keeps " " in its text) therefore makes a blank cell whose text is empty. text_get returns the text for any state
but INPUT_CHAR_EMPTY, so InputScreenDisp::name_build (0x0209755C) strcpy's "" into the name at that cell, a NUL
in the middle: the later cells' characters are written after it and never read. InputScreenDisp::delete_char
(0x020973C0, also behind backspace) shifts every later cell left with copy_state, so deleting or backspacing in
front of a typed space reaches it; confirm still passes (has_text_from sees the glyph after the blank). Example:
type A, a space, B; select cell 0 and delete: the row shows a space and B, and the name built is empty. The
entry serves the player's, the animals' and the friends' names.

## InputScreenDisp::backspace

char_insert (arm9 0x0209724C) selects the next cell, but there is none after the last, so with every cell filled the
last letter itself stays selected. backspace (0x02097450) selects `selected - 1` and calls delete_char without asking
whether the selected cell is empty.
In the game (the dog's name; the screen opened by hand, the letters tapped): ABCDEF, Backspace gives ABCDF, a second
one ABCF. ABCDE, Backspace gives ABCD, as it should. ABCDEF, Delete gives ABCDE.

## game_stat_ids.hpp

Script.bin chunk 759 (EVENT_SNOW_FESTIVAL_CEREMONY) tests each helper stat in turn and, when it is 1, pushes the
inhabitant's id, then INHABITANT_GET_FRIENDSHIP of the same inhabitant, calls RANKING_INSERT and gives the inhabitant 800
friendship points with INHABITANT_ADD_FRIENDSHIP. Under STAT_SNOW_FESTIVAL_HELPER_PIERRE (code offset 0x043C) it pushes 4 (NPC_ELLIOT)
as the npc, then INHABITANT_GET_FRIENDSHIP 7 (NPC_PIERRE), and INHABITANT_ADD_FRIENDSHIP 7, 800; every other helper's block
pushes its own inhabitant both times. The ranking loop then spawns RANKING_GET_NPC i at record i's place. The emulator
session `snow-festival-pierre` (`evidence/sessions/`) sets every helper stat to 0 but
Pierre's, starts the event and checks the result: the one rank is NPC_ELLIOT (4), Elliot is live in the meadow (whose
normal inhabitant loading the script skips) and Pierre is not.

## Font::glyph16_lookup

glyph16_lookup (arm9 0x02043BF0) loops `i < file->size`, the byte count of font2x2.bin (2,838: 1,419 codes), while `p`
steps one u16 at a time, so a key the table lacks is compared with 2,838 halfwords, the 1,419 after the table's end
included. text_token_decode builds the key from a Shift-JIS lead byte (0x81..0x9F, 0xE0..0xFF) and the byte after it. A
census of MessageDataUS.bin (128 banks, 13,083 entries; 271 two-byte tokens of 97 codes) finds two codes the table
lacks, in four entries: 0x813F (0x81 then "?", after a "!") in bank 38 entry 0, bank 97 entry 11 and bank 98 entry 102,
and 0x9273 (a Windows-1252 apostrophe, 0x92, read as a lead byte, then "s") in bank 121 entry 5700. Each lead byte takes
the character after it into its code, so the "?" or the "s" is not drawn. The emulator session `font-codes`
(`evidence/sessions/`) calls the lookup in the field: 0x8140 gives 0, 0x8267 100, 0x0A0D
1,418 (the last), and 0x813F and 0x9273 give 0. Glyph 0 is 0x8140, the full-width space. Every one-byte token of the
text is in font1x2.bin.

## MessageManager::text_load

ids is a heap array of `count` entries, and the loop runs while index <= count, so it also compares ids[count]; the test
after it accepts index == count, and offsets[count] is the end of the last string.
Shown in the emulator (the retail ROM, text_load called by hand in the field, each returned text freed, so that every
call gets the same heap blocks): bank 7 has the 27 ids 0 to 26, and the two bytes after its ids array, at 0x022CD502, are
left over from earlier use and hold 0x7878. text_load(7, 0x7878) returns an empty text; the absent ids 0x3039, 0x1B and
0x6952 return "No Message@w". With 0x3039 written by hand to those two bytes, text_load(7, 0x3039) returns the empty text
too, and with the old bytes back it is "No Message@w" again.

## MessageManager::copy_text

rancher_title_format (arm9 0x020490B0) passes `name`, a 16-byte local at sp + 0x14, to MessageManager::copy_text for
message MSG_LABEL_RANCHER_TITLES + title of bank 0x7F; copy_text writes strlen + 1 bytes and ignores its size
argument. In the US bank, 38 of the 53 titles are 16 bytes or longer: titles 15..20 ("Advanced Rancher Lv. 1"
..) are 22, so 23 bytes land from sp + 0x14 to sp + 0x2A. In retail's frame the words after name are the group
tables (best[] / counts[], sp + 0x24 on), which nothing reads after the copy, so the overflow shows nothing; a
build that lays the frame out otherwise overwrites whatever follows name.

## input_update

input_update (arm9 0x0203C4E0) sets `base = TP_GetLatestIndexInAuto() - 3` and reads
`samples[base + i].touch` for i = 0..3 before it wraps a negative index by the ring's 5. TP_GetLatestIndexInAuto
returns tpState.index, 0..4 (src/lib/nitro/spi/tp.c), so for an index of 0, 1 or 2 the first one to three passes
read before the ring. The ring is the first field of s_input_state (0x02107C36) and a TPData is 8 bytes with the
touch word at +4, so samples[-1].touch is the halfword at 0x02107C32 (s_keys_repeat), samples[-2].touch the one at
0x02107C2A (g_keys_released) and samples[-3].touch the one at 0x02107C22, the upper half of s_archive_table: a heap
pointer once the archive table is loaded (0x023C in the emulator), so that pass never takes the touch == 0 path; it
wraps and reads sample 2 as meant. The misreads that skip a sample are the other two: a pass that reads 0 in
s_keys_repeat or g_keys_released (no key repeating, none released this frame) stores touch = 0 and `continue`s, so
the real sample (j + 5) is not read; a later pass that finds a down, valid sample calibrates over it, and the last
pass reads the newest sample (j = the index, never negative). So a frame whose newest sample is down but not valid
keeps the touch an earlier pass left: 0 from the stray read where a valid older sample was down; and a frame whose
newest sample is up keeps the position of the last sample calibrated, an older frame's when the skipped samples
were the frame's only valid ones. The emulator session `touch-ring` (`evidence/sessions/`)
shows both: with the panel's samples sent to a ring of one so the newest index stays 0, samples 3 and 4 down and
valid with 0 and 2 down but not valid give touch 0 (the control, sample 0 down and valid, gives 1), and the same
with sample 0 up leaves the position written before the call.

## DSFarmScriptPlayer::dispatch

DSFarmScriptPlayer's constructor (arm9 0x0204144C, FieldScene's base) resets script_stack (`ItemStack::reset`:
item -1); nothing else clears it, and SCRIPT_CMD_SET_SCRIPT_STACK is its only writer. A FieldScene is built on every
entry to WORLD_SCENE_FIELD, a diary load among them. Script.bin 198 (Pierre's talk, field mode 7, the Cooking
Festival's afternoon): the hand-in sets STAT_COOKING_FESTIVAL_ENTERED 1 and SET_SCRIPT_STACK from the hand, then
asks "May I start the judging?"; Yes starts 720, No ends the talk with the stack set. A later talk with ENTERED
set and empty hands asks "May we begin?" and Yes starts 720 (argument 1) without setting the stack. 720 reads
ENTERED and places GET_SCRIPT_STACK_ITEM on the table with ITEM_PLACE_XYZ. The diary refuses to open in field
mode 7 (PlayerMenuIcon::touched_row), but leaving the Meadow (Script.bin 15) clears the mode; the save keeps
ENTERED, STAT_COOKING_FESTIVAL_HELD 0 and the afternoon clock, so after a load the Meadow's entry (16) starts the
afternoon setup (721) again and the talk takes the ENTERED path. ITEM_PLACE_XYZ builds an Item for -1:
Item::load_picture (ov002 0x02191A70) asks the item picture bank for segment -2, ResourceBank::size (arm9
0x02043618) seeks to (seg + 1) * 4 = 0xFFFFFFFC and returns garbage, and the sprite is made from what it read.

Emulator test (`evidence/sessions/`): cooking-festival-reload hands a salad in on the
festival afternoon, answers No, leaves the Meadow, saves to File 1 and loads it: the stack reads -1 with ENTERED 1
and HELD 0 at 13:50; back in the Meadow, Pierre's empty-handed Yes starts 720 (event id 720, the stack -1), the
script stops just past the stack's ITEM_PLACE_XYZ (VM offset 0x2FB) and the ARM9 takes a data abort in
image_cache_load_transfer (0x02040EB0); the game never reaches its frame loop again. cooking-festival-control does the
same with no load: the stack keeps the salad, the judging runs to its end and sets STAT_COOKING_FESTIVAL_HELD.

## DWC_Http_GetRecvProgress

DWC_Http_GetRecvProgress (NitroDWC's auth library, dwc_http.c) returns -1 while `receivedbody_len` or `content_len`
is below 0, else `receivedbody_len / content_len`. `content_len` starts at -1 (DWC_Http_Create) and is set only by
DWCi_Http_CheckHeaderReceived, to `atoi` of the reply's `Content-Length:` header once the header has arrived; a
reply with no such header leaves it at -1. A reply with `Content-Length: 0` (an empty body) sets it to 0, which
passes the `< 0` test, so the function divides by zero. The ARM946E-S has no divide instruction: mwcc compiles the
`/` to a call to the CodeWarrior runtime's _s32_div_f (arm9 0x0203896C, src/lib/runtime/s32_div_f.s), not to the
hardware divider. With a divisor of 0 its `cmp r1, #0; beq` goes straight to the exit, which gives back the
dividend (its sign restored) as the quotient and 0 as the remainder: no trap, and the "progress" is the count of
body bytes received (0 for an honest empty body) instead of a ratio. No code in IoH calls the function, and IoH's
retail link dead-strips it (overlay 8 has no copy), so the
retail game never runs it; only a mod that calls it, for a download whose reply has `Content-Length: 0`, meets it.

## Player::held_item_sync_from_toolbar

Holding a toolbar stack makes two copies of it: the slot and `GameState::held_item`. A storage screen (`BoxTool`) takes
the selected slot into `EquipPage` and writes it back when it closes. The slot loses its selection only in
`BoxItemEquip::deselect`, which `ItemCell::update` calls, and `ConsoleTrunk::update` updates only the page that is
shown. So when the stack is held on the equipment page and put down on another one, the slot is empty but still
selected. At the close `held_item_sync_from_toolbar` copies the slot's count, 0, into the hand. `ItemStack::is_empty`
wants the id 0xFFFF too, so the hand keeps an item with a count of 0.

Emulator tests (`evidence/sessions/`):

- `fridge-dup` (the Refrigerator) and `tool-box-dup` (the Tool Box) make a Milk of 0 this way, with the two real Milks
  in the box. When the pane is turned back to the equipment page before the close, the cell deselects itself and the
  hand is empty.
- Dragged onto the player, it becomes a rucksack stack of 0 when there is no other Milk to merge with
  (`picked_stack_store`, `ItemStack::store_units`). Dishes can be cooked from it (CookWindow::count_step, below).
- `charlie-wonderful-zero`: an Orange Wonderful of 0 can be fitted.
- `count-zero-merge`: two stacks of 0 merged by hand divide by 0 in `item_grade_weighted_average`; `_s32_div_f` returns
  the dividend, so the grades become 0.
- `count-zero-toss`, `count-zero-eat`, `count-zero-sow`: a take in the field subtracts 1 before it tests for 0, and the
  slot holds
  65535. `PlayerEquipmentIcon::count_digits_place` then asks for tens sequence 6553 of a bank that has 20,
         `NNS_G2dGetAnimSequenceByIdx` returns NULL, and `NNS_G2dResetAnimCtrlState` reads through it: a data abort, and
         the game freezes in the frame after.
- `count-zero-give-hidden`: inside an event the toolbar is hidden, so the freeze comes when the event ends.
- Madelynn's recipes (event 825) take the ingredient the same way: played with a Turnip of 0, answering Yes leaves 65535
  and freezes the game (data abort at arm9 0x02040EB0), two of two; No is safe. Luke's (event 824) are by the script.
- `count-zero-sell`: sold to a shop, it brings 0 G and is gone.
- `toolbar-count-digits`: counts from 100 to 199 only draw wrong digits, 200 and more freeze.

`feeder-return` and `throw-flight-busy` look for another way to a count above 99 and find none in play: a feeder gives a
refused item back without a limit, but the player is busy from the throw to the landing, so the slot it came from can't
change. Only the storage boxes make the stack of 0. The rucksack menu always shows its equipment page, and the kitchen
doesn't open while something is in the hand (`cook-held`).

The stack of 0, the Wonderful copied with it and the cook screen's 65535 dishes (below) are known to speedrunners.

A whole stack from two pieces. Two places disagree about what the hand holds. The storage screen lets a slot be emptied
and stay selected; the sync believes that the selected slot still holds the hand's item, and takes over the count of
whatever lies there. The steps at the Tool Box alone (X is the item; the filler is a stack of seeds, since the box takes
only tools, seeds and medicine):

1. Two of X as one stack in the top tool slot, the seeds in the rucksack. Press X: the stack is over the head. Tap the
   Tool Box.
2. Tap the seeds, press R (the whole stack) and A: they go into the box.
3. Turn the upper pane to "Equipped" and tap X: one is held. Turn to the rucksack page and tap an empty place twice, one
   piece each time. The top slot is empty now, and still selected.
4. Tap the seeds in the box, then once more for each empty place of the rucksack: a single seed goes to each until the
   rucksack is full.
5. Press R and A: the rest of the seeds goes to the first empty cell of the upper pane. `ConsoleTrunk::first_empty_cell`
   looks through the rucksack's pages and then the equipment page: the top slot.
6. Tap one single seed and then another: they join, and one place is free. Without a free place the hand can't be put
   away. Rtn: the hand holds as many X as there are seeds in the slot.
7. Drag the item down onto the player: the copies go into the rucksack, and the seeds are gone from the slot.

The hand never holds 0 this way. Put the copies away before you sell them: "Sell Item I'm Holding" at Chen's pays for what
is in the slot (played: 58 tickets in the hand were sold as 58 Turnip Seeds, for 4,176 G).

The second way takes goods from Chen instead of seeds. After step 3, without the seeds, press Rtn: X x 0 is over the
head. Walk to Chen like that; doors, map changes and the talk leave it alone. Buy up to 99 of something cheap (Oil, 50 G)
and answer "Where do you want it?" with "Equipped": `store_units` puts it into the first empty slot, the selected one.
The shop's end builds the toolbar's icons again (`SCRIPT_CMD_TOOLBAR_REFRESH`) and not the hand: still 0. Menu, Rucksack,
Rtn: `FieldScene::player_toolbar_rebuild` calls the sync, and the hand holds 99 of X. The stack of 0 must not be thrown,
eaten or given on the way (the freezes above).

One piece is not enough: tapped, it is held whole and changes places with the empty cell (`ItemCell::swap_with`), which
moves the selection along, so nothing is selected at the close. Two go one by one, and `stack_merge` clears the cell
without touching its selection. X has to be something that is lifted over the head; tools, seeds and accessories never
are. X never enters the box, so the box need not take it.

- `tool-box-copy`, the first way: two Seaweed and 99 Turnip Seeds make 96 Seaweed. Set: the Tool Box, the two Seaweed and
  the seeds; the Tool Box's event is started by hand.
- The first way was also played with nothing set (58 10000G Tickets, on Spring 5 of a new game) and with two Orichalc and
  the seeds set (92 Orichalc in the rucksack).
- `tool-box-chen-copy`, the second way: two Seaweed and 30 Oil make 32 Seaweed. Set: the Tool Box, the two Seaweed, 1,500
  G; the Tool Box's event is started by hand.
- The second way was also played with nothing set, from the morning of Spring 3 of a new game: 30 Seaweed, then 99 10000G
  Tickets three times and 99 1000000G Tickets, sold to Chen at their price; and with two pieces set: 99 Lumber, 99
  Orichalc, 99 Yogurt. The grades are the hand's.
- Wonderfuls work both ways. Played with two Orange Wonderfuls set: 94 more at the Tool Box, 30 more by Chen's Oil. A Wonderful
  is stored in the Cabinet or the Quality Improver and not in the Tool Box, which copies it all the same.
- On the way to Chen, Charlie's scenes wait at the store's door and empty the hand: about accessories (event 857) with
  Orichalc, about Wonderful Stones (858) with a Wonderful. They have to be seen before. The first way needs no walk.
- The hand without a slot of its own (`Player::action_cancel` below a sign) meets the same line: with a stack of seeds
  selected, opening and closing the Rucksack made 99 Weeds of one Weed and 99 Turnip Seeds, and 30 of 30 Grass Seeds.
  Played from two starts, the seeds set.

## CookWindow::count_step

`fridge-dup` cooks from the Milk stack of 0 it made. Hot Milk's recipe (cookstuff.bin) is one Milk;
`pot_items_build` finds the stack of 0 (the Refrigerator emptied first: on a tie of grades `is_better` prefers the
larger stack). `CookWindow`'s constructor sets `max_count = pot_max_make_count(pot)`, the smallest stack: 0, and
builds the two ones arrows because `max_count != 1`. The window reads count 1, max_count 0, arrow_count 2. DOWN:
`count--` gives 0, `count == 0` sets it to max_count, 0. DOWN again: `count--` on the u16 0 gives 65535, which is
not 0 (window count 0xFFFF; the digits draw `count / 10` and `count % 10`, "6553" and "5"). Make:
`dish_make(pot, ITEM_HOT_MILK, 65535)` sets `s_dish.count = 65535`; the Milk stack's 0 is not more than 65535, so
the slot is cleared (`stack_clear`); `store_units_any` stores into the rucksack, 99 to a free cell
(`ItemStack::store_units`: `full.count = ITEM_STACK_MAX`), all 36 cells, then the toolbar's free slot. After it
`container_count_units(ITEM_HOT_MILK, rucksack)` is 3564 and the toolbar's is 99: 3663 Hot Milks from no Milk, and
the remaining 61872 are dropped (`store_units` returns 0 with them left in the copy).

The arrows are not needed for a free dish. `count-zero-cook-one` opens the window on a Milk stack of 0 (count 1,
most 0, arrows 2) and makes at once: `dish_make(pot, ITEM_HOT_MILK, 1)` finds the stack's 0 not more than 1,
clears it, and stores one Hot Milk. `count-zero-cook-zero` taps DOWN once: `count--` gives 0, `count == 0` sets the
most, 0, and Make calls `dish_make` with a count of 0. `s_dish.count` is 0, the Milk stack is cleared, and
`store_units` writes the dish whole into the first free cell: a Hot Milk stack of 0 (grades 100). The cook screen
turns any stack of 0 into a stack of 0 of a dish it is an ingredient of.

## WifiGame::update

ItemStack::store_units returns 0 when nothing of the stack was stored; the page tries CONTAINER_TOOLBAR, then
CONTAINER_RUCKSACK, and goes on whatever the second call returns. Seen in the game with the page and gift_count set in
memory and every place of both filled: "Congratulations! You received Yellow Wonderful (1)!", and item_count_owned is 0
for all the Wonderfuls after it.

## wifi_login_name_build

`code` is an unsigned char and `kana` a pointer to char, which the compiler reads as signed: for a letter of 0xC0 and
above code is 192 to 255 and kana[j] is negative, so the comparison never holds and out[i] keeps the 0 of the first
loop. Called in the game with "Mu", 0xC1, "oz", it gives "Mu", 0, "oz".

## Friendcode::~Friendcode

The constructor makes ARRAY_COUNT(sprites) sprites; the loop ends at FRIENDCODE_SPRITE_ERROR, the last one, and nothing
else destroys it. Seen in the game: each time the screen is opened from the Friend Roster and left with Quit, one more
168-byte chunk of sprite.cpp stays in the heap (six visits, six chunks). Opening and leaving the roster alone leaves
none.

## RankingDisp::detail_text_build

`digits` is set to 0 before the test and only the else branch counts it, so `len += digits` adds nothing after the
"-----" and the next strcpy writes the line break over it. Seen in the game with the stat's place at STAT_PLACE_NONE,
which stat_entry_init gives it: the text is the name, "Rank:" and "Score:0 G".

## RankingDisp::detail_text_build (2)

The branch with "? ? ?" is the else of `stat_entry->place != 0` inside a block that has the same test. Seen in the game
with the stat's place at 0: the text is the name and spaces.

## Player::shipping_income_payout

The bin's script (event 111) asks ITEM_IS_SHIPPABLE only when the bin is touched. What is dragged onto it comes as the
event's arguments and is shipped without the question; ITEM_GET_SHIP_VALUE is -1 for an item without a price. A seed
bag isn't lifted over the head by its button, but the left-over item of `Player::action_cancel` gets one there:

1. Put the seeds into the top tool slot and select them. Touch a weed, put the stylus on the sign beside it and press
   L before you lift it: the weed stays over the head and belongs to no slot.
2. Give the weed to an inhabitant. The gift is charged to the slot in hand, and the hand is filled again from that slot:
   one seed bag, with two in the slot.
3. Drag it onto the bin: -1 G is waiting. Spend all your money before the payout, at 17:00 or in the night.

If the weed is still over the head at the bin, it is shipped for 1 G and the whole stack of seeds is gone with it.

- `bin-money-wraps` plays it from the morning of Spring 3 of a new game, with nothing set: one bag of Turnip Seeds,
  500 G spent on Grass Seeds, 1,000,000,000 G on the morning of Spring 4.
- Also played with nothing set from a weed at the ranch's sign, and with 98 Potato Seeds, 50 G and the clock set:
  there the payout at 17:00 did it.
- The Balance Sheet shows 1,000,000,000 G of revenue for every day with a negative payout. A night, a save and a
  restart change nothing.

## GameState::shipping_add

A record is 12 bytes, and the count of record 13 - 42 (Turnip Seeds) is the first word of Cooked Rice's entry in
`recipe_journal`: `known`, `recorded` and the first ingredient. The empty entry's word is negative (the ingredient is
-1), so the first shipment is clamped to 0, and the second leaves its count in `known`. The Hoe, the Fishing Rod, the
Bell and the seeds of Cabbages, Pumpkins, Yams, Bananas and Shiitake lie the same way on the entries of other recipes.

- `bin-seeds-teach`: 1 and then 8 Turnip Seeds, and Cooked Rice is known. The bin's event is started by hand there
  with what a throw gives it.
- Played with nothing set: one Turnip Seeds bag thrown into the bin on Spring 3 and eight on Spring 4, each time by
  way of a left-over weed (see `Player::shipping_income_payout`). The recipe was known, and still after a save and a
  restart.
- `bin-odd-number`: three of item -314 count up the word that holds `STAT_FIANCE`, `STAT_DAYS_ENGAGED` and
  `STAT_SPOUSE`, from 0xFF, 0, 0xFF to 2 (Chelsea), 1, 0xFF. The bin's event is started by hand there too.
- Also played with nothing set, from a new game: a rock on the ranch gave 255 of item -314 (`break_object_yield`; the
  farmer's place has to be exact to 1/4096 unit), the Tool Box made three of them
  (`Player::held_item_sync_from_toolbar`), and the bin took them on Spring 12. Such a number has no picture and the
  throw needs one, so an animal's had to be left over the head first (`Player::held_item_toss_update`). On Spring 18
  the wedding with Chelsea was held, and the credits followed.
- Past the records: the count of a Gold Coin (394) is the pointer to the ground's pool in `g_object_manager`. With
  the coins set in a slot and thrown into the bin, four of them stopped the game.
- Past the records: the count of an Angler Fish (389) is `s_frame_pool`, the pointer to the pool that the main loop
  updates. Four of them thrown into the bin stopped the game for good; with twenty it went on. The fish were set in
  a tool slot; no way to a stack of them has been played.

## GameState::ledger_season_add

Played from a new game with the date and the season's totals set in memory, 5,000 G waiting in the bin and 300 G
booked as spent. On Spring 10 the bin was paid at 17:00. Up until 6:00: the day has its 5,000 G and 300 G, the
season's total is as before, and still after the next night. In bed at 23:00, and in bed at 5:00: the total has 5,000
G and 300 G more.

The same on Spring 30: Spring's total lacks the day, and the first of the past seasons (`season_history[1]`) is the
Summer of a year ago with Spring 1 added, not Spring.

## Player::crop_plant_from_toolbar

The object is the item's number less ITEM_TURNIP_SEEDS (13): a Tomato (47) is CROP_GOLD_LUMBER (34), Seaweed (70)
CROP_MINE_COPPER (57). For another slot to be selected before the sowing, the sowing has to be put off while the
farmer is free:

1. Seeds in one tool slot, Seaweed in another, no slot used since you came to the ranch. Touch a weed, put the stylus
   on the sign and press L as the weed comes up: it is left over (`Player::action_cancel`), and the wait of its
   pick-up, up to 10 game frames, stays in `ring_wait`. Open and close the Rucksack: the hand is empty, the wait still
   stays.
2. While walking, press the Seaweed's key and drop the action with the slot's other key and L. The same with the
   seeds' key. Now the seeds are selected and a piece of Seaweed is in the hand, though not over the head. Each of the
   two costs a little of the wait; so does running over things.
3. Stop on the square. Touch the seeds' slot on the screen, slide off it, lift, and press the Seaweed's key before the
   wait is over.

- `rock-gives-square-number` plays it on Spring 3, with the seeds, the Seaweed and the Hammer set in their slots, and
  then breaks the rock.
- With Stuffed Cabbage set in place of the Seaweed the square's type is -128, and with Cake -1, an empty square
  that still counts as blocked (FIELD_ATTR_OBSTACLE). What the night does to the first is under `crop_block_select`.
- With Tomatoes set in place of the Seaweed, Golden Lumber lay on the farmer's square, one Tomato was used, and the
  seeds kept their count.
- Also played with nothing set, with one Seaweed from the beach's rock on the same morning.
- A warning: between steps 2 and 3 the Rucksack must stay closed. The item in the hand has no picture over the head
  (`held_item_object` is 0), and `Player::held_item_sync_from_toolbar` writes through it when the screen closes: a
  data abort, and the game stands still. Played after the first and after the second key.

## break_object_yield

A square's index is 53 x row + column. items[57 - 30] is the first local of `PlayerToolSwing::hammer_update`, the
index of the square being hit, and counts[57 - 30] a byte of `items` that is 0xFF.

- `rock-gives-square-number`: the rock on square 371 gives 255 Turbo Shoes (371).
- Also played: 213 gave 255 Rice Soup, 308 255 Orichalc, 348 255 1000000G Tickets, 349 255 Blue Feathers and 370 255
  blue Friendship Pendants, the last also with nothing set. The Blue Feathers were still there after a night, a save and a restart.
- A warning: with the square's type set in memory to each of the 21 rocks, nine gave a number without a picture and
  ended in a data abort: those that Edamame, Wheat Flour, Buckwheat Flour, Sweet Rice Flour, an Egg, Mayonnaise and
  Blue, Red and Orange Grass turn into. The others gave Sickles, Hoes or nothing.
- Four of the nine read the farmer's position, cut to 16 bits, while the target marks are off: Buckwheat Flour's
  (CROP_MINE_ADAMANTITE) and Orange Grass's give z, Wheat Flour's and Red Grass's x. In 1/4096 units, facing right,
  Buckwheat Flour's gives z - 6144. L with the stylus on a sign before the item is raised (`Player::action_cancel`)
  keeps the number in the hand without loading a picture.
- `ItemStack::store_units` puts a tool or an animal into one slot whatever the count. With the rock set on square 3,
  255 Hammers lay in the rucksack as one stack, and opening it was a data abort; 255 Dogs that went to a tool slot
  stopped the game at once.
- A rock left on the ranch overnight ages like a crop (`Ground::cell_growth_update`), in the bits that hold its
  hardness: a plain Hammer no longer broke it after eight nights.

## The Starry Night date you turned down comes anyway

Played with Chelsea from a new game, with the date and Chelsea's points set in memory: the refusal, the night, the way
home at 18:30 on Winter 24, the dinner. The accepted host was still none; the friendship went from 35100 to 37100. Mark and
the Witch Princess are by the script.

## A rival marries while away from the island

Played with Pierre and Natalie from a new game, with the date, the couple's first three scenes and the days without
contact set in memory: Denny left, Pierre proposed, Pierre left the next morning, the wedding was held eleven mornings
after the proposal (other scenes came first on some of them), and Pierre was still away the day after it.

## Your spouse marries the rival, with you as a guest

Played with Natalie and Pierre (event 32) from a new game, with the marriage, Natalie's 59000 friendship points and the couple's
first three scenes set in memory: the fourth scene, seven nights, the wedding. After it the player was still married
to Natalie, who was still on the island. Played the same way with Lanna and Denny (event 3), where the neglect itself
took Lanna's last points. Sabrina, Elliot and Pierre are by the scripts and their schedules. Vaughn, Denny and Julia
can't: once they are your spouse, the two are never where the scene looks for them.

## The Goddess Festival: the wrong person complains

Played from a new game with the two answers set in memory (Julia refused, Lanna accepted): Lanna stands at the table and
Julia speaks. Event 120 is by the script.

## Regis can be gone for good

Played from a new game, with the date, the couple's first three scenes, the days without contact and the long counters
(married, expecting, away) set in memory: Vaughn's fourth scene on the day between two goodbyes, 411, the wedding, the
news at the mansion, the departure, 687. Then three mornings with ore shipped and no days left away: Regis stayed away.
Control: with the ore shipped before the couple left, 422 brought both back the next morning.

## Mark's birthday stands in for your child's

Four nights from a new game, with Pierre and Natalie's wedding due the next morning and the child set in memory. Held on
a plain day; held on the child's birthday; not held on Winter 27; held on Winter 27 when no child had been born.

## Another couple's wedding pushes back your own

Played from a new game with a boy and Natalie against Elliot and Julia, with the date, the residents, the friendship,
the couples' scenes and the days counted so far set in memory. Both weddings due on Summer 11: Elliot and Julia's
(event 652) that morning, the player's (637) the next. Alone, or with rain that morning, which keeps other couples
from marrying, the player's came on Summer 11. The birth (676) gave way to the couple's goodbye (684), and the news of
the child (660) to their return (688); each came that morning when the couple had nothing due. The other people are by
the script.

## Feed and building material: you pay for 99 and get what fits

Played at Mirabelle's list from a new game, opened by its event, with the bags filled in memory but for one place: 59 Pet
Food for 590 G, then 99 for 990 G; 99 were owned after 158 were paid for. Gannon's materials are by the script.

## Gannon upgrades a Mythic Stone Cabinet for nothing

Played at Gannon's list from a new game, opened by its event, with the Cabinet and the stones set in memory: the order
was entered, with 300 stones and all the money left.

## No animal dies on a busy morning

One night, played twice from a new game with four old hens set in memory and the same random seed. The night drew all
four both times. Without an order all four were dead in the morning; with one all four were alive. Played the same way
for the other mornings: the night drew two to four of the hens, and all four were alive after a chick had hatched
(event 815), after Gannon's visit about the Snow Festival (758), after another couple's wedding (652), after a scene
that had been waiting (836) and on the morning of a typhoon. With one old hen and four sick cows the night drew all
five, and only the hen died (816); the cows alone died (817). The blizzard and the births of calves and lambs are by
the script.

## Chicks that hatch on one morning all take after one egg

One night each, played from a new game with the eggs, their quality and two nights in the incubators set in memory,
and every chick named on the screen. Quality 0 in the first incubator and 200 in the second: both chicks had 0
friendship points. The other way round: both had 500. The egg of 200 alone: 500. Four eggs of 40, 80, 120 and 200: 100
points each.

## The animals live one night when you collapse after midnight

Played from a new game with animals, an egg in an incubator, a Turnip and the date set in memory, and the Stamina set
to 0 at 1:00 on Summer 11. The player woke on Summer 12: the Turnip was two days older and the marriage two days
longer, but the pregnant cow, the sheared sheep and the egg had counted one night. Going to bed at 1:00 instead:
Summer 11, and one night for everything. A collapse at 23:00: the next day, and one night for everything. The same
collapse at 1:00 on Summer 25, with all residents on the island: no visit from Gannon (event 736),
STAT_FIREWORKS_ANNOUNCED still 0, and festival_resolve finds no festival for Summer 26. Going to bed at that hour: the
visit, and the Fireworks the next day. The Snow Festival is by the script and festival_resolve.

## A ticket sold back still counts as money spent at Chen's

Played from a new game with 1,000,000 G and Gannon's arrival set in memory: the ticket bought and sold in one visit, the
money back at 1,000,000 G, the store remodeled the next morning. Without the ticket it was not. In a game with nothing
set, 2,043,300 G of purchases, nearly all tickets, had it remodeled on the first morning with Gannon on the island.
The session chen-ticket-counts-as-spent (evidence/sessions/) buys the ticket, sells it back and finds the money
whole and the 1,000,000 G still counted; only the money is set there.

## Lumber from Taro's Hammer and Axe lesson stays in the Supply Shed

Played twice with nothing set in memory: the Lumber was still in the shed after the lesson, and the player's own rucksack
was as before.

## You can marry again while you are married

Played in parts from a new game, not in one piece from the first feather to the second wedding. Set in memory: the
residents and Harvest Sprites, the bed, the partners' friendship and heart events, and the extra feathers. A second feather
can be had by hiding the first in the Quality Improver (the session feather-hidden, with the Improver set as owned).
Married to Julia: a feather to Sabrina on Spring 22, the wedding on Spring 25 (festival mornings on 23 and 24).
Married to Sabrina: a feather to Natalie on Spring 27, the wedding on Spring 30. After the first of the two: only Sabrina
in the house, Julia at Mirabelle's shop and in Elliot's first scene, and the same after nights, a save and a load. The
other partners are by the scripts.

## Chen takes the money for a Blue Feather or a Wonderful that has no room in the Cabinet

Played at Chen's list from a new game, opened by its event, with the Cabinet, 50,000 G, the bachelorettes' friendship
and the winter day's Wonderful set in memory. Into a full Cabinet, a Blue Feather: 1,000 G less and no feather
anywhere, but still on the list; bought again into the Rucksack, it was there. A Red Wonderful: 2,000 G less, no
Wonderful anywhere, and off the list. With one place free in the Cabinet the Wonderful was in it. With a full Rucksack
and "Rucksack" chosen the money stayed. By the script: after buying many of one thing, the Cabinet is refused for want
of room for as many.

## The Harvest Goddess promises a Wonderful and doesn't keep it

Played from floor 254 of the mine down the stairs, with the floor, the turn and the bags set in memory. One place
free: the Wonderful, and a recipe on the next day. Bags full: her promise, no Wonderful, and on the next day the
recipe. Down the stairs a second time that day with the bags still full: "I already congratulated you today!", the
turn back at the Wonderful, and with a place free on the next day it was given. Without a Kitchen on a recipe's turn:
no recipe, a Wonderful the next day, and the recipe the day after, with a Kitchen.

## Your birthday with Sabrina or Denny takes the place of theirs

Played from a new game with the marriage and the birthdays set in memory, coming home by the door at 19:00. Married to
Sabrina, a birthday on Summer 1: the evening's scene (event 467) sets STAT_SPOUSE_BIRTHDAY_EVENT_SEEN and leaves
STAT_PLAYER_BIRTHDAY_EVENT_SEEN at 0; on Winter 12 nothing happens at the door. Without the first evening, Winter 12
has its scene (455). The same with Denny: 468 on Summer 1, nothing on Fall 26. Married to Julia, both evenings have
their scenes (470, 458).

## Mark's or Chelsea's birthday takes the place of your child's

Played from a new game with the marriage, the child and the birthdays set in memory, coming home by the door at 19:00.
Married to Chelsea, her evening on Spring 20 (event 463) sets STAT_CHILD_BIRTHDAY_EVENT_SEEN, and nothing happens on
the child's birthday, Summer 1. Without her evening the child's has its scene (451). Married to Mark: his evening on
Winter 27 (462), and nothing for the child on Winter 28. Married to Natalie: her evening on Summer 28 (460) and the
child's on Fall 1 (448).

## Your spouse shares a birthday that is only yours

Played from a new game with the marriage and the birthday set in memory, coming home by the door at 19:00. A boy
married to Sabrina (Winter 12): born on Winter 27, the answer is "It's our birthday!", and she says that they share
it; born on Winter 26, "My birthday."; born on Winter 12, "It's our birthday!", as it should be. A girl married to
Denny (Fall 26), born on Spring 20: "It's our birthday!" The other ten scripts have the same comparison.

## Married to Natalie, the Witch Princess thanks you as if you were single

The gift's script played from a new game with a Cookie in the hand, on Spring 14, with the marriage, the Witch
Princess and her friendship set in memory. Married to Natalie: "Well, well, well! Thanksgiving, right?! Thank you!!!"
Married to Julia: "Okay, you're doing this out of duty. Thanks, I guess." The friendship is the same.

## Julia's Orange Heart scene counts as a talk with Lanna

The scene played from a new game with Julia, Natalie and Lanna on the island, started by its event: afterward Lanna
counts as spoken to, and Julia doesn't. After Lanna's scene of the same heart (547) it is Lanna, too. The scenes of
the other ten are by the scripts.

## Some rivals of the contests come from the wrong town

Read in the ten contests' scripts, not played: each has a list of its rivals and their towns for five years in turn.
The same person is from Green Village in Years 1 and 5 and from Hill Valley in Years 2 and 4. In Year 4 the sheep,
horse, cow and dog contests have the wrong town for the fourth rival as well, but never show it.
