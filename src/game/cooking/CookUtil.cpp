/* CookUtil.cpp: the cooking helpers: the pot's ingredient record (CookIngredient) and its recipe
 * checks over a pot of six, a dish's recipe slots from cookstuff.bin and its topping records from
 * cooktopping.bin.
 *
 * The record is in game/cooking/CookUtil.hpp.
 */
#include "game/cooking/CookUtil.hpp"

#include "common/heap.h"
#include "common/item_ids.hpp"

#include "game/game_state/game_state.hpp"
#include "game/items/item_containers.hpp"
#include "game/items/item_stack.hpp"

#include "system/filesystem/File.hpp"

// --------------------
// DATA
// --------------------

static const char *s_cookstuff_path = "rom/cooking/cookstuff.bin";
static const char *s_cooktopping_path = "rom/cooking/cooktopping.bin";

/* The dish made last (dish_make). */
static ItemStack s_dish;

/* The containers find_best searches first (item_find_next_in_list's kinds). */
static const int s_search_containers[] = {CONTAINER_RUCKSACK, CONTAINER_TOOLBAR};

/* The containers a made dish is stored into: the rucksack, then the equipment (dish_make). */
static const int s_store_containers[] = {CONTAINER_RUCKSACK, CONTAINER_TOOLBAR};

// --------------------
// FUNCTIONS
// --------------------

/* Record the dish just made as its recipe's best when its quality + size + freshness beats the
 * recorded best's (GameState::recipe_best_get / _set). The Failed Dish records nothing. */
void CookIngredient::recipe_best_set(ItemStack *dish)
{
    DishGrades best;
    GameState *game_state;
    int new_total;
    int best_total;

    if (dish->item_id == ITEM_FAILED_DISH) {
        return;
    }
    game_state = GameState::instance();
    best = *game_state->recipe_best_get(dish->item_id);
    new_total = dish->quality + dish->size + dish->freshness;
    best_total = best.quality + best.size + best.freshness;
    if (new_total <= best_total) {
        return;
    }
    game_state->recipe_best_set(dish->item_id, &dish->quality);
}

/* Make `count` of `recipe` from the pot's ingredients: each ingredient (up to the first empty one)
 * gives `count` from its stack (clearing the slot when that uses the stack up) and its quality,
 * size and freshness to the dish's averages; the dish's stack (s_dish) goes to the first of the
 * rucksack and the equipment that takes it (ItemStack::store_units_any) and is returned. */
ItemStack *CookIngredient::dish_make(CookIngredient *pot, int recipe, unsigned int count)
{
    int ingredient_count;
    int sum_freshness;
    int sum_quality;
    int sum_size;
    int i;
    ItemStack *stack;

    s_dish.reset();
    ingredient_count = 0;
    sum_freshness = 0;
    s_dish.item_id = recipe;
    sum_quality = 0;
    sum_size = 0;
    s_dish.count = count;
    for (i = 0; i < COOK_POT_ITEMS; i++, pot++) {
        if (pot->container == -1) {
            break;
        }
        ingredient_count++;
        stack = pot->stack();
        pot->item = stack->item_id;
        sum_freshness += stack->freshness;
        sum_quality += stack->quality;
        sum_size += stack->size;
        /* No recipe names an item twice; in one that did, both pot slots would point at one stack
         * (pot_items_build) and the second would find it cleared: the batch would cost half. */
        if (stack->count > count) {
            stack->count = (u8)(stack->count - count);
        } else {
            pot->stack_clear();
        }
    }
    s_dish.freshness = sum_freshness / ingredient_count;
    s_dish.quality = sum_quality / ingredient_count;
    s_dish.size = sum_size / ingredient_count;
    {
        ItemStack copy = s_dish;
        copy.store_units_any(s_store_containers, ARRAY_COUNT(s_store_containers));
    }
    return &s_dish;
}

/* The dish the pot makes for `recipe`: the averages of the ingredients' quality, size and
 * freshness, and the Failed Dish when an extra ingredient has no topping record. */
ItemStack *CookIngredient::dish_preview_build(ItemStack *dish, CookIngredient *pot, int recipe)
{
    short slots[COOK_POT_ITEMS];
    int topping_count;
    CookTopping *toppings;
    bool failed;
    int count;
    int sum_freshness;
    int sum_quality;
    int sum_size;
    CookIngredient *ingredient;
    int i;

    dish->reset();
    dish->count = 1;
    cook_recipe_slots_read(slots, recipe);
    toppings = cook_toppings_load(&topping_count, recipe);
    failed = false;
    count = 0;
    sum_freshness = 0;
    sum_quality = 0;
    sum_size = 0;
    /* `pot` and `ingredient` walk the pot together. */
    for (i = 0, ingredient = pot; i < COOK_POT_ITEMS; count++, pot++, ingredient++, i++) {
        if (pot->container == -1) {
            break;
        }
        ItemStack *stack = ingredient->stack();
        sum_freshness += stack->freshness;
        sum_quality += stack->quality;
        sum_size += stack->size;
        if (!cook_recipe_slots_contain(stack->item_id, slots)) {
            if (CookTopping::find(toppings, topping_count, stack->item_id) == 0) {
                failed = true;
            }
        }
    }
    dish->freshness = sum_freshness / count;
    dish->quality = sum_quality / count;
    dish->size = sum_size / count;
    if (failed) {
        dish->item_id = ITEM_FAILED_DISH;
    } else {
        dish->item_id = recipe;
    }
    delete[] toppings;
    return dish;
}

/* Whether every ingredient the recipe journal recorded for `recipe` is at hand (up to five; the
 * first -1 ends the list). */
bool cook_recorded_ingredients_available(int recipe)
{
    int i;
    GameState *game_state;
    int result;

    game_state = GameState::instance();
    for (i = 0; i < RECIPE_INGREDIENTS; i++) {
        result = game_state->recipe_ingredient_get(recipe, i);
        if (result == -1)
            return true;
        if (!cook_ingredient_available(result))
            return false;
    }
    return true;
}

/* Whether every base ingredient of dish `recipe` is at hand: read its six recipe slots
 * (cook_recipe_slots_read), stop at the -1 terminator and require every real entry to be
 * available. */
bool cook_base_ingredients_available(int recipe)
{
    short values[COOK_POT_ITEMS];
    int i;

    cook_recipe_slots_read(values, recipe);
    for (i = 0; i < ARRAY_COUNT(values); i++) {
        if (values[i] == -1) {
            break;
        }
        if (!cook_ingredient_available(values[i])) {
            return false;
        }
    }
    return true;
}

/* How many of the dish the pot's ingredients make: the smallest count among the held
 * stacks (up to six, to the first empty ingredient), at most 0xFF. */
int CookIngredient::pot_max_make_count(CookIngredient *pot)
{
    u16 max_count;
    int i;
    CookIngredient *ingredient;

    ingredient = pot;
    max_count = 0xff;
    /* `pot` and `ingredient` walk the pot together. */
    for (i = 0; i < COOK_POT_ITEMS; i++, pot++, ingredient++) {
        if (pot->container == -1) {
            break;
        }
        if (max_count > ingredient->stack()->count) {
            max_count = ingredient->stack()->count;
        }
    }
    return max_count;
}

/* After a dish is cooked, write the pot's ingredients that are not among the recipe's own
 * slots (cook_recipe_slots_read) into the recipe journal, in order. */
void CookIngredient::recipe_journal_record(CookIngredient *pot, int recipe)
{
    GameState &game_state = *GameState::instance();
    int item;
    int count;
    int i;
    short slots[COOK_POT_ITEMS];

    game_state.recipe_ingredients_clear(recipe);
    cook_recipe_slots_read(slots, recipe);
    count = 0;
    for (i = 0; i < COOK_POT_ITEMS; i++, pot++) {
        if (pot->container == -1) {
            return;
        }
        item = pot->item;
        if (!cook_recipe_slots_contain(item, slots)) {
            game_state.recipe_ingredient_set(recipe, item, count);
            count++;
        }
    }
}

/* Fill the pot for the chosen dish: first the recipe's own slots (cook_recipe_slots_read), then,
 * unless `choice` is COOK_MAKE_BASIC, the ingredients recorded in the recipe journal, each taken
 * from where find_best finds it. */
void CookIngredient::pot_items_build(CookIngredient *pot, int recipe, int choice, int pot_choice)
{
    short slots[COOK_POT_ITEMS];
    int count;
    int j;
    int item;
    GameState *game_state;

    for (int i = 0; i < COOK_POT_ITEMS; i++) {
        pot[i].container = -1;
    }
    count = 0;
    cook_recipe_slots_read(slots, recipe);
    for (int i = 0; i < COOK_POT_ITEMS; i++, count++) {
        if (slots[i] == -1) {
            break;
        }
        pot[i].find_best(slots[i], pot_choice);
    }
    if (count == COOK_POT_ITEMS || choice == COOK_MAKE_BASIC) {
        return;
    }
    game_state = GameState::instance();
    j = 0;
    while ((item = game_state->recipe_ingredient_get(recipe, j)) != -1) {
        pot[count].find_best(item, pot_choice);
        count++;
        j++;
        if (count >= COOK_POT_ITEMS) {
            return;
        }
    }
}

/* Read `recipe`'s six recipe slots from cookstuff.bin. */
short *cook_recipe_slots_read(short *out, int recipe)
{
    const char *path = s_cookstuff_path;
    u16 dish; /* the record's dish, passed over */
    File file;

    file.open(path);
    file.seek(GameState::instance()->recipe_index(recipe) * sizeof(CookStuffRecord), FS_SEEK_CUR);
    file.read(sizeof(dish), &dish);
    file.read(COOK_POT_ITEMS * sizeof(s16), out);
    return out;
}

/* No ingredient. */
CookIngredient::CookIngredient()
{
    container = -1;
    page = 0;
    slot = 0;
    item = -1;
}

/* Hold the ingredient at (`container`, `page`, `slot`). */
void CookIngredient::hold_at(int container, int page, int slot)
{
    this->container = container;
    this->page = page;
    this->slot = slot;
}

/* The held item's stack. */
ItemStack *CookIngredient::stack()
{
    return container_stack_read(container, page, slot);
}

/* Clear the held item's slot (the stack is used up). */
void CookIngredient::stack_clear()
{
    container_stack_clear(container, page, slot);
}

/* Load `recipe`'s topping records from cooktopping.bin into a new block; their number goes to
 * *count. */
CookTopping *cook_toppings_load(int *count, int recipe)
{
    const char *path = s_cooktopping_path;
    File file;
    short start;
    short end;
    CookTopping *records;

    file.open(path);
    file.seek((GameState::instance()->recipe_index(recipe) + 1) * sizeof(start), FS_SEEK_CUR);
    file.read(sizeof(start), &start);
    file.read(sizeof(end), &end);
    *count = (unsigned int)(end - start) / sizeof(CookTopping);
    records = new ("CookUtil.cpp(581)") CookTopping[*count];
    file.seek(start, FS_SEEK_SET);
    file.read(*count * sizeof(CookTopping), records);
    return records;
}

/* The topping record of `item` among a dish's `count` records (cook_toppings_load), from
 * the second on (the first is the dish's base); 0 when none is. */
CookTopping *CookTopping::find(CookTopping *records, unsigned int count, int item)
{
    for (unsigned int i = 1; i < count; i++) {
        if (item == records[i].item) {
            return &records[i];
        }
    }
    return 0;
}

/* Whether `item` is one of the recipe's six slots (cook_recipe_slots_read; -1 ends them). */
bool cook_recipe_slots_contain(int item, short *slots)
{
    int i;
    for (i = 0; i < COOK_POT_ITEMS; i++) {
        if (slots[i] == -1)
            return false;
        if (item == slots[i])
            return true;
    }
    return false;
}

/* Point the ingredient at the best stack of `item` at hand under the pot's choice `pot_choice`
 * (is_better: the highest quality, size or freshness first, or for COOK_POT_RANDOM the lowest
 * total of the three; then the larger count) in the rucksack and the toolbar, then, for an item
 * the refrigerator can hold (ITEM_TURNIP up to ITEM_FAILED_DISH), in the refrigerator. */
void CookIngredient::find_best(int item, int pot_choice)
{
    int index = -1;
    unsigned char page = 0xff;
    unsigned char slot = 0xff;

    while (item_find_next_in_list(item, s_search_containers, ARRAY_COUNT(s_search_containers),
                                  &index, &page, &slot, 0)) {
        if (container == -1) {
            hold_at(s_search_containers[index], page, slot);
        } else {
            ItemStack *best = stack();
            ItemStack *entry = container_stack_read(s_search_containers[index], page, slot);
            if (is_better(best, entry, pot_choice))
                hold_at(s_search_containers[index], page, slot);
        }
    }

    if (item < ITEM_TURNIP || item >= ITEM_RAW_RICE)
        return;

    page = 0xff;
    if (!item_find_next(item, CONTAINER_REFRIGERATOR, &page, &slot, false))
        return;

    do {
        if (container == -1) {
            hold_at(CONTAINER_REFRIGERATOR, page, slot);
        } else {
            ItemStack *best = stack();
            ItemStack *entry = container_stack_read(CONTAINER_REFRIGERATOR, page, slot);
            if (is_better(best, entry, pot_choice))
                hold_at(CONTAINER_REFRIGERATOR, page, slot);
        }
    } while (item_find_next(item, CONTAINER_REFRIGERATOR, &page, &slot, false));
}

/* The cook screen's ingredient pick: true when stack `other` beats `best`, the incumbent, under
 * `pot_choice` (find_best keeps the winner). COOK_POT_HIGH_QUALITY compares quality, then size,
 * then freshness; COOK_POT_BIG size, quality, freshness; COOK_POT_FRESH freshness, quality,
 * size. COOK_POT_RANDOM, for all its label, is no random pick: it takes the lower total of the
 * three, breaks ties in favor of the larger stack count, and keeps the incumbent on an exact
 * tie. */
bool CookIngredient::is_better(ItemStack *best, ItemStack *other, int pot_choice)
{
    switch (pot_choice) {
    case COOK_POT_HIGH_QUALITY:
        if (best->quality < other->quality)
            return true;
        if (best->quality > other->quality)
            return false;
        if (best->size < other->size)
            return true;
        if (best->size > other->size)
            return false;
        if (best->freshness < other->freshness)
            return true;
        if (best->freshness > other->freshness)
            return false;
        if (best->count < other->count)
            return true;
        break;
    case COOK_POT_BIG:
        if (best->size < other->size)
            return true;
        if (best->size > other->size)
            return false;
        if (best->quality < other->quality)
            return true;
        if (best->quality > other->quality)
            return false;
        if (best->freshness < other->freshness)
            return true;
        if (best->freshness > other->freshness)
            return false;
        if (best->count < other->count)
            return true;
        break;
    case COOK_POT_FRESH:
        if (best->freshness < other->freshness)
            return true;
        if (best->freshness > other->freshness)
            return false;
        if (best->quality < other->quality)
            return true;
        if (best->quality > other->quality)
            return false;
        if (best->size < other->size)
            return true;
        if (best->size > other->size)
            return false;
        if (best->count < other->count)
            return true;
        break;
    case COOK_POT_RANDOM: {
        int best_sum = best->quality + best->size + best->freshness;
        int other_sum = other->quality + other->size + other->freshness;

        if (best_sum > other_sum)
            return true;
        if (best_sum < other_sum)
            return false;
        if (best->count < other->count)
            return true;
        break;
    }
    }
    return false;
}

/* Never used. Many files have such a word: docs/architecture.md, "Memory". */
static u32 s_unk_021a728c;

/* The containers searched first: the same two as s_search_containers. */
static const int s_hand_containers[] = {CONTAINER_RUCKSACK, CONTAINER_TOOLBAR};

/* Whether item `id` is at hand for cooking: in the rucksack or the toolbar, or, for an item the
 * refrigerator can hold, in the refrigerator. */
bool cook_ingredient_available(int id)
{
    unsigned char page;
    unsigned char slot;
    int index;

    index = -1;
    page = 0xff;
    slot = 0xff;
    if (item_find_next_in_list(id, s_hand_containers, ARRAY_COUNT(s_hand_containers), &index, &page,
                               &slot, 1)) {
        return true;
    }
    if (id < ITEM_TURNIP || id >= ITEM_RAW_RICE) {
        return false;
    }
    page = 0xff;
    return item_find_next(id, CONTAINER_REFRIGERATOR, &page, &slot, true);
}
