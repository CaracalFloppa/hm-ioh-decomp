/* The script player DSFarmScriptPlayer: the object that loads rom/script/Script.bin and runs its
 * scripts on the script VM (game/script/script_vm.hpp; docs/systems/script-vm.md). The field
 * scene (game/field/Game.hpp) derives from the player. */
#ifndef IOH_DSFARMSCRIPTPLAYER_HPP
#define IOH_DSFARMSCRIPTPLAYER_HPP

#include "common/event_ids.hpp"
#include "common/npc_ids.hpp"
#include "common/types.h"

#include "game/items/item_stack.hpp"
#include "game/script/field_mode.hpp"
#include "game/script/script_vm.hpp"

#include "system/filesystem/resource_bank.hpp"

class ScriptItemList;

/* DSFarmScriptPlayer::event_args: start_event's arguments arg0..arg6 by position; each event
 * gives them its own meaning (SCRIPT_CMD_GET_EVENT_ARG reads one by number). */
enum EventArg {
    EVENT_ARG_0,
    EVENT_ARG_1,
    EVENT_ARG_2,
    EVENT_ARG_3,
    EVENT_ARG_4,
    EVENT_ARG_5,
    EVENT_ARG_6,
    EVENT_ARG_COUNT
};

/* A record the script appends (SCRIPT_CMD_LIST_ADD: three operands) and reads back field by
 * field. */
struct ScriptListEntry {
    u32 word;
    u32 value;
    s8 tag;
};
IOH_CHECK_SIZE(ScriptListEntry, 0x0C);

/* A character the script ranks by priority (SCRIPT_CMD_RANKING_INSERT inserts it in order, highest
 * first). The one script that ranks (Script.bin chunk 759) passes character ids 1..24 with their
 * inhabitant friendship (SCRIPT_CMD_INHABITANT_GET_FRIENDSHIP) as the priority. */
struct ScriptRankEntry {
    NpcId npc;
    s32 priority;
};
IOH_CHECK_SIZE(ScriptRankEntry, 0x08);

/* The script player: ScriptVm with Script.bin behind it, the event it runs and what a script
 * keeps while it runs. */
class DSFarmScriptPlayer : public ScriptVm
{
  public:
    DSFarmScriptPlayer();
    virtual ~DSFarmScriptPlayer();
    virtual void close(); /* ScriptVm::finish calls it at a script's end */
    virtual ScriptResult dispatch(ScriptCommand command);
    virtual void event_start_hook(); /* start_event calls it before parse */
    virtual void closed();           /* close calls it */
    virtual void tick_hook();        /* tick calls it first */

    /* Start the script event `id` at once, over the one that runs, with up to seven arguments
     * (SCRIPT_CMD_GET_EVENT_ARG n pushes arg<n>, from event_args). */
    void start_event(EventId id, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5,
                     int arg6);
    bool tick();          /* one field update, once a frame (1/30 s); 1 while running */
    bool is_running();    /* 1 while a script owns the player */
    int pop();            /* pop the operand stack */
    void push(int value); /* push onto the operand stack */

    ScriptItemList *placed_items;
    /* The event the field is still in after its script has ended (a FieldMode).
     * SCRIPT_CMD_SET_FIELD_MODE sets it, a map change (SCRIPT_CMD_MAP_CHANGE) clears it. While
     * set the clock stops (FieldScene::is_clock_paused), the Teleport Stone is refused and talks
     * take the event's branch. */
    s32 field_mode;
    /* Set by the running script, cleared when it ends (close): */
    bool skip_inhabitant_load;    /* SCRIPT_CMD_MAP_ENTER skips spawn_scheduled */
    bool skip_inhabitant_release; /* SCRIPT_CMD_MAP_LEAVE skips live_list_release */
    bool skip_animal_load;        /* SCRIPT_CMD_MAP_ENTER skips AnimalManager::setup */
    bool skip_animal_release;     /* SCRIPT_CMD_MAP_LEAVE skips AnimalManager::close */
    u8 force_record_write; /* always 0; 1 would let cmd_inhabitant_record change the absent */
    /* Appended by SCRIPT_CMD_LIST_ADD, read by SCRIPT_CMD_LIST_GET_WORD / _VALUE / _TAG. */
    ScriptListEntry list[20];
    /* Kept sorted by priority, highest first (SCRIPT_CMD_RANKING_INSERT). */
    ScriptRankEntry ranking[20];
    s8 list_count;
    s8 ranking_count;
    int updates_waited;
    int wait_updates; /* frames (1/30 s) to wait, and one more; -1: no wait */
    /* rom/script/Script.bin; start_event reads the event's segment into event_script */
    ResourceBank script_bank;
    u8 *event_script; /* the running event's segment (script_buffer_size bytes) */
    /* how the event whose field_mode is set went, by the event's own numbers (0, 1 .. an answer
     * each): its script writes it (SCRIPT_CMD_SET_SCRIPT_BYTE), its people's talk scripts read
     * it */
    u8 script_byte;
    union {
        EventId event_id; /* the running event's id (start_event stores it) */
        /* [1..4]: the script's variables (SCRIPT_CMD_SHUFFLE_VARS_*, SCRIPT_CMD_GET_SCRIPT_VAR);
         * [0] is event_id's word. */
        int script_vars[5];
    };
    /* SCRIPT_CMD_SET_SCRIPT_FLAG sets it (pop() != 0), SCRIPT_CMD_GET_SCRIPT_FLAG pushes it. */
    bool script_flag;
    /* SCRIPT_CMD_SET_SCRIPT_STRING strcpy's a string in, _GET_ pushes its address */
    char script_string[33];
    /* Built by SCRIPT_CMD_SET_SCRIPT_STACK, read back by SCRIPT_CMD_GET_SCRIPT_STACK_*. */
    ItemStack script_stack;
    /* SCRIPT_CMD_SAVE_RUCKSACK saves the rucksack's stacks, SCRIPT_CMD_RESTORE_RUCKSACK puts them
     * back. */
    ItemStack saved_rucksack[RUCKSACK_PAGE_MAX * ITEM_SLOTS_PER_PAGE];
    /* SCRIPT_CMD_SAVE_TOOLBAR saves the toolbar's stacks, SCRIPT_CMD_RESTORE_TOOLBAR puts them
     * back. */
    ItemStack saved_toolbar[TOOLBAR_SLOT_COUNT];
    bool close_fade;
    /* The sleep event (Script.bin 886) sets it (SCRIPT_CMD_SET_SPOUSE_GIFT_SHOWN) when it hands
     * the night over to the spouse's Thanksgiving gift
     * (EVENT_SPRING_THANKSGIVING_FESTIVAL_SPOUSE_GIFT / _WINTER_..., which start 886 again at
     * their end); run again, 886 reads it (SCRIPT_CMD_GET_SPOUSE_GIFT_SHOWN), clears it and goes
     * on with the night. No other script uses the pair. */
    u8 spouse_gift_shown;
    /* start_event's arguments; SCRIPT_CMD_GET_EVENT_ARG pushes one */
    int event_args[EVENT_ARG_COUNT];
};

IOH_CHECK_OFFSET(DSFarmScriptPlayer, placed_items, 0x368);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, field_mode, 0x36c);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, skip_inhabitant_load, 0x370);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, force_record_write, 0x374);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, list, 0x378);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, ranking, 0x468);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, list_count, 0x508);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, ranking_count, 0x509);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, updates_waited, 0x50c);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, wait_updates, 0x510);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_bank, 0x514);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, event_script, 0x524);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_byte, 0x528);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, event_id, 0x52c);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_vars, 0x52c);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_flag, 0x540);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_string, 0x541);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, script_stack, 0x562);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, saved_rucksack, 0x56e);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, saved_toolbar, 0x71e);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, close_fade, 0x74e);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, spouse_gift_shown, 0x74f);
IOH_CHECK_OFFSET(DSFarmScriptPlayer, event_args, 0x750);
IOH_CHECK_SIZE(DSFarmScriptPlayer, 0x76c);

/* The size of event_script; the constructor allocates it and start_event clears and fills that
 * many bytes. */
extern const s32 script_buffer_size;

#endif
