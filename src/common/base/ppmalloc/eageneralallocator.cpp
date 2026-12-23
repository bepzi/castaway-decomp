#include "common/base/ppmalloc/eageneralallocator.h"
#include "common/base/stdio/ea_printf.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/OS/OSMutex.h>
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2interrupt.h"
#include <eekernel.h>
#endif
#include <cstring>

extern "C" void* malloc(size_t size);

static const size_t kPageSize = 4096;
static const size_t kDefaultNewCoreSize = 8 * 1024 * 1024;
static const size_t kDefaultCoreIncrementSize = 2 * 1024 * 1024;
static const size_t kMinCoreSize = 64;
static const unsigned int kMaxFastBinDataSize = 80;
static const unsigned int kLargeTopChunkSize = 8 * 1024;
static const unsigned int kMinTrimChunkSize = 64 * 1024;

inline bool PPM_IsAligned(const void* p, size_t nAlignment) { return ((size_t)p & (nAlignment - 1)) == 0; }

inline size_t PPM_AlignUp(size_t x, size_t nAlignment) { return (x + nAlignment - 1) & ~(nAlignment - 1); }

#if defined(EA_PLATFORM_PS2)
struct PPMMutexPS2
{
    int mSemaId;
    int mOwnerThreadId;
    volatile int mnLockCount;
    volatile int mnWaitCount;
};
#endif

inline void* PPMMutexCreate(void* pMutexData)
{
    if (pMutexData)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        OSInitMutex((OSMutex*)pMutexData);
#elif defined(EA_PLATFORM_PS2)
        PPMMutexPS2* const pMutex = (PPMMutexPS2*)pMutexData;
        pMutex->mnLockCount = 0;
        pMutex->mOwnerThreadId = 0;
        pMutex->mnWaitCount = 0;

        SemaParam param;
        param.maxCount = 10000;
        param.initCount = 0;
        param.option = 0x69696969;
        pMutex->mSemaId = CreateSema(&param);
#endif
    }
    return pMutexData;
}

inline void PPMMutexDestroy(void* pMutex)
{
#if defined(EA_PLATFORM_PS2)
    if (((PPMMutexPS2*)pMutex)->mSemaId >= 0)
    {
        DeleteSema(((PPMMutexPS2*)pMutex)->mSemaId);
    }
#endif
}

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

volatile InitCallbackNode* EA::Allocator::GeneralAllocator::mpInitCallbackNode;

inline int PPMMutexGetLockCount(const void* pMutex)
{
#if defined(EA_PLATFORM_REVOLUTION)
    return ((const OSMutex*)pMutex)->count;
#elif defined(EA_PLATFORM_PS2)
    return ((const PPMMutexPS2*)pMutex)->mnLockCount;
#endif
}

#if defined(EA_PLATFORM_REVOLUTION)
int PPMMutexLock(void* pMutex)
{
    OSLockMutex((OSMutex*)pMutex);
    return ((OSMutex*)pMutex)->count;
}

int PPMMutexUnlock(void* pMutex)
{
    int nReturnValue = ((OSMutex*)pMutex)->count - 1;
    OSUnlockMutex((OSMutex*)pMutex);
    return nReturnValue;
}
#elif defined(EA_PLATFORM_PS2)
int PPMMutexLock(void* pMutex)
{
    PPMMutexPS2* const pMutexPS2 = (PPMMutexPS2*)pMutex;
    const int threadId = GetThreadId();
    if (pMutexPS2->mnLockCount && pMutexPS2->mOwnerThreadId == threadId)
    {
        pMutexPS2->mnLockCount++;
    }
    else
    {
        DisableInterrupts();
        while (pMutexPS2->mnLockCount)
        {
            pMutexPS2->mnWaitCount++;
            EnableInterrupts();
            WaitSema(pMutexPS2->mSemaId);
            DisableInterrupts();
        }
        pMutexPS2->mOwnerThreadId = threadId;
        pMutexPS2->mnLockCount++;
        EnableInterrupts();
    }
    return pMutexPS2->mnLockCount;
}

int PPMMutexUnlock(void* pMutex)
{
    PPMMutexPS2* const pMutexPS2 = (PPMMutexPS2*)pMutex;
    DisableInterrupts();
    pMutexPS2->mnLockCount--;
    const int nReturnValue = pMutexPS2->mnLockCount;
    if (nReturnValue == 0 && pMutexPS2->mnWaitCount)
    {
        pMutexPS2->mnWaitCount--;
        EnableInterrupts();
        SignalSema(pMutexPS2->mSemaId);
    }
    else
    {
        EnableInterrupts();
    }
    return nReturnValue;
}
#endif

EA::Allocator::GeneralAllocator::GeneralAllocator(
    void* pInitialCore,
    size_t nInitialCoreSize,
    bool bShouldFreeInitialCore,
    bool bShouldTrimInitialCore,
    size_t (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
    void* pInitialCoreFreeFunctionContext)
    : mbInitialized(false), mnMaxFastBinChunkSize(0), mbOptionEnableFastBinAllocs(true)
{
    memset(mpFastBinArray, 0, sizeof(mpFastBinArray));
    memset(mpBinArray, 0, sizeof(mpBinArray));
    memset(mBinBitmap, 0, sizeof(mBinBitmap));
    mpTopChunk = NULL;
    mpLastRemainderChunk = NULL;
    memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
    mpHighFence = NULL;
    mbHighFenceInternallyDisabled = false;
    mbSystemAllocEnabled = true;
    mnCheckChunkReentrancyCount = 0;
    mcTraceFieldDelimiter = '\t';
    mcTraceRecordDelimiter = '\n';
    mAutoHeapValidationLevel = kHeapValidationLevelNone;
    mnAutoHeapValidationFrequency = 0;
    mnAutoHeapValidationEventCount = 0;
    mbHeapValidationActive = false;
    mnMMapCount = 0;
    mnMMapMallocTotal = 0;
    mnMMapMaxAllowed = 0;
    mnMMapThreshold = 0;
    mbMMapTopDown = false;
    memset(&mHeadMMapChunk, 0, sizeof(mHeadMMapChunk));
    mpMallocFailureFunction = NULL;
    mpMallocFailureFunctionContext = NULL;
    mnMaxMallocFailureCount = 256;
    mpAssertionFailureFunction = NULL;
    mpAssertionFailureFunctionContext = NULL;
    mpTraceFunction = NULL;
    mpTraceFunctionContext = NULL;
    mnTrimThreshold = 0;
    mnTopPad = 0;
    mpInitialTopChunk = NULL;
    mnPageSize = kPageSize;
    mnNewCoreSize = kDefaultNewCoreSize;
    mnCoreIncrementSize = kDefaultCoreIncrementSize;
    mbTraceInternalMemory = false;
    mszAllocatorName[0] = 0;
    mnHeapID = 0;
    mpMutex = NULL;
    memset(mpMutexData, 0, sizeof(mpMutexData));
    mnFillFree = 0xDD;
    mnFillDelayedFree = 0xDE;
    mnFillNew = 0xCD;
    mnFillGuard = 0xAB;
    mnFillUnusedCore = 0xFE;
    mNotifyInitState = 0;

    mpAssertionFailureFunction = AssertionFailureFunctionDefault;
    mpAssertionFailureFunctionContext = this;
    mpTraceFunction = TraceFunctionDefault;
    mpTraceFunctionContext = this;

    Init(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore, pInitialCoreFreeFunction,
         pInitialCoreFreeFunctionContext);
}

EA::Allocator::GeneralAllocator::~GeneralAllocator() { Shutdown(); }

bool EA::Allocator::GeneralAllocator::Init(
    void* pInitialCore,
    size_t nInitialCoreSize,
    bool bShouldFreeInitialCore,
    bool bShouldTrimInitialCore,
    size_t (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
    void* pInitialCoreFreeFunctionContext)
{
    if (!mbInitialized)
    {
        mbInitialized = true;
        SetOption(kOptionEnableMutex, 1);
        PPMAutoMutex autoMutex(mpMutex);

        mnMaxFastBinChunkSize = 64;
        memset(mpFastBinArray, 0, sizeof(mpFastBinArray));
        memset(mpBinArray, 0, sizeof(mpBinArray));
        for (int i = 1; i < kNumBins; i++)
        {
            Chunk* const pBin = GetBin(i);
            pBin->mpPrevChunk = pBin;
            pBin->mpNextChunk = pBin;
        }
        memset(mBinBitmap, 0, sizeof(mBinBitmap));

        mpTopChunk = GetInitialTopChunk();
        mpLastRemainderChunk = NULL;
        memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
        mHeadCoreBlock.mpPrevCoreBlock = &mHeadCoreBlock;
        mHeadCoreBlock.mpNextCoreBlock = &mHeadCoreBlock;

        mpHighFence = NULL;
        mbHighFenceInternallyDisabled = false;
        mnMaxFastBinChunkSize = (mnMaxFastBinChunkSize & kHaveFastChunks) | 72;

        mnMMapCount = 0;
        mnMMapMallocTotal = 0;
        mnMMapMaxAllowed = 64 * 1024;
        mnMMapThreshold = 128 * 1024;
        mbMMapTopDown = false;
        memset(&mHeadMMapChunk, 0, sizeof(mHeadMMapChunk));
        mHeadMMapChunk.mpPrevChunk = &mHeadMMapChunk;
        mHeadMMapChunk.mpNextChunk = &mHeadMMapChunk;

        mnTrimThreshold = 256 * 1024;
        mnTopPad = 64 * 1024;
        mpInitialTopChunk = (char*)mpTopChunk;
        mnPageSize = GetPageSize();
    }

    if (pInitialCore || nInitialCoreSize)
    {
        AddCore(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore,
                pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext);
    }

    if (!mNotifyInitState)
    {
        mNotifyInitState = 1;
        for (volatile InitCallbackNode* pCurrent = mpInitCallbackNode; pCurrent; pCurrent = pCurrent->mpNext)
        {
            pCurrent->mpInitCallbackFunction(this, 1, pCurrent->mpContext);
        }
    }

    return true;
}

bool EA::Allocator::GeneralAllocator::Shutdown()
{
    if (mNotifyInitState == 1)
    {
        mNotifyInitState = 0;
        for (volatile InitCallbackNode* pCurrent = mpInitCallbackNode; pCurrent; pCurrent = pCurrent->mpNext)
        {
            pCurrent->mpInitCallbackFunction(this, 0, pCurrent->mpContext);
        }
    }

    if (mpMutex)
    {
        PPMMutexLock(mpMutex);
    }

    if (mbInitialized)
    {
        mbInitialized = false;
        if (mnMaxFastBinChunkSize & kHaveFastChunks)
        {
            ClearFastBins();
        }

        while (mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock)
        {
            CoreBlock* const pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;
            UnlinkCoreBlock(pCoreBlock);
            FreeCore(pCoreBlock, true);
        }

        mpTopChunk = GetInitialTopChunk();
        mpHighFence = NULL;
        mbHighFenceInternallyDisabled = false;
    }

    if (mpMutex)
    {
        void* pMutex = mpMutex;
        mpMutex = NULL;
        PPMMutexUnlock(pMutex);
        PPMMutexDestroy(pMutex);
    }

    return true;
}

void EA::Allocator::GeneralAllocator::SetOption(int nOption, int nValue)
{
    void* pMutex;
    switch (nOption)
    {
        case kOptionEnableMutex:
            if (nValue)
            {
                if (!mpMutex)
                {
                    pMutex = mpMutexData;
                    mpMutex = PPMMutexCreate(pMutex);
                }
            }
            else if (mpMutex)
            {
                PPMMutexLock(mpMutex);
                pMutex = mpMutex;
                mpMutex = NULL;
                PPMMutexUnlock(pMutex);
                PPMMutexDestroy(pMutex);
            }
            break;

        case kOptionEnableHighFence:
        {
            PPMAutoMutex autoMutex(mpMutex);
            if (nValue)
            {
                if (!mbHighFenceInternallyDisabled)
                {
                    if (!mpHighFence)
                    {
                        mpHighFence = (void*)1;
                    }
                    AdjustHighFence();
                }
            }
            else
            {
                mpHighFence = NULL;
            }
            break;
        }

        case kOptionEnableSystemAlloc:
            mbSystemAllocEnabled = nValue != 0;
            break;

        case kOptionNewCoreSize:
            if (!nValue)
            {
                mnNewCoreSize = kDefaultNewCoreSize;
            }
            else
            {
                mnNewCoreSize = (nValue > mnPageSize) ? nValue : mnPageSize;
                mnNewCoreSize = PPM_AlignUp(mnNewCoreSize, mnPageSize);
            }
            break;

        case kOptionCoreIncrementSize:
            if (!nValue)
            {
                mnCoreIncrementSize = kDefaultCoreIncrementSize;
            }
            else
            {
                mnCoreIncrementSize = (nValue > mnPageSize) ? nValue : mnPageSize;
                mnCoreIncrementSize = PPM_AlignUp(mnCoreIncrementSize, mnPageSize);
                if (mnCoreIncrementSize > mnNewCoreSize)
                {
                    mnCoreIncrementSize = mnNewCoreSize;
                }
            }
            break;

        case kOptionMaxFastBinChunkSize:
        {
            PPMAutoMutex autoMutex(mpMutex);
            ClearFastBins();
            const unsigned int nFlags = mnMaxFastBinChunkSize & kHaveFastChunks;

            if (nValue)
            {
                if ((unsigned int)nValue > kMaxFastBinDataSize)
                {
                    nValue = kMaxFastBinDataSize;
                }

                const unsigned int nSize = nValue + 11;
                mnMaxFastBinChunkSize = nFlags | (nSize > kMinChunkSize ? nSize & ~7 : kMinChunkSize);
            }
            else
            {
                mnMaxFastBinChunkSize = nFlags;
            }
            break;
        }

        case kOptionEnableFastBinAllocs:
        {
            PPMAutoMutex autoMutex(mpMutex);
            if (!nValue)
            {
                mbOptionEnableFastBinAllocs = false;
                ClearFastBins();
            }
            else
            {
                mbOptionEnableFastBinAllocs = true;
            }
            break;
        }

        case kOptionTrimThreshold:
            mnTrimThreshold = nValue;
            break;
        case kOptionTopPad:
            mnTopPad = nValue;
            break;
        case kOptionMMapThreshold:
            mnMMapThreshold = nValue;
            break;
        case kOptionMMapMaxAllowed:
            mnMMapMaxAllowed = nValue;
            break;
        case kOptionMMapTopDown:
            mbMMapTopDown = nValue != 0;
            break;
        case kOptionTraceInternalMemory:
            mbTraceInternalMemory = nValue != 0;
            break;
        case kOptionMaxMallocFailureCount:
            mnMaxMallocFailureCount = nValue;
            break;
    }
}

void EA::Allocator::GeneralAllocator::SetMallocFailureFunction(
    bool (*pMallocFailureFunction)(EA::Allocator::GeneralAllocator*, size_t, size_t, void*),
    void* pContext)
{
    mpMallocFailureFunction = pMallocFailureFunction;
    mpMallocFailureFunctionContext = pContext;
}

unsigned int EA::Allocator::GeneralAllocator::GetPageSize() { return kPageSize; }

Chunk* EA::Allocator::GeneralAllocator::FindAndSetNewTopChunk()
{
    Chunk* pBestFit = GetInitialTopChunk();
    unsigned int nBestFitChunkSize = 0;
    for (CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        Chunk* pChunk = (Chunk*)pCoreBlock->mpCore;
        Chunk* pFenceChunk = (Chunk*)((unsigned int)pCoreBlock + pCoreBlock->mnSize - sizeof(Chunk));
        while (pChunk < pFenceChunk)
        {
            unsigned int nChunkSize = GetChunkSize(pChunk);
            Chunk* const pNextChunk = GetChunkAtOffset(pChunk, nChunkSize);
            if (!GetPrevChunkIsInUse(pNextChunk))
            {
                if (nChunkSize > kLargeTopChunkSize || pNextChunk == pFenceChunk)
                {
                    pBestFit = pChunk;
                    goto found;
                }

                if (nChunkSize > nBestFitChunkSize)
                {
                    pBestFit = pChunk;
                    nBestFitChunkSize = nChunkSize;
                }
            }

            pChunk = pNextChunk;
        }
    }

found:
    if (pBestFit != GetInitialTopChunk())
    {
        UnlinkChunkFromBin(pBestFit);
        pBestFit->mpPrevChunk = pBestFit->mpNextChunk = pBestFit;
    }

    mpTopChunk = pBestFit;
    return pBestFit;
}

void EA::Allocator::GeneralAllocator::AdjustHighFence() {}

void EA::Allocator::GeneralAllocator::AssertionFailureFunctionDefault(const char* pExpression, void* pContext)
{ TraceFunctionDefault(pExpression, pContext); }

void EA::Allocator::GeneralAllocator::SetAssertionFailureFunction(void (*pAssertionFailureFunction)(const char*, void*),
                                                                  void* pContext)
{
    mpAssertionFailureFunction = pAssertionFailureFunction;
    mpAssertionFailureFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::TraceFunctionDefault(const char*, void*) {}

void* EA::Allocator::GeneralAllocator::Malloc(size_t nSize, int nAllocationFlags)
{
    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue = MallocInternal(nSize, nAllocationFlags);
    return pReturnValue;
}

void* EA::Allocator::GeneralAllocator::MallocInternal(size_t nSize, int)
{
    void* pData;
    Chunk* pResultChunk;
    int nResultBinIndex;
    unsigned int nRemainderChunkSize;
    Chunk* pBin;
    int nBinIndex;
    Chunk* pNextChunk;
    unsigned int nBinBitmapWordIndex;
    unsigned int nBinBitmapBitIndex;
    unsigned int nMallocFailureCount = 0;
    pData = NULL;

retry:
    const unsigned int nChunkSize = GetChunkSizeFromDataSize(nSize);
    if (mbOptionEnableFastBinAllocs && nChunkSize <= mnMaxFastBinChunkSize)
    {
        Chunk** const ppFastBin = &mpFastBinArray[(nChunkSize >> 3) - 2];
        pResultChunk = *ppFastBin;
        if (pResultChunk)
        {
            pResultChunk->mnSize &= ~(kChunkFlagFastBin | kChunkFlagUnknown31);
            *ppFastBin = pResultChunk->mpNextChunk;
            return GetDataPtrFromChunkPtr(pResultChunk);
        }
    }

    Chunk* const pUnsortedBin = GetUnsortedBin();
    if (nChunkSize < kMinLargeBinChunkSize)
    {
        nBinIndex = nChunkSize >> 3;
        pBin = GetBin(nBinIndex);
        pResultChunk = pBin->mpPrevChunk;
        if (pResultChunk != pBin)
        {
            GetChunkAtOffset(pResultChunk, nChunkSize)->mnSize |= kChunkFlagPrevInUse;
            UnlinkChunkFromBin(pResultChunk);
            return GetDataPtrFromChunkPtr(pResultChunk);
        }
    }
    else
    {
        nBinIndex = GetLargeBinIndex(nChunkSize);
        if (mnMaxFastBinChunkSize & kHaveFastChunks)
        {
            ClearFastBins();
        }
    }

    for (;;)
    {
        while ((pResultChunk = pUnsortedBin->mpPrevChunk) != pUnsortedBin)
        {
            Chunk* pPrevChunk = pResultChunk->mpPrevChunk;
            const unsigned int nResultSize = GetChunkSize(pResultChunk);
            if (nChunkSize < kMinLargeBinChunkSize && pResultChunk == mpLastRemainderChunk &&
                pPrevChunk == pUnsortedBin && nResultSize > nChunkSize + kMinChunkSize)
            {
                pNextChunk = GetChunkAtOffset(pResultChunk, nChunkSize);
                nRemainderChunkSize = nResultSize - nChunkSize;
                pUnsortedBin->mpNextChunk = pNextChunk;
                pUnsortedBin->mpPrevChunk = pNextChunk;
                mpLastRemainderChunk = pNextChunk;
                pNextChunk->mpNextChunk = pUnsortedBin;
                pNextChunk->mpPrevChunk = pUnsortedBin;
                pResultChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
                pNextChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                GetChunkAtOffset(pNextChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
                return GetDataPtrFromChunkPtr(pResultChunk);
            }

            pUnsortedBin->mpPrevChunk = pPrevChunk;
            pPrevChunk->mpNextChunk = pUnsortedBin;
            if (nResultSize == nChunkSize)
            {
                GetChunkAtOffset(pResultChunk, nResultSize)->mnSize |= kChunkFlagPrevInUse;
                return GetDataPtrFromChunkPtr(pResultChunk);
            }

            if (nResultSize < kMinLargeBinChunkSize)
            {
                nResultBinIndex = nResultSize >> 3;
                pPrevChunk = GetBin(nResultBinIndex);
                pNextChunk = pPrevChunk->mpNextChunk;
            }
            else
            {
                nResultBinIndex = GetLargeBinIndex(nResultSize);
                pPrevChunk = GetBin(nResultBinIndex);
                pNextChunk = pPrevChunk->mpNextChunk;
                if (pPrevChunk != pNextChunk)
                {
                    pBin = pPrevChunk->mpPrevChunk;
                    if (nResultSize < pBin->mnSize)
                    {
                        pNextChunk = pPrevChunk;
                        pPrevChunk = pBin;
                    }
                    else if (nResultSize >= kMinLargeBinChunkSize)
                    {
                        while (nResultSize < GetChunkSize(pNextChunk))
                        {
                            pNextChunk = pNextChunk->mpNextChunk;
                        }
                        pPrevChunk = pNextChunk->mpPrevChunk;
                    }
                }
            }

            mBinBitmap[nResultBinIndex >> 5] |= 1 << (nResultBinIndex & 31);
            pResultChunk->mpPrevChunk = pPrevChunk;
            pResultChunk->mpNextChunk = pNextChunk;
            pNextChunk->mpPrevChunk = pResultChunk;
            pPrevChunk->mpNextChunk = pResultChunk;
        }

        if (nChunkSize >= kMinLargeBinChunkSize)
        {
            pBin = GetBin(nBinIndex);
            for (pResultChunk = pBin->mpPrevChunk; pResultChunk != pBin; pResultChunk = pResultChunk->mpPrevChunk)
            {
                const unsigned int nResultSize = GetChunkSize(pResultChunk);
                if (nResultSize < nChunkSize)
                {
                    continue;
                }

                nRemainderChunkSize = nResultSize - nChunkSize;
                UnlinkChunkFromBin(pResultChunk);
                if (nRemainderChunkSize < kMinChunkSize)
                {
                    GetChunkAtOffset(pResultChunk, nResultSize)->mnSize |= kChunkFlagPrevInUse;
                    return GetDataPtrFromChunkPtr(pResultChunk);
                }

                pNextChunk = GetChunkAtOffset(pResultChunk, nChunkSize);
                pUnsortedBin->mpNextChunk = pNextChunk;
                pUnsortedBin->mpPrevChunk = pNextChunk;
                pNextChunk->mpNextChunk = pUnsortedBin;
                pNextChunk->mpPrevChunk = pUnsortedBin;
                pResultChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
                pNextChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                GetChunkAtOffset(pNextChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
                return GetDataPtrFromChunkPtr(pResultChunk);
            }
        }

        nBinIndex++;
        nBinBitmapWordIndex = nBinIndex >> 5;
        unsigned int nBinBitmapWordValue = mBinBitmap[nBinBitmapWordIndex];
        pBin = GetBin(nBinIndex);
        nBinBitmapBitIndex = 1 << (nBinIndex & 31);
        for (;;)
        {
            if (nBinBitmapBitIndex > nBinBitmapWordValue || nBinBitmapBitIndex == 0)
            {
                do
                {
                    if (++nBinBitmapWordIndex >= kNumBinBitmapWords)
                    {
                        goto use_top;
                    }
                } while ((nBinBitmapWordValue = mBinBitmap[nBinBitmapWordIndex]) == 0);
                pBin = GetBin(nBinBitmapWordIndex << 5);
                nBinBitmapBitIndex = 1;
            }

            while (!(nBinBitmapBitIndex & nBinBitmapWordValue))
            {
                pBin = (Chunk*)((char*)pBin + 2 * sizeof(Chunk*));
                nBinBitmapBitIndex <<= 1;
            }

            pResultChunk = GetPrevChunk(pBin);
            if (pResultChunk == pBin)
            {
                mBinBitmap[nBinBitmapWordIndex] = nBinBitmapWordValue &= ~nBinBitmapBitIndex;
                pBin = (Chunk*)((char*)pBin + 2 * sizeof(Chunk*));
                nBinBitmapBitIndex <<= 1;
                continue;
            }

            const unsigned int nResultSize = GetChunkSize(pResultChunk);
            UnlinkChunkFromBin(pResultChunk);
            nRemainderChunkSize = nResultSize - nChunkSize;
            if (nRemainderChunkSize < kMinChunkSize)
            {
                GetChunkAtOffset(pResultChunk, nResultSize)->mnSize |= kChunkFlagPrevInUse;
                return GetDataPtrFromChunkPtr(pResultChunk);
            }

            pNextChunk = GetChunkAtOffset(pResultChunk, nChunkSize);
            pUnsortedBin->mpNextChunk = pNextChunk;
            pUnsortedBin->mpPrevChunk = pNextChunk;
            pNextChunk->mpNextChunk = pUnsortedBin;
            pNextChunk->mpPrevChunk = pUnsortedBin;
            if (nChunkSize < kMinLargeBinChunkSize)
            {
                mpLastRemainderChunk = pNextChunk;
            }

            pResultChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
            pNextChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
            GetChunkAtOffset(pNextChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
            return GetDataPtrFromChunkPtr(pResultChunk);
        }

    use_top:
        pResultChunk = mpTopChunk;
        const unsigned int nResultSize = GetChunkSize(pResultChunk);
        if (nResultSize >= nChunkSize + kMinChunkSize)
        {
            nRemainderChunkSize = nResultSize - nChunkSize;
            pResultChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
            pNextChunk = GetChunkAtOffset(pResultChunk, nChunkSize);
            pNextChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
            mpTopChunk = pNextChunk;
            pNextChunk->mpPrevChunk = pNextChunk->mpNextChunk = pNextChunk;
            pNextChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
            GetChunkAtOffset(pNextChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
            return GetDataPtrFromChunkPtr(pResultChunk);
        }

        if (!(mnMaxFastBinChunkSize & kHaveFastChunks))
        {
            break;
        }

        ClearFastBins();
        nBinIndex = nChunkSize >> 3;
    }

    if (mbSystemAllocEnabled)
    {
        pResultChunk = ExtendCoreInternal(nChunkSize);
        if (pResultChunk)
        {
            GetChunkAtOffset(pResultChunk, GetChunkSize(pResultChunk))->mnSize |= kChunkFlagPrevInUse;
            pData = GetDataPtrFromChunkPtr(pResultChunk);
        }
    }

    if (!pData && mpMallocFailureFunction && ++nMallocFailureCount < mnMaxMallocFailureCount)
    {
        const int nLockCount = PPMMutexGetLockCount(mpMutex);
        for (int i = 0; i < nLockCount; i++)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            OSUnlockMutex((OSMutex*)mpMutex);
#else
            PPMMutexUnlock(mpMutex);
#endif
        }

        const bool bResult = mpMallocFailureFunction(this, nSize, nSize + 64, mpMallocFailureFunctionContext);
        for (int i = 0; i < nLockCount; i++)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            OSLockMutex((OSMutex*)mpMutex);
#else
            PPMMutexLock(mpMutex);
#endif
        }

        if (bResult)
        {
            goto retry;
        }
    }

    return pData;
}

void EA::Allocator::GeneralAllocator::Free(void* pData)
{
    PPMAutoMutex autoMutex(mpMutex);
    FreeInternal(pData);
}

void EA::Allocator::GeneralAllocator::FreeInternal(void* pData)
{
    if (!pData)
    {
        return;
    }

    Chunk* pChunk = GetChunkPtrFromDataPtr(pData);
    unsigned int nChunkSize = GetChunkSize(pChunk);
    if (nChunkSize <= mnMaxFastBinChunkSize && mbOptionEnableFastBinAllocs)
    {
        mnMaxFastBinChunkSize |= kHaveFastChunks;
        Chunk** ppFastBin = &mpFastBinArray[(nChunkSize >> 3) - 2];
        pChunk->mpNextChunk = *ppFastBin;
        pChunk->mnSize |= kChunkFlagFastBin | kChunkFlagUnknown31;
        *ppFastBin = pChunk;
        return;
    }

    if (GetChunkIsMMapped(pChunk))
    {
        return;
    }

    Chunk* pNextChunkContig = GetChunkAtOffset(pChunk, nChunkSize);
    unsigned int nNextChunkSize = GetChunkSize(pNextChunkContig);
    if (!GetPrevChunkIsInUse(pChunk))
    {
        unsigned int nPrevChunkSizeContig = pChunk->mnPriorSize;
        nChunkSize += nPrevChunkSizeContig;
        pChunk = GetChunkAtOffset(pChunk, -nPrevChunkSizeContig);
        pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
        pNextChunkContig->mnPriorSize = nChunkSize;
        UnlinkChunkFromBin(pChunk);
    }

    if (GetPrevChunkIsInUse(GetChunkAtOffset(pNextChunkContig, nNextChunkSize)))
    {
        pNextChunkContig->mnSize &= ~kChunkFlagPrevInUse;
        pNextChunkContig->mnPriorSize = nChunkSize;
    }
    else
    {
        UnlinkChunkFromBin(pNextChunkContig);
        nChunkSize += nNextChunkSize;
        pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
        GetChunkAtOffset(pChunk, nChunkSize)->mnPriorSize = nChunkSize;
    }

    if (pChunk != mpTopChunk && pNextChunkContig != mpTopChunk)
    {
        Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
        LinkChunk(pChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
    }
    else
    {
        mpTopChunk = pChunk;
        pChunk->mpNextChunk = pChunk;
        pChunk->mpPrevChunk = pChunk;
        pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
        GetChunkAtOffset(pChunk, nChunkSize)->mnPriorSize = nChunkSize;
    }

    if (nChunkSize < kMinTrimChunkSize)
    {
        return;
    }

    Chunk* const pNextChunk = GetChunkAtOffset(pChunk, nChunkSize);
    bool bIsFence;
    CoreBlock* pCoreBlock;
    if (GetChunkSize(pNextChunk) < sizeof(Chunk) && (pCoreBlock = FindCoreBlockForAddress(pNextChunk)) != NULL &&
        (char*)pNextChunk >= (char*)pCoreBlock + pCoreBlock->mnSize - sizeof(Chunk))
    {
        bIsFence = true;
    }
    else
    {
        bIsFence = false;
    }

    if (bIsFence && nChunkSize >= mnTrimThreshold)
    {
        TrimCore(mnTopPad);
    }
}

void EA::Allocator::GeneralAllocator::DescribeChunk(const Chunk* pChunk, char* pBuffer) const
{
    const void* const pData = GetDataPtrFromChunkPtr(pChunk);
    const unsigned int nChunkSize = GetChunkSize(pChunk);
    pBuffer += Sprintf(pBuffer, "addr: 0x%08x%c", (unsigned int)pData, mcTraceFieldDelimiter);
    pBuffer += Sprintf(pBuffer, "size: %10u (%8x)%c", nChunkSize, nChunkSize, mcTraceFieldDelimiter);
    pBuffer += Sprintf(pBuffer, "data: %s%c", (const char*)pData, mcTraceFieldDelimiter);
    const char* pAttribute = "";
    Sprintf(pBuffer, "attr: %s %s%c", pAttribute, mbTraceInternalMemory ? "internal" : pAttribute,
            mcTraceRecordDelimiter);
}

void* EA::Allocator::GeneralAllocator::MallocAligned(size_t nSize,
                                                     size_t nAlignment,
                                                     size_t nAlignmentOffset,
                                                     int nAllocationFlags)
{
    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue = MallocAlignedInternal(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    return pReturnValue;
}

void* EA::Allocator::GeneralAllocator::MallocAlignedInternal(size_t nSize,
                                                             size_t nAlignment,
                                                             size_t nAlignmentOffset,
                                                             int nAllocationFlags)
{
    void* pReturnValue;
    Chunk* pChunk;
    Chunk* pReturnChunk;
    unsigned int nNewChunkSize;

    if (nAlignment <= kDataAlignment && !nAlignmentOffset)
    {
        pReturnValue = MallocInternal(nSize, nAllocationFlags);
        return pReturnValue;
    }

    if (nAlignment < 16)
    {
        nAlignment = 16;
    }
    if (nAlignment & (nAlignment - 1))
    {
        nAlignment--;
        nAlignment |= nAlignment >> 1;
        nAlignment |= nAlignment >> 2;
        nAlignment |= nAlignment >> 4;
        nAlignment |= nAlignment >> 8;
        nAlignment |= nAlignment >> 16;
        nAlignment++;
    }

    if (nAlignmentOffset & 7)
    {
        nAlignmentOffset = (nAlignmentOffset + 7) & ~7;
    }
    unsigned int nChunkSize = (nSize + 11 > kMinChunkSize) ? ((nSize + 11) & ~7) : kMinChunkSize;

    if (nAllocationFlags & kAllocationFlagExactFit)
    {
        Chunk* const pUnsortedBin = pChunk = GetUnsortedBin();
        while ((pChunk = pChunk->mpNextChunk) != pUnsortedBin)
        {
            if (nChunkSize == GetChunkSize(pChunk) &&
                (!nAlignment || PPM_IsAligned((char*)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset, nAlignment)))
            {
                GetChunkAtOffset(pChunk, nChunkSize)->mnSize |= kChunkFlagPrevInUse;
                UnlinkChunkFromBin(pChunk);
                return GetDataPtrFromChunkPtr(pChunk);
            }
        }

        // POTENTIAL RETAIL BUG: should use GetBin
        Chunk* const pBin = pChunk =
            mpBinArray[nChunkSize < kMinLargeBinChunkSize ? (nChunkSize >> 3) : GetLargeBinIndex(nChunkSize)];
        while ((pChunk = pChunk->mpNextChunk) != pBin)
        {
            if (nChunkSize == GetChunkSize(pChunk) &&
                (!nAlignment || PPM_IsAligned((char*)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset, nAlignment)))
            {
                GetChunkAtOffset(pChunk, nChunkSize)->mnSize |= kChunkFlagPrevInUse;
                UnlinkChunkFromBin(pChunk);
                return GetDataPtrFromChunkPtr(pChunk);
            }
        }
    }

    void* pMallocValue = MallocInternal(nChunkSize + nAlignment + nAlignmentOffset + kMinChunkSize, nAllocationFlags);
    if (pMallocValue)
    {
        pChunk = GetChunkPtrFromDataPtr(pMallocValue);
        if ((unsigned int)((char*)pMallocValue + nAlignmentOffset) % nAlignment)
        {
            char* pAlignedChunk =
                (char*)((-(int)nAlignment & (int)((char*)pMallocValue + nAlignmentOffset + nAlignment - 1)) -
                        kDataPtrOffset - nAlignmentOffset);
            if ((unsigned int)(pAlignedChunk - (char*)pChunk) < kMinChunkSize)
            {
                pAlignedChunk += nAlignment;
            }

            unsigned int nLeadingSize = pAlignedChunk - (char*)pChunk;
            nNewChunkSize = GetChunkSize(pChunk) - nLeadingSize;
            pReturnChunk = (Chunk*)pAlignedChunk;
            if (GetChunkIsMMapped(pChunk))
            {
                pReturnChunk->mnPriorSize = pChunk->mnPriorSize + nLeadingSize;
                pReturnChunk->mnSize = nNewChunkSize | kChunkFlagMMapped;
                GetChunkAtOffset(pReturnChunk, nNewChunkSize)->mnPriorSize = nNewChunkSize;
                return pAlignedChunk + kDataPtrOffset;
            }

            pReturnChunk->mnSize = nNewChunkSize | kChunkFlagPrevInUse;
            GetChunkAtOffset(pReturnChunk, nNewChunkSize)->mnSize |= kChunkFlagPrevInUse;
            GetChunkAtOffset(pReturnChunk, nNewChunkSize)->mnPriorSize = nNewChunkSize;
            SetChunkSize(pChunk, nLeadingSize);
            pReturnChunk->mnPriorSize = nLeadingSize;

            const HeapValidationLevel hvlSaved = mAutoHeapValidationLevel;
            mAutoHeapValidationLevel = kHeapValidationLevelNone;
            FreeInternal(GetDataPtrFromChunkPtr(pChunk));
            mAutoHeapValidationLevel = hvlSaved;
            pChunk = pReturnChunk;
        }

        if (!GetChunkIsMMapped(pChunk) && GetChunkSize(pChunk) > nChunkSize + kMinChunkSize)
        {
            unsigned int nRemainderChunkSize = GetChunkSize(pChunk) - nChunkSize;
            pReturnChunk = GetChunkAtOffset(pChunk, nChunkSize);
            pReturnChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
            Chunk* const pNextChunk = GetChunkAtOffset(pReturnChunk, nRemainderChunkSize);
            SetChunkSize(pChunk, nChunkSize);

            if (GetPrevChunkIsInUse(GetChunkAtOffset(pNextChunk, GetChunkSize(pNextChunk))))
            {
                const HeapValidationLevel hvlSaved = mAutoHeapValidationLevel;
                mAutoHeapValidationLevel = kHeapValidationLevelNone;
                FreeInternal(GetDataPtrFromChunkPtr(pReturnChunk));
                mAutoHeapValidationLevel = hvlSaved;
            }
            else
            {
                nRemainderChunkSize += GetChunkSize(pNextChunk);
                UnlinkChunkFromBin(pNextChunk);
                pReturnChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                GetChunkAtOffset(pReturnChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;

                if (pReturnChunk != mpTopChunk && pNextChunk != mpTopChunk)
                {
                    Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
                    LinkChunk(pReturnChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
                }
                else
                {
                    mpTopChunk = pReturnChunk;
                    pReturnChunk->mpNextChunk = pReturnChunk;
                    pReturnChunk->mpPrevChunk = pReturnChunk;
                    pReturnChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                    GetChunkAtOffset(pReturnChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
                }
            }
        }

        pReturnValue = GetDataPtrFromChunkPtr(pChunk);
        return pReturnValue;
    }

    return NULL;
}

#define PPM_MEMCPY(pDest, pSrc, nSize)         \
    if ((nSize) > 32)                          \
    {                                          \
        memcpy((pDest), (pSrc), (nSize));      \
    }                                          \
    else                                       \
    {                                          \
        size_t* pDataDestN = (size_t*)(pDest); \
        size_t* pDataSrcN = (size_t*)(pSrc);   \
        switch ((nSize) >> 2)                  \
        {                                      \
            case 8:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 7:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 6:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 5:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 4:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 3:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 2:                            \
                *pDataDestN++ = *pDataSrcN++;  \
            case 1:                            \
                *pDataDestN = *pDataSrcN;      \
        }                                      \
    }

void* EA::Allocator::GeneralAllocator::ReallocInternal(void* pData, size_t nSize, int nAllocationFlags)
{
    void* pReturnValue = NULL;
    if (!pData)
    {
        pReturnValue = MallocInternal(nSize, nAllocationFlags);
        return pReturnValue;
    }

    const unsigned int nNewDataChunkSize = GetChunkSizeFromDataSize(nSize);
    Chunk* pNewChunk = (Chunk*)((char*)pData - kDataPtrOffset);
    unsigned int nNewChunkSize;
    unsigned int nRemainderChunkSize;
    const unsigned int nOldChunkSize = GetChunkSize(pNewChunk);
    Chunk* pNextChunk;

    if (!GetChunkIsMMapped(pNewChunk))
    {
        if (nNewDataChunkSize <= nOldChunkSize)
        {
            nNewChunkSize = nOldChunkSize;
            goto Resize;
        }

        pNextChunk = GetChunkAtOffset(pNewChunk, nOldChunkSize);
        if (pNextChunk == mpTopChunk &&
            (nNewChunkSize = nOldChunkSize + GetChunkSize(pNextChunk)) >= nNewDataChunkSize + kMinChunkSize)
        {
            SetChunkSize(pNewChunk, nNewDataChunkSize);
            mpTopChunk = GetChunkAtOffset(pNewChunk, nNewDataChunkSize);
            InitTopChunk(mpTopChunk, nNewChunkSize - nNewDataChunkSize);
            return GetDataPtrFromChunkPtr(pNewChunk);
        }

        if (pNextChunk != mpTopChunk && !GetPrevChunkIsInUse(GetChunkAtOffset(pNextChunk, GetChunkSize(pNextChunk))) &&
            (nNewChunkSize = nOldChunkSize + GetChunkSize(pNextChunk)) >= nNewDataChunkSize)
        {
            UnlinkChunkFromBin(pNextChunk);
            goto Resize;
        }

        pReturnValue = MallocInternal(nNewDataChunkSize - 7, nAllocationFlags);
        if (pReturnValue)
        {
            Chunk* pAllocChunk = GetChunkPtrFromDataPtr(pReturnValue);
            nNewChunkSize = GetChunkSize(pAllocChunk);
            if (pAllocChunk == pNextChunk)
            {
                nNewChunkSize += nOldChunkSize;
                goto Resize;
            }

            PPM_MEMCPY(pReturnValue, pData, nOldChunkSize - 4);
            FreeInternal(pData);
            return GetDataPtrFromChunkPtr(pAllocChunk);
        }
        return NULL;

    Resize:
        nRemainderChunkSize = nNewChunkSize - nNewDataChunkSize;
        if (nRemainderChunkSize < kMinChunkSize)
        {
            SetChunkSize(pNewChunk, nNewChunkSize);
            GetChunkAtOffset(pNewChunk, nNewChunkSize)->mnSize |= kChunkFlagPrevInUse;
        }
        else
        {
            SetChunkSize(pNewChunk, nNewDataChunkSize);
            SetFreeChunkSize(GetChunkAtOffset(pNewChunk, nNewDataChunkSize), nRemainderChunkSize);
            GetChunkAtOffset(GetChunkAtOffset(pNewChunk, nNewDataChunkSize), nRemainderChunkSize)->mnSize |=
                kChunkFlagPrevInUse;

            HeapValidationLevel hvlSaved = mAutoHeapValidationLevel;
            mAutoHeapValidationLevel = kHeapValidationLevelNone;
            FreeInternal(GetDataPtrFromChunkPtr(GetChunkAtOffset(pNewChunk, nNewDataChunkSize)));
            mAutoHeapValidationLevel = hvlSaved;
        }

        pReturnValue = GetDataPtrFromChunkPtr(pNewChunk);
    }

    return pReturnValue;
}

void* EA::Allocator::GeneralAllocator::Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue = CallocInternal(nElementCount, nElementSize, nAllocationFlags);
    return pReturnValue;
}

void* EA::Allocator::GeneralAllocator::CallocInternal(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    void* const pReturnValue = MallocInternal(nElementCount * nElementSize, nAllocationFlags);
    if (pReturnValue)
    {
        const unsigned int nClearSize = GetChunkSize(GetChunkPtrFromDataPtr(pReturnValue)) - 4;
        if (nClearSize > 32)
        {
            memset(pReturnValue, 0, nClearSize);
        }
        else
        {
            size_t* pDataDestN = (size_t*)pReturnValue;
            switch (nClearSize >> 2)
            {
                case 8:
                    *pDataDestN++ = 0;
                case 7:
                    *pDataDestN++ = 0;
                case 6:
                    *pDataDestN++ = 0;
                case 5:
                    *pDataDestN++ = 0;
                case 4:
                    *pDataDestN++ = 0;
                case 3:
                    *pDataDestN++ = 0;
                case 2:
                    *pDataDestN++ = 0;
                case 1:
                    *pDataDestN = 0;
                case 0:
                    break;
            }
        }
    }

    return pReturnValue;
}

void EA::Allocator::GeneralAllocator::ClearFastBins()
{
    Chunk** ppFastBin;
    Chunk** ppFastBinLast;
    Chunk* pChunk;
    Chunk* pNextChunkClear;

    if (!mbOptionEnableFastBinAllocs)
    {
        return;
    }

    if (mnMaxFastBinChunkSize)
    {
        Chunk* pBinUnsorted = GetUnsortedBin();
        ppFastBinLast = &mpFastBinArray[(mnMaxFastBinChunkSize >> 3) - 2];
        ppFastBin = mpFastBinArray;

        do
        {
            pChunk = *ppFastBin;
            if (!pChunk)
            {
                continue;
            }

            *ppFastBin = NULL;
            do
            {
                pNextChunkClear = pChunk->mpNextChunk;
                pChunk->mnSize &= ~(kChunkFlagFastBin | kChunkFlagUnknown31);
                unsigned int nChunkSize = GetChunkSize(pChunk);
                Chunk* pNextChunk = GetChunkAtOffset(pChunk, nChunkSize);
                const unsigned int nNextChunkSize = GetChunkSize(pNextChunk);

                if (!GetPrevChunkIsInUse(pChunk))
                {
                    unsigned int nPrevChunkSizeContig = pChunk->mnPriorSize;
                    nChunkSize += nPrevChunkSizeContig;
                    pChunk = GetChunkAtOffset(pChunk, -nPrevChunkSizeContig);
                    pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
                    pNextChunk->mnPriorSize = nChunkSize;
                    UnlinkChunkFromBin(pChunk);
                }

                if (GetPrevChunkIsInUse(GetChunkAtOffset(pNextChunk, nNextChunkSize)))
                {
                    pNextChunk->mnSize &= ~kChunkFlagPrevInUse;
                    pNextChunk->mnPriorSize = nChunkSize;
                }
                else
                {
                    UnlinkChunkFromBin(pNextChunk);
                    nChunkSize += nNextChunkSize;
                    pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
                    GetChunkAtOffset(pChunk, nChunkSize)->mnPriorSize = nChunkSize;
                }

                if (pChunk != mpTopChunk && pNextChunk != mpTopChunk)
                {
                    LinkChunk(pChunk, pBinUnsorted, pBinUnsorted->mpNextChunk);
                }
                else
                {
                    mpTopChunk = pChunk;
                    pChunk->mpNextChunk = pChunk;
                    pChunk->mpPrevChunk = pChunk;
                    pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
                    GetChunkAtOffset(pChunk, nChunkSize)->mnPriorSize = nChunkSize;
                }

                pChunk = pNextChunkClear;
            } while (pChunk);
        } while (ppFastBin++ != ppFastBinLast);

        mnMaxFastBinChunkSize &= ~kHaveFastChunks;
    }
    else
    {
        Init(NULL, 0, true, false, NULL, NULL);
    }
}

void EA::Allocator::GeneralAllocator::SetAllocatorName(const char* pName)
{
    if (pName)
    {
        strncpy(mszAllocatorName, pName, sizeof(mszAllocatorName));
        mszAllocatorName[sizeof(mszAllocatorName) - 1] = 0;
    }
}

void EA::Allocator::GeneralAllocator::UnlinkCoreBlock(CoreBlock* pCoreBlock)
{
    pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock->mpNextCoreBlock;
    pCoreBlock->mpNextCoreBlock->mpPrevCoreBlock = pCoreBlock->mpPrevCoreBlock;
}

EA::Allocator::GeneralAllocator::CoreBlock* EA::Allocator::GeneralAllocator::FindCoreBlockForAddress(
    const void* pAddress) const
{
    for (CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        if ((const char*)pAddress >= (const char*)pCoreBlock &&
            (const char*)pAddress < (const char*)pCoreBlock + pCoreBlock->mnSize)
        {
            return pCoreBlock;
        }
    }
    return NULL;
}

bool EA::Allocator::GeneralAllocator::AddCore(
    void* pCore,
    size_t nCoreSize,
    bool bShouldFreeCore,
    bool bShouldTrimCore,
    size_t (*pCoreFreeFunction)(EA::Allocator::GeneralAllocator*, void*, size_t, void*),
    void* pCoreFreeFunctionContext)
{
    PPMAutoMutex autoMutex(mpMutex);
    if (pCore)
    {
        if (nCoreSize >= kMinCoreSize)
        {
            if (nCoreSize % mnPageSize)
            {
                nCoreSize &= ~(mnPageSize - 1);
            }
            if (nCoreSize & 15)
            {
                nCoreSize &= ~15;
            }

            CoreBlock* const pCoreBlock = (CoreBlock*)pCore;
            pCoreBlock->mpCore = (char*)(((unsigned int)pCore + sizeof(CoreBlock) + 7) & ~7);
            pCoreBlock->mnSize = nCoreSize;
            pCoreBlock->mnReservedSize = nCoreSize;
            pCoreBlock->mbMMappedMemory = false;
            pCoreBlock->mbShouldFree = bShouldFreeCore;
            pCoreBlock->mbShouldFreeOnShutdown = bShouldFreeCore;
            pCoreBlock->mbShouldTrim = bShouldTrimCore;
            pCoreBlock->mpCoreFreeFunction = pCoreFreeFunction;
            pCoreBlock->mpCoreFreeFunctionContext = pCoreFreeFunctionContext;
            pCoreBlock->mpNextCoreBlock = &mHeadCoreBlock;
            pCoreBlock->mpPrevCoreBlock = mHeadCoreBlock.mpPrevCoreBlock;
            mHeadCoreBlock.mpPrevCoreBlock = pCoreBlock;
            pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;

            Chunk* pChunk =
                MakeChunkFromCore((Chunk*)pCoreBlock->mpCore, nCoreSize - (pCoreBlock->mpCore - (char*)pCoreBlock));
            SetNewTopChunk(pChunk, mpTopChunk != GetInitialTopChunk());
            return true;
        }
    }
    else if (nCoreSize)
    {
        nCoreSize = PPM_AlignUp(nCoreSize, mnPageSize);
        Chunk* const pChunk = AddCoreInternal(nCoreSize);
        if (pChunk)
        {
            SetNewTopChunk(pChunk, true);
            return true;
        }
    }

    return false;
}

Chunk* EA::Allocator::GeneralAllocator::ExtendCoreInternal(size_t nMinSize)
{
    bool bShouldSetNewTopChunk = false;
    Chunk* pChunk = NULL;
    unsigned int nNewChunkSize = 0;
    if (!mpMallocFailureFunction)
    {
        pChunk = AddCoreInternal(nMinSize);
        if (pChunk)
        {
            SetNewTopChunk(pChunk, true);
            bShouldSetNewTopChunk = true;
            nNewChunkSize = GetChunkSize(pChunk);
        }
    }

    if (pChunk && nNewChunkSize > nMinSize)
    {
        pChunk->mnSize = nMinSize | kChunkFlagPrevInUse;
        Chunk* const pRemainderChunk = GetChunkAtOffset(pChunk, nMinSize);
        const unsigned int nRemainderChunkSize = nNewChunkSize - nMinSize;
        pRemainderChunk->mnPriorSize = nMinSize;
        pRemainderChunk->mnSize = nRemainderChunkSize;
        GetChunkAtOffset(pRemainderChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;

        if (bShouldSetNewTopChunk)
        {
            SetNewTopChunk(pRemainderChunk, false);
        }
        else
        {
            Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
            LinkChunk(pRemainderChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
        }
    }

    return pChunk;
}

Chunk* EA::Allocator::GeneralAllocator::AddCoreInternal(size_t nMinSize)
{
    const size_t nMinCoreSize = PPM_AlignUp(nMinSize, mnPageSize);
    void* pCore;
    size_t nCoreSize = nMinCoreSize;
    if (nMinCoreSize < mnNewCoreSize)
    {
        nCoreSize = PPM_AlignUp(mnNewCoreSize, mnPageSize);
    }

    do
    {
        pCore = malloc(nCoreSize);
        if (pCore)
        {
            break;
        }
        nCoreSize = (nCoreSize * 3) >> 2;
    } while (nCoreSize >= nMinCoreSize);

    if (pCore)
    {
        CoreBlock* const pCoreBlock = (CoreBlock*)pCore;
        pCoreBlock->mpCore = (char*)(((unsigned int)pCore + sizeof(CoreBlock) + 7) & ~7);
        pCoreBlock->mnSize = nCoreSize;
        pCoreBlock->mnReservedSize = nCoreSize;
        pCoreBlock->mbMMappedMemory = false;
        pCoreBlock->mbShouldFree = mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock;
        pCoreBlock->mbShouldFreeOnShutdown = true;
        pCoreBlock->mbShouldTrim = pCoreBlock->mbShouldFree;
        pCoreBlock->mpCoreFreeFunction = NULL;
        pCoreBlock->mpCoreFreeFunctionContext = NULL;
        pCoreBlock->mpNextCoreBlock = &mHeadCoreBlock;
        pCoreBlock->mpPrevCoreBlock = mHeadCoreBlock.mpPrevCoreBlock;
        mHeadCoreBlock.mpPrevCoreBlock = pCoreBlock;
        pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;

        Chunk* pChunk =
            MakeChunkFromCore((Chunk*)pCoreBlock->mpCore, nCoreSize - (pCoreBlock->mpCore - (char*)pCoreBlock));
        return pChunk;
    }

    return NULL;
}

bool EA::Allocator::GeneralAllocator::FreeCore(CoreBlock* pCoreBlock, bool bShutdown)
{
    bool bReturnValue = false;
    if ((pCoreBlock->mbShouldFree || (bShutdown && pCoreBlock->mbShouldFreeOnShutdown)) &&
        pCoreBlock->mpCoreFreeFunction)
    {
        pCoreBlock->mpCoreFreeFunction(this, pCoreBlock, pCoreBlock->mnSize, pCoreBlock->mpCoreFreeFunctionContext);
        bReturnValue = true;
    }
    return bReturnValue;
}

size_t EA::Allocator::GeneralAllocator::TrimCore(size_t)
{
    PPMAutoMutex autoMutex(mpMutex);
    size_t nCoreTrimmed = 0;
    for (CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        if (!pCoreBlock->mbShouldFree)
        {
            continue;
        }

        const Chunk* const pFenceChunk = (const Chunk*)((unsigned int)pCoreBlock + pCoreBlock->mnSize - sizeof(Chunk));
        if (GetPrevChunkIsInUse(pFenceChunk))
        {
            continue;
        }

        Chunk* const pHighestChunk = (Chunk*)((char*)pFenceChunk - pFenceChunk->mnPriorSize);
        if ((char*)pHighestChunk >= pCoreBlock->mpCore + sizeof(Chunk))
        {
            continue;
        }

        Chunk* const pListPrevSaved = GetPrevChunk(pHighestChunk);
        Chunk* const pListNextSaved = GetNextChunk(pHighestChunk);
        CoreBlock* const pCoreBlockSaved = pCoreBlock;
        UnlinkChunkFromBin(pHighestChunk);
        pCoreBlock = pCoreBlock->mpNextCoreBlock;
        UnlinkCoreBlock(pCoreBlockSaved);

        size_t nCoreBlockSize = ((const CoreBlock*)pCoreBlockSaved)->mnSize;
        if (FreeCore(pCoreBlockSaved, false))
        {
            nCoreTrimmed += nCoreBlockSize;
            if (pHighestChunk == mpTopChunk)
            {
                mpTopChunk = GetInitialTopChunk();
                FindAndSetNewTopChunk();
            }
        }
        else
        {
            pHighestChunk->mpPrevChunk = pListPrevSaved;
            pHighestChunk->mpNextChunk = pListNextSaved;
            pListPrevSaved->mpNextChunk = pHighestChunk;
            pListNextSaved->mpPrevChunk = pHighestChunk;

            pCoreBlockSaved->mpNextCoreBlock = pCoreBlock;
            pCoreBlockSaved->mpPrevCoreBlock = pCoreBlock->mpPrevCoreBlock;
            pCoreBlock->mpPrevCoreBlock = pCoreBlockSaved;
            pCoreBlock = pCoreBlockSaved;
            pCoreBlockSaved->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlockSaved;
        }
    }

    return nCoreTrimmed;
}
