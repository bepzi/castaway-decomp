#include "common/base/ppmalloc/eageneralallocatordebug.h"
#include "common/base/ppmalloc/ppm_time.h"
#include "common/base/stdio/ea_printf.h"
#if defined(EA_PLATFORM_PS2)
#include "common/base/ps2/ppm_ps2callstack.h"
#endif
#include <cstring>

static const size_t kRecordHeaderSize = 2 * sizeof(EA::Allocator::GeneralAllocatorDebug::RecordField);
static const size_t kMaxGuardFillSize = 16 * 1024;
static const size_t kMaxVerifiedGuardSize = 64;
static const size_t kMaxVerifiedDelayedFreeSize = 256;
static const unsigned char kFillDisabled = 1;

static const int kMaxFlagsTextLength = 23;
static const size_t kNameTextOverhead = 12;
static const size_t kLocationTextOverhead = 22;
static const int kMinCallstackTextLength = 32;

static inline bool IsFilledWith(const void* pData, unsigned char nFill, size_t nSize)
{
    const unsigned char* pData8 = (const unsigned char*)pData;
    const unsigned char* pData8End = pData8 + nSize;
    const unsigned int* pData32End = (const unsigned int*)pData8 + nSize / sizeof(unsigned int);

    if (nSize >= sizeof(unsigned int) && ((size_t)pData8 & (sizeof(unsigned int) - 1)) == 0)
    {
        const unsigned int nFill32 = (nFill << 24) | (nFill << 16) | (nFill << 8) | nFill;
        const unsigned int* pData32 = (const unsigned int*)pData8;
        while (pData32 < pData32End)
        {
            if (*pData32++ != nFill32)
            {
                return false;
            }
        }
        pData8 = (const unsigned char*)pData32;
    }

    while (pData8 < pData8End)
    {
        if (*pData8++ != nFill)
        {
            return false;
        }
    }
    return true;
}

bool EA::Allocator::DebugDataMap::Resize(size_t nBucketCount)
{
    bool bReturnValue = true;
    if (!mbResizing)
    {
        mbResizing = true;
        const size_t nOldBucketCount = mnBucketCount;
        Node** const pOldBuckets = mpBuckets;
        const size_t nSize = nBucketCount * sizeof(Node*);
        Node** const pNewBuckets = (Node**)mpMallocFunction(nSize, mpContext);
        bReturnValue = pNewBuckets != NULL;
        if (pNewBuckets)
        {
            memset(pNewBuckets, 0, nSize);
            mpBuckets = pNewBuckets;
            mnBucketCount = nBucketCount;

            for (size_t i = 0; i < nOldBucketCount; i++)
            {
                Node* pNode = pOldBuckets[i];
                while (pNode)
                {
                    const size_t nBucket = GetBucket(pNode->mpKey);
                    Node* const pNext = pNode->mpNext;
                    pNode->mpNext = pNewBuckets[nBucket];
                    pNewBuckets[nBucket] = pNode;
                    pNode = pNext;
                }
            }

            if (pOldBuckets)
            {
                mpFreeFunction(pOldBuckets, mpContext);
            }
        }
        mbResizing = false;
    }
    return bReturnValue;
}

void EA::Allocator::GeneralAllocatorDebug::FlushDelayedFrees(DelayedFreePolicy ePolicy, unsigned int nValue)
{
    PPMAutoMutex autoMutex(mpMutex);
    mnDelayedFreeFlushCount++;

    if (ePolicy == kDelayedFreePolicyNone)
    {
        while (mDelayedFreeList.mpNextChunk != &mDelayedFreeList)
        {
            RemoveDelayedFree(mDelayedFreeList.mpNextChunk);
        }
    }
    else if (ePolicy == kDelayedFreePolicyCount)
    {
        for (Chunk* pChunk = mDelayedFreeList.mpNextChunk; pChunk != &mDelayedFreeList && mnDelayedFreeCount > nValue;
             pChunk = mDelayedFreeList.mpNextChunk)
        {
            RemoveDelayedFree(pChunk);
        }
    }
    else if (ePolicy == kDelayedFreePolicySize)
    {
        for (Chunk* pChunk = mDelayedFreeList.mpNextChunk; pChunk != &mDelayedFreeList && mnDelayedFreeVolume > nValue;
             pChunk = mDelayedFreeList.mpNextChunk)
        {
            RemoveDelayedFree(pChunk);
        }
    }
    else if (ePolicy == kDelayedFreePolicyTime)
    {
        const unsigned int nTime = PPMGetTime();
        unsigned int nTimeLimit = nTime + nValue;
        if (nTimeLimit < nTime)
        {
            nTimeLimit = 0;
        }

        while (mDelayedFreeList.mpNextChunk != &mDelayedFreeList)
        {
            Chunk* const pChunk = mDelayedFreeList.mpNextChunk;
            void* const pData = GetDataPtrFromChunkPtr(pChunk);
            const size_t nSize = GetUsableSize(pData);
            unsigned int nFreeTime = 0;
            memcpy(&nFreeTime, pData, sizeof(nFreeTime));
            if (nFreeTime > nTimeLimit)
            {
                UnlinkChunkFromBin(pChunk);
                mnDelayedFreeCount--;
                mnDelayedFreeVolume -= nSize;
                FreeDelayedChunk(pChunk);
            }
            else
            {
                break;
            }
        }
    }

    mnDelayedFreeFlushCount--;
}

void EA::Allocator::GeneralAllocatorDebug::FreeDelayedChunk(Chunk* pChunk)
{
    VerifyGuardFill(pChunk, true, false);
    VerifyDelayedFreeFill(pChunk);
    UpdateMetrics(pChunk, false);
    FreeInternal(GetDataPtrFromChunkPtr(pChunk));
}

void EA::Allocator::GeneralAllocatorDebug::UpdateMetrics(const Chunk* pChunk, bool bAllocated)
{
    if (bAllocated)
    {
        mnAllocationCount++;
    }

    if (mbMetricsEnabled && pChunk)
    {
        const size_t nPriorSize = GetChunkIsMMapped(pChunk) ? pChunk->mnPriorSize : 0;
        const size_t nVolume = GetChunkSize(pChunk) + nPriorSize;
        const size_t nOverhead = nPriorSize + kDataPtrOffset;
        const size_t nDataEnd = GetChunkDataEnd(pChunk);
        const size_t nDebugDataSize = GetDebugDataSize(GetDataPtrFromChunkPtr(pChunk), kPlacementInternal, NULL);
        const size_t nUserSize = nDataEnd - nDebugDataSize - kDataPtrOffset;

        if (bAllocated)
        {
            mnLastAllocTime = PPMGetTime();
            mMetrics.mnCount++;
            mMetrics.mnTotalAllocCount++;
            mMetrics.mnVolume += nVolume;
            mMetrics.mnTotalAllocVolume += nVolume;
            if (mMetrics.mnMaxCount < mMetrics.mnCount)
            {
                mMetrics.mnMaxCount = mMetrics.mnCount;
            }
            if (mMetrics.mnMaxVolume < mMetrics.mnVolume)
            {
                mMetrics.mnMaxVolume = mMetrics.mnVolume;
            }

            mOverheadMetrics.mnVolume += nOverhead;
            mOverheadMetrics.mnTotalAllocVolume += nOverhead;
            mDebugDataMetrics.mnVolume += nDebugDataSize;
            mDebugDataMetrics.mnTotalAllocVolume += nDebugDataSize;
            mUserMetrics.mnVolume += nUserSize;
            mUserMetrics.mnTotalAllocVolume += nUserSize;
        }
        else
        {
            mnLastFreeTime = PPMGetTime();
            mMetrics.mnCount--;
            mMetrics.mnVolume -= nVolume;
            mMetrics.mnTotalFreeCount++;
            mMetrics.mnTotalFreeVolume += nVolume;

            mOverheadMetrics.mnVolume -= nOverhead;
            mOverheadMetrics.mnTotalFreeVolume += nOverhead;
            mDebugDataMetrics.mnVolume -= nDebugDataSize;
            mDebugDataMetrics.mnTotalFreeVolume += nDebugDataSize;
            mUserMetrics.mnVolume -= nUserSize;
            mUserMetrics.mnTotalFreeVolume += nUserSize;
        }
    }
}

void EA::Allocator::GeneralAllocatorDebug::FormatAllocationCount(char* pBuffer) const
{ Sprintf(pBuffer, "%d", (int)mnAllocationCount); }

void EA::Allocator::GeneralAllocatorDebug::InitBlockInfo(BlockInfo* pInfo,
                                                         size_t nSize,
                                                         int nAllocationFlags,
                                                         size_t nAlignment,
                                                         size_t nAlignmentOffset)
{
    const unsigned int nFlags = mnDebugDataFlags | mnDebugDataFlags2;

    for (size_t i = 0; i < kNumDebugDataIds; i++)
    {
        pInfo->mDebugData[i].mnRecordSize = 0;
        pInfo->mDebugData[i].mnDataSize = 0;
        pInfo->mDebugData[i].mPlacement = kPlacementDefault;
    }
    pInfo->mnSize = nSize;
    pInfo->mnHeaderSize = sizeof(RecordField);

    DebugDataInfo* pDebugData;
    if (nFlags & (1 << kDebugDataIdAllocator))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdAllocator];
        pDebugData->SetDataSize(sizeof(GeneralAllocator*));
        pDebugData->mPlacement = kPlacementInternal;
    }

    if (nFlags & (1 << kDebugDataIdSize))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdSize];
        pDebugData->SetDataSize(sizeof(pInfo->mnSize));
        pDebugData->mPlacement = kPlacementInternal;
        pInfo->mnSize = nSize;
    }

    if (nFlags & (1 << kDebugDataIdAllocationFlags) && nAllocationFlags)
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdAllocationFlags];
        pDebugData->SetDataSize(sizeof(pInfo->mnAllocationFlags));
        pDebugData->mPlacement = mDefaultPlacement;
        pInfo->mnAllocationFlags = nAllocationFlags;
    }

    if (nFlags & (1 << kDebugDataIdAlignment))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdAlignment];
        pDebugData->SetDataSize(nAlignment ? (nAlignmentOffset ? 2 * sizeof(size_t) : sizeof(size_t)) : 0);
        pDebugData->mPlacement = mDefaultPlacement;
        pInfo->mnAlignment = nAlignment;
        pInfo->mnAlignmentOffset = nAlignmentOffset;
    }

    if (mpName)
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdName];
        pDebugData->SetDataSize(strlen(mpName) + 1);
        pDebugData->mPlacement = kPlacementInternal;
    }

    if (mFileLine.mpFile)
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdFileLine];
        pDebugData->SetDataSize(sizeof(pInfo->mFileLine));
        pDebugData->mPlacement = mDefaultPlacement;
        pInfo->mFileLine.mpFile = mFileLine.mpFile;
        pInfo->mFileLine.mnLine = mFileLine.mnLine;
    }

#if defined(EA_PLATFORM_PS2)
    if (nFlags & (1 << kDebugDataIdCallstack))
    {
        const size_t nCount = GetCallstack(pInfo->mCallstack, BlockInfo::kCallstackCapacity);
        pDebugData = &pInfo->mDebugData[kDebugDataIdCallstack];
        pDebugData->SetDataSize(nCount * sizeof(pInfo->mCallstack[0]));
        pDebugData->mPlacement = mDefaultPlacement;
    }
#endif

    if (nFlags & (1 << kDebugDataIdThreadId))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdThreadId];
        pDebugData->SetDataSize(sizeof(int));
        pDebugData->mPlacement = mDefaultPlacement;
    }

    if (nFlags & (1 << kDebugDataIdAllocationCount))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdAllocationCount];
        pDebugData->SetDataSize(sizeof(mnAllocationCount));
        pDebugData->mPlacement = mDefaultPlacement;
    }

    if (nFlags & (1 << kDebugDataIdTime))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdTime];
        pDebugData->SetDataSize(sizeof(int));
        pDebugData->mPlacement = mDefaultPlacement;
    }

    if (nFlags & (1 << kDebugDataIdGuard))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdGuard];
        pDebugData->SetDataSize(GetGuardSizeForBlock(nSize));
        pDebugData->mPlacement = kPlacementInternal;
    }

    if (nFlags & (1 << kDebugDataIdSlackSize))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdSlackSize];
        pDebugData->SetDataSize(sizeof(size_t));
        pDebugData->mPlacement = mDefaultPlacement;
    }

    if (nFlags & (1 << kDebugDataIdUnknown13))
    {
        pDebugData = &pInfo->mDebugData[kDebugDataIdUnknown13];
        pDebugData->SetDataSize(sizeof(mnUnknown1412));
        pDebugData->mPlacement = mDefaultPlacement;
    }

    pInfo->mnInternalSize = pInfo->mnHeaderSize;
    pInfo->mnExternalSize = pInfo->mnHeaderSize;
    for (size_t i = 0; i < kNumDebugDataIds; i++)
    {
        if (pInfo->mDebugData[i].mPlacement == kPlacementInternal)
        {
            pInfo->mnInternalSize += pInfo->mDebugData[i].mnRecordSize;
        }
        else
        {
            pInfo->mnExternalSize += pInfo->mDebugData[i].mnRecordSize;
        }
    }
}

bool EA::Allocator::GeneralAllocatorDebug::WriteBlockInfo(BlockInfo* pInfo, void* pData, bool bFill)
{
    Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
    const size_t nChunkDataEnd = GetChunkDataEnd(pChunk);

    if (bFill && mnFillNew != kFillDisabled)
    {
        const size_t nUsableSize = GetUsableSize(pData);
        memset(pData, mnFillNew, nUsableSize);
    }

    memset((char*)pChunk + nChunkDataEnd - sizeof(RecordField), 0, sizeof(RecordField));
    if (AddExternalDebugData(pData, pInfo->mnExternalSize, NULL, 0))
    {
        if (pInfo->mnInternalSize > sizeof(RecordField) || pInfo->mnExternalSize > sizeof(RecordField))
        {
            const DebugDataInfo* pDebugData = &pInfo->mDebugData[kDebugDataIdAllocator];
            if (pDebugData->mnRecordSize)
            {
                const GeneralAllocatorDebug* const pAllocator = this;
                SetDebugData(pData, kDebugDataIdAllocator, &pAllocator, pDebugData->mnDataSize, pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdSize];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdSize, &pInfo->mnSize, pDebugData->mnDataSize, pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdAllocationFlags];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdAllocationFlags, &pInfo->mnAllocationFlags, pDebugData->mnDataSize,
                             pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdAlignment];
            if (pDebugData->mnRecordSize)
            {
                if (pInfo->mnAlignmentOffset)
                {
                    const size_t nAlignmentInfo[2] = { pInfo->mnAlignment, pInfo->mnAlignmentOffset };
                    SetDebugData(pData, kDebugDataIdAlignment, nAlignmentInfo, pDebugData->mnDataSize,
                                 pDebugData->mPlacement);
                }
                else
                {
                    SetDebugData(pData, kDebugDataIdAlignment, &pInfo->mnAlignment, pDebugData->mnDataSize,
                                 pDebugData->mPlacement);
                }
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdName];
            if (pDebugData->mnRecordSize)
            {
                if (mpName)
                {
                    SetDebugData(pData, kDebugDataIdName, mpName, pDebugData->mnDataSize, pDebugData->mPlacement);
                }
                else
                {
                    const char cEmpty = 0;
                    SetDebugData(pData, kDebugDataIdName, &cEmpty, sizeof(cEmpty), pDebugData->mPlacement);
                }
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdFileLine];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdFileLine, &pInfo->mFileLine, pDebugData->mnDataSize,
                             pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdCallstack];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdCallstack, pInfo->mCallstack, pDebugData->mnDataSize,
                             pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdThreadId];
            if (pDebugData->mnRecordSize)
            {
                const int nThreadId = 0;
                SetDebugData(pData, kDebugDataIdThreadId, &nThreadId, pDebugData->mnDataSize, pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdAllocationCount];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdAllocationCount, &mnAllocationCount, pDebugData->mnDataSize,
                             pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdTime];
            if (pDebugData->mnRecordSize)
            {
                const int nTime = PPMGetTime();
                SetDebugData(pData, kDebugDataIdTime, &nTime, pDebugData->mnDataSize, pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdSlackSize];
            if (pDebugData->mnRecordSize)
            {
                const size_t nSlackSize = nChunkDataEnd - pInfo->mnSize - kChunkOverhead;
                SetDebugData(pData, kDebugDataIdSlackSize, &nSlackSize, pDebugData->mnDataSize, pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdUnknown13];
            if (pDebugData->mnRecordSize)
            {
                SetDebugData(pData, kDebugDataIdUnknown13, &mnUnknown1412, pDebugData->mnDataSize,
                             pDebugData->mPlacement);
            }

            pDebugData = &pInfo->mDebugData[kDebugDataIdGuard];
            if (pDebugData->mnRecordSize)
            {
                char* const pGuard =
                    (char*)SetDebugData(pData, kDebugDataIdGuard, NULL, pDebugData->mnDataSize, pDebugData->mPlacement);
                if (pGuard)
                {
                    memset(pGuard, mnFillGuard, pDebugData->mnDataSize);

                    char* const pDataEnd = (char*)pData + pInfo->mnSize;
                    const RecordField nGapSize = pGuard - pDataEnd;
                    if (nGapSize - 1u < kMaxGuardFillSize)
                    {
                        memset(pDataEnd, mnFillGuard, nGapSize);

                        RecordField nGuardSize = pDebugData->mnDataSize + nGapSize;
                        memcpy(pGuard + pDebugData->mnDataSize + sizeof(RecordField), &nGuardSize, sizeof(nGuardSize));

                        char* const pRecordsEnd = (char*)pChunk + nChunkDataEnd - sizeof(RecordField);
                        RecordField nTotalSize;
                        memcpy(&nTotalSize, pRecordsEnd, sizeof(nTotalSize));
                        nTotalSize += nGapSize;
                        memcpy(pRecordsEnd, &nTotalSize, sizeof(nTotalSize));
                    }
                }
            }
        }
        return true;
    }
    return false;
}

void* EA::Allocator::GeneralAllocatorDebug::Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    const size_t nSize = nElementCount * nElementSize;
    BlockInfo blockInfo;

    if (mpMutex)
    {
        PPMMutexLock(mpMutex);
    }
    InitBlockInfo(&blockInfo, nSize, nAllocationFlags, kDataAlignment, 0);
    const size_t nTotalSize = nSize + blockInfo.mnInternalSize;
    if (mpMutex)
    {
        PPMMutexUnlock(mpMutex);
    }

    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue;
retry:
    pReturnValue = CallocInternal(1, nTotalSize, nAllocationFlags);
    if (pReturnValue)
    {
        if (WriteBlockInfo(&blockInfo, pReturnValue, false))
        {
            UpdateMetrics(GetChunkPtrFromDataPtr(pReturnValue), true);
        }
        else
        {
            FreeInternal(pReturnValue);
            pReturnValue = NULL;
        }
    }
    else if (mDelayedFreeList.mpNextChunk != &mDelayedFreeList)
    {
        FlushDelayedFrees(kDelayedFreePolicyNone, 0);
        goto retry;
    }
    return pReturnValue;
}

void* EA::Allocator::GeneralAllocatorDebug::MallocInternalDebug(size_t nSize, int nAllocationFlags)
{
    if (nAllocationFlags & kAllocationFlagInternal)
    {
        nSize += sizeof(RecordField);
    }

    void* const pData = MallocInternal(nSize, nAllocationFlags);
    if (pData)
    {
        Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
        memset((char*)pChunk + GetChunkDataEnd(pChunk) - sizeof(RecordField), 0, sizeof(RecordField));
    }
    return pData;
}

bool EA::Allocator::GeneralAllocatorDebug::AddExternalDebugData(const void* pData,
                                                                size_t nSize,
                                                                RecordField* pDebugData,
                                                                int)
{
    bool bReturnValue = true;
    if (mbExternalDebugDataEnabled && !mExternalDebugData.Find(pData, NULL))
    {
        bReturnValue = false;
        bool bAllocated = false;
        if (!pDebugData && nSize)
        {
            pDebugData = (RecordField*)MallocDebugData(nSize);
            if (pDebugData)
            {
                *pDebugData = nSize;
                memset((char*)pDebugData + nSize - sizeof(RecordField), 0, sizeof(RecordField));
                bAllocated = true;
            }
        }

        if (pDebugData)
        {
            if (mExternalDebugData.Add(pData, pDebugData))
            {
                bReturnValue = true;
            }
            else if (bAllocated)
            {
                FreeDebugData(pDebugData);
            }
        }
    }
    return bReturnValue;
}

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

size_t EA::Allocator::GeneralAllocatorDebug::GetGuardSizeForBlock(size_t nBlockSize)
{
    PPMAutoMutex autoMutex(mpMutex);
    size_t nGuardSize = 0;
    if ((mnDebugDataFlags | mnDebugDataFlags2) & (1 << kDebugDataIdGuard))
    {
        nGuardSize = (size_t)((float)nBlockSize * mfGuardSizeRatio);
        if (nGuardSize < mnMinGuardSize)
        {
            nGuardSize = mnMinGuardSize;
        }
        if (nGuardSize > mnMaxGuardSize)
        {
            nGuardSize = mnMaxGuardSize;
        }
    }
    return nGuardSize;
}

bool EA::Allocator::GeneralAllocatorDebug::VerifyGuardFill(const Chunk* pChunk, bool bPartialGuard, bool bForce)
{
    if (bForce || (mnDebugDataFlags & (1 << kDebugDataIdGuard)))
    {
        const char* pData = (const char*)GetDataPtrFromChunkPtr(pChunk);
        size_t nGuardSize;
        const char* pGuard =
            (const char*)GetDebugData(pData, kDebugDataIdGuard, NULL, 0, &nGuardSize, kPlacementInternal);
        if (pGuard)
        {
            const char* pGuardEnd = pGuard + (nGuardSize <= kMaxVerifiedGuardSize ? nGuardSize : kMaxVerifiedGuardSize);
            if (bPartialGuard && pGuard < (const char*)pChunk + sizeof(Chunk))
            {
                pGuard += 2 * sizeof(Chunk*) - (pGuard - pData);
            }

            if (!IsFilledWith(pGuard, mnFillGuard, pGuardEnd - pGuard))
            {
                ReportFailure(pChunk, "GeneralAllocatorDebug::VerifyGuardFill failure.");
                return false;
            }
        }
    }
    return true;
}

bool EA::Allocator::GeneralAllocatorDebug::VerifyDelayedFreeFill(const Chunk* pChunk)
{
    const char* pData = (const char*)GetDataPtrFromChunkPtr(pChunk);
    size_t nSize;
    if (!GetChunkIsFastBin(pChunk))
    {
        const char* const pRecordsEnd = (const char*)pChunk + GetChunkDataEnd(pChunk) - sizeof(RecordField);
        RecordField nRecordsSize;
        memcpy(&nRecordsSize, pRecordsEnd, sizeof(nRecordsSize));
        const char* const pRecords = pRecordsEnd - nRecordsSize;
        nSize = pRecords >= pData ? pRecords - pData : GetUsableSize(pData);
    }
    else
    {
        nSize = GetUsableSize(pData);
    }

    if (nSize > 2 * sizeof(Chunk*))
    {
        const char* const pDataEnd =
            pData + (nSize <= kMaxVerifiedDelayedFreeSize ? nSize : kMaxVerifiedDelayedFreeSize);
        pData += 2 * sizeof(Chunk*);
        if (mDelayedFreePolicy == kDelayedFreePolicyTime)
        {
            pData += sizeof(int);
        }

        if (!IsFilledWith(pData, mnFillDelayedFree, pDataEnd - pData))
        {
            ReportFailure(pChunk, "GeneralAllocatorDebug::VerifyDelayedFreeFill failure.");
            return false;
        }
    }
    return true;
}

void EA::Allocator::GeneralAllocatorDebug::ReportFailure(const Chunk* pChunk, const char* pMessage)
{
    char buffer[768];
    const size_t nCapacity = sizeof(buffer) - 1;
    const size_t nLength = strlen(pMessage);
    if (nLength + 1 < nCapacity)
    {
        strcpy(buffer, pMessage);
        buffer[nLength] = '\n';
        DescribeAllocation(pChunk, &buffer[nLength + 1], nCapacity - (nLength + 1), true);
    }
}

size_t EA::Allocator::GeneralAllocatorDebug::DescribeAllocation(const Chunk* pChunk,
                                                                char* pBuffer,
                                                                size_t nBufferLength,
                                                                bool bAppendDelimiter)
{
    PPMAutoMutex autoMutex(mpMutex);
    const void* const pData = GetDataPtrFromChunkPtr(pChunk);
    char* const pBufferEnd = pBuffer + nBufferLength;
    char* pCurrent = pBuffer + DescribeChunk(pChunk, pBuffer, nBufferLength, false);
    if (pCurrent > pBuffer && pCurrent[-1] == mcTraceRecordDelimiter)
    {
        *--pCurrent = 0;
    }

    int nAllocationFlags;
    if (GetDebugData(pData, kDebugDataIdAllocationFlags, &nAllocationFlags, sizeof(nAllocationFlags), NULL,
                     kPlacementDefault) &&
        nAllocationFlags && pBufferEnd - pCurrent > kMaxFlagsTextLength)
    {
        strcpy(pCurrent, "flags:");
        pCurrent += sizeof("flags:") - 1;
        if (nAllocationFlags & kAllocationFlagHigh)
        {
            strcpy(pCurrent, " high");
            pCurrent += sizeof(" high") - 1;
        }
        if (nAllocationFlags & kAllocationFlagEndFit)
        {
            strcpy(pCurrent, " end-fit");
            pCurrent += sizeof(" end-fit") - 1;
        }
        *pCurrent++ = mcTraceFieldDelimiter;
        *pCurrent = 0;
    }

    char szName[512];
    size_t nSize = sizeof(szName);
    if (GetDebugData(pData, kDebugDataIdName, szName, sizeof(szName), &nSize, kPlacementDefault) && nSize &&
        nSize + kNameTextOverhead <= (size_t)(pBufferEnd - pCurrent))
    {
        pCurrent += Snprintf(pCurrent, pBufferEnd - pCurrent, "name: %s%c", szName, mcTraceFieldDelimiter);
    }

    FileLine fileLine;
    if (GetDebugData(pData, kDebugDataIdFileLine, &fileLine, sizeof(fileLine), NULL, kPlacementDefault) &&
        strlen(fileLine.mpFile) + kLocationTextOverhead <= (size_t)(pBufferEnd - pCurrent))
    {
        pCurrent += Snprintf(pCurrent, pBufferEnd - pCurrent, "loc: %s, %d%c", fileLine.mpFile, fileLine.mnLine,
                             mcTraceFieldDelimiter);
    }

#if defined(EA_PLATFORM_PS2)
    unsigned int callstack[BlockInfo::kCallstackCapacity];
    if (GetDebugData(pData, kDebugDataIdCallstack, callstack, sizeof(callstack), &nSize, kPlacementDefault) && nSize &&
        pBufferEnd - pCurrent > kMinCallstackTextLength)
    {
        strcpy(pCurrent, "stack: ");
        pCurrent += sizeof("stack: ") - 1;
        pCurrent += DescribeCallstack(callstack, nSize / sizeof(callstack[0]), pCurrent, pBufferEnd - pCurrent - 4);
        *pCurrent++ = mcTraceFieldDelimiter;
        *pCurrent = 0;
    }
#endif

    if (bAppendDelimiter)
    {
        *pCurrent++ = mcTraceRecordDelimiter;
        *pCurrent = 0;
    }
    return pCurrent - pBuffer;
}

size_t EA::Allocator::GeneralAllocatorDebug::GetDebugDataSize(const void* pData,
                                                              DebugDataPlacement ePlacement,
                                                              const void** ppDebugData)
{
    PPMAutoMutex autoMutex(mpMutex);
    size_t nSize = 0;
    if (ePlacement == kPlacementDefault)
    {
        ePlacement = mDefaultPlacement;
    }

    if (ePlacement == kPlacementInternal)
    {
        const Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
        const size_t nChunkDataEnd = GetChunkDataEnd(pChunk);
        nSize = GetRecordsSize(GetDataPtrFromChunkPtr(pChunk), nChunkDataEnd - kDataPtrOffset, ppDebugData);
    }
    else if (mbExternalDebugDataEnabled)
    {
        void** ppBlock = NULL;
        if (mExternalDebugData.Find(pData, &ppBlock) && ppBlock)
        {
            const RecordField* const pBlock = (const RecordField*)*ppBlock;
            const size_t nBlockSize = *pBlock;
            if (nBlockSize)
            {
                nSize = GetRecordsSize(pBlock + 1, nBlockSize - sizeof(RecordField), ppDebugData);
            }
        }
    }
    return nSize;
}

const void* EA::Allocator::GeneralAllocatorDebug::GetDebugData(const void* pData,
                                                               unsigned short nId,
                                                               void* pDest,
                                                               size_t nDestSize,
                                                               size_t* pSize,
                                                               DebugDataPlacement ePlacement)
{
    PPMAutoMutex autoMutex(mpMutex);
    const void* pReturnValue = NULL;
    bool bValid = false;
    if (!mbExternalDebugDataEnabled || mnDelayedFreeFlushCount || mExternalDebugData.Find(pData, NULL))
    {
        bValid = true;
    }

    if (bValid)
    {
        if (ePlacement == kPlacementDefault)
        {
            ePlacement = GetDefaultPlacement(nId);
        }

        if (ePlacement == kPlacementInternal)
        {
            const Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
            const size_t nChunkDataEnd = GetChunkDataEnd(pChunk);
            pReturnValue = FindRecord(GetDataPtrFromChunkPtr(pChunk), nChunkDataEnd - kDataPtrOffset, nId, pDest,
                                      nDestSize, pSize);
        }
        else if (mbExternalDebugDataEnabled)
        {
            void** ppBlock = NULL;
            if (mExternalDebugData.Find(pData, &ppBlock) && ppBlock)
            {
                const RecordField* const pBlock = (const RecordField*)*ppBlock;
                const size_t nBlockSize = *pBlock;
                if (nBlockSize)
                {
                    pReturnValue =
                        FindRecord(pBlock + 1, nBlockSize - sizeof(RecordField), nId, pDest, nDestSize, pSize);
                }
            }
        }
    }
    return pReturnValue;
}

size_t EA::Allocator::GeneralAllocatorDebug::GetRecordsSize(const void* pBlock,
                                                            size_t nBlockSize,
                                                            const void** ppRecords)
{
    const char* const pBlockEnd = (const char*)pBlock + nBlockSize;
    RecordField nRecordsSize;
    memcpy(&nRecordsSize, pBlockEnd - sizeof(nRecordsSize), sizeof(nRecordsSize));
    if (ppRecords)
    {
        *ppRecords = pBlockEnd - (nRecordsSize + sizeof(nRecordsSize));
    }
    return nRecordsSize + sizeof(nRecordsSize);
}

const void* EA::Allocator::GeneralAllocatorDebug::FindRecord(const void* pBlock,
                                                             size_t nBlockSize,
                                                             unsigned short nId,
                                                             void* pDest,
                                                             size_t nDestSize,
                                                             size_t* pSize)
{
    const char* pCurrent = (const char*)pBlock + nBlockSize - sizeof(RecordField);
    RecordField nRecordsSize;
    memcpy(&nRecordsSize, pCurrent, sizeof(nRecordsSize));
    const char* const pRecords = pCurrent - nRecordsSize;

    if (pRecords >= pBlock)
    {
        while (pCurrent > pRecords)
        {
            RecordField nRecordSize;
            RecordField nRecordId;
            pCurrent -= sizeof(nRecordSize);
            memcpy(&nRecordSize, pCurrent, sizeof(nRecordSize));
            pCurrent -= sizeof(nRecordId);
            memcpy(&nRecordId, pCurrent, sizeof(nRecordId));
            pCurrent -= nRecordSize;

            if (nRecordId == nId)
            {
                if (pDest)
                {
                    memcpy(pDest, pCurrent, nDestSize < nRecordSize ? nDestSize : nRecordSize);
                }
                if (pSize)
                {
                    *pSize = nRecordSize;
                }
                return pCurrent;
            }
        }
    }

    if (pSize)
    {
        *pSize = 0;
    }
    return NULL;
}

void* EA::Allocator::GeneralAllocatorDebug::SetDebugData(void* pData,
                                                         unsigned short nId,
                                                         const void* pSource,
                                                         size_t nSize,
                                                         DebugDataPlacement ePlacement)
{
    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue = NULL;
    if (ePlacement == kPlacementDefault)
    {
        ePlacement = GetDefaultPlacement(nId);
    }

    if (ePlacement == kPlacementInternal)
    {
        Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
        const size_t nChunkDataEnd = GetChunkDataEnd(pChunk);
        pReturnValue = WriteRecord(GetDataPtrFromChunkPtr(pChunk), nChunkDataEnd - kDataPtrOffset, nId, pSource, nSize);
    }
    else if (mbExternalDebugDataEnabled)
    {
        void** ppBlock = NULL;
        if (mExternalDebugData.Find(pData, &ppBlock))
        {
            bool bAllocated = false;
            RecordField* pBlock = (RecordField*)*ppBlock;
            RecordField nBlockSize;
            if (pBlock)
            {
                nBlockSize = *pBlock;
                size_t nRecordSize;
                if (!FindRecord(pBlock + 1, nBlockSize - sizeof(RecordField), nId, NULL, 0, &nRecordSize))
                {
                    const size_t nNewRecordSize = nSize + kRecordHeaderSize;
                    const size_t nNewBlockSize = nBlockSize + nNewRecordSize;
                    RecordField* const pNewBlock = MallocDebugBlock(nNewBlockSize);
                    if (pNewBlock)
                    {
                        memcpy((char*)pNewBlock + (nNewBlockSize - nBlockSize), pBlock, nBlockSize);
                        FreeDebugData(pBlock);
                        pBlock = pNewBlock;
                        nBlockSize = nNewBlockSize;
                        *pBlock = nBlockSize;
                        bAllocated = true;
                        *ppBlock = pBlock;
                    }
                }
            }
            else
            {
                nBlockSize = nSize + kRecordHeaderSize + 2 * sizeof(RecordField);
                pBlock = (RecordField*)MallocDebugData(nBlockSize);
                if (pBlock)
                {
                    memset((char*)pBlock + nBlockSize - sizeof(RecordField), 0, sizeof(RecordField));
                    bAllocated = true;
                    *pBlock = nBlockSize;
                    *ppBlock = pBlock;
                }
            }

            if (pBlock)
            {
                pReturnValue = WriteRecord(pBlock + 1, nBlockSize - sizeof(RecordField), nId, pSource, nSize);
                if (!pReturnValue && bAllocated)
                {
                    FreeDebugData(pBlock);
                }
            }
        }
    }
    return pReturnValue;
}

void* EA::Allocator::GeneralAllocatorDebug::WriteRecord(void* pBlock,
                                                        size_t nBlockSize,
                                                        unsigned short nId,
                                                        const void* pSource,
                                                        size_t nSize)
{
    char* const pRecordsEnd = (char*)pBlock + nBlockSize - sizeof(RecordField);
    char* pCurrent = pRecordsEnd;
    RecordField nRecordsSize;
    memcpy(&nRecordsSize, pCurrent, sizeof(nRecordsSize));
    char* const pRecords = pCurrent - nRecordsSize;

    while (pCurrent > pRecords)
    {
        RecordField nRecordSize;
        RecordField nRecordId;
        pCurrent -= sizeof(nRecordSize);
        memcpy(&nRecordSize, pCurrent, sizeof(nRecordSize));
        pCurrent -= sizeof(nRecordId);
        memcpy(&nRecordId, pCurrent, sizeof(nRecordId));
        pCurrent -= nRecordSize;

        if (nRecordId == nId)
        {
            if (nSize <= nRecordSize)
            {
                if (pSource)
                {
                    memcpy(pCurrent, pSource, nSize);
                    if (nSize < nRecordSize)
                    {
                        memset(pCurrent + nSize, 0, nRecordSize - nSize);
                    }
                }
                return pCurrent;
            }

            memset(pCurrent, 0, nRecordSize);
            return NULL;
        }
    }

    if (pCurrent - (nSize + kRecordHeaderSize) >= pBlock)
    {
        const RecordField nRecordSize = nSize;
        pCurrent -= sizeof(nRecordSize);
        memcpy(pCurrent, &nRecordSize, sizeof(nRecordSize));
        pCurrent -= sizeof(nId);
        memcpy(pCurrent, &nId, sizeof(nId));
        pCurrent -= nSize;
        if (pSource)
        {
            memcpy(pCurrent, pSource, nSize);
        }

        nRecordsSize = nRecordsSize + nSize + kRecordHeaderSize;
        memcpy(pRecordsEnd, &nRecordsSize, sizeof(nRecordsSize));
        return pCurrent;
    }
    return NULL;
}
