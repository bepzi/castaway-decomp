#ifndef COMMON_BASE_PPMALLOC_EAGENERALALLOCATORDEBUG_H
#define COMMON_BASE_PPMALLOC_EAGENERALALLOCATORDEBUG_H

#include "common/base/ppmalloc/eageneralallocator.h"

namespace EA
{
    namespace Allocator
    {
        class GeneralAllocatorDebug : public GeneralAllocator
        {
        public:
            void FormatAllocationCount(char* pBuffer) const;
            void SetGuardSize(float fGuardSizeRatio, size_t nMinGuardSize, size_t nMaxGuardSize);
            size_t GetGuardSizeForBlock(size_t nBlockSize) const;
            bool VerifyGuardFill(const unsigned char* pGuard, size_t nGuardSize) const;
            bool VerifyDelayedFreeFill(const unsigned char* pData, size_t nDataSize) const;
            void DescribeAllocation(char* pBuffer, bool bEndFit, const char* pName, const char* pFile, int nLine) const;

        protected:
            int mnAllocationCount;
            float mfGuardSizeRatio;
            size_t mnMinGuardSize;
            size_t mnMaxGuardSize;
        };
    } // namespace Allocator
} // namespace EA

#endif
