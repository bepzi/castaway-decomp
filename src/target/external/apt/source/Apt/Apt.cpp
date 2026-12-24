#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/AptFastStack.h"
#include "target/external/apt/include/apt/AptExtObject.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/AptGC.h"
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <EABase/eabase.h>
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include <stdlib.h>
#include "target/external/apt/source/Apt/AptObject/AptScriptColour.h"
#include "target/external/apt/source/Apt/AptObject/AptXml.h"
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "target/external/apt/source/Apt/_Apt.inl"

void AptInitializeGC();
void CleanAllNativeFunctions();

static bool _profileIsNewTick()
{
    static unsigned int nLastTick;

    if (gnCurTick == nLastTick)
    {
        return false;
    }

    nLastTick = gnCurTick;
    return true;
}

AptUserFunctions gAptFuncs;
unsigned int gNullInput = 0;
static int bInitialized;
int gbSavedInputsEnabled = 0;
unsigned int gnCurTick;
bool gbGarbageCollectThisFrame = false;
AptValueVector* gpValuesToRelease = NULL;
EAStringC gstrTempString;
AptInitParmsT gAptInitParms;
SavedInputPlayback gSIPlayback;
bool gbBackgroundColorSet;
DOGMA_PoolManager* gpNonGCPoolManager;
AptValueGC_PoolManager* gpGCPoolManager;
AptValueVector* gpZombieVector = NULL;
bool gbGarbageCollectionEnabled = true;
unsigned long gAptOptFlags = 0;
bool bDefaultMouseWheel = false;
bool bPrintZombieReferences = true;
AptAnimationPoolData* gpPool;
AptLoader* gpLoader;
AptLinker* gpLinker;
AptSavedInputCheckpoints* gpSavedInputCheckpoints;
IAptXmlImpl* gpAptXmlImpl = NULL;
static int nSwfVersion = 0;
static bool bLoopSavedInputs;

static void _passthruToMemFree(void* p, size_t) { gAptFuncs.pfnMemFree(p); }

void _profileInit() {}

void AptUserFunctions::ClearSavedInputFunctions()
{
    pfnDebugAddSavedInput = NULL;
    pfnDebugSetScreenGrabPending = NULL;
}

AptUserFunctions::AptUserFunctions()
{
    pfnMemAlloc = NULL;
    pfnMemFree = NULL;
    pfnMemFreeSize = NULL;
    pfnAssertFail = NULL;
    pfnSetBackgroundColour = NULL;
    pfnDebugPrint = NULL;
    pfnDebugAddSavedInput = NULL;
    pfnDebugSetScreenGrabPending = NULL;
    pfnLoadAnimation = NULL;
    pfnFreeAnimation = NULL;
    pfnFreeConstantTable = NULL;
    pfnLoadAnimationCompleted = NULL;
    pfnCommand = NULL;
    pfnLoadVariables = NULL;
    pfnLoadVariablesNULL = NULL;
    pfnSetExternVariable = NULL;
    pfnGetExternVariable = NULL;
    pfnSendVariables = NULL;
    pfnAllocateString = NULL;
    pfnDeallocateString = NULL;
    pfnDrawString = NULL;
    pfnLoadSound = NULL;
    pfnFreeSound = NULL;
    pfnStartSound = NULL;
    pfnStartSoundStream = NULL;
    pfnLoadTexture = NULL;
    pfnFreeTexture = NULL;
    pfnBindTexture = NULL;
    pfnLoadRenderingUnit = NULL;
    pfnFreeRenderingUnit = NULL;
    pfnSetVertexMatrix = NULL;
    pfnSetColourTransform = NULL;
    pfnDrawRenderingUnit = NULL;
    pfnCustomControlRender = NULL;
    pfnPointHitTest = NULL;
    pfnGetRealTimeClock = NULL;
    pfnGetBytesTotal = NULL;
    pfnGetBytesLoaded = NULL;
    pfnUninitializedVarAccess = NULL;
    pfnGetStageHeight = NULL;
    pfnGetStageWidth = NULL;
    pfnCustomControlUpdate = NULL;
}

void AptInitialize(const AptInitParmsT* pAptInitParms, bool)
{
    AptInitParmsT defParms;
    pAptInitParms = pAptInitParms ? pAptInitParms : &defParms;
    gAptInitParms = *pAptInitParms;

    if (!gstrTempString.IsValid())
    {
        gstrTempString.Validate();
    }

    bDefaultMouseWheel = false;
    bPrintZombieReferences = pAptInitParms->bPrintZombieDump;

    if (!gAptFuncs.pfnMemFreeSize)
    {
        gAptFuncs.pfnMemFreeSize = _passthruToMemFree;
    }

    AptInitializeGC();
    EAStringC::MemInitialize(&gAptFuncs);
    StringPool::Initialize(pAptInitParms->iStringPoolSize);

    gpValuesToRelease = new AptValueVector(pAptInitParms->iDeferedVectorSize);
    if (!pAptInitParms->iZombieVectorSize)
    {
        gpZombieVector = NULL;
    }
    else
    {
        gpZombieVector = new AptValueVector(pAptInitParms->iZombieVectorSize);
    }

    AptValueInitialize();
    gAptActionInterpreter.initialize(*pAptInitParms);
    gpLoader = new AptLoader;
    gpLinker = new AptLinker;
    gpSavedInputCheckpoints = new AptSavedInputCheckpoints;
    gpPool = new AptAnimationPoolData(*pAptInitParms);

    _profileInit();
    AptMath::ClipStackInit(128);
    bInitialized = true;
}

bool AptReset()
{
    if (!bInitialized)
    {
        return false;
    }

    gpPool->PreDestroy();
    delete gpLinker;
    delete gpSavedInputCheckpoints;

    gpLinker = new AptLinker;
    gpSavedInputCheckpoints = new AptSavedInputCheckpoints;
    gpPool->displayList.pState = new AptDisplayListState;
    return true;
}

void AptShutdown(int bQuiet)
{
    gAptActionInterpreter.bShutDown = true;
    AptMath::ClipStackShutdown();
    gpPool->PreDestroy();
    AptUpdateZombieVector(true);

    delete gpLoader;
    delete gpLinker;
    delete gpSavedInputCheckpoints;

    AptValueShutdown(bQuiet);
    CleanAllNativeFunctions();
    AptGC::CleanAll();
    AptValueShutdownRemaining();
    gpValuesToRelease->ReleaseValues();

    SAFE_DELETE(gpPool);
    if (gpZombieVector)
    {
        delete gpZombieVector;
    }
    gpZombieVector = NULL;

    gstrTempString.Clear();
    StringPool::Teardown();
    gpValuesToRelease->ReleaseValues();
    SAFE_DELETE(gpValuesToRelease);
    EAStringC::MemUninitialize();

    gAptActionInterpreter.shutdown();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
    bInitialized = false;
}

bool AptIsFileResolved(const AptSharedPtr<AptFile>& f) { return f != 0 && f->GetState() == AptFile::Resolved; }

void AptAllocatorInitialize(size_t, size_t, size_t, size_t)
{
    AptValueGC_PoolManager::StaticInitialize();
    gpNonGCPoolManager = new DOGMA_PoolManager(0, 0, 0, 0, 0, false, 0, false, 0, true);
    gpGCPoolManager = new AptValueGC_PoolManager(0, 0);
}

void AptAllocatorShutdown()
{
    if (gpGCPoolManager->mnItemsAllocated || gpGCPoolManager->GetFirstOutsideAllocation())
    {
        for (AptValue* pCurrent = gpGCPoolManager->GetFirstAptValue(); pCurrent;
             pCurrent = gpGCPoolManager->GetNextAptValue(pCurrent))
        {
        }
    }

    delete gpNonGCPoolManager;
    delete gpGCPoolManager;
}

void AptInitializeGC() { AptGC::Initialize(); }

void CleanAllNativeFunctions()
{
    AptArray::CleanNativeFunctions();
    AptDate::CleanNativeFunctions();
    AptMathObj::CleanNativeFunctions();
    AptKey::CleanNativeFunctions();
    AptLoadVars::CleanNativeFunctions();
    AptSound::CleanNativeFunctions();
    AptScriptColour::CleanNativeFunctions();
    AptXml::CleanNativeFunctions();
    AptXmlNode::CleanNativeFunctions();
    AptCharacterInst::CleanNativeFunctions();
    AptString::CleanNativeFunctions();
    AptError::CleanNativeFunctions();
}

void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> f, void* pData, void* pConstTable, void* pUserData)
{ gpLoader->CompleteLoad(f, pData, pConstTable, pUserData); }

AptCIH* _AptGetAnimationAtLevel(int nLevel)
{
    if (!gpPool || !gpPool->displayList.pState)
    {
        return NULL;
    }

    for (AptCIH* pCur = gpPool->displayList.pState->pHead; pCur; pCur = pCur->pNext)
    {
        if (pCur->nDepth == nLevel)
        {
            return pCur;
        }
    }

    AptCIH* pNewLevel = new AptCIH(AptVFT_CharacterLevelInst, NULL);
    pNewLevel->setGCRoot(1);
    gpPool->displayList.pState->insert(nLevel, pNewLevel);
    return pNewLevel;
}

void AptGetAnimationSize(int* pnWidth, int* pnHeight)
{
    if (!gpPool)
    {
        return;
    }
    if (!gpPool->displayList.pState)
    {
        return;
    }

    if (gpPool->displayList.pState->pHead->pNext && gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
    {
        AptCharacterAnimationInst* pSprInst = gpPool->displayList.pState->pHead->pNext->getAnimationInst();
        if (pnWidth)
        {
            *pnWidth = pSprInst->pCharacter->animation.nWidth;
        }
        if (pnHeight)
        {
            *pnHeight = pSprInst->pCharacter->animation.nHeight;
        }
    }
    else
    {
        if (pnWidth)
        {
            *pnWidth = 0;
        }
        if (pnHeight)
        {
            *pnHeight = 0;
        }
    }
}

void AptSetValidFocusButton() { gpPool->setValidFocusButton(); }

void AptLoadAnimation(const char* szBaseName, const char* szTarget)
{
    EAStringC sTarget(szTarget);
    gbBackgroundColorSet = false;
    gpLinker->Load(EAStringC(szBaseName), sTarget);
}

void AptPreloadAnimation(const char* szBaseName) { gpLoader->Load(EAStringC(szBaseName)); }

void AptCancelPreloadedAnimation(const char* szBaseName) { gpLoader->CancelPreloadedAnimation(EAStringC(szBaseName)); }

AptValue* AptFindAnimation(const char* szTarget)
{
    EAStringC sTarget(szTarget);
    AptValue* pTarget =
        gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &sTarget, true, true, false);
}

static void _addScreenGrabToSavedInputs()
{
    if (!gbSavedInputsEnabled)
    {
        return;
    }

    char szBuf[16];
    sprintf(szBuf, "%06d", gnCurTick);
    gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);

    AptSavedInputRecordInput inputRecord;
    inputRecord.nTick = gnCurTick;
    inputRecord.nInput = AptSavedInputMarker_ScreenGrab;
    gAptFuncs.pfnDebugAddSavedInput(&inputRecord, sizeof(AptSavedInputRecord) + 1);
}

static int _tick(unsigned int nDeltaTime)
{
    int bAdvancedFrame = 0;
    if (!gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
    {
        return 0;
    }

    AptCharacterAnimationInst* pAnimInst = gpPool->displayList.pState->pHead->pNext->getAnimationInst();
    unsigned int nMillisecondsPerFrame = pAnimInst->pCharacter->animation.nMillisecondsPerFrame;
    nDeltaTime += pAnimInst->nLeftoverTime;

    while (nDeltaTime >= nMillisecondsPerFrame)
    {
        gpPool->tickIntervalTimers(nMillisecondsPerFrame);
        gpPool->displayList.tick();
        gpPool->runActions();
        gpPool->ProcessInputs();
        gpLinker->Update();

        nDeltaTime -= nMillisecondsPerFrame;
        gnCurTick += nMillisecondsPerFrame;
        bAdvancedFrame = 1;

        if (!gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
        {
            return 1;
        }
        if (gbSavedInputsEnabled)
        {
            break;
        }
    }

    if (gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
    {
        AptCharacterAnimationInst* pAnimInst = gpPool->displayList.pState->pHead->pNext->getAnimationInst();
        pAnimInst->nLeftoverTime = nDeltaTime;
    }

    return bAdvancedFrame;
}

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#define APT_READ_UINT(pData) ((pData)[0] | ((pData)[1] << 8) | ((pData)[2] << 16) | ((pData)[3] << 24))
#else
#define APT_READ_UINT(pData) (*(unsigned int*)(pData))
#endif

static void _playbackSavedInputs(unsigned int)
{
    unsigned int nTargetTime = gSIPlayback.nCurTick + 1;
    while (gSIPlayback.pSavedInputs)
    {
        if (gSIPlayback.nCurTick == nTargetTime)
        {
            break;
        }

        if (gpSavedInputCheckpoints->CanContinueSavedInputs())
        {
            while (APT_READ_UINT(gSIPlayback.pCurSavedInput) <= gSIPlayback.nCurTick)
            {
                gSIPlayback.pCurSavedInput += sizeof(unsigned int);
                switch (*gSIPlayback.pCurSavedInput & kAptInputKindMask)
                {
                    case kAptInputKindUnknown0:
                    case kAptInputKindButton:
                    {
                        unsigned int nInput = APT_READ_UINT(gSIPlayback.pCurSavedInput);
                        gSIPlayback.pCurSavedInput += sizeof(nInput);
                        gpPool->addInput(nInput);
                        break;
                    }

                    case kAptInputKindCheckpoint:
                    {
                        char* szName = (char*)++gSIPlayback.pCurSavedInput;
                        gSIPlayback.pCurSavedInput += strlen(szName) + 1;
                        gpSavedInputCheckpoints->Checkpoint(EAStringC(szName));
                        break;
                    }

                    case kAptInputKindCommand:
                        // POTENTIAL RETAIL BUG: the mask leaves no custom messages
                        switch (*gSIPlayback.pCurSavedInput & kAptInputKindMask)
                        {
                            case AptSavedInputMarker_ScreenGrab:
                                gSIPlayback.pCurSavedInput++;
                                if (!gbSavedInputsEnabled)
                                {
                                    char szBuf[16];
                                    sprintf(szBuf, "%06d", gSIPlayback.nCurTick);
                                    gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);
                                }
                                break;

                            case AptSavedInputMarker_CustomMessage:
                            {
                                gSIPlayback.pCurSavedInput += 2;
                                unsigned int nCustomMessageBytes = *(unsigned short*)gSIPlayback.pCurSavedInput;
                                gSIPlayback.pCurSavedInput += 2;

                                if (gAptFuncs.pfnCustomSavedInputHandler)
                                {
                                    gAptFuncs.pfnCustomSavedInputHandler(gSIPlayback.pCurSavedInput,
                                                                         nCustomMessageBytes);
                                }

                                gSIPlayback.pCurSavedInput += nCustomMessageBytes;
                                break;
                            }
                        }
                        break;
                }
            }
        }

        if (gSIPlayback.pCurSavedInput - gSIPlayback.pSavedInputs >= gSIPlayback.nInputFileSize)
        {
            gSIPlayback.pSavedInputs = NULL;
            gSIPlayback.pCurSavedInput = NULL;
            if (gbSavedInputsEnabled)
            {
                gbSavedInputsEnabled = 0;
            }
            break;
        }

        int bCorrectAnimsLoaded = gpSavedInputCheckpoints->CanContinueSavedInputs();
        if (bCorrectAnimsLoaded && gpPool->displayList.pState->pHead->pNext &&
            gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
        {
            if (_tick(1))
            {
                _addScreenGrabToSavedInputs();
            }

            gSIPlayback.nCurTick++;
        }
        else
        {
            gpLinker->Update();
            break;
        }
    }
}

static void _AptInternalUpdate(unsigned int nDeltaTime)
{
    static const int kMaxLoadedFiles = 96;
    AptSharedPtr<AptFile> aLoadedFiles[kMaxLoadedFiles];
    gpLoader->GetFileVector(aLoadedFiles, kMaxLoadedFiles);

    if (gSIPlayback.pSavedInputs)
    {
        _playbackSavedInputs(nDeltaTime);
    }
    else if (gpPool->displayList.pState->pHead->pNext &&
             gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
    {
        if (_tick(nDeltaTime))
        {
            _addScreenGrabToSavedInputs();
        }
    }
    else
    {
        gpLinker->Update();
        gpPool->nQueuedInputs = 0;
    }

    gpValuesToRelease->ReleaseValues();
    if (gbGarbageCollectThisFrame)
    {
        AptGC::CleanUnreachable();
        gbGarbageCollectThisFrame = false;
    }
}

static void _AptInternalRender()
{
    if (!gpPool)
    {
        return;
    }

    gpPool->clearBIL();
    AptMath::ClipStackPushUnit();
    gpPool->displayList.render(gpRenderingContext, AptMaskRenderOperation_None);
    AptMath::ClipStackPop();
}

void AptUpdate(unsigned int nDeltaTime)
{
    if (gAptOptFlags & AptOptFlag_FastStack)
    {
        AptFastStack::Begin(2, kScratchpadSize);
    }

    _AptInternalUpdate(nDeltaTime);

    if (AptFastStack::IsActive())
    {
        AptFastStack::End();
    }
}

void AptRender() { _AptInternalRender(); }

void AptAddToInputQueue(AptInputType eInput, AptInputState eState, AptInputController eController)
{
    if (bInitialized && !gSIPlayback.pSavedInputs && gpPool)
    {
        gpPool->addInput(eInput, eState, eController);
    }
}

void AptSetInternalVariable(const char* szName, const char* szValue)
{
    AptString* pValue = AptString::Create();
    pValue->AddRef(APT_SOURCE_LOCATION(__LINE__));
    pValue->cpy(szValue);

    EAStringC strName(szName);
    gAptActionInterpreter.setVariable(_AptGetAnimationAtLevel(0), NULL, &strName, pValue, true, true, false);
    pValue->Release(APT_SOURCE_LOCATION(__LINE__));
}

void AptGetInternalVariable(const char* szName, char* szValue)
{
    EAStringC strName(szName);
    AptValue* pValue = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strName, true, true, false);
    pValue->AddRef(APT_SOURCE_LOCATION(__LINE__));
    pValue->toString(szValue);
    pValue->Release(APT_SOURCE_LOCATION(__LINE__));
}

void AptCallFunction(const char* szName, char* szReturnValue, const char* szObject, int nNumParams, ...)
{
    static const int kMaxParams = 32;
    AptString* apStrings[kMaxParams];
    AptValue* pContext;
    int i;
    if (szObject)
    {
        EAStringC strObject(szObject);
        pContext = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strObject, true, true, false);
    }
    else
    {
        pContext = _AptGetAnimationAtLevel(0);
    }

    va_list varargs;
    va_start(varargs, nNumParams);
    for (i = 0; i < nNumParams; i++)
    {
        apStrings[i] = AptString::Create();
        apStrings[i]->cpy(va_arg(varargs, char*));
    }
    for (i = nNumParams - 1; i >= 0; i--)
    {
        gAptActionInterpreter.stackPush(apStrings[i]);
    }

    EAStringC strName(szName);
    AptValue* pFuncValue = gAptActionInterpreter.getVariable(pContext, NULL, &strName, true, true, false);
    void* pFuncState = AptScriptFunctionBase::PushStaticData();
    gAptActionInterpreter.callFunction(pContext, pFuncValue, nNumParams);
    AptScriptFunctionBase::PopStaticData(pFuncState);

    if (szReturnValue)
    {
        AptValue* pVal = gAptActionInterpreter.stackAt(0);
        pVal->toString(szReturnValue);
    }

    gAptActionInterpreter.stackPop();
}

bool AptIsFunctionDefined(const char* szName)
{
    EAStringC strName(szName);
    AptValue* pFuncValue =
        gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strName, true, true, false);
    return !pFuncValue->isUndefined();
}

bool AptDebugAddSavedInput(const void* pData, int nSize)
{
    if (!gbSavedInputsEnabled || !gAptFuncs.pfnDebugAddSavedInput)
    {
        return false;
    }

    gAptFuncs.pfnDebugAddSavedInput((AptSavedInputRecord*)pData, nSize);
    return true;
}

void AptClearButtonInstances() { gpPool->clearBIL(); }

void AptResetTime()
{
    gbBackgroundColorSet = false;
    gnCurTick = 0;
}

void AptDebugPlaySavedInputs(AptSavedInputRecord* pSavedInputs, int nSize)
{
    gSIPlayback.pSavedInputs = (unsigned char*)pSavedInputs;
    gSIPlayback.pCurSavedInput = (unsigned char*)pSavedInputs;
    gSIPlayback.nInputFileSize = nSize;
    gSIPlayback.nCurTick = 0;
}

void AptDebugSetLoopSavedInputs(bool bLoop) { bLoopSavedInputs = bLoop; }

#if defined(EA_PLATFORM_PS2)
float Apt_atoff(const char* sz)
{
    static const float aNegativePowersOfTen[] = { 1e-1f,  1e-2f,  1e-3f,  1e-4f,  1e-5f,  1e-6f,  1e-7f,  1e-8f, 1e-9f,
                                                  1e-10f, 1e-11f, 1e-12f, 1e-13f, 1e-14f, 1e-15f, 1e-16f, 1e-17f };

    while (isspace(*sz))
    {
        sz++;
    }

    bool bPositive = true;
    char c = *sz;
    if (c == '+')
    {
        sz++;
    }
    else if (c == '-')
    {
        sz++;
        bPositive = false;
    }

    float fValue = 0.0f;
    for (c = *sz; isdigit(c); c = *sz)
    {
        fValue = fValue * 10.0f + (c - '0');
        sz++;
    }

    if (*sz == '.')
    {
        sz++;
        const float* pPower = aNegativePowersOfTen;
        float fPower = *pPower;
        c = *sz;
        while (isdigit(c) && pPower < aNegativePowersOfTen + EAArrayCount(aNegativePowersOfTen))
        {
            fValue += fPower * (c - '0');
            sz++;
            c = *sz;
            fPower = *++pPower;
        }
    }

    while (isdigit(*sz))
    {
        sz++;
    }

    if (tolower(*sz) == 'e')
    {
        sz++;
        int nSign = 1;
        c = *sz;
        if (!isdigit(c))
        {
            if (c == '-')
            {
                nSign = -1;
            }
            sz++;
        }

        int nExponent = 0;
        for (c = *sz; isdigit(c); c = *sz)
        {
            nExponent = nExponent * 10 + (c - '0');
            sz++;
        }

        if (nSign == -1)
        {
            nExponent = -nExponent;
            nSign = 1;
        }

        while (nExponent < 0)
        {
            fValue *= 0.1f;
            nExponent++;
        }

        while (nExponent > 0)
        {
            fValue *= 10.0f;
            nExponent--;
        }
    }

    return bPositive ? fValue : -fValue;
}
#else
float Apt_atoff(const char* sz) { return atof(sz); }
#endif

void AptSetXMLImplementor(IAptXmlImpl* pImpl)
{
    if (pImpl)
    {
        gpAptXmlImpl = pImpl;
    }
}

void AptFlushInputQueue()
{
    if (!gSIPlayback.pSavedInputs && gpPool)
    {
        gpPool->nQueuedInputs = 0;
    }
}

void AptGetMemoryUsage(AptVirtualFunctionTable_Indices eType, int* pnValues, int* pnBytes)
{
    *pnValues = 0;
    *pnBytes = 0;
    for (AptValue* pCurrent = gpGCPoolManager->GetFirstAptValue(); pCurrent;
         pCurrent = gpGCPoolManager->GetNextAptValue(pCurrent))
    {
        if (pCurrent->getVtblIndex() == eType)
        {
            (*pnValues)++;
            *pnBytes += AptGetSizeOfAptValue(pCurrent);
        }
    }
}

void AptEnableGarbageCollection(bool bEnable) { gbGarbageCollectionEnabled = bEnable; }

void AptPartialGarbageCollection() { gbGarbageCollectThisFrame = true; }

void AptSetSwfVersion(int nVersion) { nSwfVersion = nVersion; }

int AptGetSwfVersion() { return nSwfVersion; }

void AptUpdateZombieVector(bool bClean)
{
    if (!gpZombieVector)
    {
        return;
    }

    AptCIH* pCIH;
    int nNumVals = gpZombieVector->GetNumValues();
    for (int i = nNumVals - 1; i >= 0; i--)
    {
        if (gpZombieVector->GetNumValues() <= i)
        {
            break;
        }

        pCIH = gpZombieVector->GetAt(i)->c_cih(true);
        if (pCIH->getZombieState() != AptZombieState_Zombie || (!bClean && pCIH->getZombieCount() != 0))
        {
            continue;
        }

        AptCharacterAnimationInst* pAnimation = pCIH->getAnimationInst();
        gpZombieVector->RemoveAt(i);
        pCIH->setZombieSate(AptZombieState_None);
        pAnimation->pFile.Get()->setState(AptFile::Resolved);
        pAnimation->pFile = AptSharedPtr<AptFile>(NULL);

        pCIH->setGCRoot(0);
        pCIH->pData->PreDestroy();
        pCIH->pData->DestroyGCPointers();
        SAFE_DELETE(pCIH->pData);
        AptPartialGarbageCollection();
    }
}

void AptRegisterGlobalReferences()
{
    gpPool->RegisterReferences();
    if (gpObjRegistrationHash)
    {
        gpObjRegistrationHash->RegisterReferences(NULL);
    }
}

void AptUnRegisterExtension(AptExtObject* pExtension)
{
    for (AptHashItem* pItem = gpGlobalExtensionObject->GetFirstItem(); pItem;
         pItem = gpGlobalExtensionObject->GetNextItem(pItem))
    {
        if (pItem->mValue == pExtension)
        {
            gpGlobalExtensionObject->GetNativeHashVirtual()->Unset(&pItem->Key);
            break;
        }
    }

    pExtension->Release(APT_SOURCE_LOCATION(__LINE__));
}

void AptUnRegisterExtension(const char* szName)
{
    EAStringC strName(szName);
    AptValue* pExtension = gpGlobalExtensionObject->Lookup(&strName);
    if (!pExtension)
    {
        return;
    }

    pExtension->Release(APT_SOURCE_LOCATION(__LINE__));
    gpGlobalExtensionObject->GetNativeHashVirtual()->Unset(&strName);
}

void AptGetValueAddress(const AptValue* pValue, char* szAddress)
{
    if (pValue->isCIH(false))
    {
        sprintf(szAddress, "0x%X", (unsigned int)pValue);
    }
}

char* AptValueToString(const AptValue* pValue, char* szValue)
{
    szValue[0] = 0;
    if (pValue)
    {
        pValue->toString(szValue);
    }

    return szValue;
}

int AptValueToInteger(const AptValue* pValue) { return pValue->toInteger(); }

float AptValueToFloat(const AptValue* pValue) { return pValue->toFloat(); }

bool AptValueToBool(const AptValue* pValue) { return pValue->toBool(); }

const unsigned char AptValueSizesByVType[AptVFT_NumVFTs] = { 0,   4,   0,   12,  16,  16,  16,  16,  16, 40, 0,  12,
                                                             100, 100, 100, 100, 100, 100, 100, 100, 36, 48, 48, 36,
                                                             36,  36,  40,  36,  36,  104, 36,  36,  44, 44, 40, 40,
                                                             68,  20,  36,  36,  0,   44,  40,  56,  56, 72, 100 };

unsigned int AptGetSizeOfAptValue(const AptValue* pValue)
{
    AptVirtualFunctionTable_Indices eType = pValue->getVtblIndex();
    if (eType == AptVFT_Extension)
    {
        return ((const AptExtObject*)pValue)->GetSize();
    }
    return AptValueSizesByVType[eType];
}

void* AptNonGCAllocSaveSize(size_t size)
{
    unsigned int* x = (unsigned int*)gpNonGCPoolManager->Allocate(size + sizeof(unsigned int));
    *x = size;
    return x + 1;
}

void AptNonGCFreeSavedSize(void* p)
{
    unsigned int* x = (unsigned int*)p;
    --x;
    gpNonGCPoolManager->Deallocate(x, *x + sizeof(unsigned int));
}
