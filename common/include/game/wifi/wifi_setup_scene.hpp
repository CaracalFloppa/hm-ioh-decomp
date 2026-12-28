/* wifi_setup_scene.hpp: the Wi-Fi setup utility's scene class. */
#ifndef IOH_WIFI_SETUP_SCENE_HPP
#define IOH_WIFI_SETUP_SCENE_HPP

#include "common/types.h"

#include "system/objects/object_node.hpp"

/* Scene 3: the Nintendo Wi-Fi Connection setup utility. Its one update runs DWC_Init, then
 * DWC_StartUtility, and when the utility returns, OS_ResetSystem(0). An ObjectNode; render and
 * vblank are ObjectNode's. */
struct WifiSetupScene : ObjectNode {
    WifiSetupScene();
    virtual ~WifiSetupScene();
    /* DWC_Init on a 0x700-byte work buffer, then DWC_StartUtility on a 0x40000-byte one */
    virtual bool update();

    /* heap_alloc(size + 32); work is its first 32-aligned byte, returned */
    u8 *work_alloc(u32 size);
    /* heap_free(allocation) */
    void work_free();

    u8 *allocation; /* the heap block work lies in */
    u8 *work;       /* the DWC work buffer: bytes, aligned by address arithmetic */
};
IOH_CHECK_OFFSET(WifiSetupScene, allocation, 0x14);
IOH_CHECK_OFFSET(WifiSetupScene, work, 0x18);
IOH_CHECK_SIZE(WifiSetupScene, 0x1C);

#endif
