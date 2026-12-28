// host-test: src/game/items/ItemDataBase.cpp src/system/filesystem/File.cpp
/* items.cpp: the item catalog, ItemDataBase (docs/systems/items-and-rucksack.md), read from a catalog file the
 * test lays out in memory as ItemDataBaseU.bin is laid out: a record count, then 0x34 bytes per record. */
#include "game_heap.hpp"
#include "host_check.hpp"
#include "host_sdk.hpp"

#include <cstring>

#include <nitro/fs/file.h>

#include "common/item_ids.hpp"
#include "game/cooking/cook_restores.hpp"
#include "game/items/ItemDataBase.hpp"

template <class T> T *Singleton<T>::s_instance;

namespace {

/* A catalog file of up to six records (test_failed_dish lays out a longer one). */
struct CatalogueFile {
    s32 count;
    ItemRecord records[6];
};

CatalogueFile g_catalogue;
CatalogueFile g_second; /* what a reload finds after the file changed */
const CatalogueFile *g_current = &g_catalogue;
int g_opens;

ItemRecord make(const char *name, u8 decay, s32 sell, s32 ship, s32 stamina, s32 fullness, u8 discardable,
                u8 eat_kind, u8 dish)
{
    ItemRecord r;
    std::memset(&r, 0, sizeof(r));
    std::strncpy(r.name, name, sizeof(r.name) - 1);
    r.decay_class = decay;
    r.sell_price = sell;
    r.ship_value = ship;
    r.stamina = stamina;
    r.fullness = fullness;
    r.discardable = discardable;
    r.eat_kind = eat_kind;
    r.dish = dish;
    return r;
}

/* Record 0 a tool (not shippable, -1), 1 a crop, 2 a drink, 3 a cooked dish, 4 a record with another negative ship
 * value (-2: not shippable for is_shippable()), 5 a crop worth 1 G. */
void lay_out()
{
    g_catalogue.count = 6;
    g_catalogue.records[0] = make("Sickle", 0, 600, -1, 0, 0, 1, EAT_KIND_NONE, 0);
    g_catalogue.records[1] = make("Turnip", 3, 36, 60, 2, 3, 1, EAT_KIND_EAT, 0);
    g_catalogue.records[2] = make("Milk", 5, 100, 150, 4, 2, 0, EAT_KIND_DRINK, 0);
    g_catalogue.records[3] = make("Stew", 7, 200, 400, 99, 99, 1, EAT_KIND_EAT, 1);
    g_catalogue.records[4] = make("Odd", 0, 10, -2, 0, 0, 1, EAT_KIND_NONE, 0);
    g_catalogue.records[5] = make("Cheap", 0, 1, 1, 0, 0, 1, EAT_KIND_EAT, 0);
    g_second.count = 2;
    g_second.records[0] = make("Hoe", 0, 700, -1, 0, 0, 1, EAT_KIND_NONE, 0);
    g_second.records[1] = make("Potato", 3, 40, 80, 3, 3, 1, EAT_KIND_EAT, 0);
}

int g_effect_calls;

} // namespace

/* The cooked dish's effects: the test's own sums, so a dish's stamina and fullness come from here. */
void cook_dish_restore_sums(short *outX, short *outY, int id)
{
    g_effect_calls++;
    *outX = (short)(id == 3 ? 50 : 7);
    *outY = (short)(id == 3 ? 30 : 9);
}

/* The cartridge's one file: rom/item/ItemDataBaseU.bin holds *g_current; every other path is missing. */
extern "C" {
void FS_Init(u32) {}
u32 FS_TryLoadTable(void *, u32) { return 0; }

BOOL FS_ConvertPathToFileID(FSFileID *id, const char *path)
{
    id->arc = 0;
    id->file_id = 0;
    return std::strcmp(path, "rom/item/ItemDataBaseU.bin") == 0;
}

void FS_InitFile(FSFile *f) { std::memset(f, 0, sizeof(*f)); }

BOOL FS_OpenFileFast(FSFile *f, FSFileID)
{
    g_opens++;
    f->stat |= FS_FILE_STATUS_IS_FILE;
    f->prop.file.top = 0;
    f->prop.file.bottom = (u32)(4 + g_current->count * sizeof(ItemRecord));
    f->prop.file.pos = 0;
    return 1;
}

BOOL FS_OpenFile(FSFile *f, const char *path)
{
    FSFileID id;
    if (!FS_ConvertPathToFileID(&id, path))
        return 0;
    return FS_OpenFileFast(f, id);
}

BOOL FS_CloseFile(FSFile *f)
{
    f->stat &= ~(u32)FS_FILE_STATUS_IS_FILE;
    return 1;
}

BOOL FS_SeekFile(FSFile *f, s32 offset, FSSeekFileMode)
{
    f->prop.file.pos = (u32)offset;
    return 1;
}

s32 FS_ReadFile(FSFile *f, void *dst, s32 len)
{
    s32 left = (s32)(f->prop.file.bottom - f->prop.file.pos);
    s32 n = len < left ? len : left;
    std::memcpy(dst, reinterpret_cast<const u8 *>(g_current) + f->prop.file.pos, n);
    f->prop.file.pos += (u32)n;
    return n;
}
}

namespace {

void test_load()
{
    g_current = &g_catalogue;
    int opens = g_opens;
    int blocks = g_allocated_len;
    ItemDataBase *db = new ItemDataBase;
    CHECK(ItemDataBase::instance() == db);
    CHECK(g_opens == opens + 1); // the constructor opens the catalog once
    CHECK(g_allocated_len == blocks + 2); // the object and one block of count records
    CHECK(std::strcmp(db->record(1)->name, "Turnip") == 0 && db->record(5) == db->records + 5);
    CHECK(db->decay_class(2) == 5 && db->sell_price(0) == 600 && db->sell_price(1) == 36);
    CHECK(db->eat_kind(1) == EAT_KIND_EAT && db->eat_kind(2) == EAT_KIND_DRINK && db->eat_kind(0) == EAT_KIND_NONE);
    CHECK(db->is_edible(2) && !db->is_edible(0));
    CHECK(db->is_dish(3) && !db->is_dish(1));
    CHECK(db->is_discardable(1) && !db->is_discardable(2));
    CHECK(!db->is_shippable(0) && db->is_shippable(1) && db->is_shippable(5));
    delete db;
    CHECK(ItemDataBase::instance() == 0); // the Singleton base clears the instance
    CHECK(g_allocated_len == blocks && g_rejected_frees == 0);
}

void test_ship_value()
{
    g_current = &g_catalogue;
    ItemDataBase db;
    // The value at grade 100 is the whole listed value; quality, size and freshness add up to the percentage.
    CHECK(db.ship_value_scaled(1, 40, 30, 30) == 60);
    CHECK(db.ship_value_scaled(1, 100, 100, 100) == 180); // each at 100: three times the listed value
    CHECK(db.ship_value_scaled(1, 33, 33, 33) == 59);     // 60 * 99 / 100 = 59.4: rounded down
    // Never below 1 for a shippable item, even at grade 0.
    CHECK(db.ship_value_scaled(1, 0, 0, 0) == 1);
    CHECK(db.ship_value_scaled(5, 20, 20, 9) == 1);
    // -1 (not shippable) passes through unscaled.
    CHECK(db.ship_value_scaled(0, 100, 100, 100) == -1);
    // Only -1 passes through: another negative value is scaled and then floored at 1, though is_shippable() says no
    // (retail's catalog has no negative value but -1; docs/systems/items-and-rucksack.md, For modders).
    CHECK(!db.is_shippable(4) && db.ship_value_scaled(4, 40, 30, 30) == 1);
    // freshness is the u8 parameter: 200, the fresh maximum, counts as 200.
    CHECK(db.ship_value_scaled(1, 0, 0, 200) == 120);
}

void test_effects()
{
    g_current = &g_catalogue;
    ItemDataBase db;
    int calls = g_effect_calls;
    // Stamina: the stored value scaled by (quality + freshness) / 100 / 2, rounded toward 0.
    CHECK(db.stamina_scaled(1, 100, 100) == 2);
    CHECK(db.stamina_scaled(1, 50, 50) == 1);
    CHECK(db.stamina_scaled(1, 0, 0) == 0);
    CHECK(db.stamina_scaled(2, 200, 200) == 8); // a drink is no dish: its stored value
    // Fullness: the stored value scaled by size / 100.
    CHECK(db.fullness_scaled(1, 100) == 3 && db.fullness_scaled(1, 50) == 1 && db.fullness_scaled(1, 0) == 0);
    CHECK(g_effect_calls == calls); // no dish asked: the cooking sums are never computed
    // A cooked dish takes the cooking sums (cook_dish_restore_sums's first for stamina, second for fullness), not its
    // stored 99s.
    CHECK(db.stamina_scaled(3, 100, 100) == 50 && db.fullness_scaled(3, 100) == 30);
    CHECK(db.stamina_scaled(3, 50, 0) == 12); // 50 * 0.25 = 12.5: rounded toward 0
    CHECK(g_effect_calls == calls + 3);
}

void test_failed_dish()
{
    // The Failed Dish is a dish, but its stored effects count (retail: -10 stamina, 1 fullness): the cooking sums
    // are not asked for it. Lay out a catalog long enough to hold its record.
    static struct {
        s32 count;
        ItemRecord records[ITEM_FAILED_DISH + 1];
    } big;
    big.count = ITEM_FAILED_DISH + 1;
    for (int i = 0; i < big.count; i++)
        big.records[i] = make("filler", 0, 0, -1, 0, 0, 1, EAT_KIND_NONE, 0);
    big.records[ITEM_FAILED_DISH] = make("Failed Dish", 0, -1, 1, -10, 1, 1, EAT_KIND_EAT, 1);
    g_current = reinterpret_cast<const CatalogueFile *>(&big);
    ItemDataBase db;
    int calls = g_effect_calls;
    CHECK(db.is_dish(ITEM_FAILED_DISH));
    CHECK(db.stamina_scaled(ITEM_FAILED_DISH, 100, 100) == -10);
    CHECK(db.stamina_scaled(ITEM_FAILED_DISH, 50, 50) == -5);
    CHECK(db.fullness_scaled(ITEM_FAILED_DISH, 100) == 1);
    CHECK(g_effect_calls == calls);
    g_current = &g_catalogue;
}

void test_reload()
{
    g_current = &g_catalogue;
    ItemDataBase db;
    int blocks = g_allocated_len;
    // reload reads the file again into a new block and frees the old one (its `delete`, not `delete[]`, frees the
    // same pointer: a record has no destructor, so the block has no count in front of it).
    g_current = &g_second;
    db.reload();
    CHECK(db.records != 0 && std::strcmp(db.record(0)->name, "Hoe") == 0 && db.sell_price(1) == 40);
    CHECK(g_allocated_len == blocks && g_rejected_frees == 0);
    g_current = &g_catalogue;
}

} // namespace

int main()
{
    lay_out();
    test_load();
    test_ship_value();
    test_effects();
    test_failed_dish();
    test_reload();
    return host_check_report("items");
}
