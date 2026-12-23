#ifndef COMMON_BASE_PPMALLOC_EAGENERALALLOCATOR_H
#define COMMON_BASE_PPMALLOC_EAGENERALALLOCATOR_H

#include <stddef.h>

struct Chunk;
namespace EA
{
    namespace Allocator
    {
        class GeneralAllocator;
    }
} // namespace EA
struct InitCallbackNode;

enum HeapValidationLevel
{
    kHeapValidationLevelNone = 0,
    kHeapValidationLevelBasic = 1,
    kHeapValidationLevelDetail = 2,
    kHeapValidationLevelFull = 3
};

struct Chunk
{
    unsigned int mnPriorSize;
    unsigned int mnSize;
    Chunk* mpPrevChunk;
    Chunk* mpNextChunk;
};

struct InitCallbackNode
{
    void (*mpInitCallbackFunction)(EA::Allocator::GeneralAllocator*, unsigned char, void*);
    void* mpContext;
    InitCallbackNode* mpNext;
};

namespace EA
{
    namespace Allocator
    {
        class GeneralAllocator
        {
        public:
            struct CoreBlock;
            struct CoreBlock
            {
            public:
                char* mpCore;
                size_t mnSize;
                size_t mnReservedSize;
                bool mbMMappedMemory;
                bool mbShouldFree;
                bool mbShouldFreeOnShutdown;
                bool mbShouldTrim;
                size_t (*mpCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*);
                void* mpCoreFreeFunctionContext;
                EA::Allocator::GeneralAllocator::CoreBlock* mpPrevCoreBlock;
                EA::Allocator::GeneralAllocator::CoreBlock* mpNextCoreBlock;
            };

        public:
            enum Option
            {
                kOptionEnableMutex = 1,
                kOptionEnableHighFence = 2,
                kOptionEnableSystemAlloc = 3,
                kOptionNewCoreSize = 4,
                kOptionCoreIncrementSize = 5,
                kOptionMaxFastBinChunkSize = 6,
                kOptionTrimThreshold = 7,
                kOptionTopPad = 8,
                kOptionMMapThreshold = 9,
                kOptionMMapMaxAllowed = 10,
                kOptionMMapTopDown = 11,
                kOptionTraceInternalMemory = 12,
                kOptionMaxMallocFailureCount = 13,
                kOptionEnableFastBinAllocs = 14
            };

            enum AllocationFlag
            {
                kAllocationFlagHigh = 1 << 0,
                kAllocationFlagEndFit = 1 << 1,
                kAllocationFlagExactFit = 1 << 2,
                kAllocationFlagNoPool = 1 << 4,
                kAllocationFlagInternal = 1 << 31
            };

            enum
            {
                kChunkFlagPrevInUse = 1 << 0,
                kChunkFlagMMapped = 1 << 1,
                kChunkFlagInternal = 1 << 2,
                kChunkFlagFastBin = 1 << 31,
                kChunkFlagMask =
                    (unsigned int)(kChunkFlagPrevInUse | kChunkFlagMMapped | kChunkFlagInternal | kChunkFlagFastBin),
                kChunkSizeMask = ~kChunkFlagMask,
                kHaveFastChunks = 1,

                kDataAlignment = 8,
                kDataAlignmentMask = kDataAlignment - 1,
                kChunkOverhead = sizeof(unsigned int),
                kDataPtrOffset = 2 * sizeof(unsigned int),
                kMinChunkSize = sizeof(Chunk),
                kFenceChunkSize = 8,
                kMinLargeBinChunkSize = 512,
                kMaxFastBinDataSize = 80,
                kBinBitmapShift = 5,
                kBinBitmapMask = (1 << kBinBitmapShift) - 1
            };

            static const int kNumBins = 128;
            static const int kNumFastBins = 10;
            static const int kNumBinBitmapWords = 4;

            static void* GetDataPtrFromChunkPtr(const Chunk* pChunk) { return (char*)pChunk + kDataPtrOffset; }
            static Chunk* GetChunkPtrFromDataPtr(const void* pData) { return (Chunk*)((char*)pData - kDataPtrOffset); }
            void SetHeapID(unsigned char nHeapID) { mnHeapID = nHeapID; }
            static unsigned int GetChunkSize(const Chunk* pChunk) { return pChunk->mnSize & kChunkSizeMask; }
            static unsigned int GetChunkSizeFromDataSize(unsigned int nDataSize)
            {
                const unsigned int n = nDataSize + kChunkOverhead + kDataAlignmentMask;
                return n > kMinChunkSize ? n & ~kDataAlignmentMask : kMinChunkSize;
            }
            void SetMaxFastBinDataSize(unsigned int nDataSize)
            {
                const unsigned int nFlags = mnMaxFastBinChunkSize & kHaveFastChunks;

                if (nDataSize)
                {
                    if (nDataSize > kMaxFastBinDataSize)
                    {
                        nDataSize = kMaxFastBinDataSize;
                    }
                    mnMaxFastBinChunkSize = GetChunkSizeFromDataSize(nDataSize) | nFlags;
                }
                else
                {
                    mnMaxFastBinChunkSize = nFlags;
                }
            }
            static Chunk* GetPrevChunk(const Chunk* pChunk) { return pChunk->mpPrevChunk; }
            static Chunk* GetNextChunk(const Chunk* pChunk) { return pChunk->mpNextChunk; }
            static unsigned int GetChunkIsMMapped(const Chunk* pChunk) { return pChunk->mnSize & kChunkFlagMMapped; }
            static unsigned int GetChunkIsInternal(const Chunk* pChunk) { return pChunk->mnSize & kChunkFlagInternal; }
            static unsigned int GetChunkIsFastBin(const Chunk* pChunk) { return pChunk->mnSize & kChunkFlagFastBin; }
            static Chunk* GetChunkAtOffset(const Chunk* pChunk, unsigned int nOffset)
            { return (Chunk*)((char*)pChunk + nOffset); }
            static bool GetPrevChunkIsInUse(const Chunk* pChunk) { return (pChunk->mnSize & kChunkFlagPrevInUse) != 0; }
            static void SetChunkSize(Chunk* pChunk, unsigned int nSize)
            { pChunk->mnSize = (pChunk->mnSize & kChunkFlagMask) | nSize; }
            Chunk* GetBin(int i) { return (Chunk*)((char*)&mpBinArray[i * 2] - 2 * sizeof(Chunk*)); }
            Chunk* GetInitialTopChunk() { return GetBin(1); }
            Chunk* GetUnsortedBin() { return GetBin(1); }
            static int GetFastBinIndex(unsigned int nSize) { return nSize / kDataAlignment - 2; }
            static int GetLargeBinIndex(unsigned int nSize);
            static int GetBinIndex(unsigned int nSize)
            { return nSize < kMinLargeBinChunkSize ? nSize / kDataAlignment : GetLargeBinIndex(nSize); }
            static void LinkChunk(Chunk* pChunk, Chunk* pPrev, Chunk* pNext)
            {
                pChunk->mpPrevChunk = pPrev;
                pChunk->mpNextChunk = pNext;
                pPrev->mpNextChunk = pChunk;
                pNext->mpPrevChunk = pChunk;
            }
            static void UnlinkChunkFromBin(Chunk* pChunk)
            {
                pChunk->mpPrevChunk->mpNextChunk = pChunk->mpNextChunk;
                pChunk->mpNextChunk->mpPrevChunk = pChunk->mpPrevChunk;
            }
            static Chunk* MakeChunkFromCore(Chunk* pChunk, unsigned int nSize)
            {
                pChunk->mnPriorSize = 0;
                nSize |= kChunkFlagPrevInUse;
                unsigned int nChunkSize = nSize & kChunkSizeMask;
                nChunkSize = (nChunkSize - kMinChunkSize) & ~kDataAlignmentMask;
                pChunk->mnSize = (nSize & kChunkFlagMask) | nChunkSize;

                Chunk* const pFenceChunk = GetChunkAtOffset(pChunk, nChunkSize);
                pFenceChunk->mnPriorSize = nChunkSize;
                pFenceChunk->mnSize = kFenceChunkSize;
                GetChunkAtOffset(pChunk, nChunkSize + kFenceChunkSize)->mnPriorSize = kFenceChunkSize;
                GetChunkAtOffset(pChunk, nChunkSize + kFenceChunkSize)->mnSize = kFenceChunkSize | kChunkFlagPrevInUse;
                return pChunk;
            }
            static void LinkCoreBlock(CoreBlock* pCoreBlock, CoreBlock* pNext)
            {
                pCoreBlock->mpNextCoreBlock = pNext;
                pCoreBlock->mpPrevCoreBlock = pNext->mpPrevCoreBlock;
                pNext->mpPrevCoreBlock = pCoreBlock;
                pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;
            }
            static void SetFreeChunkSize(Chunk* pChunk, unsigned int nSize)
            {
                pChunk->mnSize = nSize | kChunkFlagPrevInUse;
                GetChunkAtOffset(pChunk, nSize)->mnPriorSize = nSize;
            }
            static void InitTopChunk(Chunk* pChunk, unsigned int nSize)
            {
                pChunk->mpNextChunk = pChunk;
                pChunk->mpPrevChunk = pChunk;
                SetFreeChunkSize(pChunk, nSize);
            }
            void SetNewTopChunk(Chunk* pChunk, bool bFreePrevTopChunk)
            {
                Chunk* const pBin = GetUnsortedBin();
                Chunk* const pPrevTopChunk = mpTopChunk;
                mpTopChunk = pChunk;
                mpTopChunk->mpPrevChunk = mpTopChunk->mpNextChunk = pChunk;

                if (pPrevTopChunk != pBin && bFreePrevTopChunk)
                {
                    Chunk* const pNext = pBin->mpNextChunk;
                    pPrevTopChunk->mpPrevChunk = pBin;
                    pPrevTopChunk->mpNextChunk = pNext;
                    pBin->mpNextChunk = pPrevTopChunk;
                    pNext->mpPrevChunk = pPrevTopChunk;
                }
            }
            GeneralAllocator(void* pInitialCore,
                             size_t nInitialCoreSize,
                             bool bShouldFreeInitialCore,
                             bool bShouldTrimInitialCore,
                             size_t (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
                             void* pInitialCoreFreeFunctionContext);
            ~GeneralAllocator();
            bool Init(void* pInitialCore,
                      size_t nInitialCoreSize,
                      bool bShouldFreeInitialCore,
                      bool bShouldTrimInitialCore,
                      size_t (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
                      void* pInitialCoreFreeFunctionContext);
            bool Shutdown();
            void SetOption(int nOption, int nValue);
            void SetMallocFailureFunction(
                bool (*pMallocFailureFunction)(EA::Allocator::GeneralAllocator*, size_t, size_t, void*),
                void* pContext);
            static unsigned int GetPageSize();
            Chunk* FindAndSetNewTopChunk();
            void AdjustHighFence();
            static void AssertionFailureFunctionDefault(const char* pExpression, void* pContext);
            void SetAssertionFailureFunction(void (*pAssertionFailureFunction)(const char*, void*), void* pContext);
            static void TraceFunctionDefault(const char* pTraceText, void* pContext);
            int DescribeData(const void* pData,
                             size_t nDataSize,
                             char* pBuffer8,
                             unsigned short* pBuffer16,
                             size_t nBufferLength) const;
            size_t DescribeChunk(const Chunk* pChunk, char* pBuffer, size_t nBufferLength, bool bAppendDelimiter) const;
            void* Malloc(size_t nSize, int nAllocationFlags);
            void* MallocInternal(size_t nSize, int);
            void Free(void* pData);
            void FreeInternal(void* pData);
            void* MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags);
            void* MallocAlignedInternal(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags);
            void* ReallocInternal(void* pData, size_t nSize, int nAllocationFlags);
            void* Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags);
            void* CallocInternal(size_t nElementCount, size_t nElementSize, int nAllocationFlags);
            void ClearFastBins();
            size_t GetUsableSize(const void* pData);
            void SetAllocatorName(const char* pName);
            void UnlinkCoreBlock(EA::Allocator::GeneralAllocator::CoreBlock* pCoreBlock);
            EA::Allocator::GeneralAllocator::CoreBlock* FindCoreBlockForAddress(const void* pAddress) const;
            bool AddCore(void* pCore,
                         size_t nCoreSize,
                         bool bShouldFreeCore,
                         bool bShouldTrimCore,
                         size_t (*pCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
                         void* pCoreFreeFunctionContext);
            Chunk* ExtendCoreInternal(size_t nMinSize);
            Chunk* AddCoreInternal(size_t nMinSize);
            bool FreeCore(EA::Allocator::GeneralAllocator::CoreBlock* pCoreBlock, bool bShutdown);
            size_t TrimCore(size_t);

        protected:
            bool mbInitialized;
            unsigned int mnMaxFastBinChunkSize;
            bool mbOptionEnableFastBinAllocs;
            Chunk* mpFastBinArray[kNumFastBins];
            Chunk* mpBinArray[2 * kNumBins];
            unsigned int mBinBitmap[kNumBinBitmapWords];
            Chunk* mpTopChunk;
            Chunk* mpLastRemainderChunk;
            EA::Allocator::GeneralAllocator::CoreBlock mHeadCoreBlock;
            void* mpHighFence;
            bool mbHighFenceInternallyDisabled;
            bool mbSystemAllocEnabled;
            int mnCheckChunkReentrancyCount;
            unsigned char mcTraceFieldDelimiter;
            unsigned char mcTraceRecordDelimiter;
            HeapValidationLevel mAutoHeapValidationLevel;
            size_t mnAutoHeapValidationFrequency;
            size_t mnAutoHeapValidationEventCount;
            bool mbHeapValidationActive;
            int mnMMapCount;
            size_t mnMMapMallocTotal;
            int mnMMapMaxAllowed;
            unsigned int mnMMapThreshold;
            bool mbMMapTopDown;
            Chunk mHeadMMapChunk;
            bool (*mpMallocFailureFunction)(EA::Allocator::GeneralAllocator*, size_t, size_t, void*);
            void* mpMallocFailureFunctionContext;
            unsigned int mnMaxMallocFailureCount;
            void (*mpAssertionFailureFunction)(const char*, void*);
            void* mpAssertionFailureFunctionContext;
            void (*mpTraceFunction)(const char*, void*);
            void* mpTraceFunctionContext;
            unsigned int mnTrimThreshold;
            unsigned int mnTopPad;
            char* mpInitialTopChunk;
            size_t mnPageSize;
            size_t mnNewCoreSize;
            size_t mnCoreIncrementSize;
            bool mbTraceInternalMemory;
            char mszAllocatorName[64];
            unsigned char mnHeapID;
            void* mpMutex;
            unsigned int mpMutexData[8];
            unsigned char mnFillFree;
            unsigned char mnFillDelayedFree;
            unsigned char mnFillNew;
            unsigned char mnFillGuard;
            unsigned char mnFillUnusedCore;
            signed char mNotifyInitState;
            static int kTypeId;
            static volatile InitCallbackNode* mpInitCallbackNode;
        };
    } // namespace Allocator
} // namespace EA

void* PPMMutexCreate(void* pMutexData);
void PPMMutexDestroy(void* pMutex);
int PPMMutexLock(void* pMutex);
int PPMMutexUnlock(void* pMutex);
int PPMMutexGetLockCount(const void* pMutex);

struct PPMAutoMutex
{
    PPMAutoMutex(void* pMutex) : mpMutex(pMutex)
    {
        if (mpMutex)
        {
            PPMMutexLock(mpMutex);
        }
    }
    ~PPMAutoMutex()
    {
        if (mpMutex)
        {
            PPMMutexUnlock(mpMutex);
        }
    }

    void* mpMutex;
};

#endif
