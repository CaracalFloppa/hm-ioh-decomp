// host-test: src/game/game_state/game_state.cpp src/game/game_state/game_state_item_storage.cpp
// host-test: src/game/game_state/game_stat_bank_get.cpp src/game/game_state/game_stat_limits.cpp
// host-test: src/game/items/item_containers.cpp src/game/items/container_slots.cpp
// host-test: src/game/milestones/offering_milestone_check.cpp src/game/milestones/pedometer_milestone_check.cpp
// host-test: src/game/milestones/collapse_milestone_check.cpp src/game/milestones/thrown_item_milestone_check.cpp
// host-test: src/game/milestones/witch_princess_gift_milestone_check.cpp src/game/milestones/completion_checks.cpp
// host-test: src/game/milestones/shipping_milestone_check.cpp src/game/game_state/game_state_record_banks.cpp
/* game_state.cpp: GameState's stat banks and its item storage (docs/systems/game-state-and-saves.md, Edges): the
 * four banks by id, each bank's width, ids outside every bank; the storage grids' layout (where a page or a slot
 * past its grid lands), the new game's rucksack, the finders' page counts and the slot in hand; the milestone rank
 * checks, the shipping milestones and the fish book's completion (docs/systems/milestones.md). The state lives
 * in a zeroed block, as the game's own constructor leaves the banks before the new game fills them. */
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include "common/event_ids.hpp"
#include "game/field/ground.hpp"
#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/singleton.h"

#include "game/game_state/game_stat_bank_get.hpp"
#include "game/game_state/game_stat_limits.hpp"
#include "game/game_state/game_state_record_banks.hpp"
#include "game/game_state/game_state.hpp"
#include "game/game_state/game_state_item_storage.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"
#include "game/milestones/collapse_milestone_check.hpp"
#include "game/milestones/completion_checks.hpp"
#include "game/game_state/records_object.hpp"
#include "game/milestones/shipping_milestone_check.hpp"
#include "game/script/DSFarmScriptPlayer.hpp"
#include "system/objects/object_node.hpp"
#include "system/scene/scene_manager.hpp"
#include "game/milestones/offering_milestone_check.hpp"
#include "game/milestones/pedometer_milestone_check.hpp"
#include "game/milestones/thrown_item_milestone_check.hpp"
#include "game/milestones/witch_princess_gift_milestone_check.hpp"

template <class T> T *Singleton<T>::s_instance;

/* The field scene's pool: shipping_milestone_check queues its scene on the first live node. */
ObjectPool *g_scene_pool_table[9];

/* The events the field scene was asked to start, and the shipments the records object counted. */
static int g_queued_count;
static int g_queued_id;
static int g_queued_args[2];
static int g_records_shipped;

void DSFarmScriptPlayer::start_event(EventId id, int arg0, int arg1, int, int, int, int, int)
{
    g_queued_count++;
    g_queued_id = id;
    g_queued_args[0] = arg0;
    g_queued_args[1] = arg1;
}

void RecordsObject::shipping_stat_add(int, int v)
{
    g_records_shipped += v;
}

namespace {

alignas(8) unsigned char g_state_bytes[sizeof(GameState)];

GameState *state_reset()
{
    std::memset(g_state_bytes, 0, sizeof(g_state_bytes));
    GameState *gs = reinterpret_cast<GameState *>(g_state_bytes);
    Singleton<GameState>::s_instance = gs;
    return gs;
}

const char *byte_of(const void *p)
{
    return static_cast<const char *>(p);
}

void test_stat_banks()
{
    // The banks by id: bits below 0x1FF, bytes to 0x2FA, halves to 0x30B, words to 0x313; nothing outside.
    CHECK(game_stat_bank_get(-1) == -1);
    CHECK(game_stat_bank_get(0) == STAT_BANK_BITS);
    CHECK(game_stat_bank_get(STAT_BANK_BYTES_FIRST - 1) == STAT_BANK_BITS);
    CHECK(game_stat_bank_get(STAT_BANK_BYTES_FIRST) == STAT_BANK_BYTES);
    CHECK(game_stat_bank_get(STAT_BANK_HALVES_FIRST - 1) == STAT_BANK_BYTES);
    CHECK(game_stat_bank_get(STAT_BANK_HALVES_FIRST) == STAT_BANK_HALVES);
    CHECK(game_stat_bank_get(STAT_BANK_WORDS_FIRST - 1) == STAT_BANK_HALVES);
    CHECK(game_stat_bank_get(STAT_BANK_WORDS_FIRST) == STAT_BANK_WORDS);
    CHECK(game_stat_bank_get(STAT_ID_COUNT - 1) == STAT_BANK_WORDS);
    CHECK(game_stat_bank_get(STAT_ID_COUNT) == -1);

    GameState *gs = state_reset();
    // Each bank keeps its width: a bit stat stores any nonzero as 1, a byte the low 8 bits, a half the low 16.
    gs->stat_set(5, 7);
    CHECK(gs->stat_get(5) == 1);
    gs->stat_set(5, 0);
    CHECK(gs->stat_get(5) == 0);
    gs->stat_set(STAT_BANK_BYTES_FIRST, 0x1234);
    CHECK(gs->stat_get(STAT_BANK_BYTES_FIRST) == 0x34);
    gs->stat_set(STAT_BANK_HALVES_FIRST, 0x12345);
    CHECK(gs->stat_get(STAT_BANK_HALVES_FIRST) == 0x2345);
    gs->stat_set(STAT_BANK_WORDS_FIRST, -2);
    CHECK(gs->stat_get(STAT_BANK_WORDS_FIRST) == 0xFFFFFFFEu);

    // An id outside every bank is checked: no write, and 0 read.
    unsigned char before[sizeof(GameState)];
    std::memcpy(before, g_state_bytes, sizeof(before));
    gs->stat_set(STAT_ID_COUNT, 1);
    gs->stat_set(-1, 1);
    gs->stat_set(0x7FFF, 1);
    CHECK(std::memcmp(before, g_state_bytes, sizeof(before)) == 0);
    CHECK(gs->stat_get(STAT_ID_COUNT) == 0);
    CHECK(gs->stat_get(-1) == 0);

    // Every stat's maximum and default come from its bank's table (the sanitizer sees a read past one); an id
    // outside 0..STAT_ID_COUNT - 1 has neither.
    for (int stat = 0; stat < STAT_ID_COUNT; stat++) {
        CHECK(game_stat_max_get(stat) >= 0 || game_stat_bank_get(stat) == STAT_BANK_WORDS);
        CHECK(game_stat_default_get(stat) <= game_stat_max_get(stat) || game_stat_bank_get(stat) == STAT_BANK_WORDS);
    }
    CHECK(game_stat_max_get(-1) == 0 && game_stat_max_get(STAT_ID_COUNT) == 0);
    CHECK(game_stat_default_get(-1) == 0 && game_stat_default_get(STAT_ID_COUNT) == 0);

    // Each bank reads its own two tables: the sums of every stat's maximum and default, bank by bank (a table read
    // for another, or one entry changed, moves a sum). The words' maximums are summed unsigned.
    unsigned long long max_sum[4] = {0, 0, 0, 0};
    unsigned long long default_sum[4] = {0, 0, 0, 0};
    for (int stat = 0; stat < STAT_ID_COUNT; stat++) {
        int bank = game_stat_bank_get(stat);
        max_sum[bank] += (u32)game_stat_max_get(stat);
        default_sum[bank] += (u32)game_stat_default_get(stat);
    }
    CHECK(max_sum[STAT_BANK_BITS] == 511 && default_sum[STAT_BANK_BITS] == 0);
    CHECK(max_sum[STAT_BANK_BYTES] == 13874 && default_sum[STAT_BANK_BYTES] == 623);
    CHECK(max_sum[STAT_BANK_HALVES] == 530189 && default_sum[STAT_BANK_HALVES] == 0);
    CHECK(max_sum[STAT_BANK_WORDS] == 11000000000ull && default_sum[STAT_BANK_WORDS] == 0);

    // Named stats: the shipped gold's cap is 4,000,000,000, stored wrapped as an s32; the halves' caps of the
    // milestone counts; the new game's bytes (one rucksack page, no fiance or spouse, the seaweed and greenhouse).
    CHECK((u32)game_stat_max_get(STAT_SHIPPED_GOLD) == 4000000000u);
    CHECK(game_stat_max_get(STAT_BANK_WORDS_FIRST) == 1000000000);
    CHECK(game_stat_max_get(STAT_OFFERINGS_LIKED) == 1000 && game_stat_max_get(STAT_WITCH_PRINCESS_GIFTS) == 1000);
    CHECK(game_stat_max_get(STAT_COLLAPSES) == 350 && game_stat_max_get(STAT_ITEMS_THROWN) == 1000);
    CHECK(game_stat_max_get(STAT_CHILD_NIGHTS) == 511 && game_stat_max_get(STAT_FESTIVALS_WON) == 65535);
    CHECK(game_stat_default_get(STAT_RUCKSACK_PAGES) == 1 && game_stat_max_get(STAT_RUCKSACK_PAGES) == 3);
    CHECK(game_stat_default_get(STAT_FIANCE) == 255 && game_stat_max_get(STAT_FIANCE) == 255);
    CHECK(game_stat_default_get(STAT_SPOUSE) == 255 && game_stat_default_get(STAT_DAYS_ENGAGED) == 0);
    CHECK(game_stat_default_get(STAT_SEAWEED_SIZE) == 100 && game_stat_default_get(STAT_GREENHOUSE_SEASON) == 4);
    CHECK(game_stat_max_get(STAT_CHILD_STAGE) == 2 && game_stat_max_get(0) == 1 &&
          game_stat_max_get(STAT_BANK_BYTES_FIRST - 1) == 1);

    // The clamped add on a word stat compares unsigned: the shipped gold stops at 4,000,000,000.
    gs->stat_set(STAT_SHIPPED_GOLD, 3999999990u);
    gs->stat_add_clamped(STAT_SHIPPED_GOLD, 5);
    CHECK(gs->stat_get(STAT_SHIPPED_GOLD) == 3999999995u);
    gs->stat_add_clamped(STAT_SHIPPED_GOLD, 100);
    CHECK(gs->stat_get(STAT_SHIPPED_GOLD) == 4000000000u);
    gs->stat_add_clamped(STAT_SHIPPED_GOLD, 1);
    CHECK(gs->stat_get(STAT_SHIPPED_GOLD) == 4000000000u);
    gs->stat_set(STAT_BANK_WORDS_FIRST, 999999999);
    gs->stat_add_clamped(STAT_BANK_WORDS_FIRST, 2);
    CHECK(gs->stat_get(STAT_BANK_WORDS_FIRST) == 1000000000u);
    gs->stat_set(STAT_BANK_WORDS_FIRST, 5);
    gs->stat_add_clamped(STAT_BANK_WORDS_FIRST, (unsigned int)-1);
    CHECK(gs->stat_get(STAT_BANK_WORDS_FIRST) == 1000000000u);

    // The clamped add stops at the stat's maximum; an amount that is "negative" (it is unsigned) sets the maximum.
    int id = STAT_RUCKSACK_PAGES;
    int max = game_stat_max_get(id);
    gs->stat_set(id, 0);
    gs->stat_add_clamped(id, 1);
    CHECK(gs->stat_get(id) == (max >= 1 ? 1u : (u32)max));
    gs->stat_add_clamped(id, 1000);
    CHECK(gs->stat_get(id) == (u32)max);
    gs->stat_set(id, 0);
    gs->stat_add_clamped(id, (unsigned int)-1);
    CHECK(gs->stat_get(id) == (u32)max);

    // The milestone ranks stop at their stat's maximum, which is each threshold table's length (milestones.md).
    CHECK(game_stat_max_get(STAT_PEDOMETER_RANK) == 6);
    CHECK(game_stat_max_get(STAT_OFFERING_RANK) == 7);
    CHECK(game_stat_max_get(STAT_THROWN_ITEM_RANK) == 7);
    CHECK(game_stat_max_get(STAT_COLLAPSE_RANK) == 7);
    CHECK(game_stat_max_get(STAT_WITCH_PRINCESS_GIFT_RANK) == 7);
}

void test_storage_layout()
{
    GameState *gs = state_reset();
    const unsigned stack = sizeof(ItemStack);
    CHECK(stack == 12);
    // The grids follow each other: after the rucksack's three pages comes the toolbar, after the toolbar's four slots
    // the Tool Box, and the toolbar's slot 0xFF (the "nothing in hand" value) the Refrigerator's page 9 slot 12.
    CHECK(byte_of(gs->rucksack_base()) + RUCKSACK_PAGE_MAX * ITEM_SLOTS_PER_PAGE * stack ==
          byte_of(gs->toolbar_base()));
    CHECK(byte_of(gs->toolbar_base()) + TOOLBAR_SLOT_COUNT * stack == byte_of(gs->tool_box_base()));
    CHECK(byte_of(gs->toolbar_base()) + 0xFF * stack == byte_of(gs->refrigerator_stack(8, 11)));
    CHECK(byte_of(gs->toolbar_base()) - byte_of(gs) == 0x294);
    CHECK(byte_of(gs->refrigerator_stack(8, 11)) - byte_of(gs) == 0xE88);
    CHECK(gs->toolbar_slot(3) == gs->toolbar_base() + 3);
    CHECK(gs->rucksack_stack(2, 11) == gs->rucksack_base() + 35);
}

void test_new_game_rucksack()
{
    GameState *gs = state_reset();
    gs->new_game_storage_init();
    CHECK(gs->stat_get(STAT_RUCKSACK_PAGES) == 1);
    CHECK(gs->toolbar_slot_selected() == 0xFF);
    const s16 want[] = {ITEM_SICKLE, ITEM_HOE, ITEM_AXE, ITEM_HAMMER, ITEM_WATERING_CAN, ITEM_TURNIP_SEEDS};
    for (int i = 0; i < 6; i++)
        CHECK(gs->rucksack_stack(0, i)->item_id == want[i]);
    CHECK(gs->rucksack_stack(0, 5)->count == 2);
    CHECK(gs->rucksack_stack(0, 6)->item_id == -1);
    for (int i = 0; i < TOOLBAR_SLOT_COUNT; i++)
        CHECK(gs->toolbar_slot(i)->item_id == -1);
    CHECK(gs->tool_box_upgrade_level() == 0);
    CHECK(storage_page_count(0) == 3);
    CHECK(storage_page_count(3) == STORAGE_PAGE_MAX);
}

void test_finders_and_hand()
{
    GameState *gs = state_reset();
    gs->new_game_storage_init();
    // A stack on the rucksack's second page is found only once the page is open.
    ItemStack bag = *gs->rucksack_stack(0, 5);
    gs->rucksack_stack_store(&bag, 1, 4);
    gs->rucksack_stack_reset(0, 5);
    u8 page = 0, slot = 0;
    CHECK(item_find_in_rucksack(ITEM_TURNIP_SEEDS, &page, &slot, true) == 0);
    gs->stat_set(STAT_RUCKSACK_PAGES, 2);
    page = slot = 0;
    CHECK(item_find_in_rucksack(ITEM_TURNIP_SEEDS, &page, &slot, true) != 0);
    CHECK(page == 1 && slot == 4);

    // Emptying the slot in hand puts the tool away; emptying another slot leaves the hand alone.
    ItemStack hoe = *gs->rucksack_stack(0, 1);
    gs->toolbar_slot_store(&hoe, 2);
    gs->toolbar_slot_selected_set(2);
    gs->toolbar_slot_clear(1);
    CHECK(gs->toolbar_slot_selected() == 2);
    gs->toolbar_slot_clear(2);
    CHECK(gs->toolbar_slot_selected() == 0xFF);
    CHECK(gs->toolbar_slot(2)->item_id == -1);
}

/* The pending-event queue as the game resets it: every id -1 (free). */
void pending_events_free()
{
    GameState *gs = reinterpret_cast<GameState *>(g_state_bytes);

    for (PendingEvent &event : gs->pending_events)
        event.id = -1;
}

void test_milestones()
{
    GameState *gs = state_reset();
    pending_events_free();
    int a = 0, b = 0;

    // A rank rises when its count reaches the rank's threshold, and queues the milestone scene with the new rank.
    gs->stat_set(STAT_OFFERINGS_LIKED, 9);
    offering_milestone_check();
    CHECK(gs->stat_get(STAT_OFFERING_RANK) == 0);
    gs->stat_set(STAT_OFFERINGS_LIKED, 10);
    offering_milestone_check();
    CHECK(gs->stat_get(STAT_OFFERING_RANK) == 1);
    CHECK(gs->pending_event_pop(&a, &b) == EVENT_OFFERING_MILESTONE && a == 1);
    // At the maximum (7, the table's length) nothing is read or queued, whatever the count.
    gs->stat_set(STAT_OFFERING_RANK, 7);
    gs->stat_set(STAT_OFFERINGS_LIKED, 0x7FFFFFFF);
    offering_milestone_check();
    CHECK(gs->stat_get(STAT_OFFERING_RANK) == 7);
    CHECK(gs->pending_event_pop(&a, &b) == -1);

    gs->pedometer_steps_set(10000);
    pedometer_milestone_check();
    CHECK(gs->stat_get(STAT_PEDOMETER_RANK) == 1);
    CHECK(gs->pending_event_pop(&a, &b) == EVENT_PEDOMETER_MILESTONE && a == 1);
    gs->stat_set(STAT_PEDOMETER_RANK, 6);
    pedometer_milestone_check();
    CHECK(gs->stat_get(STAT_PEDOMETER_RANK) == 6);

    gs->stat_set(STAT_COLLAPSES, 49);
    CHECK(!collapse_milestone_check());
    gs->stat_set(STAT_COLLAPSES, 50);
    CHECK(collapse_milestone_check());
    CHECK(gs->stat_get(STAT_COLLAPSE_RANK) == 1);
    CHECK(gs->pending_event_pop(&a, &b) == EVENT_COLLAPSE_MILESTONE && a == 1);

    gs->stat_set(STAT_ITEMS_THROWN, 100);
    thrown_item_milestone_check();
    CHECK(gs->stat_get(STAT_THROWN_ITEM_RANK) == 1); // one rank a call, though 100 also reaches the second
    thrown_item_milestone_check();
    CHECK(gs->stat_get(STAT_THROWN_ITEM_RANK) == 2);
    gs->stat_set(STAT_WITCH_PRINCESS_GIFTS, 10);
    witch_princess_gift_milestone_check();
    CHECK(gs->stat_get(STAT_WITCH_PRINCESS_GIFT_RANK) == 1);
    while (gs->pending_event_pop(&a, &b) != -1) {
    }

    // The fish book is complete only with every record caught, the junk and the kings included.
    for (int fish = 0; fish < FISH_BOOK_COUNT - 1; fish++)
        gs->fish_catches_add(fish, 1);
    fish_book_complete_check();
    CHECK(gs->stat_get(STAT_ALL_FISH_SCENE) == 0);
    gs->fish_catches_add(FISH_BOOK_COUNT - 1, 1);
    fish_book_complete_check();
    CHECK(gs->stat_get(STAT_ALL_FISH_SCENE) == 1);
    CHECK(gs->pending_event_pop(&a, &b) == EVENT_ALL_FISH);
}

void test_shipping_milestones()
{
    GameState *gs = state_reset();
    pending_events_free();
    alignas(8) static unsigned char records[sizeof(RecordsObject)];
    alignas(8) static unsigned char scene[0x10000];
    alignas(8) static unsigned char pool_bytes[sizeof(ObjectPool)];
    alignas(8) static unsigned char head_bytes[sizeof(ObjectNode)];
    Singleton<RecordsObject>::s_instance = reinterpret_cast<RecordsObject *>(records);
    ObjectPool *pool = reinterpret_cast<ObjectPool *>(pool_bytes);
    pool->live_head = reinterpret_cast<ObjectNode *>(head_bytes);
    pool->live_head->next = reinterpret_cast<ObjectNode *>(scene);
    g_scene_pool_table[WORLD_SCENE_FIELD] = pool;
    g_queued_count = 0;
    g_records_shipped = 0;

    // Below the first threshold (1,000 shipped) nothing is queued; at it the milestone scene starts with rank 1.
    gs->shipping_add(ITEM_TURNIP, 999);
    shipping_milestone_check(ITEM_TURNIP);
    CHECK(g_queued_count == 0 && gs->shipping_rank_get(ITEM_TURNIP) == 0);
    gs->shipping_add(ITEM_TURNIP, 1);
    CHECK(gs->shipping_count_get(ITEM_TURNIP) == 1000 && g_records_shipped == 1000);
    shipping_milestone_check(ITEM_TURNIP);
    CHECK(g_queued_count == 1 && g_queued_id == EVENT_SHIPPING_MILESTONE);
    CHECK(g_queued_args[0] == 1 && g_queued_args[1] == ITEM_TURNIP);
    CHECK(gs->shipping_rank_get(ITEM_TURNIP) == 1);

    // One rank a call: 10,000 reaches every threshold, yet each check raises the rank by one, up to SHIPPING_RANKS.
    gs->shipping_add(ITEM_TURNIP, 9000);
    for (int rank = 2; rank <= SHIPPING_RANKS; rank++) {
        shipping_milestone_check(ITEM_TURNIP);
        CHECK(gs->shipping_rank_get(ITEM_TURNIP) == rank && g_queued_args[0] == rank);
    }
    // At the last rank nothing more is queued, whatever the count.
    gs->shipping_add(ITEM_TURNIP, GAME_COUNTER_MAX);
    CHECK(gs->shipping_count_get(ITEM_TURNIP) == GAME_COUNTER_MAX);
    int queued = g_queued_count;
    shipping_milestone_check(ITEM_TURNIP);
    CHECK(g_queued_count == queued && gs->shipping_rank_get(ITEM_TURNIP) == SHIPPING_RANKS);

    // A negative count takes shipments back, floored at 0, and adds no season stat.
    gs->shipping_add(ITEM_POTATO, 5);
    int season_items = gs->stat_get(STAT_ITEMS_SHIPPED_SEASON);
    int season_vegetables = gs->stat_get(STAT_VEGETABLES_SHIPPED_SEASON);
    gs->shipping_add(ITEM_POTATO, -9);
    CHECK(gs->shipping_count_get(ITEM_POTATO) == 0);
    CHECK(gs->stat_get(STAT_ITEMS_SHIPPED_SEASON) == season_items &&
          gs->stat_get(STAT_VEGETABLES_SHIPPED_SEASON) == season_vegetables);

    // The second Alexandrite counts as the first; its own record and milestone stay untouched.
    gs->shipping_add(ITEM_ALEXANDRITE_2, 1000);
    CHECK(gs->shipping_count_get(ITEM_ALEXANDRITE) == 1000 && gs->shipping_count_get(ITEM_ALEXANDRITE_2) == 0);
    queued = g_queued_count;
    shipping_milestone_check(ITEM_ALEXANDRITE_2);
    CHECK(g_queued_count == queued && gs->shipping_rank_get(ITEM_ALEXANDRITE_2) == 0);

    // Every check ends with the all-shipped test: every record from the Turnip to the last before the Pedometer,
    // the three duplicates (the second Alexandrite, Bird Feed and Pet Food) left out.
    int a = 0, b = 0;
    while (gs->pending_event_pop(&a, &b) != -1) {
    }
    for (int id = ITEM_TURNIP; id < ITEM_PEDOMETER; id++)
        if (id != ITEM_ALEXANDRITE_2 && id != ITEM_BIRD_FEED_2 && id != ITEM_PET_FOOD_2 && id != ITEM_SPINACH)
            gs->shipping_add(id, 1);
    shipping_milestone_check(ITEM_TURNIP);
    CHECK(gs->stat_get(STAT_ALL_SHIPPED_SCENE) == 0 && gs->pending_event_pop(&a, &b) == -1);
    gs->shipping_add(ITEM_SPINACH, 1);
    shipping_milestone_check(ITEM_SPINACH);
    CHECK(gs->stat_get(STAT_ALL_SHIPPED_SCENE) == 1);
    CHECK(gs->pending_event_pop(&a, &b) == EVENT_ALL_SHIPPED);
}

void test_record_banks()
{
    GameState *gs = state_reset();
    // A reset bank holds no item; only the rice area's bank columns (3, 7 and 11 of 15) are unworkable.
    gs->field_cells_reset();
    GroundCell *farm = gs->ranch_cells_get();
    GroundCell *rice = gs->rice_field_cells_get();
    int unworkable = 0;
    for (int i = 0; i < RANCH_CELL_COUNT; i++)
        unworkable += farm[i].type != -1 || farm[i].attr != 0;
    CHECK(unworkable == 0);
    for (int i = 0; i < RICE_FIELD_CELL_COUNT; i++) {
        int col = i % RICE_FIELD_GRID_W;
        bool bank = col == RICE_FIELD_BANK_1 || col == RICE_FIELD_BANK_2 || col == RICE_FIELD_BANK_3;
        CHECK(rice[i].type == -1 && (rice[i].attr == (s8)FIELD_ATTR_UNWORKABLE) == bank);
    }

    // The positions: a column every 4.5 units from the row base, a row every 6.4; in the rice area the column after
    // each bank restarts at the next paddy's left edge. Exactly cols * rows records are written.
    static VecFx32 pos[RICE_FIELD_CELL_COUNT + 1];
    std::memset(pos, 0x55, sizeof(pos));
    field_cell_positions_fill(pos, FX32_CONST(-100), FX32_CONST(10), RICE_FIELD_GRID_W, RICE_FIELD_GRID_H);
    CHECK(pos[0].x == FX32_CONST(-100) + 0x4800 && pos[0].y == 0 && pos[0].z == FX32_CONST(10));
    CHECK(pos[RICE_FIELD_BANK_1 + 1].x == FX32_CONST(-82.4));
    CHECK(pos[RICE_FIELD_BANK_2 + 1].x == FX32_CONST(-45));
    CHECK(pos[RICE_FIELD_BANK_3 + 1].x == FX32_CONST(-7.6));
    CHECK(pos[RICE_FIELD_GRID_W].x == pos[0].x && pos[RICE_FIELD_GRID_W].z == FX32_CONST(10) + FX32_CONST(6.4));
    VecFx32 untouched;
    std::memset(&untouched, 0x55, sizeof(untouched));
    CHECK(std::memcmp(&pos[RICE_FIELD_CELL_COUNT], &untouched, sizeof(untouched)) == 0);
}

} // namespace

int main()
{
    test_stat_banks();
    test_storage_layout();
    test_new_game_rucksack();
    test_finders_and_hand();
    test_milestones();
    test_shipping_milestones();
    test_record_banks();
    return host_check_report("game_state");
}
