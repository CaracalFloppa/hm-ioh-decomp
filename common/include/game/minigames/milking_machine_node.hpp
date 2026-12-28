/* milking_machine_node.hpp: the milking machine of the milking minigame, the classes of
 * src/game/minigames/milking_machine_node.cpp. */
#ifndef IOH_MILKING_MACHINE_NODE_HPP
#define IOH_MILKING_MACHINE_NODE_HPP

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"

#include "system/objects/object_node.hpp"

/* MilkingMachineCell: the machine's animated cell (MILKING_MACHINE). */
class MilkingMachineCell
{
  public:
    MilkingMachineCell();
    ~MilkingMachineCell(); /* release */

    void create();
    void release();
    void submit();

    CellHandle cell;
};
IOH_CHECK_SIZE(MilkingMachineCell, 0x4);

/* MilkingBoard: the wooden board the machine and the bottles stand on (LOWER_COW_01). */
class MilkingBoard
{
  public:
    MilkingBoard();
    ~MilkingBoard(); /* release */

    void create();
    void release();
    void submit();

    SpriteHandle sprite;
};
IOH_CHECK_SIZE(MilkingBoard, 0x4);

/* MilkingMachineNode: the milking machine and the board under it. */
struct MilkingMachineNode : ObjectNode {
    MilkingMachineNode();
    virtual ~MilkingMachineNode();
    virtual bool update();                  /* draw both; returns 1 */
    static void *operator new(size_t size); /* a block of COW_POOL_MILKING_MACHINE */

    void create_handles();
    void release_handles();

    MilkingMachineCell machine;
    MilkingBoard board;
};
IOH_CHECK_OFFSET(MilkingMachineNode, machine, 0x14);
IOH_CHECK_OFFSET(MilkingMachineNode, board, 0x18);
IOH_CHECK_SIZE(MilkingMachineNode, 0x1C);

#endif
