#include "common/base/ppmalloc/eageneralallocatordebug.h"
#include "common/base/stdio/ea_printf.h"
#include <cstring>

void EA::Allocator::GeneralAllocatorDebug::FormatAllocationCount(char* pBuffer) const
{ Sprintf(pBuffer, "%d", mnAllocationCount); }

void EA::Allocator::GeneralAllocatorDebug::SetGuardSize(float fGuardSizeRatio,
                                                        size_t nMinGuardSize,
                                                        size_t nMaxGuardSize)
{
    if (fGuardSizeRatio < 0.0f)
    {
        fGuardSizeRatio = 0.0f;
    }
    mfGuardSizeRatio = fGuardSizeRatio;
    mnMinGuardSize = nMinGuardSize;
    mnMaxGuardSize = nMaxGuardSize;
}

size_t EA::Allocator::GeneralAllocatorDebug::GetGuardSizeForBlock(size_t nBlockSize) const
{
    size_t nGuardSize = (size_t)((float)nBlockSize * mfGuardSizeRatio);
    if (nGuardSize < mnMinGuardSize)
    {
        nGuardSize = mnMinGuardSize;
    }
    if (nGuardSize > mnMaxGuardSize)
    {
        nGuardSize = mnMaxGuardSize;
    }
    return nGuardSize;
}

bool EA::Allocator::GeneralAllocatorDebug::VerifyGuardFill(const unsigned char* pGuard, size_t nGuardSize) const
{
    for (size_t i = 0; i < nGuardSize; i++)
    {
        if (pGuard[i] != mnFillGuard)
        {
            if (mpAssertionFailureFunction)
            {
                mpAssertionFailureFunction("GeneralAllocatorDebug::VerifyGuardFill failure.",
                                           mpAssertionFailureFunctionContext);
            }
            return false;
        }
    }
    return true;
}

bool EA::Allocator::GeneralAllocatorDebug::VerifyDelayedFreeFill(const unsigned char* pData, size_t nDataSize) const
{
    for (size_t i = 0; i < nDataSize; i++)
    {
        if (pData[i] != mnFillDelayedFree)
        {
            if (mpAssertionFailureFunction)
            {
                mpAssertionFailureFunction("GeneralAllocatorDebug::VerifyDelayedFreeFill failure.",
                                           mpAssertionFailureFunctionContext);
            }
            return false;
        }
    }
    return true;
}

void EA::Allocator::GeneralAllocatorDebug::DescribeAllocation(char* pBuffer,
                                                              bool bEndFit,
                                                              const char* pName,
                                                              const char* pFile,
                                                              int nLine) const
{
    if (bEndFit)
    {
        strcpy(pBuffer, " end-fit");
        pBuffer += strlen(pBuffer);
    }
    pBuffer += Sprintf(pBuffer, "name: %s%c", pName, mcTraceFieldDelimiter);
    Sprintf(pBuffer, "loc: %s, %d%c", pFile, nLine, mcTraceRecordDelimiter);
}
