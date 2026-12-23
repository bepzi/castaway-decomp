#ifndef COMMON_BASE_CORE_BITTRICKS_H
#define COMMON_BASE_CORE_BITTRICKS_H

namespace EA
{
    template <class T, int N>
    inline T RoundUpTo(T x)
    { return (x + (N - 1)) & ~(N - 1); }
} // namespace EA

#endif
