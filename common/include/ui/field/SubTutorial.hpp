/* SubTutorial.hpp: the tutorial sub-screen. */
#ifndef IOH_SUBTUTORIAL_HPP
#define IOH_SUBTUTORIAL_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

/* The tutorials, by their titles in Noe's help menu (Basic Controls, How to Grow Crops,
 * Shipping, Getting Materials, Animal Care, Fishing; EVENT_NOE_HELP offers them in this order).
 * Their files keep the developers' words (tutrial_<name>, SubTutorial<Name>_<lang>.bin: kihon,
 * ikusei, syukka, sizai, katiku, fishing). SceneRequest builds SCENE_TUTORIAL_BASIC_CONTROLS ..
 * one each. */
enum TutorialPage {
    TUTORIAL_BASIC_CONTROLS,
    TUTORIAL_GROW_CROPS,
    TUTORIAL_SHIPPING,
    TUTORIAL_GETTING_MATERIALS,
    TUTORIAL_ANIMAL_CARE,
    TUTORIAL_FISHING,
    TUTORIAL_COUNT
};

/* The sub screen's tutorial page: an ObjectNode with no fields of its own. The constructor loads
 * rom/console/SubTutorial<Name>_Eng.bin for a TutorialPage and copies its palette, characters
 * and screen to the sub BG0. */
struct SubTutorial : ObjectNode {
    SubTutorial(TutorialPage page);
    virtual ~SubTutorial();
    virtual bool update(); /* always 1 */
    virtual void render(); /* nothing */
    virtual void vblank(); /* nothing */
};

#endif
