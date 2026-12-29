/* fixed_stack.hpp: FixedStack<T, N>, a stack of at most N entries held in the object itself. The
 * script VM's operand stack is one. */
#ifndef IOH_FIXED_STACK_HPP
#define IOH_FIXED_STACK_HPP

#include "common/types.h"

extern "C++" {
/* top() of an empty stack reads entries[-1]; pop() of an empty stack and push() onto a full one do
 * nothing. */
template <class T, int N> class FixedStack
{
  public:
    FixedStack() : depth(0)
    {
    }
    virtual ~FixedStack()
    {
    }
    T &top()
    {
        return entries[depth - 1];
    }
    void pop()
    {
        if (depth != 0) {
            depth--;
        }
    }
    void push(const T &value)
    {
        if (depth < N) {
            entries[depth++] = value;
        }
    }

    T entries[N];
    u32 depth;
};
}

#endif /* IOH_FIXED_STACK_HPP */
