/* words_paw_node.hpp: the class of src/game/minigames/words_paw_node.cpp. */
#ifndef IOH_WORDS_PAW_NODE_HPP
#define IOH_WORDS_PAW_NODE_HPP

#include "common/types.h"

#include "game/minigames/cell_sprite_handles.hpp"
#include "game/minigames/words_node.hpp"

#include "system/objects/object_node.hpp"

/* The paw presses in a cycle of PAW_PRESS_CYCLE_FRAMES frames: drawn pressed in the first
 * PAW_PRESSED_FRAMES, up in the rest. */
#define PAW_PRESS_CYCLE_FRAMES 16
#define PAW_PRESSED_FRAMES 7

/* WordsPawNode: the cow's paw (BUTTON) beside the milking minigame's first words, pressing in
 * time to show what to do. */
struct WordsPawNode : ObjectNode {
    WordsPawNode(WordsNode *words);
    virtual ~WordsPawNode();
    virtual bool update(); /* follow the words, press */
    virtual void render();
    static void *operator new(size_t size); /* a block of COW_POOL_WORDS_PAW */

    void create_cell(); /* the paw's cell */
    void release_cell();

    CellHandle cell;
    WordsNode *words;
    int frame; /* the frame of the press cycle (PAW_PRESS_CYCLE_FRAMES) */
};
IOH_CHECK_OFFSET(WordsPawNode, cell, 0x14);
IOH_CHECK_OFFSET(WordsPawNode, words, 0x18);
IOH_CHECK_OFFSET(WordsPawNode, frame, 0x1C);
IOH_CHECK_SIZE(WordsPawNode, 0x20);

#endif
