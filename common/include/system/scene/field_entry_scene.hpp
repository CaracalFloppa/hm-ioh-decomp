/* field_entry_scene.hpp: a scene that only hands over to the field, WORLD_SCENE_FIELD
 * (field_entry_scene.cpp). */
#ifndef IOH_FIELD_ENTRY_SCENE_HPP
#define IOH_FIELD_ENTRY_SCENE_HPP

#include "system/objects/object_node.hpp"

/* The scene (ObjectNode's members only): the scene factory loads its module and calls its
 * constructor; its update asks the scene manager for WORLD_SCENE_FIELD at once. */
struct FieldEntryScene : ObjectNode {
    FieldEntryScene();
    virtual ~FieldEntryScene();
    virtual bool update();
};

#endif
