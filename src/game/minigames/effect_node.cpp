/* effect_node.cpp: the base of the minigames' effects.
 * The class is in game/minigames/effect_node.hpp. */
#include "game/minigames/effect_node.hpp"

// --------------------
// FUNCTIONS
// --------------------

EffectNode::EffectNode() : visible(0)
{
}

EffectNode::~EffectNode()
{
}

bool EffectNode::update()
{
    if (visible)
        update_hook();
    return true;
}

void EffectNode::update_hook()
{
}

void EffectNode::render()
{
    if (!visible)
        return;
    render_hook();
}

void EffectNode::render_hook()
{
}

void EffectNode::vblank()
{
    if (visible)
        vblank_hook();
}

bool EffectNode::show()
{
    bool was_hidden = !visible;

    if (!visible)
        visible = true;
    return was_hidden;
}

void EffectNode::hide()
{
    visible = false;
}
