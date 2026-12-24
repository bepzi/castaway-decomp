#include "common/base/ppmalloc/eageneralallocator.h"
#include "common/base/stdio/ea_printf.h"
#include <cstring>

extern "C" void* malloc(size_t size);

static const size_t kPageSize = 4096;
#if defined(EA_PLATFORM_PS2)
static const size_t kDefaultNewCoreSize = 4 * 1024 * 1024;
static const size_t kDefaultCoreIncrementSize = 1024 * 1024;
#else
static const size_t kDefaultNewCoreSize = 8 * 1024 * 1024;
static const size_t kDefaultCoreIncrementSize = 2 * 1024 * 1024;
#endif
static const size_t kMinCoreSize = 64;
static const unsigned int kDefaultMaxFastBinDataSize = 64;
static const unsigned int kLargeTopChunkSize = 8 * 1024;
static const unsigned int kMinTrimChunkSize = 64 * 1024;

static const size_t kHexTextLengthPerByte = 3;
static const size_t kTextLengthPerByte = kHexTextLengthPerByte + 1;
static const size_t kAddressTextLength = 20;
static const size_t kSizeTextLength = 31;
static const size_t kMaxDataTextLength = 256;
static const size_t kDataTextOverhead = 10;
static const size_t kAttributesTextLength = 25;
static const size_t kMaxChunkTextLength = 2560;
static const size_t kHeapMapWidth = 80;

inline bool PPM_IsAligned(const void* p, size_t nAlignment) { return ((size_t)p & (nAlignment - 1)) == 0; }

inline size_t PPM_AlignUp(size_t x, size_t nAlignment) { return (x + (nAlignment - 1)) & ~(nAlignment - 1); }

bool PPM_IsFilledWith(const void* pData, unsigned char nFill, size_t nSize)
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

volatile InitCallbackNode* EA::Allocator::GeneralAllocator::mpInitCallbackNode = NULL;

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

        mnMaxFastBinChunkSize = kDefaultMaxFastBinDataSize;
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
        SetMaxFastBinDataSize(kDefaultMaxFastBinDataSize);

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
            SetMaxFastBinDataSize(nValue);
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

void EA::Allocator::GeneralAllocator::SetTraceFunction(void (*pTraceFunction)(const char*, void*), void* pContext)
{
    mpTraceFunction = pTraceFunction;
    mpTraceFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::SetTraceDelimiters(unsigned char cFieldDelimiter, unsigned char cRecordDelimiter)
{
    mcTraceFieldDelimiter = cFieldDelimiter;
    mcTraceRecordDelimiter = cRecordDelimiter;
}

unsigned int EA::Allocator::GeneralAllocator::GetPageSize() { return kPageSize; }

Chunk* EA::Allocator::GeneralAllocator::GetBinForChunkSize(unsigned int nChunkSize)
{ return GetBin(GetBinIndex(nChunkSize)); }

inline int EA::Allocator::GeneralAllocator::GetLargeBinIndex(unsigned int nSize)
{
    int nIndex;
    if ((nSize >> 6) <= 32)
    {
        nIndex = 56 + (nSize >> 6);
    }
    else if ((nSize >> 9) <= 20)
    {
        nIndex = 91 + (nSize >> 9);
    }
    else if ((nSize >> 12) <= 10)
    {
        nIndex = 110 + (nSize >> 12);
    }
    else if ((nSize >> 15) <= 4)
    {
        nIndex = 119 + (nSize >> 15);
    }
    else if ((nSize >> 18) <= 2)
    {
        nIndex = 124 + (nSize >> 18);
    }
    else
    {
        nIndex = 126;
    }
    return nIndex;
}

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

bool EA::Allocator::GeneralAllocator::GetChunkIsFence(const Chunk* pChunk) const
{
    if (GetChunkSize(pChunk) < sizeof(Chunk))
    {
        const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
        if (pCoreBlock && pChunk >= GetFenceChunk(pCoreBlock))
        {
            return true;
        }
    }
    return false;
}

void EA::Allocator::GeneralAllocator::AdjustHighFence() {}

void EA::Allocator::GeneralAllocator::DisableHighFence(bool bDisable)
{
    mbHighFenceInternallyDisabled = bDisable;
    if (bDisable)
    {
        mpHighFence = NULL;
    }
}

void EA::Allocator::GeneralAllocator::AddInitCallback(void (*pInitCallbackFunction)(EA::Allocator::GeneralAllocator*,
                                                                                    unsigned char,
                                                                                    void*),
                                                      void* pContext,
                                                      volatile InitCallbackNode* pNode)
{
    pNode->mpInitCallbackFunction = pInitCallbackFunction;
    pNode->mpContext = pContext;
    pNode->mpNext = (InitCallbackNode*)mpInitCallbackNode;
    mpInitCallbackNode = pNode;
}

void EA::Allocator::GeneralAllocator::SetChunkIsInternal(Chunk* pChunk, bool bInternal)
{
    if (bInternal)
    {
        pChunk->mnSize |= kChunkFlagInternal;
    }
    else
    {
        pChunk->mnSize &= ~kChunkFlagInternal;
    }
}

void EA::Allocator::GeneralAllocator::SetAutoHeapValidation(HeapValidationLevel eLevel, size_t nFrequency)
{
    mAutoHeapValidationLevel = eLevel;
    mnAutoHeapValidationFrequency = nFrequency;
    mnAutoHeapValidationEventCount = 0;
}

bool EA::Allocator::GeneralAllocator::AutoValidateHeap()
{
    if (mAutoHeapValidationLevel != kHeapValidationLevelNone &&
        ++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency)
    {
        mnAutoHeapValidationEventCount = 0;
        return ValidateHeap(mAutoHeapValidationLevel);
    }
    return true;
}

bool EA::Allocator::GeneralAllocator::CheckChunk(const Chunk* pChunk)
{
    bool bReturnValue = true;
    if (++mnCheckChunkReentrancyCount == 1)
    {
        const unsigned int nChunkSize = GetChunkSize(pChunk);
        if (GetChunkIsMMapped(pChunk))
        {
            bReturnValue = PPM_IsAligned((const char*)pChunk - pChunk->mnPriorSize, mnPageSize) &&
                           (pChunk->mnPriorSize + nChunkSize) % mnPageSize == 0;
        }
        else
        {
            const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
            bReturnValue = pCoreBlock && (const char*)pChunk >= pCoreBlock->mpCore && nChunkSize >= kMinChunkSize &&
                           PPM_IsAligned(GetDataPtrFromChunkPtr(pChunk), kDataAlignment) &&
                           GetChunkAtOffset(pChunk, nChunkSize) <= GetFenceChunk(pCoreBlock);
        }
    }
    mnCheckChunkReentrancyCount--;
    return bReturnValue;
}

bool EA::Allocator::GeneralAllocator::CheckFreeChunk(const Chunk* pChunk)
{
    bool bReturnValue = CheckChunk(pChunk);
    if (bReturnValue)
    {
        const unsigned int nChunkSize = GetChunkSize(pChunk);
        const Chunk* const pNextChunk = GetChunkAtOffset(pChunk, nChunkSize);
        bReturnValue = !GetPrevChunkIsInUse(pNextChunk) && pNextChunk->mnPriorSize == nChunkSize &&
                       GetPrevChunkIsInUse(pChunk) && GetChunkIsInUse(pNextChunk) &&
                       GetNextChunk(GetPrevChunk(pChunk)) == pChunk && GetPrevChunk(GetNextChunk(pChunk)) == pChunk;
    }
    return bReturnValue;
}

bool EA::Allocator::GeneralAllocator::CheckUsedChunk(const Chunk* pChunk)
{
    if (!CheckChunk(pChunk))
    {
        return false;
    }
    if (GetChunkIsMMapped(pChunk))
    {
        return true;
    }

    const Chunk* const pNextChunk = GetChunkAtOffset(pChunk, GetChunkSize(pChunk));
    if (!GetPrevChunkIsInUse(pNextChunk))
    {
        return false;
    }

    if (!GetPrevChunkIsInUse(pChunk))
    {
        const Chunk* const pPrevChunk = GetChunkAtOffset(pChunk, -pChunk->mnPriorSize);
        if (GetChunkSize(pPrevChunk) != pChunk->mnPriorSize || !CheckFreeChunk(pPrevChunk))
        {
            return false;
        }
    }
    return GetChunkIsInUse(pNextChunk) || CheckFreeChunk(pNextChunk);
}

bool EA::Allocator::GeneralAllocator::CheckAllocatedChunk(const Chunk* pChunk, size_t nDataSize)
{
    const unsigned int nChunkSize = GetChunkSizeFromDataSize(nDataSize);
    if (!CheckUsedChunk(pChunk) || pChunk == mpTopChunk || GetChunkIsFastBin(pChunk))
    {
        return false;
    }
    return GetChunkSize(pChunk) >= nChunkSize && GetChunkSize(pChunk) <= nChunkSize + kMinChunkSize;
}

bool EA::Allocator::GeneralAllocator::CheckTopChunk()
{
    bool bReturnValue = true;
    if (mpTopChunk != GetInitialTopChunk())
    {
        bReturnValue = GetNextChunk(mpTopChunk) == mpTopChunk && CheckFreeChunk(mpTopChunk);
    }
    return bReturnValue;
}

bool EA::Allocator::GeneralAllocator::CheckMMappedChunks()
{
    int nCount = 0;
    for (const Chunk* pChunk = GetNextChunk(&mHeadMMapChunk); pChunk != &mHeadMMapChunk; pChunk = GetNextChunk(pChunk))
    {
        if (!GetChunkIsMMapped(pChunk) || !CheckChunk(pChunk))
        {
            return false;
        }
        nCount++;
    }
    return nCount == mnMMapCount;
}

bool EA::Allocator::GeneralAllocator::CheckBins()
{
    for (int i = 0; i < kNumFastBins; i++)
    {
        for (const Chunk* pChunk = mpFastBinArray[i]; pChunk; pChunk = GetNextChunk(pChunk))
        {
            if (!GetChunkIsFastBin(pChunk) || GetFastBinIndex(GetChunkSize(pChunk)) != i || !CheckUsedChunk(pChunk))
            {
                return false;
            }
        }
    }

    for (int i = 1; i < kNumBins; i++)
    {
        const Chunk* const pBin = GetBin(i);
        for (const Chunk* pChunk = pBin->mpNextChunk; pChunk != pBin; pChunk = pChunk->mpNextChunk)
        {
            const unsigned int nChunkSize = GetChunkSize(pChunk);
            if (!CheckFreeChunk(pChunk) || (i > 1 && GetBinIndex(nChunkSize) != i))
            {
                return false;
            }
        }
    }
    return true;
}

bool EA::Allocator::GeneralAllocator::CheckCoreBlocks()
{
    for (const CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        for (const Chunk* pChunk = (const Chunk*)pCoreBlock->mpCore; pChunk < GetFenceChunk(pCoreBlock);
             pChunk = GetChunkAtOffset(pChunk, GetChunkSize(pChunk)))
        {
            if (GetChunkSize(pChunk) < kMinChunkSize)
            {
                return false;
            }
            if (!(GetChunkIsInUse(pChunk) ? CheckUsedChunk(pChunk) : CheckFreeChunk(pChunk)))
            {
                return false;
            }
        }
    }
    return true;
}

bool EA::Allocator::GeneralAllocator::ValidateHeap(HeapValidationLevel eLevel)
{
    PPMAutoMutex autoMutex(mpMutex);
    if (mbHeapValidationActive)
    {
        return true;
    }

    mbHeapValidationActive = true;
    bool bReturnValue = true;
    if (eLevel >= kHeapValidationLevelBasic)
    {
        bReturnValue = CheckTopChunk() && CheckMMappedChunks();
    }
    if (eLevel >= kHeapValidationLevelDetail)
    {
        bReturnValue = bReturnValue && CheckBins();
    }
    if (eLevel >= kHeapValidationLevelFull)
    {
        bReturnValue = bReturnValue && CheckCoreBlocks();
    }
    mbHeapValidationActive = false;
    return bReturnValue;
}

void EA::Allocator::GeneralAllocator::ReportBlocks(BlockReportFunction pReportFunction, void* pContext, int nBlockTypes)
{
    PPMAutoMutex autoMutex(mpMutex);
    BlockReport report;
    for (const CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        for (const Chunk* pChunk = (const Chunk*)pCoreBlock->mpCore; pChunk < GetFenceChunk(pCoreBlock);
             pChunk = GetChunkAtOffset(pChunk, GetChunkSize(pChunk)))
        {
            const int nBlockType = GetChunkBlockType(pChunk);
            if (!(nBlockType & nBlockTypes))
            {
                continue;
            }

            report.mpChunk = pChunk;
            report.mpData = GetDataPtrFromChunkPtr(pChunk);
            report.mnSize = GetChunkSize(pChunk) - kChunkOverhead;
            report.mnBlockType = nBlockType;
            pReportFunction(&report, pContext);
        }
    }
}

void EA::Allocator::GeneralAllocator::AssertionFailureFunctionDefault(const char* pExpression, void* pContext)
{ TraceFunctionDefault(pExpression, pContext); }

void EA::Allocator::GeneralAllocator::SetAssertionFailureFunction(void (*pAssertionFailureFunction)(const char*, void*),
                                                                  void* pContext)
{
    mpAssertionFailureFunction = pAssertionFailureFunction;
    mpAssertionFailureFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::AssertionFailure(const char* pExpression) const
{
    if (mpAssertionFailureFunction)
    {
        mpAssertionFailureFunction(pExpression, mpAssertionFailureFunctionContext);
    }
}

void EA::Allocator::GeneralAllocator::TraceFunctionDefault(const char*, void*) {}

static inline bool IsPrintable(unsigned char c) { return c >= ' ' && c < 127; }

int EA::Allocator::GeneralAllocator::DescribeData(const void* pData,
                                                  size_t nDataSize,
                                                  char* pBuffer8,
                                                  unsigned short* pBuffer16,
                                                  size_t nBufferLength) const
{
    if (nBufferLength < 5)
    {
        if (nBufferLength)
        {
            if (pBuffer8)
            {
                pBuffer8[0] = 0;
            }
            if (pBuffer16)
            {
                pBuffer16[0] = 0;
            }
        }
        return 0;
    }

    const char hexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
    const char* const pBytes = (const char*)pData;
    size_t nCount = (nBufferLength - 2) / kTextLengthPerByte;
    if (nCount > nDataSize)
    {
        nCount = nDataSize;
    }

    if (pBuffer8)
    {
        memset(pBuffer8, ' ', nBufferLength);
        pBuffer8[nBufferLength - 1] = 0;
    }
    if (pBuffer16)
    {
        memset(pBuffer16, ' ', nBufferLength * sizeof(*pBuffer16));
        pBuffer16[nBufferLength - 1] = 0;
    }

    // POTENTIAL RETAIL BUG: writes before the buffer if nCount is 0
    if (pBuffer8)
    {
        pBuffer8[nCount * kHexTextLengthPerByte - 1] = '\t';
    }
    if (pBuffer16)
    {
        pBuffer16[nCount * kHexTextLengthPerByte - 1] = '\t';
    }

    for (size_t i = 0; i < nCount; i++)
    {
        const char cHigh = hexDigits[(pBytes[i] & 0xF0) >> 4];
        const char cLow = hexDigits[pBytes[i] & 0x0F];
        if (pBuffer8)
        {
            pBuffer8[i * kHexTextLengthPerByte] = cHigh;
            pBuffer8[i * kHexTextLengthPerByte + 1] = cLow;
            if (!IsPrintable(pBytes[i]) || pBytes[i] == '"' || pBytes[i] == '\'')
            {
                pBuffer8[nCount * kHexTextLengthPerByte + i] = '.';
            }
            else
            {
                pBuffer8[nCount * kHexTextLengthPerByte + i] = pBytes[i];
            }
        }
        if (pBuffer16)
        {
            pBuffer16[i * kHexTextLengthPerByte] = cHigh;
            pBuffer16[i * kHexTextLengthPerByte + 1] = cLow;
            if (pBytes[i] < ' ' || pBytes[i] == '"' || pBytes[i] == '\'')
            {
                pBuffer16[nCount * kHexTextLengthPerByte + i] = '.';
            }
            else
            {
                pBuffer16[nCount * kHexTextLengthPerByte + i] = pBytes[i];
            }
        }
    }
    return 0;
}

size_t EA::Allocator::GeneralAllocator::DescribeChunk(const Chunk* pChunk,
                                                      char* pBuffer,
                                                      size_t nBufferLength,
                                                      bool bAppendDelimiter) const
{
    char* const pBufferStart = pBuffer;
    const void* const pData = GetDataPtrFromChunkPtr(pChunk);
    const size_t nDataSize = GetChunkSize(pChunk) - kDataPtrOffset;

    if (nBufferLength >= kAddressTextLength)
    {
        const size_t nLength = Snprintf(pBuffer, nBufferLength, "addr: 0x%08x%c", pData, mcTraceFieldDelimiter);
        pBuffer += nLength;
        nBufferLength -= nLength;
    }

    if (nBufferLength >= kSizeTextLength)
    {
        const size_t nLength =
            Snprintf(pBuffer, nBufferLength, "size: %10u (%8x)%c", nDataSize, nDataSize, mcTraceFieldDelimiter);
        pBuffer += nLength;
        nBufferLength -= nLength;
    }

    if (nBufferLength >= kMaxDataTextLength + kDataTextOverhead)
    {
        char dataText[kMaxDataTextLength] = { 0 };
        DescribeData(pData, nDataSize, dataText, NULL, sizeof(dataText));
        const size_t nLength = Snprintf(pBuffer, nBufferLength, "data: %s%c", dataText, mcTraceFieldDelimiter);
        pBuffer += nLength;
        nBufferLength -= nLength;
    }

    if ((GetChunkIsInternal(pChunk) || GetChunkIsMMapped(pChunk)) && nBufferLength >= kAttributesTextLength)
    {
        pBuffer += Snprintf(pBuffer, nBufferLength, "attr: %s %s%c", GetChunkIsInternal(pChunk) ? "internal" : "",
                            GetChunkIsMMapped(pChunk) ? "mapped" : "", mcTraceFieldDelimiter);
    }

    if (bAppendDelimiter)
    {
        *pBuffer++ = mcTraceRecordDelimiter;
        *pBuffer = 0;
    }
    return pBuffer - pBufferStart;
}

void EA::Allocator::GeneralAllocator::TraceHeapMap(size_t nBytesPerCharacter)
{
    if (!mpTraceFunction)
    {
        return;
    }

    char buffer[kHeapMapWidth + 2];
    Lock();
    for (const CoreBlock* pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock;
         pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        const Chunk* const pFenceChunk = GetFenceChunk(pCoreBlock);
        const Chunk* pChunk = (const Chunk*)pCoreBlock->mpCore;
        const char* pAddress = pCoreBlock->mpCore;
        size_t nLength = 0;
        while (pChunk < pFenceChunk)
        {
            pAddress += nBytesPerCharacter;
            int nBlockTypes = 0;
            while (pChunk < pFenceChunk && (const char*)pChunk < pAddress)
            {
                nBlockTypes |= GetChunkBlockType(pChunk);
                const Chunk* const pNextChunk = GetChunkAtOffset(pChunk, GetChunkSize(pChunk));
                if ((const char*)pNextChunk > pAddress)
                {
                    break;
                }
                pChunk = pNextChunk;
            }

            buffer[nLength++] = nBlockTypes == kBlockTypeFree ? '.' : (nBlockTypes & kBlockTypeFree) ? '+' : '#';
            if (nLength == kHeapMapWidth || pChunk >= pFenceChunk)
            {
                buffer[nLength++] = mcTraceRecordDelimiter;
                buffer[nLength] = 0;
                mpTraceFunction(buffer, mpTraceFunctionContext);
                nLength = 0;
            }
        }
    }
    Unlock();
}

void EA::Allocator::GeneralAllocator::TraceFreeBlocks()
{
    if (!mpTraceFunction)
    {
        return;
    }

    Lock();
    if (mpTopChunk != GetInitialTopChunk())
    {
        TraceChunk(mpTopChunk);
    }

    for (int i = 0; i < kNumFastBins; i++)
    {
        for (const Chunk* pChunk = mpFastBinArray[i]; pChunk; pChunk = GetNextChunk(pChunk))
        {
            TraceChunk(pChunk);
        }
    }

    for (int i = kNumBins - 1; i > 0; i--)
    {
        const Chunk* const pBin = GetBin(i);
        for (const Chunk* pChunk = GetNextChunk(pBin); pChunk != pBin; pChunk = GetNextChunk(pChunk))
        {
            TraceChunk(pChunk);
        }
    }
    Unlock();
}

void EA::Allocator::GeneralAllocator::TraceChunk(const Chunk* pChunk) const
{
    if (mpTraceFunction)
    {
        char buffer[kMaxChunkTextLength];
        DescribeChunk(pChunk, buffer, sizeof(buffer), true);
        mpTraceFunction(buffer, mpTraceFunctionContext);
    }
}

void EA::Allocator::GeneralAllocator::TraceReportedBlock(const BlockReport* pReport, void* pContext)
{ ((const GeneralAllocator*)pContext)->TraceChunk(pReport->mpChunk); }

void EA::Allocator::GeneralAllocator::TraceSnapshot(const Snapshot* pSnapshot) const
{
    const void* const* const ppBlocksEnd = pSnapshot->mpBlocks + pSnapshot->mnBlockCount;
    for (const void* const* ppBlock = pSnapshot->mpBlocks; ppBlock != ppBlocksEnd; ppBlock++)
    {
        TraceChunk(GetChunkPtrFromDataPtr(*ppBlock));
    }
}

void EA::Allocator::GeneralAllocator::TraceAllocatedMemory()
{
    ReportBlocks(TraceReportedBlock, this,
                 mbTraceInternalMemory ? kBlockTypeUsed | kBlockTypeInternal : kBlockTypeUsed);
}

size_t EA::Allocator::GeneralAllocator::CountBlocks(int nBlockTypes)
{
    size_t nBlockCount = 0;
    ReportBlocks(CountReportedBlock, &nBlockCount, nBlockTypes);
    return nBlockCount;
}

EA::Allocator::GeneralAllocator::Snapshot* EA::Allocator::GeneralAllocator::TakeSnapshot()
{
    PPMAutoMutex autoMutex(mpMutex);
    const size_t nBlockCount = CountBlocks(kBlockTypeUsed);
    Snapshot* const pSnapshot = (Snapshot*)MallocInternal(sizeof(Snapshot) + nBlockCount * sizeof(void*), 0);
    if (pSnapshot)
    {
        SetChunkIsInternal(GetChunkPtrFromDataPtr(pSnapshot), true);
        pSnapshot->mnBlockCount = 0;
        ReportBlocks(AddReportedBlock, pSnapshot, kBlockTypeUsed);
    }
    return pSnapshot;
}

void EA::Allocator::GeneralAllocator::FreeSnapshot(Snapshot* pSnapshot)
{
    if (pSnapshot)
    {
        Free(pSnapshot);
    }
}

void EA::Allocator::GeneralAllocator::CountReportedBlock(const BlockReport*, void* pContext) { ++*(size_t*)pContext; }

void EA::Allocator::GeneralAllocator::AddReportedBlock(const BlockReport* pReport, void* pContext)
{
    Snapshot* const pSnapshot = (Snapshot*)pContext;
    pSnapshot->mpBlocks[pSnapshot->mnBlockCount++] = pReport->mpData;
}

bool EA::Allocator::GeneralAllocator::IsInSnapshot(const Snapshot* pSnapshot, const void* pData)
{
    const void* const* const ppBlocksEnd = pSnapshot->mpBlocks + pSnapshot->mnBlockCount;
    for (const void* const* ppBlock = pSnapshot->mpBlocks; ppBlock < ppBlocksEnd; ppBlock++)
    {
        if (*ppBlock == pData)
        {
            return true;
        }
    }
    return false;
}

bool EA::Allocator::GeneralAllocator::HasUsedBlocks() { return CountBlocks(kBlockTypeUsed) != 0; }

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
    unsigned int nResultSize;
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
        Chunk** const ppFastBin = &mpFastBinArray[GetFastBinIndex(nChunkSize)];
        pResultChunk = *ppFastBin;
        if (pResultChunk)
        {
            pResultChunk->mnSize &= ~(kChunkFlagInternal | kChunkFlagFastBin);
            *ppFastBin = pResultChunk->mpNextChunk;
            return GetDataPtrFromChunkPtr(pResultChunk);
        }
    }

    if (nChunkSize < kMinLargeBinChunkSize)
    {
        nBinIndex = nChunkSize / kDataAlignment;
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

    Chunk* const pUnsortedBin = GetUnsortedBin();
    for (;;)
    {
        while ((pResultChunk = pUnsortedBin->mpPrevChunk) != pUnsortedBin)
        {
            Chunk* pPrevChunk = pResultChunk->mpPrevChunk;
            nResultSize = GetChunkSize(pResultChunk);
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
                nResultBinIndex = nResultSize / kDataAlignment;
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
                    if (nResultSize < pPrevChunk->mpPrevChunk->mnSize)
                    {
                        pNextChunk = pPrevChunk;
                        pPrevChunk = pPrevChunk->mpPrevChunk;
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

            mBinBitmap[nResultBinIndex >> kBinBitmapShift] |= 1 << (nResultBinIndex & kBinBitmapMask);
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
                nResultSize = GetChunkSize(pResultChunk);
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
        nBinBitmapWordIndex = nBinIndex >> kBinBitmapShift;
        unsigned int nBinBitmapWordValue = mBinBitmap[nBinBitmapWordIndex];
        pBin = GetBin(nBinIndex);
        nBinBitmapBitIndex = 1 << (nBinIndex & kBinBitmapMask);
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
                pBin = GetBin(nBinBitmapWordIndex << kBinBitmapShift);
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

            nResultSize = GetChunkSize(pResultChunk);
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
        nResultSize = GetChunkSize(pResultChunk);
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

        if (mnMaxFastBinChunkSize & kHaveFastChunks)
        {
            ClearFastBins();
            nBinIndex = nChunkSize / kDataAlignment;
        }
        else
        {
            break;
        }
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
        int i;
        const int nLockCount = PPMMutexGetLockCount(mpMutex);
        for (i = 0; i < nLockCount; i++)
        {
            PPMMutexUnlock(mpMutex);
        }

        const bool bResult = mpMallocFailureFunction(this, nSize, nSize + 64, mpMallocFailureFunctionContext);
        for (i = 0; i < nLockCount; i++)
        {
            PPMMutexLock(mpMutex);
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
        Chunk** ppFastBin = &mpFastBinArray[GetFastBinIndex(nChunkSize)];
        pChunk->mpNextChunk = *ppFastBin;
        pChunk->mnSize |= kChunkFlagInternal | kChunkFlagFastBin;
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
    if (GetChunkIsFence(pNextChunk) && nChunkSize >= mnTrimThreshold)
    {
        TrimCore(mnTopPad);
    }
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
    Chunk* pRemainderChunk;
    unsigned int nNewChunkSize;

    if (nAlignment <= kDataAlignment && !nAlignmentOffset)
    {
        pReturnValue = MallocInternal(nSize, nAllocationFlags);
        return pReturnValue;
    }

    if (nAlignment < kMinChunkSize)
    {
        nAlignment = kMinChunkSize;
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

    if (nAlignmentOffset & kDataAlignmentMask)
    {
        nAlignmentOffset = PPM_AlignUp(nAlignmentOffset, kDataAlignment);
    }
    unsigned int nChunkSize = GetChunkSizeFromDataSize(nSize);

    if (nAllocationFlags & kAllocationFlagExactFit)
    {
        Chunk* const pUnsortedBin = pChunk = GetUnsortedBin();
        while ((pChunk = pChunk->mpNextChunk) != pUnsortedBin)
        {
            if (GetChunkSize(pChunk) == nChunkSize &&
                (!nAlignment || PPM_IsAligned((char*)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset, nAlignment)))
            {
                GetChunkAtOffset(pChunk, nChunkSize)->mnSize |= kChunkFlagPrevInUse;
                UnlinkChunkFromBin(pChunk);
                return GetDataPtrFromChunkPtr(pChunk);
            }
        }

        // POTENTIAL RETAIL BUG: should use GetBin
        Chunk* const pBin = pChunk = mpBinArray[GetBinIndex(nChunkSize)];
        while ((pChunk = pChunk->mpNextChunk) != pBin)
        {
            if (GetChunkSize(pChunk) == nChunkSize &&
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
        const size_t nOffsetAddress = (size_t)pMallocValue + nAlignmentOffset;
        if (nOffsetAddress % nAlignment)
        {
            const size_t nAlignmentMask = nAlignment - 1;
            char* const pAlignedChunk =
                (char*)(((nOffsetAddress + nAlignmentMask) & -nAlignment) - kDataPtrOffset - nAlignmentOffset);
            Chunk* const pReturnChunk =
                (Chunk*)((unsigned int)(pAlignedChunk - (char*)pChunk) < kMinChunkSize ? pAlignedChunk + nAlignment :
                                                                                         pAlignedChunk);
            const unsigned int nLeadingSize = (char*)pReturnChunk - (char*)pChunk;
            nNewChunkSize = GetChunkSize(pChunk) - nLeadingSize;
            if (GetChunkIsMMapped(pChunk))
            {
                pReturnChunk->mnPriorSize = pChunk->mnPriorSize + nLeadingSize;
                pReturnChunk->mnSize = nNewChunkSize | kChunkFlagMMapped;
                GetChunkAtOffset(pReturnChunk, nNewChunkSize)->mnPriorSize = nNewChunkSize;
                return GetDataPtrFromChunkPtr(pReturnChunk);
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

        if (!GetChunkIsMMapped(pChunk) && (nNewChunkSize = GetChunkSize(pChunk)) > nChunkSize + kMinChunkSize)
        {
            unsigned int nRemainderChunkSize = nNewChunkSize - nChunkSize;
            pRemainderChunk = GetChunkAtOffset(pChunk, nChunkSize);
            pRemainderChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
            Chunk* const pNextChunk = GetChunkAtOffset(pRemainderChunk, nRemainderChunkSize);
            SetChunkSize(pChunk, nChunkSize);

            if (GetPrevChunkIsInUse(GetChunkAtOffset(pNextChunk, GetChunkSize(pNextChunk))))
            {
                const HeapValidationLevel hvlSaved = mAutoHeapValidationLevel;
                mAutoHeapValidationLevel = kHeapValidationLevelNone;
                FreeInternal(GetDataPtrFromChunkPtr(pRemainderChunk));
                mAutoHeapValidationLevel = hvlSaved;
            }
            else
            {
                nRemainderChunkSize += GetChunkSize(pNextChunk);
                UnlinkChunkFromBin(pNextChunk);
                pRemainderChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                GetChunkAtOffset(pRemainderChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;

                if (pRemainderChunk != mpTopChunk && pNextChunk != mpTopChunk)
                {
                    Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
                    LinkChunk(pRemainderChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
                }
                else
                {
                    mpTopChunk = pRemainderChunk;
                    pRemainderChunk->mpNextChunk = pRemainderChunk;
                    pRemainderChunk->mpPrevChunk = pRemainderChunk;
                    pRemainderChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
                    GetChunkAtOffset(pRemainderChunk, nRemainderChunkSize)->mnPriorSize = nRemainderChunkSize;
                }
            }
        }

        pReturnValue = GetDataPtrFromChunkPtr(pChunk);
        return pReturnValue;
    }

    return NULL;
}

#define PPM_MEMCPY(pDest, pSrc, nSize)         \
    if ((size_t)(nSize) > 32)                  \
    {                                          \
        memcpy((pDest), (pSrc), (nSize));      \
    }                                          \
    else                                       \
    {                                          \
        size_t* pDataDestN = (size_t*)(pDest); \
        size_t* pDataSrcN = (size_t*)(pSrc);   \
        switch ((nSize) / sizeof(size_t))      \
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

#define PPM_MEMCLEAR(pDest, nSize)             \
    if ((size_t)(nSize) > 32)                  \
    {                                          \
        memset((pDest), 0, (nSize));           \
    }                                          \
    else                                       \
    {                                          \
        size_t* pDataDestN = (size_t*)(pDest); \
        switch ((nSize) / sizeof(size_t))      \
        {                                      \
            case 8:                            \
                *pDataDestN++ = 0;             \
            case 7:                            \
                *pDataDestN++ = 0;             \
            case 6:                            \
                *pDataDestN++ = 0;             \
            case 5:                            \
                *pDataDestN++ = 0;             \
            case 4:                            \
                *pDataDestN++ = 0;             \
            case 3:                            \
                *pDataDestN++ = 0;             \
            case 2:                            \
                *pDataDestN++ = 0;             \
            case 1:                            \
                *pDataDestN = 0;               \
        }                                      \
    }

void* EA::Allocator::GeneralAllocator::Realloc(void* pData, size_t nSize, int nAllocationFlags)
{
    PPMAutoMutex autoMutex(mpMutex);
    void* pReturnValue = ReallocInternal(pData, nSize, nAllocationFlags);
    return pReturnValue;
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

        pReturnValue = MallocInternal(nNewDataChunkSize - kDataAlignmentMask, nAllocationFlags);
        if (pReturnValue)
        {
            Chunk* pAllocChunk = GetChunkPtrFromDataPtr(pReturnValue);
            nNewChunkSize = GetChunkSize(pAllocChunk);
            if (pAllocChunk == pNextChunk)
            {
                nNewChunkSize += nOldChunkSize;
                goto Resize;
            }

            PPM_MEMCPY(pReturnValue, pData, nOldChunkSize - kChunkOverhead);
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
        const unsigned int nChunkSize = GetChunkSize(GetChunkPtrFromDataPtr(pReturnValue));
        PPM_MEMCLEAR(pReturnValue, nChunkSize - kChunkOverhead);
    }

    return pReturnValue;
}

void** EA::Allocator::GeneralAllocator::MallocMultiple(size_t nElementCount,
                                                       size_t nElementSize,
                                                       void** ppResultArray,
                                                       int nAllocationFlags)
{
    PPMAutoMutex autoMutex(mpMutex);
    const size_t nElementChunkSize = GetChunkSizeFromDataSize(nElementSize);
    const size_t nElementsSize = nElementCount * nElementChunkSize;
    const size_t nArraySize = ppResultArray ? 0 : GetChunkSizeFromDataSize(nElementCount * sizeof(void*));
    const int nMMapMaxAllowed = mnMMapMaxAllowed;
    mnMMapMaxAllowed = 0;
    void* const pData = MallocInternal(nElementsSize + nArraySize - kChunkOverhead, nAllocationFlags);
    mnMMapMaxAllowed = nMMapMaxAllowed;
    if (!pData)
    {
        return NULL;
    }

    Chunk* pChunk = GetChunkPtrFromDataPtr(pData);
    if (!ppResultArray)
    {
        ppResultArray = (void**)pData;
        pChunk = SplitChunk(pChunk, nArraySize);
    }

    for (size_t i = 0; i < nElementCount; i++)
    {
        ppResultArray[i] = GetDataPtrFromChunkPtr(pChunk);
        if (i + 1 < nElementCount)
        {
            pChunk = SplitChunk(pChunk, nElementChunkSize);
        }
    }
    return ppResultArray;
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
        ppFastBinLast = &mpFastBinArray[GetFastBinIndex(mnMaxFastBinChunkSize)];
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
                pChunk->mnSize &= ~(kChunkFlagInternal | kChunkFlagFastBin);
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

size_t EA::Allocator::GeneralAllocator::GetUsableSize(const void* pData)
{
    PPMAutoMutex autoMutex(mpMutex);
    if (pData)
    {
        const Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
        const size_t nChunkSize = GetChunkSize(pChunk);
        if (GetChunkIsMMapped(pChunk))
        {
            return nChunkSize - kDataPtrOffset;
        }
        if (GetPrevChunkIsInUse(GetChunkAtOffset(pChunk, nChunkSize)))
        {
            return nChunkSize - kChunkOverhead;
        }
    }
    return 0;
}

void EA::Allocator::GeneralAllocator::SetAllocatorName(const char* pName)
{
    if (pName)
    {
        strncpy(mszAllocatorName, pName, sizeof(mszAllocatorName));
        mszAllocatorName[sizeof(mszAllocatorName) - 1] = 0;
    }
}

void EA::Allocator::GeneralAllocator::LinkCoreBlock(CoreBlock* pCoreBlock, CoreBlock* pNext)
{
    pCoreBlock->mpNextCoreBlock = pNext;
    pCoreBlock->mpPrevCoreBlock = pNext->mpPrevCoreBlock;
    pNext->mpPrevCoreBlock = pCoreBlock;
    pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;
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
            if (nCoreSize % kMinChunkSize)
            {
                nCoreSize = nCoreSize / kMinChunkSize * kMinChunkSize;
            }

            CoreBlock* const pCoreBlock = (CoreBlock*)pCore;
            pCoreBlock->mpCore = (char*)PPM_AlignUp((size_t)pCore + sizeof(CoreBlock), kDataAlignment);
            pCoreBlock->mnSize = nCoreSize;
            pCoreBlock->mnReservedSize = nCoreSize;
            pCoreBlock->mbMMappedMemory = false;
            pCoreBlock->mbShouldFree = bShouldFreeCore;
            pCoreBlock->mbShouldFreeOnShutdown = bShouldFreeCore;
            pCoreBlock->mbShouldTrim = bShouldTrimCore;
            pCoreBlock->mpCoreFreeFunction = pCoreFreeFunction;
            pCoreBlock->mpCoreFreeFunctionContext = pCoreFreeFunctionContext;
            LinkCoreBlock(pCoreBlock, &mHeadCoreBlock);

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
    void* pCore = NULL;
    nMinSize = PPM_AlignUp(nMinSize, mnPageSize);
    size_t nCoreSize = nMinSize;
    if (nMinSize < mnNewCoreSize)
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
    } while (nCoreSize >= nMinSize);

    if (pCore)
    {
        CoreBlock* const pCoreBlock = (CoreBlock*)pCore;
        pCoreBlock->mpCore = (char*)PPM_AlignUp((size_t)pCore + sizeof(CoreBlock), kDataAlignment);
        pCoreBlock->mnSize = nCoreSize;
        pCoreBlock->mnReservedSize = nCoreSize;
        pCoreBlock->mbMMappedMemory = false;
        pCoreBlock->mbShouldFree = mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock;
        pCoreBlock->mbShouldFreeOnShutdown = true;
        pCoreBlock->mbShouldTrim = pCoreBlock->mbShouldFree;
        pCoreBlock->mpCoreFreeFunction = NULL;
        pCoreBlock->mpCoreFreeFunctionContext = NULL;
        LinkCoreBlock(pCoreBlock, &mHeadCoreBlock);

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
            pCoreBlockSaved->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlockSaved;
            pCoreBlock = pCoreBlockSaved;
        }
    }

    return nCoreTrimmed;
}
