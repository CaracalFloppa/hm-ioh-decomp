/* game_state_record_banks.hpp: the record fill and the mine floor's cell positions (the banks'
 * accessors and resets are GameState members). */
#ifndef IOH_GAME_STATE_RECORD_BANKS_HPP
#define IOH_GAME_STATE_RECORD_BANKS_HPP

#include "common/fx.hpp"

struct GroundCell;
struct GameState;
void field_cell_positions_fill(VecFx32 *positions, int first_x, int first_z, int cols, int rows);
void field_cells_clear(GroundCell *records, int count);

#endif
