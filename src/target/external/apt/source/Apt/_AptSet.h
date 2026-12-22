#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTSET_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTSET_H

#include <string.h>
#include "common/base/e_standard_macros.h"
#include "target/external/apt/include/apt/DogmaAllocator.h"

template <class T>
class AptValueSet
{
public:
    AptValueSet(int nMaxElements)
    {
        mnMaxElements = nMaxElements;
        maElements = (T*)gpNonGCPoolManager->Allocate(mnMaxElements * sizeof(*maElements));
        clear();
    }
    ~AptValueSet()
    {
        int nCount = mnElements;
        for (int i = 0; i < mnMaxElements; i++)
        {
            if (!maElements[i])
            {
                continue;
            }

            maElements[i]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(25));
            if (--nCount == 0)
            {
                break;
            }
        }

        gpNonGCPoolManager->Deallocate(maElements, mnMaxElements * sizeof(T));
    }
    void clear()
    {
        mnElements = 0;
        memset(maElements, 0, mnMaxElements * sizeof(T));
    }
    int capacity() { return mnMaxElements; }
    void add(T pValue)
    {
        int i = ++mnElements;
        while (maElements[i])
        {
            if (i >= mnMaxElements)
            {
                i = 0;
            }
            i++;
        }
        maElements[i] = pValue;
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(56));
    }
    int remove(T pValue)
    {
        if (!mnElements)
        {
            return 0;
        }

        int i;
        for (i = 0; i < mnMaxElements && maElements[i] != pValue; i++) {}
        if (i < mnMaxElements)
        {
            mnElements--;
            maElements[i]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(77));
            maElements[i] = 0;
            return 1;
        }
        return 0;
    }
    bool has(T pValue)
    {
        for (int i = 0; i < mnMaxElements; i++)
        {
            if (maElements[i] == pValue)
            {
                return true;
            }
        }
        return false;
    }

    unsigned short mnElements;
    unsigned short mnMaxElements;
    T* maElements;
};

#endif
