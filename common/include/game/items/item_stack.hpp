/* Some of one item: which item, how many, and what is special about these: a tool's Wonderfuls
 * and water, or the quality, size and freshness of what was grown, made, caught or cooked. */
#ifndef IOH_ITEM_STACK_H
#define IOH_ITEM_STACK_H

#include "common/types.h"

/* A page of the rucksack or of a storage piece holds ITEM_SLOTS_PER_PAGE stacks; a stack's index
 * in all of them is page * ITEM_SLOTS_PER_PAGE + slot. */
#define ITEM_SLOTS_PER_PAGE 12
#define RUCKSACK_PAGE_MAX 3
#define TOOLBAR_SLOT_COUNT 4
/* The toolbar's slots, by the button that uses them: X or up, A or right, B or down, Y or left. */
enum ToolbarSlot {
    TOOLBAR_SLOT_X,
    TOOLBAR_SLOT_A,
    TOOLBAR_SLOT_B,
    TOOLBAR_SLOT_Y,
};
#define TOOLBAR_SLOT_NONE 0xff /* GameState::toolbar_slot_selected when no slot is selected */
#define ITEM_STACK_MAX 99      /* the units one stack holds at most */
/* A storage piece (the Tool Box, Refrigerator, Cabinet, Beauty Box) has STORAGE_PAGES_PER_LEVEL
 * pages a level (storage_page_count), STORAGE_PAGE_MAX at the top one; the Quality Improver
 * QUALITY_IMPROVER_PAGES. */
#define STORAGE_PAGES_PER_LEVEL 3
/* A storage piece's upgrade level (GameState::tool_box_upgrade_level ..): how many of its three
 * upgrade stats are BUILD_DONE. */
enum StorageUpgrade {
    STORAGE_UPGRADE_NONE,
    STORAGE_UPGRADE_1,
    STORAGE_UPGRADE_2,
    STORAGE_UPGRADE_3,
};
#define STORAGE_PAGE_MAX 12
#define QUALITY_IMPROVER_PAGES 3

/* Two bytes of an ItemStack. */
union ItemStackPair {
    struct {
        u8 a;
        u8 b;
    };
    u8 v[2];
};

/* The most a quality, size or freshness can be; a fresh item's freshness. */
#define ITEM_GRADE_MAX 200

/* The three grades of an item, where they are kept as an array: the order of ItemStack's fields. */
enum ItemGrade {
    ITEM_GRADE_QUALITY,
    ITEM_GRADE_SIZE,
    ITEM_GRADE_FRESHNESS,
    ITEM_GRADE_COUNT,
};

/* With this many Orange Wonderfuls a watering can never runs dry. */
#define CAN_ORANGE_NO_DRAIN 5
/* With fewer, it holds this much water, and as much again for each. */
#define CAN_WATER_PER_ORANGE 50
#define PURPLE_WONDERFUL_PAY 2 /* G for each Purple Wonderful on the tool, per action */
/* A tool holds its base Wonderful slots (wonderful_slots) plus this many for each Indigo Wonderful
 * fitted. */
#define WONDERFUL_SLOTS_PER_INDIGO 5

/* What sort of thing an item is, by its id: which containers take it, and whether it shares a
 * slot. Tools and held animals never do. */
enum ItemClass {
    /* nothing, or what is never carried: the rucksacks, the six king fish, the coins */
    ITEM_CLASS_NONE = 0,
    ITEM_CLASS_TOOL = 1, /* all but the Fishing Rod; toolbar, rucksack, tool box */
    /* the Fishing Rod, the Bell, medicines, potions, seeds; kept with the tools */
    ITEM_CLASS_SUPPLY = 2,
    ITEM_CLASS_FOOD = 3,      /* crops, products, fish and dishes; refrigerator */
    ITEM_CLASS_GOODS = 4,     /* grains, flowers, ores, materials, feed; cabinet */
    ITEM_CLASS_ACCESSORY = 5, /* beauty box */
    ITEM_CLASS_ANIMAL = 6,    /* held in the hands */
};

/* The letter the detail panel gives an item, by its quality, size and freshness added up. */
enum QualityRank {
    QUALITY_RANK_D,
    QUALITY_RANK_C,
    QUALITY_RANK_B,
    QUALITY_RANK_A,
    QUALITY_RANK_S,
    QUALITY_RANK_COUNT,
};

/* The sums the ranks start at. */
#define QUALITY_RANK_C_MIN 300
#define QUALITY_RANK_B_MIN 400
#define QUALITY_RANK_A_MIN 500
#define QUALITY_RANK_S_MIN 590

struct ItemStack {
    union {
        struct {
            /* How many Wonderfuls of each color are fitted to a tool. */
            u8 purple : 6; /* pay for each use */
            u8 green : 2;
            u8 red : 4;             /* a longer reach */
            u8 blue : 4;            /* a wider reach */
            u8 yellow : 4;          /* the tool's level */
            u8 orange : 4;          /* more yield; a can's water */
            u8 indigo : 4;          /* more slots */
            u8 wonderful_slots : 4; /* how many the tool can take at first */
            u8 quality;
            u8 size;
        };
        /* The same bytes in twos: a stack is copied this way. */
        ItemStackPair pairs[3];
    };
    u8 freshness;
    u8 water; /* in a watering can */
    s16 item_id;
    u16 count;

    /* A container is a ContainerKind. With `match_grades`, only stacks with the same three
     * grades count. */
    bool take_units(int container, int match_grades);
    int room_in(int container, int match_grades);
    int count_units(int container);
    bool store_units_any(const int *list, int list_count);
    bool store_units(int container);
    QualityRank quality_rank();
    ItemClass item_class();
    bool is_graded();
    bool is_empty();
    void reset();
    /* Whether the units of `stack`, the same item, may be added to this one. `graded` is its
     * is_graded. */
    bool can_merge(ItemStack *stack, int graded);
    bool holds_item()
    {
        return !is_empty();
    }
};

IOH_CHECK_OFFSET(ItemStack, freshness, 0x06);
IOH_CHECK_OFFSET(ItemStack, item_id, 0x08);
IOH_CHECK_OFFSET(ItemStack, count, 0x0A);
IOH_CHECK_SIZE(ItemStack, 0x0C);

#endif
