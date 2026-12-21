#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUEVECTOR_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUEVECTOR_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include <string.h>
#include "target/external/apt/include/apt/AptSharedPtr.h"

class AptValue;

class AptValueVector
{
public:
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
    AptValue* GetAt(int i) { return mpValues[i]; }
    void RemoveAt(int i)
    {
        if (--mCurrentNum && i != mCurrentNum)
        {
            memmove(&mpValues[i], &mpValues[i + 1], (mCurrentNum - i) * sizeof(*mpValues));
        }
        mpValues[mCurrentNum] = NULL;
    }
    void PushValue(AptValue* pValue);
    int GetNumValues() const;
    int IsVectorFull() const;
    AptValueVector(int nCapacity);
    ~AptValueVector();
    void ReleaseValues();
    void operator delete(void* p, size_t nSize) { gpNonGCPoolManager->Deallocate(p, nSize); }
    AptValue* PopValue();

private:
    int mCapacity;
    int mCurrentNum;
    AptValue** mpValues;
};

extern AptValueVector* gpValuesToRelease;

#endif
