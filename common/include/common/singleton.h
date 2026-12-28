/* The game's singleton base.
 *
 * A class T that derives from Singleton<T> has one instance, Singleton<T>::s_instance, which
 * callers read through T::instance(). The base constructor sets it to the object; the base
 * destructor clears it. */
#ifndef SHARED_SINGLETON_H
#define SHARED_SINGLETON_H

template <class T> struct Singleton {
    Singleton()
    {
        s_instance = &static_cast<T &>(*this);
    }
    virtual ~Singleton()
    {
        s_instance = 0;
    }

    static T *instance()
    {
        return s_instance;
    }

    static T *s_instance; /* the one instance */
};

#endif
