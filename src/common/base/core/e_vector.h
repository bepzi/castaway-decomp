#ifndef COMMON_BASE_CORE_E_VECTOR_H
#define COMMON_BASE_CORE_E_VECTOR_H

#include <stddef.h>

template <class T>
class VECTOR
{
public:
    int size() const
    {
        if (pData)
        {
            return ((const int*)pData)[-1];
        }
        return 0;
    }
    const T& operator[](size_t n) const { return begin()[n]; }
    T& operator[](size_t n) { return begin()[n]; }
    const T* begin() const { return pData; }
    const T* end() const { return (const T*)pData + size(); }

    T* begin() { return pData; }

private:
    T* pData;
};

#endif
