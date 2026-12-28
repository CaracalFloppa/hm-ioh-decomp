/* field_entry_scene.cpp: FieldEntryScene, the scene before the field: it only requests
 * WORLD_SCENE_FIELD. */
#include "system/scene/field_entry_scene.hpp"

#include "system/scene/scene_manager.hpp"

// --------------------
// FUNCTIONS
// --------------------

FieldEntryScene::FieldEntryScene()
{
}

FieldEntryScene::~FieldEntryScene()
{
}

/* Request the field; returns 0. */
bool FieldEntryScene::update()
{
    SceneManager::instance()->request(WORLD_SCENE_FIELD);
    return false;
}
