/* slot_functors.hpp: the functors run over a slot pool's slots (slot_pool.hpp) and the loops that
 * call them. */
#ifndef IOH_SLOT_FUNCTORS_HPP
#define IOH_SLOT_FUNCTORS_HPP

#include "game/animals/slot_pool.hpp"

/* A test on a fixed array's elements (one pure virtual). */
template <class T> class Predicate
{
  public:
    virtual bool operator()(const T &x) const = 0;
};

/* The slot holds an object. */
class SlotPresent : public Predicate<ActorSlot>
{
  public:
    virtual bool operator()(const ActorSlot &x) const
    {
        return x.has_value();
    }
};

/* An operation on a fixed array's elements (one pure virtual). */
template <class T> class Operation
{
  public:
    virtual void operator()(T &x) const = 0;
};

/* Empty the slot. */
class SlotClear : public Operation<ActorSlot>
{
  public:
    virtual void operator()(ActorSlot &x) const
    {
        x.clear();
    }
};

/* How many of [first, last) pass `pred`. */
template <class T> inline int count_if(const T *first, const T *last, const Predicate<T> &pred)
{
    int count = 0;
    for (; first != last; ++first) {
        if (pred(*first))
            ++count;
    }
    return count;
}

template <class T> inline bool fails(const Predicate<T> &pred, const T &x)
{
    return !pred(x);
}

/* The first of [first, last) that fails `pred`. */
template <class T> inline T *find_if_not(T *first, T *last, const Predicate<T> &pred)
{
    while (first != last && !fails(pred, *first))
        ++first;
    return first;
}

/* Run `action` on each of [first, last). */
template <class T, class F> inline void for_each(T *first, T *last, const F &action)
{
    for (; first != last; ++first)
        action(*first);
}

#endif /* IOH_SLOT_FUNCTORS_HPP */
