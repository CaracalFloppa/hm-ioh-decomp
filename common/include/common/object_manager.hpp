/* Object manager and actor lifecycle.
 *
 * `g_object_manager` is an array of fixed-block pool pointers. Every actor starts with an
 * ObjectNode, linked into its pool's live list: ObjectNode::operator new pops the pool's free
 * list, ObjectPool::update walks the live list, and FieldScene::FieldScene builds the pools
 * (docs/systems/object-pools.md). */
#ifndef IOH_OBJECT_MANAGER_H
#define IOH_OBJECT_MANAGER_H

#include "common/types.h"

#include "system/objects/object_node.hpp"
#include "system/objects/object_pool_list.hpp"

#define OBJECT_POOL_COUNT 0x3A

/* The object pools, g_object_manager.pool[]: each is named after the class its blocks hold, found
 * where code allocates one (`new (g_object_manager.pool[POOL_ITEM]) Item(...)`, a class's operator
 * new). FieldScene::FieldScene builds the field's pools, WifiGame::WifiGame the Wi-Fi mode's.
 * POOL_UNK_<index>: a pool no code allocates from (03 and 33 are never built; 16, 1A, 1B and 1F are
 * built and updated, but nothing allocates a block from them). */
enum ObjectPoolId {
    POOL_MAP3D = 0x00,
    POOL_SUMMIT_SKY_MAP = 0x01,
    POOL_GROUND = 0x02,
    POOL_UNK_03 = 0x03,
    POOL_SCENE_REQUEST = 0x04,
    POOL_SHISAN_MAIN = 0x05,
    POOL_COOK = 0x06,
    POOL_INPUT_SCREEN = 0x07,
    POOL_INPUT_BIRTHDAY = 0x08,
    POOL_RUCK = 0x09,
    POOL_CALENDAR = 0x0A,
    POOL_DIARY_SCREEN = 0x0B,
    POOL_BOX_TOOL = 0x0C,
    POOL_BOX_SUTEKI = 0x0D,
    POOL_BOX_COOK = 0x0E,
    POOL_SUB_ITEM_DETAIL = 0x0F,
    POOL_SUB_SHISAN_MAIN = 0x10,
    POOL_SUB_CALENDAR = 0x11,
    POOL_SUB_BALANCE = 0x12,
    POOL_SUB_ANIMAL = 0x13,
    POOL_SUB_FISHING = 0x14,
    POOL_SUB_RECIPE = 0x15,
    POOL_UNK_16 = 0x16,
    POOL_SUB_INHABITANT = 0x17,
    POOL_SUB_MINE = 0x18,
    POOL_SUB_EXTENSION = 0x19,
    POOL_UNK_1A = 0x1A,
    POOL_UNK_1B = 0x1B,
    POOL_SUB_EVENT = 0x1C,
    POOL_SUB_NAME_BIRTH = 0x1D,
    POOL_SUB_DIARY = 0x1E,
    POOL_UNK_1F = 0x1F,
    POOL_PLAYER_USER = 0x20,
    POOL_SCENE_CAMERA = 0x21,
    POOL_ITEM = 0x22,
    POOL_EFFECT_WEATHER = 0x23,
    POOL_GROUND_OBJECT = 0x24,
    POOL_STRUCTURE = 0x25,
    POOL_EGG = 0x26,
    POOL_INHABITANT = 0x27,
    POOL_ANIMAL_ACTOR = 0x28,
    POOL_PROPERTIES = 0x29,
    POOL_EFFECT = 0x2A,
    POOL_MSG = 0x2B,
    POOL_SCREEN_FADE = 0x2C,
    POOL_SHOP_MAIN = 0x2D,
    POOL_STAFFROLL = 0x2E,
    POOL_WIFISYSTEM = 0x2F,
    POOL_FRIENDCODE = 0x30,
    POOL_FRIEND_LIST = 0x31,
    POOL_CHAT_LOBBY = 0x32,
    POOL_UNK_33 = 0x33,
    POOL_RANKING_DISP = 0x34,
    POOL_WM_EXCHANGE_NODE = 0x35,
    POOL_SUB_FRIEND_LIST = 0x36,
    POOL_SUB_VCHAT_ROOM = 0x37,
    POOL_OPENING_SCREEN = 0x38,
    POOL_BILLBOARD_EFFECT = 0x39
};

/* The block counts of the pools that hold more than one object (FieldScene::FieldScene). */
enum ObjectPoolBlocks {
    MAP3D_POOL_BLOCKS = 2,
    SUMMIT_SKY_MAP_POOL_BLOCKS = 2,
    ITEM_POOL_BLOCKS = 24,
    GROUND_OBJECT_POOL_BLOCKS = 907,
    STRUCTURE_POOL_BLOCKS = 140,
    EGG_POOL_BLOCKS = 12,
    INHABITANT_POOL_BLOCKS = 20,
    EFFECT_POOL_BLOCKS = 128,
    MSG_POOL_BLOCKS = 256,
    SCREEN_FADE_POOL_BLOCKS = 2
};

struct ObjectManager {
    ObjectPool *pool[OBJECT_POOL_COUNT];
};

IOH_CHECK_SIZE(ObjectManager, 0xE8);

extern ObjectManager g_object_manager;

#endif /* IOH_OBJECT_MANAGER_H */
