/* What every object of the field has. */
#include "game/field/field_object.hpp"

#include "system/input/input.hpp"
#include "system/render/world_to_screen.hpp"

// --------------------
// DATA
// --------------------

const s32 FieldObject::default_reach = FX32_CONST(5);

// --------------------
// FUNCTIONS
// --------------------

FieldObject::FieldObject()
{
    facing_direction = 0;
    reach = default_reach;
    position.x = 0;
    position.y = 0;
    position.z = 0;
}

FieldObject::~FieldObject()
{
}

const s16 FieldObject::touch_range_x = 16;
const s16 FieldObject::touch_range_y = 16;

/* Whether the stylus is on the object, give or take touch_range_x and touch_range_y pixels. */
bool FieldObject::touched()
{
    int x;
    int y;
    int touch_x;
    int touch_y;

    if (g_touch_flags == 0)
        return false;
    if (world_to_screen(pos(), &x, &y) < 0)
        return false;
    touch_x = g_touch_x;
    touch_y = g_touch_y;
    return x - touch_range_x <= touch_x && touch_x <= x + touch_range_x &&
           y - touch_range_y <= touch_y && touch_y <= y + touch_range_y;
}
