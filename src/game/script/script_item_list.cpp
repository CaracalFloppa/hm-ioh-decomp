/* script_item_list.cpp: the script's object list (game/script/script_item_list.hpp). */
#include "game/script/script_item_list.hpp"

#include "game/field/field_object.hpp"

// --------------------
// FUNCTIONS
// --------------------

ScriptItemList::ScriptItemList()
{
    objects.fill(0);
}

ScriptItemList::~ScriptItemList()
{
}

void ScriptItemList::clear()
{
    u32 i;

    for (i = 0; i < objects.size(); i++) {
        if (objects[i] != 0) {
            delete objects[i];
            objects[i] = 0;
        }
    }
}

void ScriptItemList::add(FieldObject *object)
{
    u32 i;

    /* A full list drops the object: the item is still placed, but SCRIPT_CMD_ITEM_REMOVE and
     * SCRIPT_CMD_ITEM_REMOVE_ALL never reach it. */
    for (i = 0; i < objects.size(); i++) {
        if (objects[i] == 0) {
            objects[i] = object;
            return;
        }
    }
}

void ScriptItemList::remove(FieldObject *object)
{
    u32 i;

    for (i = 0; i < objects.size(); i++) {
        if (objects[i] == object) {
            delete objects[i];
            objects[i] = 0;
            return;
        }
    }
}

FieldObject *ScriptItemList::object_at(u32 i) const
{
    return objects[i];
}
