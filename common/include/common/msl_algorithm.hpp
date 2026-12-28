/* msl_algorithm.hpp: the two templates of MSL's <algorithm> that the game uses, std::max and
 * std::min. */
#ifndef IOH_MSL_ALGORITHM_HPP
#define IOH_MSL_ALGORITHM_HPP

namespace std
{
template <class T> const T &max(const T &first, const T &second)
{
    return first > second ? first : second;
}

template <class T> const T &min(const T &first, const T &second)
{
    return first < second ? first : second;
}
} // namespace std

#endif
