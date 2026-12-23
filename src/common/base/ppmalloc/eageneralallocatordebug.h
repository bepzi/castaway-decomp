#ifndef COMMON_BASE_PPMALLOC_EAGENERALALLOCATORDEBUG_H
#define COMMON_BASE_PPMALLOC_EAGENERALALLOCATORDEBUG_H

#include <EABase/eabase.h>
#include "common/base/ppmalloc/eageneralallocator.h"

namespace EA
{
    namespace Allocator
    {
        class DebugDataMap
        {
        public:
            struct Node
            {
                const void* mpKey;
                void* mpValue;
                Node* mpNext;
            };

            size_t GetBucket(const void* pKey) const { return ((size_t)pKey / kKeyAlignment) % mnBucketCount; }

            bool Find(const void* pKey, void*** pppValue) const
            {
                if (mpBuckets)
                {
                    for (Node* pNode = mpBuckets[GetBucket(pKey)]; pNode; pNode = pNode->mpNext)
                    {
                        if (pNode->mpKey == pKey)
                        {
                            if (pppValue)
                            {
                                *pppValue = &pNode->mpValue;
                            }
                            return true;
                        }
                    }
                }
                return false;
            }

            bool Add(const void* pKey, void* pValue)
            {
                if ((mnNodeCount + 1) * 4 >= mnBucketCount * 2)
                {
                    size_t nNewBucketCount = mnBucketCount * 2 + 1;
                    if (nNewBucketCount < mnMinBucketCount)
                    {
                        nNewBucketCount = mnMinBucketCount;
                    }
                    if (!Resize(nNewBucketCount))
                    {
                        return false;
                    }
                }

                Node* const pNode = (Node*)mpMallocFunction(sizeof(Node), mpContext);
                if (pNode)
                {
                    const size_t nBucket = GetBucket(pKey);
                    Node* const pNext = mpBuckets[nBucket];
                    pNode->mpKey = pKey;
                    pNode->mpNext = pNext;
                    pNode->mpValue = pValue;
                    mpBuckets[nBucket] = pNode;
                    mnNodeCount++;
                }
                return pNode != NULL;
            }

            bool Resize(size_t nBucketCount);

        private:
            enum
            {
                kKeyAlignment = 8
            };

            Node** mpBuckets;
            bool mbResizing;
            size_t mnBucketCount;
            size_t mnMinBucketCount;
            size_t mnNodeCount;
            void* (*mpMallocFunction)(size_t, void*);
            void (*mpFreeFunction)(void*, void*);
            void* mpContext;
        };

        class GeneralAllocatorDebug : public GeneralAllocator
        {
        public:
            typedef unsigned short RecordField;

            enum DebugDataId
            {
                kDebugDataIdAllocator = 1,
                kDebugDataIdSize = 2,
                kDebugDataIdAllocationFlags = 3,
                kDebugDataIdAlignment = 4,
                kDebugDataIdName = 5,
                kDebugDataIdFileLine = 6,
                kDebugDataIdCallstack = 7,
                kDebugDataIdThreadId = 8,
                kDebugDataIdAllocationCount = 9,
                kDebugDataIdTime = 10,
                kDebugDataIdGuard = 11,
                kDebugDataIdSlackSize = 12,
                kDebugDataIdUnknown13 = 13,
                kNumDebugDataIds = 14
            };

            enum DebugDataPlacement
            {
                kPlacementInternal = 0,
                kPlacementExternal = 1,
                kPlacementDefault = 2
            };

            enum DelayedFreePolicy
            {
                kDelayedFreePolicyNone = 0,
                kDelayedFreePolicyCount = 1,
                kDelayedFreePolicySize = 2,
                kDelayedFreePolicyTime = 3
            };

            struct DebugDataInfo
            {
                void SetDataSize(size_t nDataSize)
                {
                    mnDataSize = nDataSize;
                    mnRecordSize = nDataSize ? nDataSize + 2 * sizeof(RecordField) : 0;
                }

                size_t mnRecordSize;
                size_t mnDataSize;
                DebugDataPlacement mPlacement;
            };

            struct FileLine
            {
                const char* mpFile;
                int mnLine;
            };

            struct BlockInfo
            {
                static const int kCallstackCapacity = 16;

                size_t mnHeaderSize;
                DebugDataInfo mDebugData[kNumDebugDataIds];
                size_t mnInternalSize;
                size_t mnExternalSize;
                size_t mnSize;
                int mnAllocationFlags;
                size_t mnAlignment;
                size_t mnAlignmentOffset;
                FileLine mFileLine;
                unsigned int mCallstack[kCallstackCapacity];
            };

            struct Metrics
            {
                uint64_t mnCount;
                uint64_t mnTotalAllocCount;
                uint64_t mnMaxCount;
                uint64_t mnVolume;
                uint64_t mnTotalAllocVolume;
                uint64_t mnMaxVolume;
                uint64_t mnTotalFreeCount;
                uint64_t mnTotalFreeVolume;
            };

            void FormatAllocationCount(char* pBuffer) const;
            void* Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags);

        protected:
            void FlushDelayedFrees(DelayedFreePolicy ePolicy, unsigned int nValue);
            void UpdateMetrics(const Chunk* pChunk, bool bAllocated);
            void InitBlockInfo(BlockInfo* pInfo,
                               size_t nSize,
                               int nAllocationFlags,
                               size_t nAlignment,
                               size_t nAlignmentOffset);
            bool WriteBlockInfo(BlockInfo* pInfo, void* pData, bool bFill);
            bool AddExternalDebugData(const void* pData, size_t nSize, RecordField* pDebugData, int nUnknown);
            bool VerifyDelayedFreeFill(const Chunk* pChunk);
            size_t DescribeAllocation(const Chunk* pChunk, char* pBuffer, size_t nBufferLength, bool bAppendDelimiter);
            size_t GetDebugDataSize(const void* pData, DebugDataPlacement ePlacement, const void** ppDebugData);
            const void* GetDebugData(const void* pData,
                                     unsigned short nId,
                                     void* pDest,
                                     size_t nDestSize,
                                     size_t* pSize,
                                     DebugDataPlacement ePlacement);
            void* SetDebugData(void* pData,
                               unsigned short nId,
                               const void* pSource,
                               size_t nSize,
                               DebugDataPlacement ePlacement);
            void* WriteRecord(void* pBlock, size_t nBlockSize, unsigned short nId, const void* pSource, size_t nSize);
            void FreeDelayedChunk(Chunk* pChunk);
            void* MallocInternalDebug(size_t nSize, int nAllocationFlags);
            void SetGuardSize(float fGuardSizeRatio, size_t nMinGuardSize, size_t nMaxGuardSize);
            size_t GetGuardSizeForBlock(size_t nBlockSize);
            bool VerifyGuardFill(const Chunk* pChunk, bool bPartialGuard, bool bForce);
            void ReportFailure(const Chunk* pChunk, const char* pMessage);
            size_t GetRecordsSize(const void* pBlock, size_t nBlockSize, const void** ppRecords);
            const void* FindRecord(const void* pBlock,
                                   size_t nBlockSize,
                                   unsigned short nId,
                                   void* pDest,
                                   size_t nDestSize,
                                   size_t* pSize);

            void RemoveDelayedFree(Chunk* pChunk)
            {
                const size_t nSize = GetUsableSize(GetDataPtrFromChunkPtr(pChunk));
                UnlinkChunkFromBin(pChunk);
                mnDelayedFreeCount--;
                mnDelayedFreeVolume -= nSize;
                FreeDelayedChunk(pChunk);
            }

            static size_t GetChunkDataEnd(const Chunk* pChunk)
            { return !GetChunkIsMMapped(pChunk) ? GetChunkSize(pChunk) + kChunkOverhead : GetChunkSize(pChunk); }

            DebugDataPlacement GetDefaultPlacement(unsigned short nId) const
            {
                switch (nId)
                {
                    case kDebugDataIdAllocator:
                    case kDebugDataIdSize:
                    case kDebugDataIdName:
                    case kDebugDataIdGuard:
                        return kPlacementInternal;
                }
                return mDefaultPlacement;
            }

            void* MallocDebugData(size_t nSize)
            {
                GeneralAllocatorDebug* const pAllocator = mpDebugDataAllocator;
                if (pAllocator == this)
                {
                    const HeapValidationLevel eValidationLevel = mAutoHeapValidationLevel;
                    mAutoHeapValidationLevel = kHeapValidationLevelNone;

                    void* pData;
                retry:
                    pData = MallocInternalDebug(nSize, kAllocationFlagInternal);
                    if (!pData && mDelayedFreeList.mpNextChunk != &mDelayedFreeList)
                    {
                        FlushDelayedFrees(kDelayedFreePolicyNone, 0);
                        goto retry;
                    }
                    if (pData)
                    {
                        GetChunkPtrFromDataPtr(pData)->mnSize |= kChunkFlagInternal;
                    }

                    mAutoHeapValidationLevel = eValidationLevel;
                    return pData;
                }

                PPMAutoMutex autoMutex(pAllocator->mpMutex);
                return pAllocator->MallocInternal(nSize, 0);
            }

            RecordField* MallocDebugBlock(size_t nSize) { return (RecordField*)MallocDebugData(nSize); }

            void FreeDebugData(void* pData)
            {
                GeneralAllocatorDebug* const pAllocator = mpDebugDataAllocator;
                if (pAllocator == this)
                {
                    if (mbUnknown1384)
                    {
                        const HeapValidationLevel eValidationLevel = mAutoHeapValidationLevel;
                        mAutoHeapValidationLevel = kHeapValidationLevelNone;
                        FreeInternal(pData);
                        mAutoHeapValidationLevel = eValidationLevel;
                    }
                }
                else
                {
                    PPMAutoMutex autoMutex(pAllocator->mpMutex);
                    pAllocator->FreeInternal(pData);
                }
            }

            bool mbUnknown1384;
            unsigned int mnDebugDataFlags;
            unsigned int mnDebugDataFlags2;
            const char* mpName;
            FileLine mFileLine;
            int mnUnknown1408;
            int mnUnknown1412;
            int mnDelayedFreeFlushCount;
            float mfGuardSizeRatio;
            size_t mnMinGuardSize;
            size_t mnMaxGuardSize;
            DelayedFreePolicy mDelayedFreePolicy;
            unsigned int mnDelayedFreeValue;
            Chunk mDelayedFreeList;
            unsigned int mnDelayedFreeCount;
            size_t mnDelayedFreeVolume;
            bool mbMetricsEnabled;
            uint64_t mnAllocationCount;
            Metrics mMetrics;
            Metrics mOverheadMetrics;
            Metrics mDebugDataMetrics;
            Metrics mUserMetrics;
            int mnLastAllocTime;
            int mnLastFreeTime;
            GeneralAllocatorDebug* mpDebugDataAllocator;
            DebugDataPlacement mDefaultPlacement;
            bool mbExternalDebugDataEnabled;
            DebugDataMap mExternalDebugData;
        };
    } // namespace Allocator
} // namespace EA

#endif
