/* static_array.hpp: StaticArray<T, N>, the array container that holds its elements itself
 * (HeapArray, heap_array.hpp, has them on the heap). FixedList (fixed_list.hpp) is the same but for
 * its name. */
#ifndef IOH_STATIC_ARRAY_HPP
#define IOH_STATIC_ARRAY_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

/* A FixedArray<T> holding its N elements inline. The members are inline. */
template <class T, int N> class StaticArray : public FixedArray<T>
{
  public:
    virtual T *begin()
    {
        return entries;
    }
    virtual const T *begin() const
    {
        return entries;
    }
    virtual T *end()
    {
        return entries + N;
    }
    virtual const T *end() const
    {
        return entries + N;
    }
    virtual u32 size() const
    {
        return N;
    }
    virtual T &operator[](u32 i)
    {
        return entries[i];
    }
    virtual const T &operator[](u32 i) const
    {
        return entries[i];
    }
    virtual bool empty() const
    {
        return false;
    }

    T entries[N];
};

#endif
