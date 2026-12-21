// common/Eastl/1.03.00/source/string.cpp
// Object: common/Eastl/1.03.00/source/string.cpp

#include <EASTL/internal/config.h>
#include <EASTL/string.h>

namespace eastl
{
    /// gEmptyString
    ///
    /// gEmptyString is used for empty strings. This allows us to avoid allocating
    /// memory for empty strings without having to add null pointer checks.
    EASTL_API uint32_t gEmptyString = 0;

} // namespace eastl
