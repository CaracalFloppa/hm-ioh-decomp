/* pool_base.hpp: PoolBase is the common base of the slot pools (ScriptActorPool,
 * WildDogTargetPool: slot_pool.hpp), a class with only a virtual destructor. */
#ifndef IOH_POOL_BASE_HPP
#define IOH_POOL_BASE_HPP

class PoolBase
{
  public:
    PoolBase(); /* the derived pools' constructors call it */
    virtual ~PoolBase();
};

#endif /* IOH_POOL_BASE_HPP */
