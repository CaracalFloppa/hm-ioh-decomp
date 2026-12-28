/* fixed_list.hpp: FixedList<T, N>, a FixedArray<T> of N entries held in the object itself (no heap
 * block, unlike HeapArray<T>). StaticArray (static_array.hpp) is the same but for its name. */
#ifndef IOH_FIXED_LIST_HPP
#define IOH_FIXED_LIST_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

template <class T, int N> class FixedList : public FixedArray<T>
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

#endif /* IOH_FIXED_LIST_HPP */
