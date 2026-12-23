#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptValue** AptScriptFunctionBase::spRegBlockBase = NULL;
AptValue** AptScriptFunctionBase::spRegBlockCurrentFrameBase = NULL;
int AptScriptFunctionBase::snRegBlockCurrentFrameCount = 0;
int AptScriptFunctionBase::snRegisterBlockSize = 0;
AptFrameStack* AptScriptFunctionBase::spFrameStack = NULL;
const int AptScriptFunctionBase::MAX_REGISTERS_IN_FUNCTION = 256;

void AptScriptFunctionBase::InitializeStaticData(const AptInitParmsT& aptInitParms)
{
    snRegisterBlockSize = aptInitParms.iRegArraySize;
    spRegBlockBase = new AptValue*[snRegisterBlockSize];
    spRegBlockCurrentFrameBase = spRegBlockBase;
    for (int i = 0; i < snRegisterBlockSize; i++)
    {
        spRegBlockBase[i] = gpUndefinedValue;
    }
    snRegBlockCurrentFrameCount = 0;
}

void AptScriptFunctionBase::ShutdownStaticData()
{
    SAFE_DELETE_ARR(spRegBlockBase);
    spRegBlockCurrentFrameBase = NULL;
}

void* AptScriptFunctionBase::PushStaticData()
{
    AptValue** pSaveBase = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;
    return pSaveBase;
}

void AptScriptFunctionBase::PopStaticData(void* pPushValue)
{
    AptValue** pSaveBase = (AptValue**)pPushValue;
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++)
    {
        AptValue* pValue = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        pValue->Release(APT_SOURCE_LOCATION(206));
    }
    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - pSaveBase;
    spRegBlockCurrentFrameBase = pSaveBase;
}

AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType,
                                             AptScriptFunctionBase* pCreatorFunction,
                                             AptCIH* pCurCIH,
                                             bool bNeedsPrototype)
    : AptObject(eType, AptNativeHash::DEFAULT_SIZE)
{
    mpCIH = pCurCIH;
    mpParentAnim = NULL;
    mpCreatorScope = NULL;
    mnFrameStackReserve = 0;

    if (pCreatorFunction)
    {
        pCreatorFunction->CreatingNestedFunction();
        mpCreatorScope = spFrameStack;
        if (mpCreatorScope)
        {
            mpCreatorScope->AddRef(APT_SOURCE_LOCATION(250));
        }
    }

    if (pCurCIH->isCIH(false))
    {
        mpParentAnim = mpCIH->getRootAnimation();
    }
    else
    {
        mpParentAnim = _AptGetAnimationAtLevel(0);
    }

    mpCIH->AddRef(APT_SOURCE_LOCATION(259));
    mpParentAnim->AddRef(APT_SOURCE_LOCATION(260));
    mpParentAnim->incZombieCount();

    if (bNeedsPrototype)
    {
        AptPrototype* pPrototype = new AptPrototype;
        mNativeHash.SetPrototype(pPrototype);
        pPrototype->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    }
}

AptScriptFunctionBase::AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType,
                                             AptScriptFunctionBase* pOrigFunc,
                                             AptCIH* pCurCIH)
    : AptObject(eType, AptNativeHash::DEFAULT_SIZE)
{
    mpCIH = pCurCIH;
    mpParentAnim = NULL;
    mnFrameStackReserve = 0;
    mpCreatorScope = pOrigFunc->mpCreatorScope;

    if (pCurCIH->isCIH(false))
    {
        mpParentAnim = mpCIH->getRootAnimation();
    }
    else
    {
        mpParentAnim = _AptGetAnimationAtLevel(0);
    }

    if (mpCreatorScope)
    {
        mpCreatorScope->AddRef(APT_SOURCE_LOCATION(317));
    }

    mpCIH->AddRef(APT_SOURCE_LOCATION(318));
    mpParentAnim->AddRef(APT_SOURCE_LOCATION(319));
    mpParentAnim->incZombieCount();

    AptValue* pTemp = pOrigFunc->mNativeHash.GetPrototype();
    mNativeHash.SetPrototype(pTemp);
    pTemp = pOrigFunc->mNativeHash.Get__Proto__();
    mNativeHash.Set__Proto__(pTemp);
}

AptScriptFunctionBase::~AptScriptFunctionBase() {}

AptScriptFunction1::AptScriptFunction1(AptScriptFunctionBase* pCreatorFunction,
                                       const AptAction_DefineFunction* _pFunction,
                                       AptCIH* pCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction1, pCreatorFunction, pCIH, true)
{ mpFunction = _pFunction; }

AptScriptFunction1::AptScriptFunction1(AptScriptFunction1* pOrigFunc, AptCIH* pCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction1, pOrigFunc, pCIH)
{ mpFunction = pOrigFunc->mpFunction; }

AptScriptFunction2::AptScriptFunction2(AptScriptFunctionBase* pCreatorFunction,
                                       const AptAction_DefineFunction2* _pFunction,
                                       AptCIH* pCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction2, pCreatorFunction, pCIH, true)
{ mpFunction = _pFunction; }

AptScriptFunction2::AptScriptFunction2(AptScriptFunction2* pOrigFunc, AptCIH* pCIH)
    : AptScriptFunctionBase(AptVFT_ScriptFunction2, pOrigFunc, pCIH)
{ mpFunction = pOrigFunc->mpFunction; }

AptScriptFunction1::~AptScriptFunction1() {}

AptScriptFunction2::~AptScriptFunction2() {}

void AptScriptFunctionBase::PreDestroy() {}

void AptScriptFunctionBase::RegisterReferences() const
{
    AptObject::RegisterReferences();
    if (mpCreatorScope)
    {
        AptValue::sReferenceRegistrationCb(this, mpCreatorScope, "ParentScope");
    }
    if (mpCIH)
    {
        AptValue::sReferenceRegistrationCb(this, mpCIH, "CIH");
    }
    if (mpParentAnim)
    {
        AptValue::sReferenceRegistrationCb(this, mpParentAnim, "ParentAnim");
    }
}

void AptScriptFunctionBase::DestroyGCPointers()
{
    if (mpCreatorScope)
    {
        mpCreatorScope->Release(APT_SOURCE_LOCATION(574));
    }
    mpCreatorScope = NULL;
    mpCIH->Release(APT_SOURCE_LOCATION(576));
    mpCIH = NULL;
    mpParentAnim->decZombieCount();
    mpParentAnim->Release(APT_SOURCE_LOCATION(590));
    mpParentAnim = NULL;
    AptObject::DestroyGCPointers();
}

void AptScriptFunctionBase::SetupBeforeExecution(AptScriptFunctionState* pState, AptValue*)
{
    pState->mpFrameStack = spFrameStack;
    spFrameStack = NULL;
}

void AptScriptFunctionBase::CleanupAfterExecution(AptScriptFunctionState* pState)
{
    if (spFrameStack)
    {
        mnFrameStackReserve = spFrameStack->GetNativeHashVirtual()->GetHashSize();
        spFrameStack->Release(APT_SOURCE_LOCATION(656));
    }

    spFrameStack = pState->mpFrameStack;
}

AptValue* AptScriptFunctionBase::GetRegisterValue(int nIndex) { return spRegBlockCurrentFrameBase[nIndex]; }

void AptScriptFunctionBase::SetRegisterValue(int nIndex, AptValue* pValue)
{
    if (nIndex + 1 > snRegBlockCurrentFrameCount)
    {
        snRegBlockCurrentFrameCount = nIndex + 1;
    }
    AptValue* pOldValue = spRegBlockCurrentFrameBase[nIndex];
    spRegBlockCurrentFrameBase[nIndex] = pValue;
    pValue->AddRef(APT_SOURCE_LOCATION(729));
    pOldValue->Release(APT_SOURCE_LOCATION(730));
}

void AptScriptFunction2::SetupBeforeExecution(AptScriptFunctionState* pState, AptValue* pContext)
{
    AptValue* pTemp;
    AptScriptFunctionBase::SetupBeforeExecution(pState, pContext);
    int nStartReg = 1;

    pState->mpRegBlockPreviousFrameBase = spRegBlockCurrentFrameBase;
    spRegBlockCurrentFrameBase += snRegBlockCurrentFrameCount;
    snRegBlockCurrentFrameCount = 0;

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadThis))
    {
        SetRegisterValue(nStartReg++, mpCIH->findChild(StringPool::GetString(SC_this), NULL));
    }

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadArguments))
    {
        SetRegisterValue(nStartReg++, gpUndefinedValue);
    }

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadSuper))
    {
        pTemp = pContext->findChild(StringPool::GetString(SC_super), NULL);
        if (!pTemp || !pTemp->getIsDefined())
        {
            pTemp = mpCIH->findChild(StringPool::GetString(SC_super), NULL);
        }

        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadRoot))
    {
        EAStringC pTmpStr("_root");
        pTemp = mpCIH->findChild(&pTmpStr, NULL);
        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadParent))
    {
        EAStringC pTmpStr("_parent");
        pTemp = mpCIH->findChild(&pTmpStr, NULL);
        if (!pTemp)
        {
            pTemp = gpUndefinedValue;
        }

        SetRegisterValue(nStartReg++, pTemp);
    }

    if (mpFunction->getDF2Flag(AptDefinefunction2FlagsType_PreloadGlobal))
    {
        SetRegisterValue(nStartReg, gpGlobalGlobalObject);
    }
}

void AptScriptFunction2::CleanupAfterExecution(AptScriptFunctionState* pState)
{
    AptScriptFunctionBase::CleanupAfterExecution(pState);
    for (int i = 0; i < snRegBlockCurrentFrameCount; i++)
    {
        AptValue* pValue = spRegBlockCurrentFrameBase[i];
        spRegBlockCurrentFrameBase[i] = gpUndefinedValue;
        pValue->Release(APT_SOURCE_LOCATION(857));
    }

    snRegBlockCurrentFrameCount = spRegBlockCurrentFrameBase - pState->mpRegBlockPreviousFrameBase;
    spRegBlockCurrentFrameBase = pState->mpRegBlockPreviousFrameBase;
}

AptScriptFunctionByteCodeBlock::AptScriptFunctionByteCodeBlock(const unsigned char* pBytecodeBase,
                                                               int blockSize,
                                                               AptConstantPool constantPool,
                                                               const char* pName,
                                                               AptCIH* pCIH,
                                                               AptScriptFunctionBase* pCreator)
    : AptScriptFunctionBase(AptVFT_ScriptFunctionByteCodeBlock, pCreator, pCIH, false)
    , mpByteCodeBase(pBytecodeBase)
    , mnByteCodeSize(blockSize)
    , mpName(pName)
    , mConstantPool(constantPool)
{
}
