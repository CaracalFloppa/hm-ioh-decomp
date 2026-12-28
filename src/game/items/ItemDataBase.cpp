/* The item catalog: what each item is called, costs and does. */
#include "game/items/ItemDataBase.hpp"

#include "common/heap.h"
#include "common/item_ids.hpp"
#include "common/language.hpp"

#include "game/cooking/cook_restores.hpp"

#include "system/filesystem/File.hpp"

// --------------------
// DATA
// --------------------

/* Only the English one is ever read. */
const char *item_database_filenames[LANGUAGE_COUNT] = {
    /* LANGUAGE_ENGLISH */ "rom/item/ItemDataBaseU.bin",
    /* LANGUAGE_FRENCH */ "rom/item/ItemDataBaseF.bin",
    /* LANGUAGE_GERMAN */ "rom/item/ItemDataBaseG.bin",
    /* LANGUAGE_ITALIAN */ "rom/item/ItemDataBaseI.bin",
    /* LANGUAGE_SPANISH */ "rom/item/ItemDataBaseS.bin",
};

// --------------------
// FUNCTIONS
// --------------------

ItemDataBase::ItemDataBase()
{
    int count;
    const char *path;

    records = 0;
    path = item_database_filenames[LANGUAGE_ENGLISH];
    File file;
    file.open(path);
    count = 0;
    file.read(4, &count);
    records = new ("ItemDataBase.cpp(75)") ItemRecord[count];
    file.read(count * sizeof(ItemRecord), records);
    file.close();
}

void ItemDataBase::reload()
{
    int count;
    const char *path;

    path = item_database_filenames[LANGUAGE_ENGLISH];
    File file;
    file.open(path);
    count = 0;
    file.read(4, &count);
    if (records != 0)
        /* Plain delete on an array: both free the same block of the heap. */
        delete records;
    records = new ("ItemDataBase.cpp(92)") ItemRecord[count];
    file.read(count * sizeof(ItemRecord), records);
    file.close();
}

ItemDataBase::~ItemDataBase()
{
    delete[] records;
}

ItemRecord *ItemDataBase::record(int item)
{
    return &records[item];
}

unsigned char ItemDataBase::decay_class(int item)
{
    return records[item].decay_class;
}

int ItemDataBase::sell_price(int item)
{
    return records[item].sell_price;
}

/* What shipping one pays, at least 1 G; -1 for an item that cannot be shipped. */
int ItemDataBase::ship_value_scaled(int item, int quality, int size, unsigned char freshness)
{
    int value = records[item].ship_value;

    if (value != -1) {
        value = (float)(value * (quality + size + freshness)) / SHIP_VALUE_PERCENT_FULL;
        if (value < 1)
            value = 1;
    }
    return value;
}

/* The Stamina eating one restores. A cooked dish other than the Failed Dish restores
 * what its recipe is written down as (cook_dish_restore_sums), not its own record's and not
 * what this one was cooked with. */
int ItemDataBase::stamina_scaled(int item, int quality, int freshness)
{
    short stamina = 0;
    short fullness = 0;
    int value;

    if (!is_dish(item) || item == ITEM_FAILED_DISH) {
        value = records[item].stamina;
    } else {
        cook_dish_restore_sums(&stamina, &fullness, item);
        value = stamina;
    }
    return (float)value * ((float)(quality + freshness) / 100.0f / 2.0f);
}

/* The Fullness eating one restores, in the same way. */
int ItemDataBase::fullness_scaled(int item, int size)
{
    short stamina = 0;
    short fullness = 0;
    int value;

    if (!is_dish(item) || item == ITEM_FAILED_DISH) {
        value = records[item].fullness;
    } else {
        cook_dish_restore_sums(&stamina, &fullness, item);
        value = fullness;
    }
    return (float)value * ((u32)size / 100.0f);
}

unsigned char ItemDataBase::eat_kind(int item)
{
    return records[item].eat_kind;
}

bool ItemDataBase::is_discardable(int item)
{
    return (records[item].discardable == 1);
}

bool ItemDataBase::is_edible(int item)
{
    return records[item].eat_kind != EAT_KIND_NONE;
}

bool ItemDataBase::is_dish(int item)
{
    return (records[item].dish == 1);
}

bool ItemDataBase::is_shippable(int item)
{
    return records[item].ship_value >= 0;
}
