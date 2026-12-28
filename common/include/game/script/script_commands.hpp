/* script_commands.hpp: the script commands, the operand of the script VM's call opcode (0x21,
 * ScriptVm::execute) that the player's dispatch runs (docs/systems/script-vm.md).
 * FieldScene::dispatch offers a command to its 23 handler groups in turn (script_command_table)
 * and gives what none takes to DSFarmScriptPlayer::dispatch; each group below is one handler. A
 * command pops its operands (the last one pushed first) and may push a result; one that waits
 * returns SCRIPT_RESULT_WAIT and the script goes on at the field's next update. Each name says
 * what the handler does. docs/systems/script-commands.md is the reference with every command's
 * operands and result. */
#ifndef IOH_SCRIPT_COMMANDS_HPP
#define IOH_SCRIPT_COMMANDS_HPP

enum ScriptCommand {
    /* DSFarmScriptPlayer::dispatch: the script player's own commands, taken when no field group
     * does: closing, waiting, starting another event, the player's variables and flags, random
     * numbers, the script's string and item stack, and saving and restoring the rucksack and the
     * toolbar around a script. */
    /* whether the script's end fades the screens back to normal brightness (close_fade, on by
     * default); waits */
    SCRIPT_CMD_SET_CLOSE_FADE = 0x02,
    SCRIPT_CMD_WAIT_UPDATES = 0x03, /* wait n + 1 frames (1/30 s each; -1: none) */
    /* start an event with no arguments (it replaces the running one); waits */
    SCRIPT_CMD_START_EVENT_0 = 0x04,
    SCRIPT_CMD_START_EVENT_1 = 0x05, /* start an event with 1 argument; waits */
    SCRIPT_CMD_START_EVENT_2 = 0x06, /* start an event with 2 arguments; waits */
    SCRIPT_CMD_START_EVENT_3 = 0x07, /* start an event with 3 arguments; waits */
    SCRIPT_CMD_START_EVENT_4 = 0x08, /* start an event with 4 arguments; waits */
    SCRIPT_CMD_START_EVENT_5 = 0x09, /* start an event with 5 arguments; waits */
    SCRIPT_CMD_START_EVENT_6 = 0x0A, /* start an event with 6 arguments; waits */
    SCRIPT_CMD_START_EVENT_7 = 0x0B, /* start an event with 7 arguments; waits */
    /* push the field's scripted mode (field_mode, -1: none) */
    SCRIPT_CMD_GET_FIELD_MODE = 0x0C,
    SCRIPT_CMD_SET_FIELD_MODE = 0x0D,  /* set the field's scripted mode */
    SCRIPT_CMD_GET_SCRIPT_BYTE = 0x0E, /* push the script player's script_byte */
    SCRIPT_CMD_SET_SCRIPT_BYTE = 0x0F, /* set the script player's script_byte */
    /* set spouse_gift_shown (the sleep event hands the night to the spouse's gift) */
    SCRIPT_CMD_SET_SPOUSE_GIFT_SHOWN = 0x10,
    /* push spouse_gift_shown: whether the sleep event (Script.bin 886, its only reader) already
     * handed this night to the spouse's Thanksgiving gift */
    SCRIPT_CMD_GET_SPOUSE_GIFT_SHOWN = 0x11,
    /* push force_record_write: whether cmd_inhabitant_record's setters also change someone who
     * is not INHABITANT_PRESENT */
    SCRIPT_CMD_GET_FORCE_RECORD_WRITE = 0x12,
    SCRIPT_CMD_GET_EVENT_ARG = 0x13, /* push one of the running event's arguments (0..6) */
    SCRIPT_CMD_RANDOM = 0x14,        /* push a random non-negative number */
    /* push a random number in a range (rand_range), made non-negative */
    SCRIPT_CMD_RANDOM_RANGE = 0x15,
    /* store the four operands in script variables 1..4 in a random order */
    SCRIPT_CMD_SHUFFLE_VARS_4 = 0x16,
    /* store the three operands in script variables 1..3 in a random order */
    SCRIPT_CMD_SHUFFLE_VARS_3 = 0x17,
    SCRIPT_CMD_GET_SCRIPT_VAR = 0x18,  /* push script variable 0..4 (0 is the running event's id) */
    SCRIPT_CMD_SET_SCRIPT_FLAG = 0x19, /* set the script player's script_flag */
    SCRIPT_CMD_GET_SCRIPT_FLAG = 0x1A, /* push the script player's script_flag */
    SCRIPT_CMD_FACING_OPPOSITE = 0x1B, /* push the 8-way facing turned around */
    /* entering a map (SCRIPT_CMD_MAP_ENTER) keeps the live inhabitants as they are */
    SCRIPT_CMD_SET_SKIP_INHABITANT_LOAD = 0x1C,
    /* leaving a map (SCRIPT_CMD_MAP_LEAVE) keeps the live inhabitants */
    SCRIPT_CMD_SET_SKIP_INHABITANT_RELEASE = 0x1D,
    SCRIPT_CMD_SET_SKIP_ANIMAL_LOAD = 0x1E,    /* entering a map skips loading the animals */
    SCRIPT_CMD_SET_SKIP_ANIMAL_RELEASE = 0x1F, /* leaving a map keeps the animals */
    SCRIPT_CMD_SET_SCRIPT_STRING = 0x20,       /* copy a string into the script player's string */
    SCRIPT_CMD_GET_SCRIPT_STRING = 0x21,       /* push the script string's address */
    /* build the script's item stack (item, quality, size, freshness) */
    SCRIPT_CMD_SET_SCRIPT_STACK = 0x22,
    SCRIPT_CMD_GET_SCRIPT_STACK_ITEM = 0x23,      /* push the script's item stack's item */
    SCRIPT_CMD_GET_SCRIPT_STACK_QUALITY = 0x24,   /* push the script's item stack's quality */
    SCRIPT_CMD_GET_SCRIPT_STACK_SIZE = 0x25,      /* push the script's item stack's size */
    SCRIPT_CMD_GET_SCRIPT_STACK_FRESHNESS = 0x26, /* push the script's item stack's freshness */
    SCRIPT_CMD_SAVE_RUCKSACK = 0x27,              /* save the rucksack's stacks and empty it */
    SCRIPT_CMD_RESTORE_RUCKSACK = 0x28,           /* put the saved rucksack stacks back */
    SCRIPT_CMD_SAVE_TOOLBAR = 0x29,               /* save the toolbar's stacks and empty it */
    SCRIPT_CMD_RESTORE_TOOLBAR = 0x2A,            /* put the saved toolbar stacks back */

    /* FieldScene::cmd_npc_actor: the inhabitants' actors in a scene: spawning, placing, facing,
     * animations, scripted walks, and effects. An inhabitant is given as an NpcId; one of its
     * models counts as the character (inhabitant_of_model), NPC_PLAYER is the player. Effect and
     * actor handles are the objects' addresses as script ints. */
    /* spawn an inhabitant at (x, z) in tenths with a facing (festival and story scenes swap in the
     * character's stand-in model) */
    SCRIPT_CMD_NPC_SPAWN = 0x2B,
    SCRIPT_CMD_NPC_SET_Z_OFFSET = 0x2C,       /* set an inhabitant actor's depth offset (tenths) */
    SCRIPT_CMD_NPC_SET_SHADOW_VISIBLE = 0x2D, /* show or hide an inhabitant's shadow */
    SCRIPT_CMD_NPC_GET_X = 0x2E,              /* push an inhabitant's x (tenths) */
    SCRIPT_CMD_NPC_GET_Z = 0x2F,              /* push an inhabitant's z (tenths) */
    SCRIPT_CMD_NPC_SET_FACING = 0x30,         /* turn an inhabitant to a facing */
    SCRIPT_CMD_NPC_FACE_PLAYER = 0x31,        /* turn an inhabitant to the player */
    SCRIPT_CMD_NPC_FACE_NPC = 0x32,           /* turn an inhabitant to another inhabitant */
    SCRIPT_CMD_NPC_KEEP_FACING_PLAYER = 0x33, /* keep an inhabitant turned toward the player */
    SCRIPT_CMD_NPC_KEEP_FACING = 0x34,        /* keep an inhabitant turned toward an actor */
    SCRIPT_CMD_NPC_STOP_FACING = 0x35,        /* no longer keep an inhabitant turned */
    SCRIPT_CMD_NPC_PLACE = 0x36,              /* place an inhabitant at (x, z) in tenths */
    SCRIPT_CMD_NPC_GET_FACING = 0x37,         /* push an inhabitant's facing */
    SCRIPT_CMD_NPC_SET_ANIMATION = 0x38,      /* play an animation on an inhabitant */
    /* push whether an inhabitant's animation is over; waits */
    SCRIPT_CMD_NPC_ANIMATION_DONE = 0x39,
    /* walk an inhabitant along x to an x in tenths at a pace (the player: bound_walk_to_x) */
    SCRIPT_CMD_NPC_WALK_X = 0x3A,
    /* walk an inhabitant along z to a z in tenths at a pace (the player: bound_walk_to_z) */
    SCRIPT_CMD_NPC_WALK_Z = 0x3B,
    /* as SCRIPT_CMD_NPC_WALK_X, without turning to face the way it walks */
    SCRIPT_CMD_NPC_WALK_X_KEEP_FACING = 0x3C,
    /* as SCRIPT_CMD_NPC_WALK_Z, without turning to face the way it walks */
    SCRIPT_CMD_NPC_WALK_Z_KEEP_FACING = 0x3D,
    /* push whether an inhabitant's (or the player's) walk is still under way; waits */
    SCRIPT_CMD_NPC_WALK_RUNNING = 0x3E,
    SCRIPT_CMD_NPC_WALK_FINISH = 0x3F,  /* finish an inhabitant's move */
    SCRIPT_CMD_NPC_WALK_STOP = 0x40,    /* reset an inhabitant's move */
    SCRIPT_CMD_NPC_DESPAWN = 0x41,      /* despawn an inhabitant; waits */
    SCRIPT_CMD_NPC_DESPAWN_ALL = 0x42,  /* despawn every inhabitant in use; waits */
    SCRIPT_CMD_NPC_SET_VISIBLE = 0x43,  /* show or hide an inhabitant */
    SCRIPT_CMD_NPC_EFFECT_SPAWN = 0x44, /* spawn an effect on an inhabitant; push its handle */
    SCRIPT_CMD_EFFECT_RELEASE = 0x45,   /* release an effect (its handle); waits */
    SCRIPT_CMD_EFFECT_ALIVE = 0x46,     /* push whether an effect is alive; waits */
    SCRIPT_CMD_EFFECT_SPAWN_XZ = 0x47,  /* spawn an effect at (x, z) in tenths; push its handle */
    /* spawn an effect at (x, y, z) in tenths; push its handle */
    SCRIPT_CMD_EFFECT_SPAWN_XYZ = 0x48,
    /* release an effect: the same code as SCRIPT_CMD_EFFECT_RELEASE (18 Script.bin chunks use this
     * one); waits */
    SCRIPT_CMD_EFFECT_RELEASE_2 = 0x49,
    /* push whether an effect is alive: the same code as SCRIPT_CMD_EFFECT_ALIVE (55 Script.bin
     * chunks use this one); waits */
    SCRIPT_CMD_EFFECT_ALIVE_2 = 0x4A,
    SCRIPT_CMD_EFFECT_SET_ALPHA = 0x4B, /* set an effect's alpha */
    SCRIPT_CMD_NPC_GET_HANDLE = 0x4C,   /* push an inhabitant's actor handle (0: the player's) */

    /* FieldScene::cmd_text: the talk text box: messages (a message bank and an entry), choices,
     * text slots, and item and fish stacks. */
    SCRIPT_CMD_TEXT_STOP = 0x4D, /* stop the text box; waits */
    /* show a message (bank, entry), typed (MSG_MODE_TYPED); waits */
    SCRIPT_CMD_TEXT_SHOW_TYPED = 0x4E,
    /* show a message, typed slowly (MSG_MODE_TYPED_SLOW); waits */
    SCRIPT_CMD_TEXT_SHOW_TYPED_SLOW = 0x4F,
    /* show a message, typed fast (MSG_MODE_TYPED_FAST); waits */
    SCRIPT_CMD_TEXT_SHOW_TYPED_FAST = 0x50,
    SCRIPT_CMD_TEXT_SHOW_INSTANT = 0x51, /* show a message, all at once (MSG_MODE_INSTANT); waits */
    SCRIPT_CMD_TEXT_CHOICES_2 = 0x52,    /* set two choices (a bank, then their entries); waits */
    SCRIPT_CMD_TEXT_CHOICES_3 = 0x53,    /* set three choices; waits */
    SCRIPT_CMD_TEXT_CHOICES_4 = 0x54,    /* set four choices; waits */
    SCRIPT_CMD_TEXT_CHOICES_5 = 0x55,    /* set five choices; waits */
    SCRIPT_CMD_TEXT_CHOICES_6 = 0x56,    /* set six choices; waits */
    /* show a message with two choices after it (mode 0); waits */
    SCRIPT_CMD_TEXT_SHOW_CHOICES_2 = 0x57,
    SCRIPT_CMD_TEXT_SHOW_CHOICES_3 = 0x58, /* show a message with three choices (mode 0); waits */
    SCRIPT_CMD_TEXT_SHOW_CHOICES_4 = 0x59, /* show a message with four choices (mode 0); waits */
    /* show a message with two choices, all the text at once; waits */
    SCRIPT_CMD_TEXT_SHOW_CHOICES_2_INSTANT = 0x5A,
    /* show a message with three choices, all the text at once; waits */
    SCRIPT_CMD_TEXT_SHOW_CHOICES_3_INSTANT = 0x5B,
    /* show a message with four choices, all the text at once; waits */
    SCRIPT_CMD_TEXT_SHOW_CHOICES_4_INSTANT = 0x5C,
    SCRIPT_CMD_TEXT_GET_CHOICE = 0x5D,       /* push the choice cursor */
    SCRIPT_CMD_TEXT_SHOW_WINDOW = 0x5E,      /* make the text window's frame sprite visible */
    SCRIPT_CMD_TEXT_SLOT_SET_STRING = 0x5F,  /* fill a text slot with a string */
    SCRIPT_CMD_TEXT_SLOT_SET_MESSAGE = 0x60, /* fill a text slot with a message (bank, entry) */
    /* fill a text slot with a number in the number font */
    SCRIPT_CMD_TEXT_SLOT_SET_NUMBER_FONT = 0x61,
    SCRIPT_CMD_TEXT_SLOT_SET_NUMBER = 0x62, /* fill a text slot with a number */
    SCRIPT_CMD_ITEM_GET_NAME = 0x63,        /* push an item's record, which starts with its name */
    /* push an item's shipping value for a quality, size and freshness */
    SCRIPT_CMD_ITEM_GET_SHIP_VALUE = 0x64,
    SCRIPT_CMD_ITEM_IS_SHIPPABLE = 0x65, /* push whether an item can be shipped */
    /* push whether an item can be thrown away (no Script.bin chunk uses it; two use
     * SCRIPT_CMD_ITEM_IS_DISCARDABLE_2) */
    SCRIPT_CMD_ITEM_IS_DISCARDABLE = 0x66,
    SCRIPT_CMD_FISH_GET_NAME = 0x67, /* push a fish's name */
    /* push the name of a fish of a size class (0..2: its middle size is a Fish (S) / (M) / (L); -1:
     * ITEM_CARP..ITEM_COELACANTH) that lives on a map (-1: any): not random but the day of the
     * month modulo their number picks one; an empty text when there is none */
    SCRIPT_CMD_FISH_PICK_BY_SIZE = 0x68,

    /* FieldScene::cmd_text_window: the text box's two face rows, the left (row 0: MsgCharacter's
     * face, name plate and hearts on the screen's left) and the right (row 1), and the window's
     * side. */
    /* place the character left of the text: a face, a name (NpcIds) and an expression */
    SCRIPT_CMD_TEXT_CHARACTER_PLACE_LEFT = 0x69,
    /* place the character right of the text: a face, a name and an expression */
    SCRIPT_CMD_TEXT_CHARACTER_PLACE_RIGHT = 0x6A,
    SCRIPT_CMD_TEXT_CHARACTER_NAME_LEFT = 0x6B,  /* set the left character's name (an inhabitant) */
    SCRIPT_CMD_TEXT_CHARACTER_NAME_RIGHT = 0x6C, /* set the right character's name */
    /* the window's side sprite on the left row's side (TextWindow::tail_side_set 0: 16 px left),
     * none when off */
    SCRIPT_CMD_TEXT_SELECT_WINDOW_LEFT = 0x6D,
    /* the window's side sprite on the right row's side (tail_side_set 1: 16 px right, mirrored),
     * none when off */
    SCRIPT_CMD_TEXT_SELECT_WINDOW_RIGHT = 0x6E,
    SCRIPT_CMD_TEXT_CHARACTER_EXPRESSION_LEFT = 0x6F,  /* set the left character's expression */
    SCRIPT_CMD_TEXT_CHARACTER_EXPRESSION_RIGHT = 0x70, /* set the right character's expression */
    /* show a face on the left (an inhabitant, an expression) */
    SCRIPT_CMD_TEXT_CHARACTER_FACE_LEFT = 0x71,
    SCRIPT_CMD_TEXT_CHARACTER_FACE_RIGHT = 0x72, /* show a face on the right */

    /* FieldScene::cmd_sound: music and sound effects. */
    SCRIPT_CMD_MUSIC_PLAY = 0x73, /* load and play a sequence */
    /* push the sequence that plays, then stop it, fading over a number of frames */
    SCRIPT_CMD_MUSIC_STOP = 0x74,
    SCRIPT_CMD_SOUND_PLAY = 0x75,        /* play a sound effect or a stream */
    SCRIPT_CMD_SOUND_NOP = 0x76,         /* does nothing */
    SCRIPT_CMD_MUSIC_GET_ID = 0x77,      /* push the field's music id */
    SCRIPT_CMD_MUSIC_GET_CURRENT = 0x78, /* push the sequence playing */

    /* FieldScene::cmd_ui_fade: the screen brightness fades and the color fades. */
    /* start a brightness fade (mode, step, screen: 0 the sub screen); skipped when the screen is
     * already at the mode's level (black, white or, for a fade from them, normal), and for the
     * sub screen while the petting minigame runs (ANIMAL_MINIGAME_PETTING) */
    SCRIPT_CMD_FADE_BRIGHTNESS = 0x79,
    /* push whether a screen's brightness fade is running; waits */
    SCRIPT_CMD_FADE_BRIGHTNESS_RUNNING = 0x7A,
    /* start a color fade over the field (ScriptFadeColor; speed) */
    SCRIPT_CMD_FADE_COLOR = 0x7B,
    SCRIPT_CMD_FADE_COLOR_RANGE = 0x7C,   /* a color fade between two alpha levels */
    SCRIPT_CMD_FADE_COLOR_RUNNING = 0x7D, /* push whether the color fade is still running; waits */

    /* FieldScene::cmd_item_query: the item catalog, the recipe journal and the script's placed
     * items. */
    /* push whether an item can be thrown away (as SCRIPT_CMD_ITEM_IS_DISCARDABLE) */
    SCRIPT_CMD_ITEM_IS_DISCARDABLE_2 = 0x7E,
    /* push whether an item can be eaten (drops an operand first) */
    SCRIPT_CMD_ITEM_IS_EDIBLE = 0x7F,
    SCRIPT_CMD_ITEM_IS_DISH = 0x80, /* push whether an item is a dish (drops an operand first) */
    /* push whether an item is an ore or a gem (ITEM_JUNK_ORE..the jewels before
     * ITEM_THE_SPRING_SUN) */
    SCRIPT_CMD_ITEM_IS_ORE = 0x81,
    /* push an item's stamina effect for a quality and freshness */
    SCRIPT_CMD_ITEM_GET_STAMINA = 0x82,
    SCRIPT_CMD_ITEM_GET_FULLNESS = 0x83,  /* push an item's fullness effect for a size */
    SCRIPT_CMD_RECIPE_LEARN = 0x84,       /* mark a recipe known */
    SCRIPT_CMD_RECIPE_KNOWN = 0x85,       /* push whether a recipe is known */
    SCRIPT_CMD_RECIPE_KNOWN_COUNT = 0x86, /* push the number of recipes known */
    SCRIPT_CMD_NPC_ITEM_REACTION = 0x87,  /* push an inhabitant's reaction mode to an item */
    /* place an item at (x, z) in tenths among the script's items; push it */
    SCRIPT_CMD_ITEM_PLACE = 0x88,
    /* hold an item at (x, y, z) in tenths among the script's items; push it */
    SCRIPT_CMD_ITEM_PLACE_XYZ = 0x89,
    SCRIPT_CMD_ITEM_REMOVE = 0x8A,     /* remove one of the script's items */
    SCRIPT_CMD_ITEM_REMOVE_ALL = 0x8B, /* clear the script's items */
    /* push whether an item is a dessert (ITEM_YAM_PUDDING..ITEM_CHOCOLATE_FONDUE, popcorn,
     * chocolate) */
    SCRIPT_CMD_ITEM_IS_SWEET = 0x8C,
    /* push a dish's category 0..5 (salads, soups, appetizers, mains, desserts, staples), or -1 */
    SCRIPT_CMD_ITEM_GET_DISH_CATEGORY = 0x8D,
    SCRIPT_CMD_ITEM_GET_EFFECT_SUM = 0x8E, /* push an item's stamina plus fullness effect */
    /* push the Wonderful the rancher points' last two digits pick
     * (ITEM_BLUE_WONDERFUL..ITEM_INDIGO_WONDERFUL, -1) */
    SCRIPT_CMD_WONDERFUL_BY_RANCHER_POINTS = 0x8F,
    SCRIPT_CMD_ITEM_GET_SELL_PRICE = 0x90, /* push an item's sell price */

    /* FieldScene::cmd_item_stack: the item stacks the game stores. A `container` operand is a
     * ContainerKind; an `index` is page * ITEM_SLOTS_PER_PAGE + slot (the slot alone in the
     * toolbar). SCRIPT_CMD_STACK_FIND takes -1 as any for each of quality, size and freshness;
     * the commands that count take it so only when all three are -1. */
    /* store a new stack (item, quality, size, freshness, count) in a container at an index */
    SCRIPT_CMD_STACK_STORE = 0x91,
    /* push the index of the first stack of an item in a container, or -1 */
    SCRIPT_CMD_STACK_FIND = 0x92,
    SCRIPT_CMD_STACK_CLEAR = 0x93, /* clear the stack at a container's index */
    /* store a new stack where it fits (container, item, quality, size, freshness, Wonderful
     * slots, count); push whether all of it did */
    SCRIPT_CMD_STACK_ADD = 0x94,
    /* push whether a container has room for a number of an item */
    SCRIPT_CMD_STACK_HAS_ROOM = 0x95,
    SCRIPT_CMD_STACK_ROOM = 0x96,       /* push a container's room for an item */
    SCRIPT_CMD_STACK_FREE_SLOTS = 0x97, /* push a container's free slots */
    SCRIPT_CMD_STACK_COUNT_ITEM = 0x98, /* push how many of an item a container holds */
    /* take a number of an item out of a container; push what is left to take */
    SCRIPT_CMD_STACK_TAKE = 0x99,
    SCRIPT_CMD_STACK_GET_ITEM = 0x9A,    /* push the item of the stack at a container's index */
    SCRIPT_CMD_STACK_GET_COUNT = 0x9B,   /* push the count of the stack at a container's index */
    SCRIPT_CMD_STACK_GET_QUALITY = 0x9C, /* push the quality of the stack at a container's index */
    SCRIPT_CMD_STACK_GET_SIZE = 0x9D,    /* push the size of the stack at a container's index */
    /* push the freshness of the stack at a container's index */
    SCRIPT_CMD_STACK_GET_FRESHNESS = 0x9E,
    /* push whether the stack at a container's index has a Wonderful counted */
    SCRIPT_CMD_STACK_HAS_WONDERFUL = 0x9F,
    /* push one Wonderful counter (0..6: red, blue, yellow, orange, indigo, green, purple) of the
     * stack at a container's index */
    SCRIPT_CMD_STACK_GET_WONDERFUL = 0xA0,

    /* FieldScene::cmd_money_shipping: the money and the shipping records. */
    SCRIPT_CMD_MONEY_GET = 0xA1, /* push the money */
    /* add to the money, booked in the day's ledger as income or expense (clamped to
     * 1,000,000,000) */
    SCRIPT_CMD_MONEY_ADD_LEDGER = 0xA2,
    SCRIPT_CMD_MONEY_ADD = 0xA3,           /* add to the money (clamped) */
    SCRIPT_CMD_MONEY_SET = 0xA4,           /* set the money (clamped) */
    SCRIPT_CMD_SHIPPING_ADD_INCOME = 0xA5, /* add to the pending shipping income */
    SCRIPT_CMD_SHIPPING_ADD_ITEM = 0xA6,   /* add to an item's shipping record */
    /* push whether an item's three shipped quality bytes sum below the given three */
    SCRIPT_CMD_SHIPPING_BEST_BELOW = 0xA7,
    SCRIPT_CMD_SHIPPING_BEST_SET = 0xA8, /* set an item's three shipped quality bytes */

    /* FieldScene::cmd_map: the map, entering and leaving it, and its doors. */
    SCRIPT_CMD_MAP_BUILD = 0xA9,  /* build a map's models */
    SCRIPT_CMD_MAP_CHANGE = 0xAA, /* change to a map; leave the scripted field mode; waits */
    SCRIPT_CMD_MAP_IS_NOT = 0xAB, /* push whether the map is not the given one; waits */
    /* leave the map: release its animals, effects, inhabitants, ground, objects and models
     * (drops an operand); waits */
    SCRIPT_CMD_MAP_LEAVE = 0xAC,
    /* enter the map: the weather, the inhabitants, the ground, the map objects and the animals;
     * waits */
    SCRIPT_CMD_MAP_ENTER = 0xAD,
    /* mark a full reload: SCRIPT_CMD_MAP_ENTER rebuilds what SCRIPT_CMD_MAP_LEAVE released;
     * waits */
    SCRIPT_CMD_MAP_FULL_RELOAD = 0xAE,
    SCRIPT_CMD_MAP_GET = 0xAF,          /* push the live map */
    SCRIPT_CMD_MAP_GET_PREVIOUS = 0xB0, /* push the map the player came from */
    SCRIPT_CMD_DOOR_PLAY = 0xB1,        /* play a door's animation; waits */
    SCRIPT_CMD_DOOR_PLAY_BACK = 0xB2,   /* play a door's animation backwards; waits */
    /* push whether a door animation plays (drops an operand); waits */
    SCRIPT_CMD_DOOR_PLAYING = 0xB3,
    SCRIPT_CMD_DOOR_IS_OPEN = 0xB4, /* push whether the door to a map is open now; waits */
    /* push the house's room map for its size (MAP_MY01_ROOM..MAP_MY04_ROOM) */
    SCRIPT_CMD_HOUSE_ROOM_MAP = 0xB5,
    /* set the festival whose decorations the map shows; waits */
    SCRIPT_CMD_MAP_SET_FESTIVAL_DECORATION = 0xB6,
    /* reset the ranch's ground and place its debris once on a new game (no save slot yet); waits */
    SCRIPT_CMD_NEW_GAME_GROUND_INIT = 0xB7,

    /* FieldScene::cmd_calendar: the calendar, the clock and the weather. */
    SCRIPT_CMD_WEATHER_TODAY = 0xB8,     /* push today's weather */
    SCRIPT_CMD_WEATHER_TOMORROW = 0xB9,  /* push tomorrow's weather */
    SCRIPT_CMD_WEATHER_YESTERDAY = 0xBA, /* push yesterday's weather */
    SCRIPT_CMD_DATE_GET_YEAR = 0xBB,     /* push the year (0: Year 1) */
    SCRIPT_CMD_DATE_GET_SEASON = 0xBC,   /* push the season */
    SCRIPT_CMD_DATE_GET_DAY = 0xBD,      /* push the day (0..29) */
    SCRIPT_CMD_CLOCK_GET_HOUR = 0xBE,    /* push the hour */
    SCRIPT_CMD_CLOCK_GET_MINUTE = 0xBF,  /* push the minute */
    SCRIPT_CMD_DATE_GET_WEEKDAY = 0xC0,  /* push the weekday */
    /* set the date and the time (year, season, day, hour, minute; the weekday follows) */
    SCRIPT_CMD_DATE_SET = 0xC1,
    SCRIPT_CMD_CLOCK_ADVANCE_TO = 0xC2, /* advance the clock to a time of day (through midnight) */
    SCRIPT_CMD_CLOCK_ADVANCE_BY = 0xC3, /* advance the clock by hours and minutes */
    SCRIPT_CMD_CLOCK_PAUSE = 0xC4,      /* pause or resume the clock */
    /* push festival_gathering_active: with STAT_FESTIVAL_ACTIVE set, whether today's festival is
     * one other than the two Thanksgivings, the Pumpkin Festival and Starry Night */
    SCRIPT_CMD_FESTIVAL_GATHERING_ACTIVE = 0xC5,
    /* push festival_any_active: with STAT_FESTIVAL_ACTIVE set, whether any festival is on today */
    SCRIPT_CMD_FESTIVAL_ANY_ACTIVE = 0xC6,
    /* push is_festival_date: whether today is one of the 22 festival days (STAT_FESTIVAL_ACTIVE not
     * read) */
    SCRIPT_CMD_IS_FESTIVAL_DATE = 0xC7,
    SCRIPT_CMD_WEATHER_EFFECT_START = 0xC8, /* start the falling rain or snow outside; waits */

    /* FieldScene::cmd_player_action: the player: its actor, actions, stamina and fullness, the held
     * item, the toolbar, names. */
    SCRIPT_CMD_PLAYER_SPAWN = 0xC9,      /* create the player */
    SCRIPT_CMD_PLAYER_RELEASE = 0xCA,    /* release the player; waits */
    SCRIPT_CMD_PLAYER_GET_HANDLE = 0xCB, /* push the player's handle */
    SCRIPT_CMD_PLAYER_EXISTS = 0xCC,     /* push whether the player exists */
    SCRIPT_CMD_PLAYER_PLACE = 0xCD,      /* place the player at (x, z) in tenths */
    SCRIPT_CMD_PLAYER_GET_X = 0xCE,      /* push the player's x (tenths) */
    SCRIPT_CMD_PLAYER_GET_Z = 0xCF,      /* push the player's z (tenths) */
    SCRIPT_CMD_PLAYER_SET_FACING = 0xD0, /* turn the player to a script facing 0..7; waits */
    SCRIPT_CMD_PLAYER_FACE_NPC = 0xD1,   /* turn the player toward an inhabitant */
    SCRIPT_CMD_PLAYER_ACTION = 0xD2,     /* queue a player action; waits */
    /* push whether an action of the player's is still in progress; waits */
    SCRIPT_CMD_PLAYER_ACTION_RUNNING = 0xD3,
    SCRIPT_CMD_STAMINA_GET = 0xD4, /* push the stamina */
    /* add an amount to the stamina, then set the stamina gauge again */
    SCRIPT_CMD_STAMINA_ADD = 0xD5,
    SCRIPT_CMD_FULLNESS_GET = 0xD6, /* push the fullness */
    /* add an amount to the fullness, then set the fullness gauge again */
    SCRIPT_CMD_FULLNESS_ADD = 0xD7,
    SCRIPT_CMD_PLAYER_INPUT_ENABLE = 0xD8,   /* let the player's input through; waits */
    SCRIPT_CMD_PLAYER_INPUT_DISABLE = 0xD9,  /* stop the player's input; waits */
    SCRIPT_CMD_PLAYER_COLLAPSE_CLEAR = 0xDA, /* clear the player's collapse */
    SCRIPT_CMD_PLAYER_SLEEP_CLEAR = 0xDB,    /* clear the player's sleep_started */
    /* push whether the player holds an item (drops an operand); waits */
    SCRIPT_CMD_PLAYER_HOLDING = 0xDC,
    SCRIPT_CMD_TOOL_GET_SELECTED = 0xDD, /* push the selected toolbar slot (-1: none) */
    SCRIPT_CMD_TOOL_SET_SELECTED = 0xDE, /* select a toolbar slot (-1: none) */
    SCRIPT_CMD_HELD_GET_ITEM = 0xDF,     /* push the held item (drops an operand); waits */
    SCRIPT_CMD_HELD_GET_QUALITY = 0xE0, /* push the held item's quality (drops an operand); waits */
    SCRIPT_CMD_HELD_GET_SIZE = 0xE1,    /* push the held item's size (drops an operand); waits */
    /* push the held item's freshness (drops an operand); waits */
    SCRIPT_CMD_HELD_GET_FRESHNESS = 0xE2,
    SCRIPT_CMD_HELD_GET_COUNT = 0xE3, /* push the held stack's count (drops an operand); waits */
    /* put away what the player holds and deselect the tool; waits */
    SCRIPT_CMD_HELD_PUT_AWAY = 0xE4,
    SCRIPT_CMD_PLAYER_ON_HORSEBACK = 0xE6, /* push whether the player rides the horse; waits */
    SCRIPT_CMD_PLAYER_GET_GENDER = 0xE7,   /* push the player's gender (1 a boy, 2 a girl) */
    SCRIPT_CMD_PLAYER_SET_NAME = 0xE8,     /* set the player's name */
    SCRIPT_CMD_PLAYER_GET_NAME = 0xE9,     /* push the player's name */
    SCRIPT_CMD_PLAYER_SET_NICKNAME = 0xEA, /* set the player's nickname */
    SCRIPT_CMD_RANCH_SET_NAME = 0xEB,      /* set the ranch's name */
    SCRIPT_CMD_ISLAND_SET_NAME = 0xEC,     /* set the island's name */
    SCRIPT_CMD_CHILD_GET_MODEL = 0xED,     /* push the child's model (0xD a boy, 0xE a girl) */
    SCRIPT_CMD_CHILD_SET_NAME = 0xEE,      /* set the child's name */
    SCRIPT_CMD_MODEL_NAME = 0xEF,          /* push a model's name (npc_name_format) */
    SCRIPT_CMD_TOOLBAR_HIDE = 0xF0,        /* hide the toolbar and stop the player's input */
    SCRIPT_CMD_TOOLBAR_SHOW = 0xF1,        /* show the toolbar and let the player's input through */
    SCRIPT_CMD_HELD_SHOW_ITEM = 0xF2, /* the player holds up an item (what it held is stashed) */
    SCRIPT_CMD_HELD_RESTORE = 0xF3,   /* give back the stashed held item */
    /* push whether the player's motion is still loading (its cells not built); waits */
    SCRIPT_CMD_PLAYER_MOTION_LOADING = 0xF4,
    /* take a number from the selected tool's stack (empty: put it away) */
    SCRIPT_CMD_TOOL_USE_UP = 0xF5,
    /* rebuild the toolbar's slots and reapply the accessories' effects; waits */
    SCRIPT_CMD_TOOLBAR_REFRESH = 0xF6,
    /* spawn an effect at the player at a height in whole units, not tenths; push its handle */
    SCRIPT_CMD_PLAYER_EFFECT_SPAWN = 0xF7,
    SCRIPT_CMD_PLAYER_EFFECT_RELEASE = 0xF8, /* release an effect; waits */
    SCRIPT_CMD_PLAYER_EFFECT_ALIVE = 0xF9,   /* push whether an effect is alive */
    /* put a stack in the player's hand (item, quality, size, freshness, count) */
    SCRIPT_CMD_HELD_SET = 0xFA,
    /* set the held item effect's stack (item, quality, size, freshness, count) */
    SCRIPT_CMD_HELD_EFFECT_SET_STACK = 0xFB,
    /* throw the held item toward (x, z) in tenths; push the selected toolbar slot; waits */
    SCRIPT_CMD_PLAYER_THROW_TO = 0xFC,
    /* put the held item in a toolbar slot (ACTION_TAKE_OUT); waits */
    SCRIPT_CMD_TOOLBAR_STORE_HELD = 0xFD,
    /* raise the held item and put it in a toolbar slot, equipped; waits */
    SCRIPT_CMD_TOOLBAR_STORE_HELD_RAISE = 0xFE,
    SCRIPT_CMD_PLAYER_ANIMAL_SERIAL = 0xFF,       /* push the serial of the player's animal */
    SCRIPT_CMD_PLAYER_HORSE_DISMOUNT_NOW = 0x100, /* take the player off the horse at once */
    SCRIPT_CMD_HELD_DOG_CLEAR = 0x101,            /* let go of the held dog; waits */

    /* FieldScene::cmd_fishing: fishing: the bite, the catch and the fish book. */
    /* arm the bite timer: the bite delay, then a give-up time 120..600 / (12 * time_scale) polls
     * later */
    SCRIPT_CMD_FISH_ARM_BITE = 0x102,
    SCRIPT_CMD_FISH_SET_MOTION = 0x103, /* load the selected tool's motion file (ACTION_EQUIP) */
    /* push whether there is water to fish in where the float lands (0: no map) */
    SCRIPT_CMD_FISH_WATER_AHEAD = 0x104,
    /* push the x of the point where the float lands (tenths) */
    SCRIPT_CMD_FISH_FLOAT_X = 0x105,
    /* push the z of the point where the float lands (tenths) */
    SCRIPT_CMD_FISH_FLOAT_Z = 0x106,
    /* push whether a toolbar button holding the fishing rod was pressed or touched */
    SCRIPT_CMD_FISH_ROD_BUTTON = 0x107,
    /* roll a catch for the polls waited in the reel window (weather bias + 60 %): the fish on the
     * line; waits */
    SCRIPT_CMD_FISH_ROLL_CATCH = 0x108,
    /* push whether a fish bites: 30 % once the bite delay is due, else the timer is re-armed with
     * a new delay; waits */
    SCRIPT_CMD_FISH_BITE_DUE = 0x109,
    SCRIPT_CMD_FISH_GIVE_UP_DUE = 0x10A,    /* push whether the give-up time is reached; waits */
    SCRIPT_CMD_PLAYER_UP_ALL_NIGHT = 0x10B, /* push whether the player has been up all night */
    SCRIPT_CMD_FISH_IS_KING = 0x10C,        /* push whether the catch is a King fish */
    SCRIPT_CMD_FISH_IS_FISH = 0x10D, /* push whether the catch is a fish (not a King, not junk) */
    SCRIPT_CMD_FISH_NEVER_CAUGHT = 0x10E,      /* push whether a fish was never caught */
    SCRIPT_CMD_FISH_IS_NEW_RECORD = 0x10F,     /* push whether a size beats a fish's best size */
    SCRIPT_CMD_FISH_SET_BEST_SIZE = 0x110,     /* set a fish's best size */
    SCRIPT_CMD_RUCKSACK_HAS_FREE_SLOT = 0x111, /* push whether the rucksack has a free slot */
    /* with room in the rucksack, put the catch in the player's hand; push whether there is */
    SCRIPT_CMD_FISH_CATCH_TO_RUCKSACK = 0x112,
    SCRIPT_CMD_FISH_CATCH_TO_TOOLBAR = 0x113, /* put the catch in the toolbar; push the result */
    SCRIPT_CMD_FISH_GET_INDEX = 0x114,        /* push the fish on the line */
    SCRIPT_CMD_FISH_GET_LENGTH = 0x115,       /* push its length */
    SCRIPT_CMD_FISH_BOOK_ADD = 0x116,         /* count the catch in the fish book */
    /* the stamina cost of the reel-in (ACTION_FISHING_REEL_IN_CATCH, a light action) */
    SCRIPT_CMD_FISH_STAMINA_COST = 0x117,
    /* take the Stamina lost by staying up at 00:00, 02:00, 04:00 and 06:00 */
    SCRIPT_CMD_PLAYER_NIGHT_STAMINA_DRAIN = 0x118,
    /* update the player's fullness drain (the clock caught up) */
    SCRIPT_CMD_PLAYER_FULLNESS_DRAIN = 0x119,
    SCRIPT_CMD_PLAYER_TOSS_IN_FRONT = 0x11A, /* the next toss drops in front of the player */

    /* FieldScene::cmd_camera: the script camera (FieldScene::camera). */
    SCRIPT_CMD_CAMERA_CREATE = 0x11B,     /* a new SceneCamera in its pool slot becomes the view */
    SCRIPT_CMD_CAMERA_SET_TARGET = 0x11C, /* make the camera follow an actor (its handle) */
    SCRIPT_CMD_CAMERA_CLEAR_TARGET = 0x11D, /* stop following */
    SCRIPT_CMD_CAMERA_PLACE = 0x11E,        /* place the camera at (x, z) in tenths */
    /* move the camera to (x, z) in tenths at a speed of percent / 100 units an update */
    SCRIPT_CMD_CAMERA_MOVE_TO = 0x11F,
    SCRIPT_CMD_CAMERA_MOVING = 0x120, /* push whether the camera is moving; waits */
    /* shake the camera (amplitude in tenths, speed percent, update count) */
    SCRIPT_CMD_CAMERA_SHAKE = 0x121,
    SCRIPT_CMD_CAMERA_SHAKING = 0x122, /* push whether the camera shakes; waits */
    /* end the shake and any move, looking at the shake's center */
    SCRIPT_CMD_CAMERA_STOP_SHAKE = 0x123,

    /* FieldScene::cmd_night: the night's day change (the sleep event, EVENT_SLEEP) and the
     * inhabitants' schedules. */
    /* the night's first step: the forage tables age a day, Ground is made where the map has
     * none (else its tables are released), the day's watering pass, and Player::night_sleep_apply
     * (it advances the date only when it is still the day of the last sleep: the collapse, script
     * 886, runs this and SCRIPT_CMD_NIGHT_NEW_DAY after the game's own day change, so after a
     * collapse past midnight the day that has begun is slept through) */
    SCRIPT_CMD_NIGHT_GROUND_WEATHER = 0x124,
    /* the night's second step: the season ledgers (on a season's first day), the daily stats,
     * relationships, forage, the ground's growth pass; Ground's pool released, the shop
     * unlocks from the building schedule */
    SCRIPT_CMD_NIGHT_NEW_DAY = 0x125,
    SCRIPT_CMD_NPC_RELOAD_ALL = 0x126, /* reload every inhabitant's schedule */
    SCRIPT_CMD_NPC_RELOAD = 0x127,     /* reload one inhabitant's schedule */

    /* FieldScene::cmd_inhabitant_record: the inhabitants' records and their talk state. An
     * inhabitant is given as an NpcId (one of its models counts as the character). The setters,
     * but SCRIPT_CMD_INHABITANT_SET_STATE, skip an inhabitant who is not present
     * (force_record_write would lift that, but nothing sets it). */
    /* push an inhabitant's friendship points */
    SCRIPT_CMD_INHABITANT_GET_FRIENDSHIP = 0x128,
    /* add to an inhabitant's friendship points (an inhabitant not present only with
     * force_record_write) */
    SCRIPT_CMD_INHABITANT_ADD_FRIENDSHIP = 0x129,
    SCRIPT_CMD_INHABITANT_SET_FRIENDSHIP = 0x12A, /* set an inhabitant's friendship points */
    /* push how many inhabitants in use have come to the island */
    SCRIPT_CMD_INHABITANT_COUNT_ARRIVED = 0x12B,
    SCRIPT_CMD_RESIDENTS_AND_FAMILY_COME =
        0x12C, /* push whether every resident, the other main character and the child have come */
    SCRIPT_CMD_RESIDENTS_ALL_COME = 0x12D,     /* push whether every resident has come */
    SCRIPT_CMD_VISITORS_ALL_COME = 0x12E,      /* push whether every visitor has come */
    SCRIPT_CMD_INHABITANT_GET_NEGLECT = 0x12F, /* push an inhabitant's neglect count */
    /* push the days since the player last talked to an inhabitant */
    SCRIPT_CMD_INHABITANT_GET_DAYS_SINCE_CONTACT = 0x130,
    SCRIPT_CMD_INHABITANT_MET = 0x131,     /* push whether the player has met an inhabitant */
    SCRIPT_CMD_INHABITANT_SET_MET = 0x132, /* mark an inhabitant met */
    SCRIPT_CMD_INHABITANT_GET_DAYS_ON_ISLAND = 0x133, /* push an inhabitant's days on the island */
    /* mark an inhabitant talked to today and here, met, contact today */
    SCRIPT_CMD_INHABITANT_SET_TALKED = 0x134,
    /* push whether the player talked to an inhabitant today */
    SCRIPT_CMD_INHABITANT_TALKED_TODAY = 0x135,
    /* push whether the player talked to an inhabitant here */
    SCRIPT_CMD_INHABITANT_TALKED_HERE = 0x136,
    SCRIPT_CMD_INHABITANT_GIFT_TODAY = 0x137,     /* push whether an inhabitant got a gift today */
    SCRIPT_CMD_INHABITANT_SET_GIFT_TODAY = 0x138, /* mark an inhabitant's gift today */
    SCRIPT_CMD_INHABITANT_CLEAR_GIFT_TODAY = 0x139, /* clear an inhabitant's gift today */
    /* push an inhabitant's presence state (InhabitantState) */
    SCRIPT_CMD_INHABITANT_GET_STATE = 0x13A,
    SCRIPT_CMD_INHABITANT_SET_STATE = 0x13B,        /* set an inhabitant's presence state */
    SCRIPT_CMD_INHABITANT_ENGAGEMENT_STATE = 0x13C, /* push an inhabitant's engagement state */
    SCRIPT_CMD_INHABITANT_MARRIAGE_STATE = 0x13D,   /* push an inhabitant's marriage state */
    SCRIPT_CMD_NPC_IS_LIVE = 0x13E,                 /* push whether an inhabitant is in the scene */
    SCRIPT_CMD_NPC_SCHEDULED_MAP = 0x13F, /* push the map an inhabitant's schedule puts it on now */
    SCRIPT_CMD_NPC_BEGIN_TALKING = 0x140, /* a live inhabitant starts talking */
    SCRIPT_CMD_NPC_RECORD_TALK = 0x141,   /* count a talk with a live inhabitant */
    /* a live inhabitant starts a gift talk (ended by NPC_MARK_GIFT) */
    SCRIPT_CMD_NPC_BEGIN_GIFT_TALK = 0x142,
    SCRIPT_CMD_NPC_MARK_GIFT = 0x143, /* mark a live inhabitant's gift (given or not) */
    /* push the days the wife has been expecting (STAT_DAYS_EXPECTING) */
    SCRIPT_CMD_PREGNANCY_DAYS = 0x144,
    SCRIPT_CMD_CHILD_GROWTH_DAYS = 0x145, /* push the child's growth days */
    /* push whether today is an inhabitant's birthday (NPC_PLAYER: the player's; NPC_NONE: no) */
    SCRIPT_CMD_INHABITANT_BIRTHDAY_TODAY = 0x146,
    /* push whether the player holds the Blue Feather (drops an operand) */
    SCRIPT_CMD_PLAYER_HOLDS_BLUE_FEATHER = 0x147,
    /* push the message bank of a person's lines (-1: none) */
    SCRIPT_CMD_NPC_MESSAGE_BANK = 0x148,

    /* FieldScene::cmd_animals: the script's animal actors (by actor slot) and the farm
     * animals' records (by record index). */
    /* place an animal (AnimalType, x, z in tenths, facing) among the script's animal actors; once
     * released it idles by itself; push its slot */
    SCRIPT_CMD_ACTOR_CREATE = 0x149,
    SCRIPT_CMD_ACTOR_RELEASE = 0x14A, /* release an actor slot */
    /* place an animal (AnimalType, x, z in tenths, facing) that only does what the script says;
     * push its slot */
    SCRIPT_CMD_ACTOR_CREATE_STILL = 0x14B,
    SCRIPT_CMD_ACTOR_GET_X = 0x14C,      /* push an actor's x (tenths) */
    SCRIPT_CMD_ACTOR_GET_Z = 0x14D,      /* push an actor's z (tenths) */
    SCRIPT_CMD_ACTOR_SET_FACING = 0x14E, /* set an actor's facing */
    /* turn an actor to the player (NPC_PLAYER) or to an inhabitant */
    SCRIPT_CMD_ACTOR_FACE = 0x14F,
    SCRIPT_CMD_ACTOR_SET_TYPE = 0x150,     /* set an actor's AnimalType */
    SCRIPT_CMD_ACTOR_SET_POSITION = 0x151, /* move an actor to (x, z) in tenths */
    /* push 0 (drops an operand); no Script.bin chunk uses it */
    SCRIPT_CMD_ACTOR_NOP_PUSH_0 = 0x152,
    SCRIPT_CMD_ACTOR_SET_POSE = 0x153, /* set an actor's pose 0..8 */
    /* walk an actor to an x in tenths at a speed (0: 0.15, 1: 0.5, else 0.1); waits */
    SCRIPT_CMD_ACTOR_WALK_X = 0x154,
    SCRIPT_CMD_ACTOR_WALK_Z = 0x155,       /* walk an actor to a z in tenths at a speed; waits */
    SCRIPT_CMD_ACTOR_STEP_PENDING = 0x156, /* push whether an actor's step is pending; waits */
    SCRIPT_CMD_ACTOR_DESPAWN = 0x157,      /* despawn an actor (its slot) */
    SCRIPT_CMD_ACTOR_ICON_SHOW = 0x158,    /* show an icon over an actor (slot, icon, endless) */
    SCRIPT_CMD_ACTOR_ICON_CLEAR = 0x159,   /* take away the icon over an actor */
    SCRIPT_CMD_ACTOR_ICON_SHOWING = 0x15A, /* push whether an actor's icon still shows; waits */
    SCRIPT_CMD_ACTOR_PUSH_0 = 0x15B,       /* push 0; no Script.bin chunk uses it */
    SCRIPT_CMD_ACTOR_GET_SERIAL = 0x15C,   /* push the index of an actor's animal record */
    /* push an inhabitant's gift reaction to an animal (ITEM_DOG, ITEM_CHICK, ITEM_CHICKEN) */
    SCRIPT_CMD_NPC_ANIMAL_GIFT_REACTION = 0x15D,
    /* mark an animal at a festival and move it to the festival's map */
    SCRIPT_CMD_ANIMAL_SEND_TO_FESTIVAL = 0x15E,
    SCRIPT_CMD_ANIMAL_FIND_AT_FESTIVAL = 0x15F, /* push the first animal at a festival (-1: none) */
    SCRIPT_CMD_ANIMAL_CLEAR_FESTIVAL = 0x160,   /* clear the festival mark on every animal */
    /* add an animal (name, type, friendship points); push its index */
    SCRIPT_CMD_ANIMAL_ADD = 0x161,
    SCRIPT_CMD_ANIMAL_FREE = 0x162,          /* free an animal record */
    SCRIPT_CMD_ANIMAL_GET_NAME = 0x163,      /* push an animal's name */
    SCRIPT_CMD_ANIMAL_RAISE_AWARD = 0x164,   /* raise an animal's award level */
    SCRIPT_CMD_ANIMAL_AWARDS_RECORD = 0x165, /* count an animal award in the records */
    SCRIPT_CMD_ANIMAL_GET_AWARD = 0x166,     /* push an animal's award level */
    /* push an animal's class title (-1 without an award) */
    SCRIPT_CMD_ANIMAL_GET_CLASS_TITLE = 0x167,
    SCRIPT_CMD_ANIMAL_GET_TYPE = 0x168,          /* push an animal's type */
    SCRIPT_CMD_ANIMAL_FIND_DOG = 0x169,          /* push the dog's record (-1: none) */
    SCRIPT_CMD_ANIMAL_FIND_HORSE = 0x16A,        /* push the horse's record (-1: none) */
    SCRIPT_CMD_ANIMAL_PRODUCT_QUALITY = 0x16B,   /* push an animal's product quality */
    SCRIPT_CMD_ANIMAL_PRODUCT_SIZE = 0x16C,      /* push an animal's product size */
    SCRIPT_CMD_ANIMAL_PRODUCT_FRESHNESS = 0x16D, /* push an animal's product freshness */
    /* add friendship points to an animal (a gain of 1..9 counts a petting in the records) */
    SCRIPT_CMD_ANIMAL_ADD_FRIENDSHIP = 0x16E,
    SCRIPT_CMD_ANIMAL_GET_FRIENDSHIP = 0x16F, /* push an animal's friendship points */
    SCRIPT_CMD_ANIMAL_ADD_STRESS = 0x170,     /* add stress to an animal (its record, the amount) */
    SCRIPT_CMD_ANIMAL_GET_STRESS = 0x171,     /* push an animal's stress (0 for the dog) */
    SCRIPT_CMD_ANIMAL_SET_CONDITION = 0x172,  /* set an animal's condition */
    SCRIPT_CMD_ANIMAL_RESET_STATUS = 0x173,   /* reset an animal's status */
    SCRIPT_CMD_ANIMAL_GET_CONDITION = 0x174,  /* push an animal's condition */
    SCRIPT_CMD_ANIMAL_IS_SICK = 0x175,        /* push whether an animal is sick */
    /* set an AnimalMark on an animal (setting ANIMAL_MARK_BRUSHED counts in the records) */
    SCRIPT_CMD_ANIMAL_SET_MARK = 0x176,
    /* clear an AnimalMark (clearing ANIMAL_MARK_PRODUCT_READY counts in the records) */
    SCRIPT_CMD_ANIMAL_CLEAR_MARK = 0x177,
    SCRIPT_CMD_ANIMAL_GET_MARK = 0x178,          /* push an AnimalMark */
    SCRIPT_CMD_ANIMAL_COUNTER_INCREMENT = 0x179, /* increment one of an animal's counters */
    SCRIPT_CMD_ANIMAL_GET_COUNTER = 0x17A,       /* push one of an animal's counters */
    SCRIPT_CMD_ANIMAL_SET_COUNTER = 0x17B,       /* set one of an animal's counters */
    SCRIPT_CMD_ANIMAL_SET_MAP = 0x17C,           /* move an animal to a map (no longer held) */
    SCRIPT_CMD_ANIMAL_GET_MAP = 0x17D,           /* push an animal's map (0 for record -1) */
    SCRIPT_CMD_ANIMAL_SET_POSITION = 0x17E,      /* set an animal's position (x, z in tenths) */
    SCRIPT_CMD_ANIMAL_TYPE_PRESENT = 0x17F,      /* push whether an animal of a type is kept */
    SCRIPT_CMD_ANIMAL_COUNT_TYPE = 0x180,        /* push how many animals of a type are kept */
    SCRIPT_CMD_ANIMAL_COUNT_PREGNANT = 0x181,    /* push how many animals are pregnant */
    /* push whether the birthing pen of a game stat is used */
    SCRIPT_CMD_IS_BIRTHING_PEN_TAKEN = 0x182,
    /* mark every animal on a map to be placed again, then move the Ranch's animals standing in the
     * site of the building the game stat names to the site's bottom edge (the case falls through to
     * SCRIPT_CMD_ANIMAL_LEAVE_BUILDING_SITE, which pops the stat). Its one caller,
     * EVENT_CONSTRUCTION_DONE (Script.bin 442), pushes only the map, 24 times (the barn and coop
     * rooms, maps 43..48), each on an empty stack: the second pop reads entries[-1], the word
     * before the stack's entries, which names no building, so nothing moves; the drop after it pops
     * the empty stack, which keeps its depth at 0 */
    SCRIPT_CMD_ANIMAL_RESPAWN_MAP = 0x183,
    /* move the Ranch's animals standing on the site of the building the game stat names (the
     * building work just done) to the site's bottom edge */
    SCRIPT_CMD_ANIMAL_LEAVE_BUILDING_SITE = 0x184,
    SCRIPT_CMD_ACTOR_COUNT = 0x185, /* push how many actor slots hold an actor */
    /* the animals' day change: the world tick, the wild dog disarmed, the incubators' nights;
     * no animal is asleep any more */
    SCRIPT_CMD_ANIMAL_DAY_CHANGE = 0x186,
    /* push whether a morning group (0 the illness deaths, 1 old age, 2 the births) holds any
     * record */
    SCRIPT_CMD_ANIMAL_GROUP_ANY = 0x187,
    SCRIPT_CMD_ANIMAL_GROUP_SLOT_USED = 0x188, /* push whether a group's slot holds a record */
    SCRIPT_CMD_ANIMAL_GROUP_SET_TYPE = 0x189,  /* set the type of a group slot's record */
    SCRIPT_CMD_ANIMAL_GROUP_GET_TYPE = 0x18A,  /* push the type of a group slot's record */
    SCRIPT_CMD_ANIMAL_GROUP_GET_NAME = 0x18B,  /* push the name of a group slot's record */
    /* push the friendship points of a group slot's animal */
    SCRIPT_CMD_ANIMAL_GROUP_GET_FRIENDSHIP = 0x18C,
    SCRIPT_CMD_ANIMAL_GROUP_FREE = 0x18D, /* free a group's records */
    /* the births (SCRIPT_ANIMAL_GROUP_BIRTH): clear the mothers' ANIMAL_MARK_PREGNANT and
     * ANIMAL_COUNTER_WAIT_DAYS; a pregnant cow is an ANIMAL_COW again, any other an ANIMAL_SHEEP */
    SCRIPT_CMD_ANIMAL_BIRTHS_DONE = 0x18E,
    /* push whether an incubator's egg is due (3 nights or more) */
    SCRIPT_CMD_INCUBATOR_EGG_DUE = 0x18F,
    SCRIPT_CMD_ANIMAL_GROUPS_CLEAR = 0x190,    /* clear the three morning groups */
    SCRIPT_CMD_MINIGAME_EXIT_PROGRESS = 0x191, /* push the minigame's progress at its end */
    SCRIPT_CMD_ANIMAL_TOOL_SWEEP = 0x192,     /* push the last Milker / Clipper scan's sweep flag */
    SCRIPT_CMD_ANIMAL_MINIGAME_CLEAR = 0x193, /* no minigame is active any more */

    /* FieldScene::cmd_game_stat: the game stats, the event queues, the marriage and the child. */
    SCRIPT_CMD_STAT_SET = 0x194, /* set a game stat */
    SCRIPT_CMD_STAT_GET = 0x195, /* push a game stat */
    /* add to a game stat (a negative amount subtracts, floored at 0) */
    SCRIPT_CMD_STAT_ADD = 0x196,
    /* add an event to the morning events, which the sleep event's script takes one by one (no
     * duplicates) */
    SCRIPT_CMD_MORNING_EVENT_ADD = 0x197,
    SCRIPT_CMD_MORNING_EVENT_POP = 0x198,    /* push and remove the first morning event */
    SCRIPT_CMD_MORNING_EVENT_PEEK = 0x199,   /* push the first morning event */
    SCRIPT_CMD_MORNING_EVENTS_EMPTY = 0x19A, /* push whether no morning event is left */
    /* add a pending event with two arguments, which the field starts once no script runs (no
     * duplicates) */
    SCRIPT_CMD_PENDING_EVENT_ADD = 0x19B,
    /* the wedding: married, the spouse and their HEART_MARRIED flag, the wedding date, STAT_FIANCE
     * cleared, STAT_CHILD_IS_GIRL drawn, STAT_RANCHER_POINTS + 500 */
    SCRIPT_CMD_WEDDING = 0x19C,
    /* the pregnancy: expecting, its days from 0, STAT_RANCHER_POINTS + 100 */
    SCRIPT_CMD_PREGNANCY = 0x19D,
    /* the child's birth: its birthday and record, STAT_RANCHER_POINTS + 1000 */
    SCRIPT_CMD_CHILD_BIRTH = 0x19E,
    SCRIPT_CMD_ANNIVERSARY_SEEN = 0x19F, /* the anniversary event seen, STAT_RANCHER_POINTS + 100 */
    /* the player's birthday event seen (and the spouse's on a shared birthday), + 100 */
    SCRIPT_CMD_PLAYER_BIRTHDAY_SEEN = 0x1A0,
    SCRIPT_CMD_SPOUSE_BIRTHDAY_SEEN = 0x1A1, /* the spouse's birthday event seen, + 100 */
    SCRIPT_CMD_CHILD_BIRTHDAY_SEEN = 0x1A2,  /* the child's birthday event seen, + 100 */
    SCRIPT_CMD_CHILD_CRAWLING_SEEN = 0x1A3,  /* the child's crawling event seen, + 100 */
    SCRIPT_CMD_CHILD_WALK_SEEN = 0x1A4,      /* the child's walking event seen, + 100 */
    /* an inhabitant comes to the island: present, days without contact and neglect 0, days on
     * the island 1 */
    SCRIPT_CMD_INHABITANT_ARRIVE = 0x1A5,
    SCRIPT_CMD_INHABITANT_LEAVE = 0x1A6, /* an inhabitant leaves the island for 30 nights */
    /* an inhabitant comes back: present again, its contact and neglect reset */
    SCRIPT_CMD_INHABITANT_RETURN = 0x1A7,
    /* push whether the engagement's days reached their maximum; no Script.bin chunk uses it */
    SCRIPT_CMD_ENGAGEMENT_DUE = 0x1A8,
    SCRIPT_CMD_ANNIVERSARY_TODAY = 0x1A9, /* push whether today is the wedding anniversary */
    SCRIPT_CMD_INHABITANT_PRESENCE_UPDATE = 0x1AA, /* refresh every inhabitant's presence */
    /* reload every inhabitant and the buildings' shop stats */
    SCRIPT_CMD_INHABITANT_RELOAD_ALL = 0x1AB,
    /* check the shipping milestones (a rank starts its event at once); waits */
    SCRIPT_CMD_SHIPPING_MILESTONE = 0x1AC,
    /* check the thrown-item milestone; waits; no Script.bin chunk uses it */
    SCRIPT_CMD_THROWN_ITEM_MILESTONE = 0x1AD,
    SCRIPT_CMD_FESTIVAL_POINTS_ADD = 0x1AE, /* add to the records' festival points */

    /* FieldScene::cmd_scene_request: the scene request: a screen opened over the field. */
    /* begin a scene request (a screen over the field); waits */
    SCRIPT_CMD_SCENE_REQUEST_BEGIN = 0x1AF,
    /* submit a sub-event scene request (screen, argument); waits */
    SCRIPT_CMD_SCENE_REQUEST_SUBMIT = 0x1B0,
    /* push whether the requested screen is not ready yet; waits */
    SCRIPT_CMD_SCENE_REQUEST_PENDING = 0x1B1,
    /* keep the SubEvent card's page and title as the committed ones */
    SCRIPT_CMD_SCENE_REQUEST_COMMIT = 0x1B2,

    /* FieldScene::cmd_screens: the screen the scene request built: the assets book, the name and
     * birthday inputs, the suteki box, the staff roll and the shop. */
    SCRIPT_CMD_ASSETS_BOOK_ROW = 0x1B3,     /* the assets book (ShisanMain): push the row index */
    SCRIPT_CMD_ASSETS_BOOK_REQUEST = 0x1B4, /* push the assets book's request; waits */
    SCRIPT_CMD_ASSETS_BOOK_RELEASE_PAGE = 0x1B5, /* release the assets book's page; waits */
    /* the name input (InputScreen): push whether it is done; waits */
    SCRIPT_CMD_NAME_ENTRY_DONE = 0x1B6,
    SCRIPT_CMD_NAME_ENTRY_TEXT = 0x1B7, /* push the text typed */
    /* restart the name input: free the text, back to entry */
    SCRIPT_CMD_NAME_ENTRY_RESTART = 0x1B8,
    /* the birthday input (InputBirthday): push whether it is done; waits */
    SCRIPT_CMD_BIRTHDAY_ENTRY_DONE = 0x1B9,
    SCRIPT_CMD_BIRTHDAY_ENTRY_SEASON = 0x1BA, /* push the season chosen */
    SCRIPT_CMD_BIRTHDAY_ENTRY_DAY = 0x1BB,    /* push the day chosen */
    /* take the date again: clear done, enable the input */
    SCRIPT_CMD_BIRTHDAY_ENTRY_RESTART = 0x1BC,
    SCRIPT_CMD_SUTEKI_BOX_STATE = 0x1BD, /* the suteki box (BoxSuteki): push its state; waits */
    /* push whether a Hammer in the toolbar or the rucksack has a Yellow Wonderful counted */
    SCRIPT_CMD_HAMMER_HAS_YELLOW = 0x1BE,
    SCRIPT_CMD_STAFFROLL_DONE = 0x1BF, /* the staff roll: push whether it is done; waits */
    /* the shop (ShopMain): show or hide the quantity window's texts */
    SCRIPT_CMD_SHOP_SET_QUANTITY_VISIBLE = 0x1C1,
    SCRIPT_CMD_SHOP_SET_ENLARGE_VISIBLE = 0x1C2, /* show or hide the enlargement rows */
    /* dim the screen behind the enlargement rows, or stop */
    SCRIPT_CMD_SHOP_SET_BACKGROUND_DIM = 0x1C3,
    SCRIPT_CMD_SHOP_SET_FIRST_ROW = 0x1C4,    /* scroll the list to a first row */
    SCRIPT_CMD_SHOP_SET_ROWS_VISIBLE = 0x1C5, /* show or hide the list's rows */
    SCRIPT_CMD_SHOP_GET_FIRST_ROW = 0x1C6,    /* push the first row shown */
    SCRIPT_CMD_SHOP_READY = 0x1C7,            /* push whether the shop is ready; waits */
    /* open the quantity dialog (stock line, item, limit) */
    SCRIPT_CMD_SHOP_QUANTITY_DIALOG = 0x1C8,
    SCRIPT_CMD_SHOP_MONEY_DISPLAY = 0x1C9, /* redraw the shop's money display */
    /* drop the selected row, empty the upper screen's panel, go to the panel mode */
    SCRIPT_CMD_SHOP_SELECTION_CANCEL = 0x1CB,
    /* show the quantity dialog's Buy, Cancel and arrow buttons unpressed */
    SCRIPT_CMD_SHOP_QUANTITY_BUTTONS_RELEASE = 0x1CC,
    SCRIPT_CMD_SHOP_ENLARGE_SELECTION_CANCEL = 0x1CD, /* drop the selected enlargement row */
    SCRIPT_CMD_SHOP_SET_MODE = 0x1CE,                 /* set the shop's mode */
    SCRIPT_CMD_SHOP_SET_LIST_RESULT = 0x1CF,          /* set the list's button result */
    SCRIPT_CMD_SHOP_SET_QUANTITY_RESULT = 0x1D0,      /* set the quantity dialog's result */
    SCRIPT_CMD_SHOP_SET_ENLARGE_RESULT = 0x1D1,       /* set the enlargement rows' result */
    SCRIPT_CMD_SHOP_GET_LIST_RESULT = 0x1D2,          /* push the list's button result; waits */
    SCRIPT_CMD_SHOP_GET_QUANTITY_RESULT = 0x1D3,      /* push the quantity dialog's result; waits */
    SCRIPT_CMD_SHOP_GET_ENLARGE_RESULT = 0x1D4,       /* push the enlargement rows' result; waits */
    SCRIPT_CMD_SHOP_BUILD_ROWS = 0x1D5,               /* build the list's rows */
    /* build the page of enlargement rows for a stock line */
    SCRIPT_CMD_SHOP_BUILD_ENLARGE_PAGE = 0x1D6,
    SCRIPT_CMD_SHOP_SELECTED_STOCK_INDEX = 0x1D7, /* push the selected row's stock line */
    SCRIPT_CMD_SHOP_SELECTED_NAME = 0x1D8,        /* push the selected row's name */
    SCRIPT_CMD_SHOP_ENLARGE_INDEX = 0x1D9,        /* push the enlargement row's index */
    SCRIPT_CMD_SHOP_SELECTED_ITEM = 0x1DA,        /* push the selected row's item */
    SCRIPT_CMD_SHOP_SELECTED_QUALITY = 0x1DB,     /* push the selected row's quality */
    SCRIPT_CMD_SHOP_SELECTED_SIZE = 0x1DC,        /* push the selected row's size */
    SCRIPT_CMD_SHOP_SELECTED_FRESHNESS = 0x1DD,   /* push the selected row's freshness */
    SCRIPT_CMD_SHOP_SELECTED_WONDERFUL = 0x1DE,   /* push the selected row's Wonderful slots */
    /* push one of the selected row's values (column 0..2) */
    SCRIPT_CMD_SHOP_SELECTED_VALUE = 0x1DF,
    SCRIPT_CMD_SHOP_STOCK_PRICE = 0x1E0,    /* push a stock row's price */
    SCRIPT_CMD_SHOP_STOCK_CATEGORY = 0x1E1, /* push a stock row's category */
    SCRIPT_CMD_SHOP_GET_QUANTITY = 0x1E2,   /* push the quantity */
    SCRIPT_CMD_SHOP_GET_TOTAL = 0x1E3,      /* push the total price */
    /* push how much material the enlargement row takes */
    SCRIPT_CMD_SHOP_ENLARGE_MATERIAL_COUNT = 0x1E4,
    /* push one of the enlargement row's values (column 0..4) */
    SCRIPT_CMD_SHOP_ENLARGE_VALUE = 0x1E5,
    /* show a storage piece's Change Material line in the upper screen's panel (material, level) */
    SCRIPT_CMD_SHOP_SHOW_MATERIAL_ORDER = 0x1E6,
    SCRIPT_CMD_SHOP_GET_MODE = 0x1E7, /* push the shop's mode; waits */

    /* FieldScene::cmd_properties: the props (Properties: up to four 2D props) and the mine floor's
     * entry cell. */
    SCRIPT_CMD_PROP_ADD = 0x1E8,          /* add a prop (kind, x, y, z in tenths); push its index */
    SCRIPT_CMD_PROP_REMOVE = 0x1E9,       /* remove a prop (the index PROP_ADD pushed) */
    SCRIPT_CMD_PROP_SET_POSITION = 0x1EA, /* move a prop to (x, y, z) in tenths */
    SCRIPT_CMD_PROP_SET_VISIBLE = 0x1EB,  /* show or hide a prop */
    SCRIPT_CMD_PROP_MOVE_X = 0x1EC, /* send a prop toward an x in tenths, its z kept (speed mode) */
    SCRIPT_CMD_PROP_MOVE_Z = 0x1ED, /* send a prop toward a z in tenths, its x kept (speed mode) */
    SCRIPT_CMD_PROP_MOVE_XZ = 0x1EE, /* send a prop toward (x, z) in tenths (speed mode) */
    SCRIPT_CMD_PROP_MOVING = 0x1EF,  /* push whether a prop is still moving; waits */
    SCRIPT_CMD_MINE_ENTRY_X = 0x1FA, /* push the mine floor's entry cell x (tenths) */
    SCRIPT_CMD_MINE_ENTRY_Z = 0x1FB, /* push the mine floor's entry cell z (tenths) */

    /* FieldScene::cmd_animation: the animations of the map's objects: makers, bins, boxes, a
     * door. */
    /* push the bed zone under the player (Map3d::bed_zone_at: 1 be01, 0 be00, -1 none; 0 with no
     * map) */
    SCRIPT_CMD_BED_ZONE_AT_PLAYER = 0x1F0,
    /* play a building's animation (ScriptMapObjectAnim, play: 1 plays it once from the start and
     * holds the end, 0 stops it where it is) */
    SCRIPT_CMD_MAP_OBJECT_ANIM_PLAY = 0x1F1,
    SCRIPT_CMD_MAP_OBJECT_ANIM_STOP = 0x1F2, /* stop a building's animation */

    /* FieldScene::cmd_ranking: the script player's list and its priority ranking. */
    SCRIPT_CMD_LIST_ADD = 0x1F3, /* append an entry to the list (word, value, tag) */
    /* insert a character with a priority into the ranking, highest first */
    SCRIPT_CMD_RANKING_INSERT = 0x1F4,
    SCRIPT_CMD_RANKING_COUNT = 0x1F5,   /* push the ranking's count */
    SCRIPT_CMD_RANKING_GET_NPC = 0x1F6, /* push the character at a ranking position */
    SCRIPT_CMD_LIST_GET_WORD = 0x1F7,   /* push a list entry's word */
    SCRIPT_CMD_LIST_GET_VALUE = 0x1F8,  /* push a list entry's value */
    SCRIPT_CMD_LIST_GET_TAG = 0x1F9,    /* push a list entry's tag */

    /* FieldScene::cmd_exit: leaving the field for another world scene. */
    /* leave the field for the Wi-Fi game scene; ends the script */
    SCRIPT_CMD_EXIT_TO_WIFI_GAME = 0x1FC,
    /* leave the field for the minigame stages (MinigameScene); ends the script */
    SCRIPT_CMD_EXIT_TO_MINIGAME = 0x1FD,
    SCRIPT_CMD_EXIT_TO_TITLE = 0x1FE, /* leave the field for the title screen; ends the script */
};

/* SCRIPT_CMD_FADE_COLOR's and SCRIPT_CMD_FADE_COLOR_RANGE's color argument: the color, and whether
 * the overlay's alpha falls (_IN: the color clears from the field) or rises (_OUT: the field turns
 * to it). */
enum ScriptFadeColor {
    SCRIPT_FADE_BLACK_IN = 1,
    SCRIPT_FADE_WHITE_IN,
    SCRIPT_FADE_RED_IN,
    SCRIPT_FADE_GREEN_IN,
    SCRIPT_FADE_BLUE_IN,
    SCRIPT_FADE_BLACK_OUT,
    SCRIPT_FADE_WHITE_OUT,
    SCRIPT_FADE_RED_OUT,
    SCRIPT_FADE_GREEN_OUT,
    SCRIPT_FADE_BLUE_OUT,
};

#endif
