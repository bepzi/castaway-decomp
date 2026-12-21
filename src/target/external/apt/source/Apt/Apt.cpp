#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/ea/string/basic_string.h"
#include "target/external/apt/source/Apt/_AptVector.h"
#include "target/external/apt/source/Apt/_AptLoad.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/CommonSense/SingleList/SingleList.h"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/include/apt/AptValueGCAllocator.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/ea/string/default_policy.h"
#include "target/external/apt/include/apt/AptStd/AptMath.h"
#include "target/external/apt/source/Apt/AptFastStack.h"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/_AptBasePtrStack.h"
#include "target/external/apt/source/Apt/AptObject/AptGlobalExtensionObject.inl"
#include "target/external/apt/include/apt/AptExtObject.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"

#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/game/aptauxpceorgl.h"
#include "target/external/apt/source/Apt/AptGC.h"

#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include <stdio.h>
#include <stdarg.h>
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include <stdlib.h>
#include "target/external/apt/source/Apt/AptObject/AptScriptColour.h"
#include "target/external/apt/source/Apt/AptObject/AptXml.h"
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/string/EAString.inl"


void AptInitializeGC();
void CleanAllNativeFunctions();


extern const unsigned char AptValueSizesByVType[AptVFT_NumVFTs] = {
    0,  4,  0,  12, 16, 16,  16, 16, 16, 40, 0,  12, 100, 100, 100, 100, 100, 100, 100, 100, 36, 48, 48, 36,
    36, 36, 40, 36, 36, 104, 36, 36, 44, 44, 40, 40, 68,  20,  36,  36,  0,   44,  40,  56,  56, 72, 100
};
AptUserFunctions gAptFuncs;
unsigned int gNullInput;
static int bInitialized;
int gbSavedInputsEnabled;
unsigned int gnCurTick;
bool gbGarbageCollectThisFrame;
AptValueVector* gpValuesToRelease;
EAStringC gstrTempString;
AptInitParmsT gAptInitParms;
SavedInputPlayback gSIPlayback;
bool bPrintZombieReferences = true;
bool gbBackgroundColorSet;
DOGMA_PoolManager* gpNonGCPoolManager;
AptValueGC_PoolManager* gpGCPoolManager;
AptValueVector* gpZombieVector;
unsigned long gAptOptFlags;
bool bDefaultMouseWheel;
AptAnimationPoolData* gpPool;
AptLoader* gpLoader;
AptLinker* gpLinker;
AptSavedInputCheckpoints* gpSavedInputCheckpoints;
IAptXmlImpl* gpAptXmlImpl;
static int nSwfVersion;

static void _passthruToMemFree(void* p, size_t) { gAptFuncs.pfnMemFree(p); }

void _profileInit() {}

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

AptDisplayListState* AptCreateDisplayListState()
{
    gpLinker->~AptLinker();
    gpSavedInputCheckpoints->~AptSavedInputCheckpoints();
    return new AptDisplayListState;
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

int AptGetFileState(const AptSharedPtr<AptFile>& f) { return f->GetState(); }

bool AptIsFileValid(const AptSharedPtr<AptFile>& f) { return f != 0; }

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
    if (gpPool)
    {
        if (gpPool->displayList.pState)
        {
            if (gpPool->displayList.pState->pHead->pNext &&
                gpPool->displayList.pState->pHead->pNext->isAnimationInst(false))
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
    }
}

void AptSetValidFocusButton() { gpPool->setValidFocusButton(); }

void AptLoadAnimation(const char* szBaseName, const char* szTarget)
{
    EAStringC sTarget(szTarget);
    gbBackgroundColorSet = false;
    gpLinker->Load(EAStringC(szBaseName), sTarget);
}

static void _addScreenGrabToSavedInputs()
{
    if (gbSavedInputsEnabled)
    {
        char szBuf[16];
        sprintf(szBuf, "%06d", gnCurTick);
        gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);
        AptSavedInputRecordInput inputRecord;
        inputRecord.nTick = gnCurTick;
        inputRecord.nInput = 3;
        gAptFuncs.pfnDebugAddSavedInput(&inputRecord, 5);
    }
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
        bAdvancedFrame = 1;
        gnCurTick += nMillisecondsPerFrame;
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
            while (*(unsigned int*)gSIPlayback.pCurSavedInput <= gSIPlayback.nCurTick)
            {
                gSIPlayback.pCurSavedInput += 4;
                switch (*gSIPlayback.pCurSavedInput & 3)
                {
                    case 0:
                    case 1:
                    {
                        unsigned int nInput = *(unsigned int*)gSIPlayback.pCurSavedInput;
                        gSIPlayback.pCurSavedInput += 4;
                        gpPool->addInput(nInput);
                        break;
                    }
                    case 2:
                    {
                        char* szName = (char*)++gSIPlayback.pCurSavedInput;
                        gSIPlayback.pCurSavedInput += strlen(szName) + 1;
                        gpSavedInputCheckpoints->Checkpoint(EAStringC(szName));
                        break;
                    }
                    case 3:
                        switch (*gSIPlayback.pCurSavedInput & 3)
                        {
                            case 3:
                                gSIPlayback.pCurSavedInput++;
                                if (!gbSavedInputsEnabled)
                                {
                                    char szBuf[16];
                                    sprintf(szBuf, "%06d", gSIPlayback.nCurTick);
                                    gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);
                                }
                                break;
                            case 7:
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
    AptSharedPtr<AptFile> aLoadedFiles[96];
    gpLoader->GetFileVector(aLoadedFiles, 96);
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
    if (gpPool)
    {
        gpPool->clearBIL();
        AptMath::ClipStackPushUnit();
        gpPool->displayList.render(gpRenderingContext, AptMaskRenderOperation_None);
        AptMath::ClipStackPop();
    }
}

void AptUpdate(unsigned int nDeltaTime)
{
    if (gAptOptFlags & AptOptFlag_FastStack)
    {
        AptFastStack::Begin(2, 0x4000);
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

AptString* AptCreateString(const char* sz)
{
    AptString* pString = AptString::Create();
    pString->cpy(sz);
    return pString;
}

void AptCallFunction(const char* szName, char* szReturnValue, const char* szObject, int nNumParams, ...)
{
    AptString* apStrings[32];
    AptValue* pContext;
    if (szObject)
    {
        EAStringC strObject(szObject);
        pContext = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strObject, 1, 1, 0);
    }
    else
    {
        pContext = _AptGetAnimationAtLevel(0);
    }
    va_list varargs;
    va_start(varargs, nNumParams);
    int i;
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
    AptValue* pFuncValue = gAptActionInterpreter.getVariable(pContext, NULL, &strName, 1, 1, 0);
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

void AptDebugPlaySavedInputs(AptSavedInputRecord* pSavedInputs, int nSize)
{
    gSIPlayback.pSavedInputs = (unsigned char*)pSavedInputs;
    gSIPlayback.pCurSavedInput = (unsigned char*)pSavedInputs;
    gSIPlayback.nInputFileSize = nSize;
    gSIPlayback.nCurTick = 0;
}

float Apt_atoff(const char* sz) { return atof(sz); }

void AptSetXMLImplementor(IAptXmlImpl* pImpl)
{
    if (pImpl)
    {
        gpAptXmlImpl = pImpl;
    }
}

void AptFlushInputQueue()
{
    if (!gSIPlayback.pSavedInputs)
    {
        if (gpPool)
        {
            gpPool->nQueuedInputs = 0;
        }
    }
}

void AptPartialGarbageCollection() { gbGarbageCollectThisFrame = true; }

void AptSetSwfVersion(int nVersion) { nSwfVersion = nVersion; }

int AptGetSwfVersion() { return nSwfVersion; }

void AptUpdateZombieVector(bool bClean)
{
    if (gpZombieVector)
    {
        AptCIH* pCIH;
        int nNumVals = gpZombieVector->GetNumValues();
        for (int i = nNumVals - 1; i >= 0; i--)
        {
            if (gpZombieVector->GetNumValues() <= i)
            {
                break;
            }
            pCIH = gpZombieVector->GetAt(i)->c_cih(true);
            if (pCIH->getZombieState() == 1 && (bClean || pCIH->getZombieCount() == 0))
            {
                AptCharacterAnimationInst* pAnimation = pCIH->getAnimationInst();
                gpZombieVector->RemoveAt(i);
                pCIH->setZombieSate(0);
                pAnimation->pFile.Get()->setState(AptFile::Resolved);
                pAnimation->pFile = AptSharedPtr<AptFile>(NULL);
                pCIH->setGCRoot(0);
                pCIH->pData->PreDestroy();
                pCIH->pData->DestroyGCPointers();
                SAFE_DELETE(pCIH->pData);
                AptPartialGarbageCollection();
            }
        }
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

AptValue* AptLookupGlobalExtension(AptGlobalExtensionObject* pObject, const EAStringC* pKey, AptValue* pValue)
{
    if (pValue->isCIH(false))
    {
        return pValue;
    }
    return pObject->Lookup(pKey);
}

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
    size_t* p = (size_t*)gpNonGCPoolManager->Allocate(size + 4);
    *p = size;
    return p + 1;
}

void AptNonGCFreeSavedSize(void* p)
{
    unsigned int* x = (unsigned int*)p;
    --x;
    gpNonGCPoolManager->Deallocate(x, *x + 4);
}
