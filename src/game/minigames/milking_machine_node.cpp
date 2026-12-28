/* milking_machine_node.cpp: the milking machine of the milking minigame.
 * The classes are in game/minigames/milking_machine_node.hpp. */
#include "game/minigames/milking_machine_node.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/minigame.hpp"

// --------------------
// FUNCTIONS
// --------------------

MilkingMachineNode::MilkingMachineNode()
{
    create_handles();
}

MilkingMachineNode::~MilkingMachineNode()
{
    release_handles();
}

bool MilkingMachineNode::update()
{
    machine.submit();
    board.submit();
    return true;
}

void *MilkingMachineNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_MILKING_MACHINE];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void MilkingMachineNode::create_handles()
{
    release_handles();
    machine.create();
    board.create();
}

void MilkingMachineNode::release_handles()
{
    board.release();
    machine.release();
}

MilkingMachineCell::MilkingMachineCell()
{
}

MilkingMachineCell::~MilkingMachineCell()
{
    release();
}

void MilkingMachineCell::create()
{
    release();
    cell.create("MILKING_MACHINE.NCBR", "MILKING_MACHINE.NCER", "MILKING_MACHINE.NANR",
                "MILKING_MACHINE.NCLR", 0x80, 0x60, SCENE_UI_LAYER_MIDDLE);
}

void MilkingMachineCell::release()
{
    cell.release();
}

void MilkingMachineCell::submit()
{
    cell.submit();
}

MilkingBoard::MilkingBoard()
{
}

MilkingBoard::~MilkingBoard()
{
    release();
}

void MilkingBoard::create()
{
    release();
    sprite.create("LOWER_COW_01.NCBR", "LOWER_COW_01.NCLR", 0x80, 0xB0, SCENE_UI_LAYER_LOW);
}

void MilkingBoard::release()
{
    sprite.release();
}

void MilkingBoard::submit()
{
    sprite.submit();
}
