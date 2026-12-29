/* heap_array.hpp: HeapArray<T>, a FixedArray<T> whose elements are one new[] block (resize) that
 * the destructor and clear() delete[]. */
#ifndef IOH_HEAP_ARRAY_HPP
#define IOH_HEAP_ARRAY_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

template <class T> class HeapArray : public FixedArray<T>
{
  public:
    HeapArray() : count(0), data(0)
    {
    }
    ~HeapArray()
    {
        clear();
    }
    virtual T *begin()
    {
        return data;
    }
    virtual const T *begin() const
    {
        return data;
    }
    virtual T *end()
    {
        return data + count;
    }
    virtual const T *end() const
    {
        return data + count;
    }
    virtual u32 size() const
    {
        return count;
    }
    virtual T &operator[](u32 i)
    {
        return data[i];
    }
    virtual const T &operator[](u32 i) const
    {
        return data[i];
    }
    virtual bool empty() const
    {
        return data == 0;
    }
    /* Deletes the array but keeps `data`, so empty() stays false: a second clear deletes it again,
     * which the game heap rejects as a pointer it has not allocated
     * (docs/systems/object-pools.md). */
    void clear()
    {
        if (!empty()) {
            delete[] data;
            count = 0;
        }
    }
    void resize(u32 new_count)
    {
        clear();
        count = new_count;
        data = new T[new_count];
    }

    u32 count;
    T *data;
};

#endif /* IOH_HEAP_ARRAY_HPP */
