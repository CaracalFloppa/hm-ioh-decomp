/* words_paw_node.cpp: the cow's paw beside the milking minigame's words, which presses in time.
 * The class is in game/minigames/words_paw_node.hpp. */
#include "game/minigames/words_paw_node.hpp"

#include "common/language.hpp"

#include "game/minigames/cow_minigame.hpp"
#include "game/minigames/minigame.hpp"

// --------------------
// DATA
// --------------------

/* The paw's offset from the words, by language: x (row 0), y (row 1); only the English column is
 * read. */
static int s_offset[][LANGUAGE_COUNT] = {
    {-0x48, -0x38, -0x4C, -0x30, -0x40},
    {-0x18, -0x18, -0x15, -0x18, -0x18},
};

// --------------------
// FUNCTIONS
// --------------------

WordsPawNode::WordsPawNode(WordsNode *words) : words(words), frame(0)
{
    create_cell();
}

WordsPawNode::~WordsPawNode()
{
    release_cell();
}

bool WordsPawNode::update()
{
    int x, y;
    words->get_pos(&x, &y);
    cell.set_pos(x + s_offset[0][LANGUAGE_ENGLISH], y + s_offset[1][LANGUAGE_ENGLISH]);
    frame++;
    cell.sequence_set((frame & (PAW_PRESS_CYCLE_FRAMES - 1U)) < PAW_PRESSED_FRAMES);
    return true;
}

void WordsPawNode::render()
{
    cell.submit();
}

void *WordsPawNode::operator new(size_t size)
{
    ObjectPoolEntry &entry = Minigame::instance()->pool_list.pools[COW_POOL_WORDS_PAW];
    entry.check();
    return ObjectNode::operator new(size, entry.pool);
}

void WordsPawNode::create_cell()
{
    release_cell();
    cell.create("BUTTON.NCBR", "BUTTON.NCER", "BUTTON.NANR", "BUTTON.NCLR", 0, 0,
                SCENE_UI_LAYER_TOP);
}

void WordsPawNode::release_cell()
{
    cell.release();
}
