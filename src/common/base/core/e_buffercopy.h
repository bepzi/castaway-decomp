#ifndef COMMON_BASE_CORE_E_BUFFERCOPY_H
#define COMMON_BASE_CORE_E_BUFFERCOPY_H

#include <string.h>

// Returns the number of bytes read: ptr += CopyFromBuffer(value, ptr);
template <class T>
inline unsigned int CopyFromBuffer(T& value, const void* pBuffer)
{
    memcpy(&value, pBuffer, sizeof(value));
    return sizeof(value);
}

#endif
