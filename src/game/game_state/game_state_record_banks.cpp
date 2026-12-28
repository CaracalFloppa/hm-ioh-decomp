/* game_state_record_banks.cpp: the grids of the field records: the ranch, the greenhouse, the rice
 * field, the mushroom logs and the mine floor. Their addresses, their resets and the fill they
 * share, plus the mine floor's cell positions (mine_floor_build). */
#include "game/game_state/game_state_record_banks.hpp"

#include "game/field/ground.hpp"
#include "game/game_state/game_state.hpp"

// --------------------
// FUNCTIONS
// --------------------

/* Clear the cells of the ranch, the greenhouse, the rice field and the mushroom logs. */
void GameState::field_cells_reset()
{
    ranch_cells_reset();
    greenhouse_cells_reset();
    rice_field_cells_reset();
    mushroom_log_cells_reset();
}

/* The ranch's cells. */
void GameState::ranch_cells_reset()
{
    field_cells_clear(ranch_cells, RANCH_CELL_COUNT);
}

void GameState::greenhouse_cells_reset()
{
    field_cells_clear(greenhouse_cells, GREENHOUSE_CELL_COUNT);
}

/* The three columns that are banks between the paddies (RiceFieldBank) are marked
 * FIELD_ATTR_UNWORKABLE. */
void GameState::rice_field_cells_reset()
{
    field_cells_clear(rice_field_cells, RICE_FIELD_CELL_COUNT);
}

void GameState::mushroom_log_cells_reset()
{
    field_cells_clear(mushroom_log_cells, MUSHROOM_LOG_COUNT);
}

/* The 13x9 mine floor's cells (mine_floor_build passes mine_floor_cells_get's table). */
void GameState::mine_floor_cells_clear(GroundCell *records)
{
    field_cells_clear(records, MINE_FLOOR_CELL_COUNT);
}

/* The 20x14 mine floor's cells. */
void GameState::mine_floor_large_cells_clear(GroundCell *records)
{
    field_cells_clear(records, MINE_FLOOR_LARGE_CELL_COUNT);
}

GroundCell *GameState::ranch_cells_get()
{
    return ranch_cells;
}

GroundCell *GameState::greenhouse_cells_get()
{
    return greenhouse_cells;
}

GroundCell *GameState::rice_field_cells_get()
{
    return rice_field_cells;
}

GroundCell *GameState::mushroom_log_cells_get()
{
    return mushroom_log_cells;
}

/* The cells of the 13x9 mine floor (every mine map but MAP_MINED_ROOM). */
GroundCell *GameState::mine_floor_cells_get()
{
    return mine_floor_cells;
}

/* The cells of the 20x14 mine floor (MAP_MINED_ROOM). */
GroundCell *GameState::mine_floor_large_cells_get()
{
    return mine_floor_large_cells;
}

/* The field positions of an area's cells (ground.cpp: the ranch's, the mine floors', the rice
 * area's), row by row: each column 4.5 further in x, each row 6.4 further in z. The first column
 * lies 4.5 past `first_x`, the first row at `first_z` itself. The rice area (RICE_FIELD_GRID_W
 * wide) restarts x from fixed values after each bank column (RiceFieldBank). */
void field_cell_positions_fill(VecFx32 *positions, int first_x, int first_z, int cols, int rows)
{
    u16 row = 0;
    int x = first_x;
    u16 idx = 0;
    int z = first_z;
    while (row < rows) {
        for (u16 col = 0; col < cols; col++) {
            VecFx32 *position = &positions[idx];
            x += GROUND_CELL_WIDTH;
            if (cols == RICE_FIELD_GRID_W) {
                /* On a bank column x runs on: no cell is there. */
                if (col == RICE_FIELD_BANK_1) {
                } else if (col == RICE_FIELD_BANK_1 + 1) {
                    x = FX32_CONST(-82.4);
                } else if (col == RICE_FIELD_BANK_2) {
                } else if (col == RICE_FIELD_BANK_2 + 1) {
                    x = FX32_CONST(-45);
                } else if (col == RICE_FIELD_BANK_3) {
                } else if (col == RICE_FIELD_BANK_3 + 1) {
                    x = FX32_CONST(-7.6);
                }
            }
            position->x = x;
            position->y = 0;
            idx++;
            position->z = z;
        }
        row++;
        z += GROUND_CELL_DEPTH;
        x = first_x;
    }
}

/* Reset `count` cells: nothing planted or placed (type -1), every field 0; in the rice field's grid
 * the bank columns (RiceFieldBank) are FIELD_ATTR_UNWORKABLE. */
void field_cells_clear(GroundCell *records, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        records[i].type = -1;
        records[i].raw = 0;
        records[i].clear.days = 0;
        records[i].clear.sun = 0;
        records[i].clear.water = 0;
        records[i].clear.stage = 0;
        records[i].clear.hp = 0;
        records[i].clear.hardness = 0;
        records[i].clear.rest = 0;
        records[i].quality = 0;
        records[i].final_quality = 0;
        records[i].attr = 0;
        /* The rice area is told apart by its count alone: any bank of RICE_FIELD_CELL_COUNT
         * records gets the bank columns marked. */
        if (count == RICE_FIELD_CELL_COUNT) {
            int col = i % RICE_FIELD_GRID_W;
            if (!((col >= 0 && col < RICE_FIELD_BANK_1) ||
                  (col > RICE_FIELD_BANK_1 && col < RICE_FIELD_BANK_2) ||
                  (col > RICE_FIELD_BANK_2 && col < RICE_FIELD_BANK_3) ||
                  (col > RICE_FIELD_BANK_3 && col < RICE_FIELD_GRID_W)))
                records[i].attr = (s8)FIELD_ATTR_UNWORKABLE;
        }
        records[i].object = 0;
    }
}
