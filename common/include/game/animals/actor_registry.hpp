/* actor_registry.hpp: ActorRegistry<T, N>, a global set of up to N actors (FixedPtrSet<T, N>): the
 * animal registries animal_idle_walkers and animal_followers of animal_behavior.cpp. */
#ifndef IOH_ACTOR_REGISTRY_HPP
#define IOH_ACTOR_REGISTRY_HPP

#include "common/fixed_array.hpp"
#include "common/types.h"

/* A set of up to N distinct non-null pointers in N slots (a free slot holds 0) and their count. */
template <class T, int N> class FixedPtrSet : public FixedArray<T *>
{
  public:
    FixedPtrSet()
    {
        count = 0;
        clear();
    }
    virtual T **begin()
    {
        return entries;
    }
    virtual T *const *begin() const
    {
        return entries;
    }
    virtual T **end()
    {
        return entries + N;
    }
    virtual T *const *end() const
    {
        return entries + N;
    }
    virtual u32 size() const
    {
        return N;
    }
    virtual T *&operator[](u32 i)
    {
        return entries[i];
    }
    virtual T *const &operator[](u32 i) const
    {
        return entries[i];
    }
    virtual bool empty() const
    {
        return false;
    }

    bool insert(T *value);
    bool remove(T *value);
    void clear();
    bool contains(T *value) const;
    bool is_full() const;
    u32 capacity() const;
    u32 count_get() const;
    T **first();
    T **last();
    T **find(T *value);
    T *const *find(T *value) const;
    T *const *first() const;
    T *const *last() const;

    T *entries[N];
    s32 count;
};

/* The first slot, through the virtual begin(). */
template <class T, int N> T **FixedPtrSet<T, N>::first()
{
    return begin();
}

template <class T, int N> T *const *FixedPtrSet<T, N>::first() const
{
    return begin();
}

/* One past the last slot, through the virtual end(). */
template <class T, int N> T **FixedPtrSet<T, N>::last()
{
    return end();
}

template <class T, int N> T *const *FixedPtrSet<T, N>::last() const
{
    return end();
}

template <class T, int N> u32 FixedPtrSet<T, N>::count_get() const
{
    return count;
}

template <class T, int N> u32 FixedPtrSet<T, N>::capacity() const
{
    return N;
}

/* The slot holding value, or last() when no slot does. */
template <class T, int N> T **FixedPtrSet<T, N>::find(T *value)
{
    T **stop = last();
    T **slot = first();
    while (slot != stop && *slot != value)
        slot++;
    return slot;
}

template <class T, int N> T *const *FixedPtrSet<T, N>::find(T *value) const
{
    T *const *stop = last();
    T *const *slot = first();
    while (slot != stop && *slot != value)
        slot++;
    return slot;
}

template <class T, int N> bool FixedPtrSet<T, N>::is_full() const
{
    return count_get() >= capacity();
}

template <class T, int N> bool FixedPtrSet<T, N>::contains(T *value) const
{
    return find(value) != last();
}

template <class T, int N> void FixedPtrSet<T, N>::clear()
{
    T **stop = last();
    T **slot = first();
    int left = stop - slot;
    for (; left > 0; left--)
        *slot++ = 0;
    count = 0;
}

/* Frees value's slot; false when value is null or not in the set. */
template <class T, int N> bool FixedPtrSet<T, N>::remove(T *value)
{
    bool result = false;
    if (value != 0) {
        T **slot = find(value);
        if (slot != last()) {
            *slot = 0;
            count--;
            result = true;
        }
    }
    return result;
}

/* Puts value in the first free slot; false when value is null, already in the set or the set is
 * full. */
template <class T, int N> bool FixedPtrSet<T, N>::insert(T *value)
{
    bool result = false;
    if (value != 0) {
        if (!contains(value)) {
            T **slot = find(0);
            if (slot != last()) {
                *slot = value;
                count++;
                result = true;
            }
        }
    }
    return result;
}

/* A global set of actors. Its constructor and destructor are defined outside the class: the static
 * initializer calls the constructor (which builds the set in place) and registers the destructor
 * for the program's end. */
template <class T, int N> class ActorRegistry
{
  public:
    ActorRegistry();
    ~ActorRegistry();

    FixedPtrSet<T, N> actors;
};

template <class T, int N> ActorRegistry<T, N>::ActorRegistry()
{
}

template <class T, int N> ActorRegistry<T, N>::~ActorRegistry()
{
}

#endif /* IOH_ACTOR_REGISTRY_HPP */
