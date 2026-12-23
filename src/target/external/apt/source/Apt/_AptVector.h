#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTVECTOR_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTVECTOR_H

#include "target/external/apt/source/Apt/ea/string/default_policy.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

struct StringAsVectorPolicy : public EA::String::DefaultPolicy
{
    enum
    {
        kSmallStringSize = 1,
        kUseLargeString = true
    };

    static float GrowthFactor() { return 2.0f; }
    template <class T>
    static T* ReAlloc(const T* ptr, int oldNum, int newNum)
    {
        T* ret = 0;
        if (!ptr)
        {
            return new T[newNum];
        }

        if (newNum)
        {
            ret = new T[newNum];
            int numElem = oldNum;
            if (newNum < oldNum)
            {
                numElem = newNum;
            }

            T* dst = ret;
            while (numElem--)
            {
                *dst++ = *ptr++;
            }
        }

        delete[] ptr;
        return ret;
    }
    template <class InputIterator, class OutputIterator>
    static OutputIterator Copy(InputIterator srcBegin, InputIterator srcEnd, OutputIterator dstBegin)
    {
        while (srcBegin != srcEnd)
        {
            *dstBegin++ = *srcBegin++;
        }
        return dstBegin;
    }
};

template <class T>
struct StringAsVectorEncoding
{
    typedef T value_type;
};

template <>
inline char* StringAsVectorPolicy::ReAlloc<char>(const char* ptr, int oldNum, int newNum)
{
    char* ret = NULL;
    if (!ptr)
    {
        return (char*)gpNonGCPoolManager->Allocate(newNum);
    }

    if (newNum)
    {
        ret = (char*)gpNonGCPoolManager->Allocate(newNum);
        int numElem = oldNum;
        if (newNum < oldNum)
        {
            numElem = newNum;
        }

        char* dst = ret;
        while (numElem--)
        {
            *dst++ = *ptr++;
        }
    }

    gpNonGCPoolManager->Deallocate((void*)ptr, oldNum);
    return ret;
}

#endif
