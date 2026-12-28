/* egg_record.hpp: EggRecord, the ranch's egg records (GameState::eggs). */
#ifndef IOH_EGG_RECORD_HPP
#define IOH_EGG_RECORD_HPP

#include "common/types.h"

struct ItemStack;
struct AnimalRecord;

/* One egg on the ranch, GameState::eggs. A record is free when serial is 0xFF; a laying chicken
 * fills one through GameState::egg_add / init_from_animal, AnimalManager::spawn_eggs puts an Egg on
 * the field for each record on the current map, and Egg::pick_up turns it into the egg item through
 * build_stack. */
struct EggRecord {
    EggRecord();  /* a free slot (the GameState constructor builds the 12) */
    ~EggRecord(); /* empty */
    void init_from_animal(AnimalRecord *animal);
    void build_stack(ItemStack *stack); /* the egg item (77) */
    void set_free();
    bool is_free();
    void map_resolve(); /* the coop variant's map */
    void serial_set(int value);
    void quality_set(int value);
    void size_set(int value);
    void freshness_set(int value);
    void map_id_set(int value);
    void x_set(int value);
    void z_set(int value);

    u8 serial;  /* the hen's serial (AnimalRecord::serial); 0xFF = free
 * (serial_set, set_free) */
    u8 quality; /* AnimalRecord::product_quality (reset 0); the egg item's quality */
    u8 size;    /* AnimalRecord::product_size; the egg item's size */
    /* AnimalRecord::product_freshness (reset 0xC8 = 200); the egg item's freshness */
    u8 freshness;
    /* the map the egg lies on, compared with spawn_eggs' id; the coop maps
     * (MAP_COOP_SMALL_ROOM..MAP_COOP_XL_ROOM) are re-resolved from STAT_COOP_SIZE by map_resolve */
    u8 map_id;
    s32 x; /* AnimalRecord.pos_x; the Egg's x */
    s32 z; /* AnimalRecord.pos_z; the Egg's z */
};

IOH_CHECK_OFFSET(EggRecord, serial, 0x00);
IOH_CHECK_OFFSET(EggRecord, quality, 0x01);
IOH_CHECK_OFFSET(EggRecord, size, 0x02);
IOH_CHECK_OFFSET(EggRecord, freshness, 0x03);
IOH_CHECK_OFFSET(EggRecord, map_id, 0x04);
IOH_CHECK_OFFSET(EggRecord, x, 0x08);
IOH_CHECK_OFFSET(EggRecord, z, 0x0C);
IOH_CHECK_SIZE(EggRecord, 0x10);

#endif
