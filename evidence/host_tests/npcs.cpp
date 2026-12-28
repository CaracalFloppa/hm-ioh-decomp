// host-test: src/game/npcs/gift_reaction.cpp src/game/npcs/inhabitant_of_model.cpp
/* npcs.cpp: the inhabitants' gift reactions and the special models' characters (docs/systems/npcs.md): the nibble
 * order of the reaction tables, the items with a fixed reaction, the dog held out, and inhabitant_of_model's
 * special models 102..156. */
#include "host_check.hpp"

#include "common/animal_types.hpp"
#include "common/item_ids.hpp"
#include "common/npc_ids.hpp"

#include "game/npcs/inhabitant_of_model.hpp"
#include "game/npcs/gift_reaction.hpp"

namespace {

void test_nibbles()
{
    // Two reactions to a byte, the odd id in the high nibble: 0x21 is ids 1 (2) and 2 (1); 0x5A ids 3 and 4.
    const unsigned char row[] = {0x21, 0x5A};
    CHECK(reaction_get(1, row) == 2);
    CHECK(reaction_get(2, row) == 1);
    CHECK(reaction_get(3, row) == 5);
    CHECK(reaction_get(4, row) == 0xA);
}

void test_items()
{
    // The Turnip's row: Mark and Chelsea like it, Pierre and Felicia really like it, Taro loves it.
    CHECK(item_reaction_get(NPC_MARK, ITEM_TURNIP) == GIFT_LIKES);
    CHECK(item_reaction_get(NPC_CHELSEA, ITEM_TURNIP) == GIFT_LIKES);
    CHECK(item_reaction_get(NPC_PIERRE, ITEM_TURNIP) == GIFT_REALLY_LIKES);
    CHECK(item_reaction_get(NPC_FELICIA, ITEM_TURNIP) == GIFT_REALLY_LIKES);
    CHECK(item_reaction_get(NPC_TARO, ITEM_TURNIP) == GIFT_LOVES);
    // A middle row, Milk, whole: Vaughn loves it, Elliot is horrified by it (one reaction per
    // id 1..102, the odd ids in the high nibbles).
    static const char milk[] = "331632213333223202333133332322424244222242444222"
                               "222422242222444222222222244422224242244422422422244200";
    CHECK(item_reaction_get(NPC_VAUGHN, ITEM_MILK) == GIFT_LOVES);
    CHECK(item_reaction_get(NPC_ELLIOT, ITEM_MILK) == GIFT_HORROR);
    for (int id = 1; id <= 102; id++)
        CHECK(item_reaction_get(id, ITEM_MILK) == milk[id - 1] - '0');
    // The row after it, Cheese, whole as retail's bytes hold it.
    static const char cheese[] = "332532213333441322332133330343444422222422224222"
                                 "444242244242242222222222224424422242244222222422244200";
    for (int id = 1; id <= 102; id++)
        CHECK(item_reaction_get(id, ITEM_CHEESE) == cheese[id - 1] - '0');
    // The last row, Pet Food 2: ids 101 and 102 share its final byte, 0.
    CHECK(item_reaction_get(1, ITEM_PET_FOOD_2) == GIFT_LIKES);
    CHECK(item_reaction_get(99, ITEM_PET_FOOD_2) == GIFT_DISLIKES);
    CHECK(item_reaction_get(101, ITEM_PET_FOOD_2) == GIFT_SPECIAL);
    CHECK(item_reaction_get(102, ITEM_PET_FOOD_2) == GIFT_SPECIAL);
    // The tickets and the Wonderfuls make anyone talk instead; the Blue Feather reads as Likes for everyone.
    for (int id = 1; id <= 102; id++) {
        CHECK(item_reaction_get(id, ITEM_10000G_TICKET) == GIFT_TALK_INSTEAD);
        CHECK(item_reaction_get(id, ITEM_1000000G_TICKET) == GIFT_TALK_INSTEAD);
        CHECK(item_reaction_get(id, ITEM_BLUE_WONDERFUL) == GIFT_TALK_INSTEAD);
        CHECK(item_reaction_get(id, ITEM_INDIGO_WONDERFUL) == GIFT_TALK_INSTEAD);
        CHECK(item_reaction_get(id, ITEM_BLUE_FEATHER) == GIFT_LIKES);
    }
}

void test_held_animals()
{
    // The dog has a row; every other held animal gets no reaction.
    CHECK(animal_reaction_get(1, ANIMAL_DOG) == GIFT_REALLY_LIKES);
    CHECK(animal_reaction_get(4, ANIMAL_DOG) == GIFT_DISLIKES);
    CHECK(animal_reaction_get(NPC_PIERRE, ANIMAL_DOG) == GIFT_DISLIKES);
    for (int animal = 0; animal < 16; animal++) {
        if (animal != ANIMAL_DOG)
            CHECK(animal_reaction_get(1, animal) == GIFT_NONE);
    }
}

void test_id_lookup()
{
    // Ids below the special models are their own character; 102..156 map through the table.
    CHECK(!npc_is_event_model(NPC_PLAYER_M - 1));
    CHECK(npc_is_event_model(NPC_PLAYER_M));
    CHECK(npc_is_event_model(NPC_ID_COUNT));
    CHECK(!npc_is_event_model(NPC_ID_COUNT + 1));
    CHECK(!npc_is_event_model(-1));
    for (int id = 0; id < NPC_PLAYER_M; id++)
        CHECK(inhabitant_of_model(id) == id);
    CHECK(inhabitant_of_model(NPC_PLAYER_M) == NPC_MARK);
    CHECK(inhabitant_of_model(NPC_MARK_STAND) == NPC_MARK);
    CHECK(inhabitant_of_model(NPC_PIERRE_STAND) == NPC_PIERRE);
    CHECK(inhabitant_of_model(NPC_ID_COUNT + 1) == NPC_ID_COUNT + 1);
    // Each special model's character: the player models, the event models (FALSE_*) and the standing ones.
    static const struct {
        int model;
        int character;
    } specials[] = {
        {NPC_PLAYER_M, NPC_MARK},
        {NPC_PLAYER_M_RUN, NPC_MARK},
        {NPC_PLAYER_M_TOOL, NPC_MARK},
        {NPC_PLAYER_M_RAISE, NPC_MARK},
        {NPC_PLAYER_W, NPC_CHELSEA},
        {NPC_PLAYER_W_RUN, NPC_CHELSEA},
        {NPC_PLAYER_W_TOOL, NPC_CHELSEA},
        {NPC_PLAYER_W_RAISE, NPC_CHELSEA},
        {NPC_PLAYER_W_DANCE, NPC_CHELSEA},
        {NPC_FALSE_VAUGHN, NPC_VAUGHN},
        {NPC_FALSE_ELLIOT, NPC_ELLIOT},
        {NPC_FALSE_DENNY, NPC_DENNY},
        {NPC_FALSE_SHEA, NPC_SHEA},
        {NPC_FALSE_PIERRE, NPC_PIERRE},
        {NPC_FALSE_PIERRE2, NPC_PIERRE},
        {NPC_FALSE_JULIA, NPC_JULIA},
        {NPC_FALSE_JULIA2, NPC_JULIA},
        {NPC_FALSE_NATALIE, NPC_NATALIE},
        {NPC_FALSE_NATALIE2, NPC_NATALIE},
        {NPC_FALSE_LANNA, NPC_LANNA},
        {NPC_FALSE_LANNA2, NPC_LANNA},
        {NPC_FALSE_SABRINA, NPC_SABRINA},
        {NPC_FALSE_SABRINA2, NPC_SABRINA},
        {NPC_FALSE_WITCH_PRINCESS, NPC_WITCH_PRINCESS},
    };
    for (const auto &row : specials)
        CHECK(inhabitant_of_model(row.model) == row.character);
    // The standing models follow the residents' order: id + (NPC_MARK_STAND - NPC_MARK), as
    // Inhabitant's constructor picks a standing resident's model.
    for (int id = NPC_MARK; id <= NPC_HARVEST_GODDESS; id++)
        CHECK(inhabitant_of_model(id + (NPC_MARK_STAND - NPC_MARK)) == id);
    CHECK(NPC_HARVEST_GODDESS_STAND + 1 == NPC_ID_COUNT);
    // Every special model but the last stands for a character 1..30.
    for (int id = NPC_PLAYER_M; id < NPC_ID_COUNT; id++) {
        CHECK(inhabitant_of_model(id) >= 1);
        CHECK(inhabitant_of_model(id) <= NPC_HARVEST_GODDESS);
    }
}

} // namespace

int main()
{
    test_nibbles();
    test_items();
    test_held_animals();
    test_id_lookup();
    return host_check_report("npcs");
}
