/* The items in the toolbar, the rucksack and the house's storage: finding, counting, taking and
 * storing them, and what a day does to them. */
#include "game/items/item_containers.hpp"

#include <nitro/mi/memory.h>

#include "common/game_stat_ids.hpp"
#include "common/item_ids.hpp"
#include "common/types.h"

#include "game/calendar/game_clock.hpp"
#include "game/game_state/game_state.hpp"
#include "game/items/container_slots.hpp"
#include "game/items/item_stack.hpp"
#include "game/items/ItemDataBase.hpp"

#include "system/math/random.hpp"

// --------------------
// TYPES
// --------------------

/* GameState's functions for a container's stacks, one per ContainerKind; CONTAINER_NONE has
 * none. */
typedef ItemStack *(GameState::*ContainerStackReader)(u8, u8);
typedef void (GameState::*ContainerStackWriter)(const ItemStack *, u8, u8);
typedef void (GameState::*ContainerStackClearer)(u8, u8);

// --------------------
// DATA
// --------------------

ContainerStackReader container_stack_read_ops[CONTAINER_KIND_COUNT] = {
    /* CONTAINER_NONE */ 0,
    /* CONTAINER_TOOLBAR */ &GameState::toolbar_stack,
    /* CONTAINER_RUCKSACK */ &GameState::rucksack_stack,
    /* CONTAINER_TOOL_BOX */ &GameState::tool_box_stack,
    /* CONTAINER_REFRIGERATOR */ &GameState::refrigerator_stack,
    /* CONTAINER_CABINET */ &GameState::cabinet_stack,
    /* CONTAINER_BEAUTY_BOX */ &GameState::beauty_box_stack,
    /* CONTAINER_QUALITY_IMPROVER */ &GameState::quality_improver_stack,
};

ContainerStackWriter container_stack_write_ops[CONTAINER_KIND_COUNT] = {
    /* CONTAINER_NONE */ 0,
    /* CONTAINER_TOOLBAR */ &GameState::toolbar_stack_store,
    /* CONTAINER_RUCKSACK */ &GameState::rucksack_stack_store,
    /* CONTAINER_TOOL_BOX */ &GameState::tool_box_stack_store,
    /* CONTAINER_REFRIGERATOR */ &GameState::refrigerator_stack_store,
    /* CONTAINER_CABINET */ &GameState::cabinet_stack_store,
    /* CONTAINER_BEAUTY_BOX */ &GameState::beauty_box_stack_store,
    /* CONTAINER_QUALITY_IMPROVER */ &GameState::quality_improver_stack_store,
};

ContainerStackClearer container_stack_clear_ops[CONTAINER_KIND_COUNT] = {
    /* CONTAINER_NONE */ 0,
    /* CONTAINER_TOOLBAR */ &GameState::toolbar_stack_reset,
    /* CONTAINER_RUCKSACK */ &GameState::rucksack_stack_reset,
    /* CONTAINER_TOOL_BOX */ &GameState::tool_box_stack_reset,
    /* CONTAINER_REFRIGERATOR */ &GameState::refrigerator_stack_reset,
    /* CONTAINER_CABINET */ &GameState::cabinet_stack_reset,
    /* CONTAINER_BEAUTY_BOX */ &GameState::beauty_box_stack_reset,
    /* CONTAINER_QUALITY_IMPROVER */ &GameState::quality_improver_stack_reset,
};

/* Finds the next stack of an item after (*page, *slot), or the first one with `from_start`. */
typedef bool (*ContainerFinder)(int item_id, u8 *page, u8 *slot, bool from_start);

ContainerFinder container_finders[CONTAINER_KIND_COUNT] = {
    /* CONTAINER_NONE */ 0,
    /* CONTAINER_TOOLBAR */ item_find_next_in_toolbar,
    /* CONTAINER_RUCKSACK */ item_find_next_in_rucksack,
    /* CONTAINER_TOOL_BOX */ item_find_next_in_tool_box,
    /* CONTAINER_REFRIGERATOR */ item_find_next_in_refrigerator,
    /* CONTAINER_CABINET */ item_find_next_in_cabinet,
    /* CONTAINER_BEAUTY_BOX */ item_find_next_in_beauty_box,
    /* CONTAINER_QUALITY_IMPROVER */
    item_find_next_in_quality_improver,
};

// --------------------
// FUNCTIONS
// --------------------

/* The stack itself, not a copy. */
ItemStack *container_stack_read(int container, u8 page, u8 slot)
{
    return (GameState::instance()->*container_stack_read_ops[container])(page, slot);
}

void container_stack_write(const ItemStack *stack, int container, u8 page, u8 slot)
{
    (GameState::instance()->*container_stack_write_ops[container])(stack, page, slot);
}

void container_stack_clear(int container, u8 page, u8 slot)
{
    (GameState::instance()->*container_stack_clear_ops[container])(page, slot);
}

static inline u16 stack_units(const ItemStack &stack)
{
    return stack.count;
}

/* Take this stack's units out of a container, slot by slot, and empty the slots used up. True
 * when all were found; else the stack keeps the count still missing. */
bool ItemStack::take_units(int container, int match_grades)
{
    u8 page;
    u8 slot;

    if (match_grades != 0 && !is_graded()) {
        match_grades = 0;
    }
    page = 0xFF;
    slot = 0xFF;
    while (item_find_next(item_id, container, &page, &slot, false)) {
        ItemStack *entry = container_stack_read(container, page, slot);
        if (match_grades == 0 || item_grades_match(&quality, &entry->quality)) {
            if (stack_units(*entry) <= count) {
                count -= stack_units(*entry);
                (GameState::instance()->*container_stack_clear_ops[container])(page, slot);
            } else {
                entry->count -= count;
                count = 0;
            }
            if (count == 0) {
                reset();
                return true;
            }
        }
    }
    return false;
}

/* How many units of this stack a container can still take: the room left in the slots of its
 * item, and ITEM_STACK_MAX for each empty slot. A tool or a held animal takes a slot of its own,
 * so there only the empty slots count. */
int ItemStack::room_in(int container, int match_grades)
{
    ItemClass stack_class;
    int total;
    unsigned char page;
    unsigned char slot;
    ItemStack *stored;

    stack_class = item_class();
    if (match_grades != 0) {
        if (!item_class_is_graded(stack_class)) {
            match_grades = 0;
        }
    }
    if (stack_class == ITEM_CLASS_TOOL &&
        (unsigned int)(container - CONTAINER_TOOLBAR) <= CONTAINER_TOOL_BOX - CONTAINER_TOOLBAR) {
        return container_free_slots(container);
    }
    if (stack_class == ITEM_CLASS_ANIMAL && container == CONTAINER_TOOLBAR) {
        return container_free_slots(container);
    }
    page = 0xFF;
    slot = 0xFF;
    total = 0;
    while (item_find_next(item_id, container, &page, &slot, false)) {
        stored = container_stack_read(container, page, slot);
        if (match_grades == 0 || item_grades_match(&quality, &stored->quality)) {
            total += ITEM_STACK_MAX - stored->count;
        }
    }
    return total + container_free_slots(container) * ITEM_STACK_MAX;
}

/* How many units of this stack a container holds; of a graded one, only those with its own
 * grades. */
int ItemStack::count_units(int container)
{
    unsigned char page;
    unsigned char slot;
    int total;
    ItemStack *entry;

    if (!is_graded())
        return container_count_units(item_id, container);
    page = 0xff;
    slot = 0xff;
    total = 0;
    while (container_finders[container](item_id, &page, &slot, 0) != 0) {
        entry = container_stack_read(container, page, slot);
        if (item_grades_match(&quality, &entry->quality))
            total += entry->count;
    }
    return total;
}

/* Where to look for an item: every container, or those that take its class. */

struct ContainerLists {
    int all[7];
    int tool_and_supply[2];
    int food[3];
    int goods[3];
    int accessory[2];
};
static const ContainerLists container_lists = {
    {CONTAINER_TOOLBAR, CONTAINER_RUCKSACK, CONTAINER_TOOL_BOX, CONTAINER_REFRIGERATOR,
     CONTAINER_CABINET, CONTAINER_BEAUTY_BOX, CONTAINER_QUALITY_IMPROVER},
    {CONTAINER_RUCKSACK, CONTAINER_TOOL_BOX},
    {CONTAINER_RUCKSACK, CONTAINER_REFRIGERATOR, CONTAINER_QUALITY_IMPROVER},
    {CONTAINER_RUCKSACK, CONTAINER_CABINET, CONTAINER_QUALITY_IMPROVER},
    {CONTAINER_RUCKSACK, CONTAINER_BEAUTY_BOX},
};

/* How many of an item the player owns, in the toolbar and in every container that takes its
 * class. For item_id -1, the free slots of all seven containers. */
int item_count_owned(int item_id)
{
    ItemStack stack;
    int total;

    if (item_id == -1)
        return containers_count_units(item_id, container_lists.all,
                                      ARRAY_COUNT(container_lists.all));
    stack.reset();
    stack.item_id = (short)item_id;
    stack.count = 1;
    total = container_count_units(item_id, CONTAINER_TOOLBAR);
    switch (stack.item_class()) {
    case ITEM_CLASS_NONE:
    case ITEM_CLASS_ANIMAL:
        break;
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
        total += containers_count_units(item_id, container_lists.tool_and_supply,
                                        ARRAY_COUNT(container_lists.tool_and_supply));
        break;
    case ITEM_CLASS_FOOD:
        total += containers_count_units(item_id, container_lists.food,
                                        ARRAY_COUNT(container_lists.food));
        break;
    case ITEM_CLASS_GOODS:
        total += containers_count_units(item_id, container_lists.goods,
                                        ARRAY_COUNT(container_lists.goods));
        break;
    case ITEM_CLASS_ACCESSORY:
        total += containers_count_units(item_id, container_lists.accessory,
                                        ARRAY_COUNT(container_lists.accessory));
        break;
    }
    return total;
}

/* How many of an item several containers hold; for item_id -1, their free slots. */
int containers_count_units(int item_id, const int *containers, int container_count)
{
    int total = 0;
    int i;

    for (i = 0; i < container_count; i++)
        total += container_count_units(item_id, containers[i]);
    return total;
}

int container_count_units(int item_id, int container)
{
    int count = 0;
    unsigned char page = 0xff;
    unsigned char slot = 0xff;
    if (item_id != -1) {
        while (container_finders[container](item_id, &page, &slot, 0) != 0)
            count += container_stack_read(container, page, slot)->count;
    } else {
        while (container_finders[container](item_id, &page, &slot, 0) != 0)
            count++;
    }
    return count;
}

int container_free_slots(int container)
{
    return (unsigned char)container_count_units(-1, container);
}

bool item_find_next(int id, int container, unsigned char *page, unsigned char *slot,
                    bool from_start)
{
    return container_finders[container](id, page, slot, from_start);
}

/* Find the next stack of an item in a list of containers, going on from where the last one was
 * found. */
bool item_find_next_in_list(int item_id, const int *containers, int count, int *container_index,
                            u8 *page, u8 *slot, bool from_start)
{
    int i;

    if (from_start || *container_index >= count || *container_index < 0) {
        *container_index = 0;
        from_start = true;
    }
    for (i = *container_index; i < count; i++) {
        if (container_finders[containers[*container_index]](item_id, page, slot, from_start))
            return true;
        (*container_index)++;
    }
    *container_index = -1;
    return false;
}

/* Put the stack into the first container of `list` that takes all of it. */
bool ItemStack::store_units_any(const int *list, int list_count)
{
    int i;

    for (i = 0; i < list_count; i++) {
        if (store_units(list[i]))
            return true;
    }
    return false;
}

static inline int available_room(const ItemStack &entry)
{
    return ITEM_STACK_MAX - entry.count;
}

/* Put this stack's units into a container. A tool or a held animal takes a free slot; anything
 * else first fills up the stacks it may join, then free slots. True when all were stored; else the
 * stack keeps what is left. */
bool ItemStack::store_units(int container)
{
    u8 page = 0xFF;
    u8 slot = 0xFF;
    ItemClass stack_class = item_class();

    if (stack_class == ITEM_CLASS_TOOL || stack_class == ITEM_CLASS_ANIMAL) {
        if (!item_find_next(-1, container, &page, &slot, true)) {
            return false;
        }
        container_stack_write(this, container, page, slot);
        reset();
        return true;
    }

    bool graded = is_graded();
    while (item_find_next(item_id, container, &page, &slot, false)) {
        ItemStack *entry = container_stack_read(container, page, slot);
        if (entry->can_merge(this, graded)) {
            int room = available_room(*entry);
            if (room >= count) {
                entry->count += count;
                reset();
                return true;
            }
            count -= (u16)room;
            entry->count = ITEM_STACK_MAX;
        }
    }

    ItemStack full = *this;
    full.count = ITEM_STACK_MAX;
    while (item_find_next(-1, container, &page, &slot, false)) {
        if (count <= ITEM_STACK_MAX) {
            container_stack_write(this, container, page, slot);
            reset();
            return true;
        }
        container_stack_write(&full, container, page, slot);
        count -= ITEM_STACK_MAX;
    }
    return false;
}

/* The pages of a storage piece: STORAGE_PAGES_PER_LEVEL, and as many again for each upgrade
 * level. */
u8 storage_page_count(StorageUpgrade level)
{
    return (u8)((level + 1) * STORAGE_PAGES_PER_LEVEL);
}

QualityRank ItemStack::quality_rank()
{
    unsigned short value = quality + size + freshness;
    if (value >= QUALITY_RANK_S_MIN)
        return QUALITY_RANK_S;
    if (value >= QUALITY_RANK_A_MIN)
        return QUALITY_RANK_A;
    if (value >= QUALITY_RANK_B_MIN)
        return QUALITY_RANK_B;
    if (value >= QUALITY_RANK_C_MIN)
        return QUALITY_RANK_C;
    return QUALITY_RANK_D;
}

ItemClass ItemStack::item_class()
{
    if (is_empty())
        return ITEM_CLASS_NONE;
    int id = item_id;
    /* The Fishing Rod lies among the tools but counts as a supply: rods share a slot. */
    if (id >= ITEM_SICKLE && id <= ITEM_CLIPPER && id != ITEM_FISHING_ROD)
        return ITEM_CLASS_TOOL;
    if ((id >= ITEM_BELL && id < ITEM_TURNIP) || id == ITEM_FISHING_ROD)
        return ITEM_CLASS_SUPPLY;
    if (id >= ITEM_TURNIP && id < ITEM_RAW_RICE)
        return ITEM_CLASS_FOOD;
    if (id >= ITEM_RAW_RICE && id < ITEM_PEDOMETER)
        return ITEM_CLASS_GOODS;
    if (id >= ITEM_PEDOMETER && id < ITEM_RUCKSACK_MALE)
        return ITEM_CLASS_ACCESSORY;
    if (id >= ITEM_DOG && id < ITEM_ID_COUNT)
        return ITEM_CLASS_ANIMAL;
    return ITEM_CLASS_NONE;
}

bool ItemStack::is_graded()
{
    return item_class_is_graded(item_class());
}

/* Whether its items have a quality, size and freshness of their own. */
bool item_class_is_graded(int item_class)
{
    bool result = false;
    switch (item_class) {
    case ITEM_CLASS_FOOD:
    case ITEM_CLASS_GOODS:
        result = true;
        break;
    case ITEM_CLASS_NONE:
    case ITEM_CLASS_TOOL:
    case ITEM_CLASS_SUPPLY:
    case ITEM_CLASS_ACCESSORY:
    case ITEM_CLASS_ANIMAL:
        break;
    }
    return result;
}

/* Whether the stack holds nothing: no item and no units. An item with a count of 0 is not empty. */
bool ItemStack::is_empty()
{
    if (item_id == -1 && count == 0)
        return true;
    if (item_id == -1 && count)
        return false;
    return false;
}

void ItemStack::reset()
{
    MI_CpuFill8(this, 0, sizeof(ItemStack));
    item_id = -1;
}

bool rucksack_has_free_slot(void)
{
    return container_free_slots(CONTAINER_RUCKSACK) != 0;
}

/* How much freshness an item loses in a day besides its own decay_class. In Winter it loses only
 * that. */
#define FRESHNESS_LOSS_BASE 1
#define FRESHNESS_LOSS_SUMMER 2

/* A day passes. What the player carries, and what lies in the refrigerator and the cabinet, gets
 * less fresh; what is in the Quality Improver gets a little better. Mythic Stone storage keeps
 * its items as they are. */
void item_grades_daily_update(void)
{
    int base_loss = 0;
    GameState *game_state;
    ItemDataBase *items;
    ItemStack *stack;
    unsigned int i;
    int material;
    unsigned int random_bits;

    /* The date has already moved on: the night into Summer 1 is a Summer one. */
    switch (game_date_season_get()) {
    case SEASON_SPRING:
    case SEASON_FALL:
        base_loss = FRESHNESS_LOSS_BASE;
        break;
    case SEASON_SUMMER:
        base_loss = FRESHNESS_LOSS_SUMMER;
        break;
    }

    game_state = GameState::instance();
    items = ItemDataBase::instance();

    {
        ItemStack *stack = game_state->rucksack_base();
        unsigned int slot_count = game_state->stat_get(STAT_RUCKSACK_PAGES) * ITEM_SLOTS_PER_PAGE;
        unsigned int i;
        for (i = 0; i < slot_count; i++, stack++) {
            if (stack->is_graded() && stack->freshness != 0) {
                unsigned int decay_class = items->decay_class(stack->item_id);
                unsigned int loss = freshness_daily_loss(base_loss, decay_class, 1);
                stack->freshness = stack->freshness > loss ? stack->freshness - loss : 0;
            }
        }
    }

    {
        ItemStack *stack = game_state->toolbar_base();
        unsigned int i;
        for (i = 0; i < TOOLBAR_SLOT_COUNT; i++, stack++) {
            if (stack->is_graded() && stack->freshness != 0) {
                unsigned int decay_class = items->decay_class(stack->item_id);
                unsigned int loss = freshness_daily_loss(base_loss, decay_class, 1);
                stack->freshness = stack->freshness > loss ? stack->freshness - loss : 0;
            }
        }
    }

    if (game_state->stat_get(STAT_REFRIGERATOR_OWNED) != 0) {
        material = game_state->stat_get(STAT_REFRIGERATOR_MATERIAL);
        if (material != MATERIAL_MYTHIC_STONE) {
            ItemStack *stack = game_state->refrigerator_base();
            unsigned int slot_count =
                storage_page_count(game_state->refrigerator_upgrade_level()) * ITEM_SLOTS_PER_PAGE;
            int divisor = storage_decay_divisor(material);
            unsigned int i;
            for (i = 0; i < slot_count; i++, stack++) {
                if (stack->item_id != -1 && stack->freshness != 0) {
                    unsigned int decay_class = items->decay_class(stack->item_id);
                    unsigned int loss = freshness_daily_loss(base_loss, decay_class, divisor);
                    stack->freshness = stack->freshness > loss ? stack->freshness - loss : 0;
                }
            }
        }
    }

    if (game_state->stat_get(STAT_CABINET_OWNED) != 0) {
        material = game_state->stat_get(STAT_CABINET_MATERIAL);
        if (material != MATERIAL_MYTHIC_STONE) {
            ItemStack *stack = game_state->cabinet_base();
            unsigned int slot_count =
                storage_page_count(game_state->cabinet_upgrade_level()) * ITEM_SLOTS_PER_PAGE;
            int divisor = storage_decay_divisor(material);
            unsigned int i;
            for (i = 0; i < slot_count; i++, stack++) {
                if (stack->item_id != -1 && stack->freshness != 0) {
                    unsigned int decay_class = items->decay_class(stack->item_id);
                    unsigned int loss = freshness_daily_loss(base_loss, decay_class, divisor);
                    stack->freshness = stack->freshness > loss ? stack->freshness - loss : 0;
                }
            }
        }
    }

    if (game_state->stat_get(STAT_QUALITY_IMPROVER_OWNED) == 0)
        return;

    stack = game_state->quality_improver_base();
    for (i = 0; i < QUALITY_IMPROVER_PAGES * ITEM_SLOTS_PER_PAGE; i++, stack++) {
        unsigned int raised;
        if (stack->item_id == -1)
            continue;
        random_bits = rand_u32();
        raised = stack->quality + (random_bits & 1);
        if (raised >= ITEM_GRADE_MAX)
            raised = ITEM_GRADE_MAX;
        stack->quality = raised;
        random_bits >>= 1;
        raised = stack->size + (random_bits & 1);
        if (raised >= ITEM_GRADE_MAX)
            raised = ITEM_GRADE_MAX;
        stack->size = raised;
        random_bits >>= 1;
        raised = stack->freshness + (random_bits & 1);
        if (raised >= ITEM_GRADE_MAX)
            raised = ITEM_GRADE_MAX;
        stack->freshness = raised;
    }
}

bool item_find_in_rucksack(int id, u8 *page, u8 *slot, bool from_start)
{
    ItemStack *base = GameState::instance()->rucksack_base();
    u8 page_count = GameState::instance()->stat_get(STAT_RUCKSACK_PAGES);
    return stacks_find_or_reset(id, page, slot, base, page_count, ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_in_tool_box(int id, u8 *page, u8 *slot, bool from_start)
{
    ItemStack *base = GameState::instance()->tool_box_base();
    u8 page_count = storage_page_count(GameState::instance()->tool_box_upgrade_level());
    return stacks_find_or_reset(id, page, slot, base, page_count, ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start)
{
    ItemStack *base = GameState::instance()->refrigerator_base();
    u8 page_count = storage_page_count(GameState::instance()->refrigerator_upgrade_level());
    return stacks_find_or_reset(id, page, slot, base, page_count, ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_in_cabinet(int id, u8 *page, u8 *slot, bool from_start)
{
    ItemStack *base = GameState::instance()->cabinet_base();
    u8 page_count = storage_page_count(GameState::instance()->cabinet_upgrade_level());
    return stacks_find_or_reset(id, page, slot, base, page_count, ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start)
{
    ItemStack *base = GameState::instance()->beauty_box_base();
    u8 page_count = storage_page_count(GameState::instance()->beauty_box_upgrade_level());
    return stacks_find_or_reset(id, page, slot, base, page_count, ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_in_toolbar(int id, u8 *slot, bool from_start)
{
    unsigned char page = 0;
    ItemStack *base = GameState::instance()->toolbar_base();
    return stacks_find_or_reset(id, &page, slot, base, 1, TOOLBAR_SLOT_COUNT, from_start);
}

int item_count_in_rucksack(ItemId item_id)
{
    return container_count_units(item_id, CONTAINER_RUCKSACK);
}

int item_count_in_toolbar(ItemId item_id)
{
    return container_count_units(item_id, CONTAINER_TOOLBAR);
}

int item_count_in_tool_box(ItemId item_id)
{
    return container_count_units(item_id, CONTAINER_TOOL_BOX);
}

bool item_find_next_in_toolbar(int id, u8 *page, u8 *slot, bool from_start)
{
    if (!from_start) {
        if (*page != 0 || *slot >= TOOLBAR_SLOT_COUNT)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, GameState::instance()->toolbar_base(), 1,
                            TOOLBAR_SLOT_COUNT, from_start);
}

bool item_find_next_in_rucksack(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        unsigned int page_count = game_state->stat_get(STAT_RUCKSACK_PAGES);
        if (*page >= page_count || *slot >= ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->rucksack_base(),
                            game_state->stat_get(STAT_RUCKSACK_PAGES) & 0xff, ITEM_SLOTS_PER_PAGE,
                            from_start);
}

bool item_find_next_in_tool_box(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        unsigned int page_count = storage_page_count(game_state->tool_box_upgrade_level());
        if (*page >= page_count || *slot >= ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->tool_box_base(),
                            storage_page_count(game_state->tool_box_upgrade_level()),
                            ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_next_in_refrigerator(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        unsigned int page_count = storage_page_count(game_state->refrigerator_upgrade_level());
        if (*page >= page_count || *slot >= ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->refrigerator_base(),
                            storage_page_count(game_state->refrigerator_upgrade_level()),
                            ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_next_in_cabinet(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        unsigned int page_count = storage_page_count(game_state->cabinet_upgrade_level());
        /* One too many, but a slot always comes from a find. */
        if (*page >= page_count || *slot > ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->cabinet_base(),
                            storage_page_count(game_state->cabinet_upgrade_level()),
                            ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_next_in_beauty_box(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        unsigned int page_count = storage_page_count(game_state->beauty_box_upgrade_level());
        if (*page >= page_count || *slot >= ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->beauty_box_base(),
                            storage_page_count(game_state->beauty_box_upgrade_level()),
                            ITEM_SLOTS_PER_PAGE, from_start);
}

bool item_find_next_in_quality_improver(int id, u8 *page, u8 *slot, bool from_start)
{
    GameState *game_state = GameState::instance();
    if (!from_start) {
        if (*page >= QUALITY_IMPROVER_PAGES || *slot >= ITEM_SLOTS_PER_PAGE)
            from_start = true;
    }
    return stacks_find_next(id, page, slot, game_state->quality_improver_base(),
                            QUALITY_IMPROVER_PAGES, ITEM_SLOTS_PER_PAGE, from_start);
}
