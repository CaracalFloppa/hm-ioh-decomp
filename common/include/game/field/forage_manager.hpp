/* The forage lying on the map the player is on. */
#ifndef IOH_FORAGE_MANAGER_HPP
#define IOH_FORAGE_MANAGER_HPP

#include "common/fx.hpp"
#include "common/singleton.h"
#include "common/types.h"

#include "game/development/Structure.hpp"
#include "game/items/item_stack.hpp"

/* The forage of the map the player is on, one Structure for each record of its forage table. The
 * tools and the touch pickup ask it what lies where, and take it. */
class ForageManager : public Singleton<ForageManager>
{
  public:
    ForageManager();
    virtual ~ForageManager();
    void build_objects(int map);
    void release_objects();
    int index_at_touch(u16 *touch_x, u16 *touch_y);
    VecFx32 *position(int index);
    int item_id(int index);
    int type(int index);
    bool pickup(int index, ItemStack *out);
    int index_near(VecFx32 *point);
    bool breakable_near(VecFx32 *point, VecFx32 *out);
    bool break_hit(int index, int strength, ItemStack *out, int direction);

    s32 map;                 /* a MapId, -1 for none */
    Structure *objects[140]; /* a few more than the longest table, the jungle's */
    bool take_requested;     /* the next pickup takes the item, instead of only describing it */
};
IOH_CHECK_OFFSET(ForageManager, map, 0x004);
IOH_CHECK_OFFSET(ForageManager, objects, 0x008);
IOH_CHECK_OFFSET(ForageManager, take_requested, 0x238);
IOH_CHECK_SIZE(ForageManager, 0x23C);

#endif
