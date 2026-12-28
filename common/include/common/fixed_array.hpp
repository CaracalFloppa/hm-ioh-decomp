/* fixed_array.hpp: FixedArray<T>, the abstract interface of the game's fixed-size arrays: a
 * destructor and eight pure virtuals. The general implementations: StaticArray<T, N>
 * (static_array.hpp), FixedList<T, N> (fixed_list.hpp) and HeapArray<T> (heap_array.hpp). */
#ifndef IOH_FIXED_ARRAY_HPP
#define IOH_FIXED_ARRAY_HPP

#include "common/types.h"

template <class T> class FixedArray
{
  public:
    virtual ~FixedArray()
    {
    }
    virtual T *begin() = 0;
    virtual const T *begin() const = 0;
    virtual T *end() = 0;
    virtual const T *end() const = 0;
    virtual u32 size() const = 0;
    virtual T &operator[](u32 i) = 0;
    virtual const T &operator[](u32 i) const = 0;
    virtual bool empty() const = 0;

    /* Every entry set to `value` (through the virtual begin/size). */
    void fill(const T &value)
    {
        u32 left = size();
        T *entry = begin();

        for (; left != 0; left--)
            *entry++ = value;
    }
};

#endif /* IOH_FIXED_ARRAY_HPP */
