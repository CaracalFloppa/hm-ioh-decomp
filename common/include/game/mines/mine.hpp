/* The mine's roll tables (rom/mine/). */
#ifndef IOH_MINE_H
#define IOH_MINE_H

#include "common/types.h"

/* The floors that share an entry of a roll table, both ends included. */
struct MineFloorRange {
    u8 first;
    u8 last;
};

/* A roll of base to base + spread, both included. */
struct MineRoll {
    u8 base;
    u8 spread;

    inline int roll() const; /* mine_tables.cpp */
};

/* The mine's roll tables, an entry for each floor range (MINE_BURY_RANGE_COUNT for bury,
 * MINE_BREAK_RANGE_COUNT for the others). */
struct MineRollTables {
    const MineRoll *bury;        /* a row for each MineFind that is buried */
    const MineRoll *rock;        /* one row */
    const MineRoll *break_rolls; /* a row for each MineMineral */
};

IOH_CHECK_OFFSET(MineRollTables, bury, 0x0);
IOH_CHECK_OFFSET(MineRollTables, rock, 0x4);
IOH_CHECK_OFFSET(MineRollTables, break_rolls, 0x8);
IOH_CHECK_SIZE(MineRollTables, 0xC);

#endif
