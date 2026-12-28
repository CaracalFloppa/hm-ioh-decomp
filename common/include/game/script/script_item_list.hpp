/* The script's object list: 50 field objects that the scripts spawn (SCRIPT_CMD_ITEM_PLACE /
 * SCRIPT_CMD_ITEM_PLACE_XYZ and FieldScene::facility_item_place make an Item and add it,
 * SCRIPT_CMD_ITEM_REMOVE removes and deletes one, SCRIPT_CMD_ITEM_REMOVE_ALL deletes them all). The
 * script player allocates one and keeps it in placed_items; SCRIPT_CMD_MAP_LEAVE clears it. */
#ifndef IOH_SCRIPT_ITEM_LIST_HPP
#define IOH_SCRIPT_ITEM_LIST_HPP

#include "common/fixed_list.hpp"
#include "common/types.h"

struct FieldObject;

/* The field objects the list holds. */
#define SCRIPT_ITEM_LIST_SIZE 50

class ScriptItemList
{
  public:
    ScriptItemList();
    ~ScriptItemList(); /* leaves the objects: their pool frees them with the scene */

    void clear();                        /* delete every object */
    void add(FieldObject *object);       /* into the first free slot */
    void remove(FieldObject *object);    /* delete it, free its slot */
    FieldObject *object_at(u32 i) const; /* nothing calls it */

    FixedList<FieldObject *, SCRIPT_ITEM_LIST_SIZE> objects;
};
IOH_CHECK_OFFSET(ScriptItemList, objects, 0x00);
IOH_CHECK_SIZE(ScriptItemList, 0xCC);

#endif
