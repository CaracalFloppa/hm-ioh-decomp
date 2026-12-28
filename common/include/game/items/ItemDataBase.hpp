/* The item catalog. */
#ifndef IOH_ITEMDATABASE_HPP
#define IOH_ITEMDATABASE_HPP

#include "common/singleton.h"
#include "common/types.h"

/* An item's quality, size and freshness add up to a percentage of its shipping value: this is
 * all of it. */
#define SHIP_VALUE_PERCENT_FULL 100

struct ItemRecord {
    char name[31];
    u8 decay_class;
    s32 sell_price; /* what Chen pays for one from your toolbar */
    s32 ship_value; /* at SHIP_VALUE_PERCENT_FULL; -1: cannot be shipped */
    s32 stamina;    /* what eating one restores, at quality and freshness 100 */
    s32 fullness;   /* what eating one restores, at size 100 */
    u8 discardable; /* 1: may be thrown away */
    u8 eat_kind;    /* an EatKind */
    u8 dish;        /* 1: a cooked dish */
    u8 unk_33;      /* nothing reads it */
};
IOH_CHECK_OFFSET(ItemRecord, name, 0x00);
IOH_CHECK_OFFSET(ItemRecord, decay_class, 0x1F);
IOH_CHECK_OFFSET(ItemRecord, sell_price, 0x20);
IOH_CHECK_OFFSET(ItemRecord, ship_value, 0x24);
IOH_CHECK_OFFSET(ItemRecord, stamina, 0x28);
IOH_CHECK_OFFSET(ItemRecord, fullness, 0x2C);
IOH_CHECK_OFFSET(ItemRecord, discardable, 0x30);
IOH_CHECK_OFFSET(ItemRecord, eat_kind, 0x31);
IOH_CHECK_OFFSET(ItemRecord, dish, 0x32);
IOH_CHECK_OFFSET(ItemRecord, unk_33, 0x33);

enum EatKind {
    EAT_KIND_NONE,
    EAT_KIND_EAT,
    EAT_KIND_DRINK,
};

struct ItemDataBase : Singleton<ItemDataBase> {
    ItemDataBase();
    virtual ~ItemDataBase();

    void reload();
    ItemRecord *record(int item);
    unsigned char decay_class(int item);
    int sell_price(int item);
    int ship_value_scaled(int item, int quality, int size, unsigned char freshness);
    int stamina_scaled(int item, int quality, int freshness);
    int fullness_scaled(int item, int size);
    unsigned char eat_kind(int item);
    bool is_discardable(int item);
    bool is_edible(int item);
    bool is_dish(int item);
    bool is_shippable(int item);

    ItemRecord *records;
};

IOH_CHECK_SIZE(ItemRecord, 0x34);
IOH_CHECK_OFFSET(ItemDataBase, records, 0x04);
IOH_CHECK_SIZE(ItemDataBase, 0x08);

#endif
