#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTSCRIPTFUNCTION_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTSCRIPTFUNCTION_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptFrameStack.h"
#include "target/external/apt/source/Apt/_AptActions.h"
#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"
#include "target/external/apt/source/Apt/AptObject/aptconstantpool.h"
#include "target/external/apt/source/Apt/AptObject/aptaction_definefunction.h"
#include "target/external/apt/source/Apt/aptregisterparam.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

struct AptAction_DefineFunction;
struct AptAction_DefineFunction2;
class AptCIH;
class AptFrameStack;
struct AptInitParmsT;
class AptScriptFunctionBase;
class AptValue;
class EAStringC;

typedef struct _AptScriptFunctionState
{
    friend class AptScriptFunctionBase;
    friend class AptScriptFunction2;

protected:
    AptFrameStack* mpFrameStack;
    AptValue** mpRegBlockPreviousFrameBase;
} AptScriptFunctionState;

class AptScriptFunctionBase : public AptObject
{
public:
    virtual void PreDestroy();
    virtual void DestroyGCPointers();
    virtual void RegisterReferences() const;
    virtual ~AptScriptFunctionBase();
    virtual AptScriptFunctionBase* Duplicate(AptCIH* pCurCIH) = 0;
    virtual const char* GetName() const = 0;
    virtual unsigned int GetNumArguments() = 0;
    virtual const unsigned char* GetByteCodeBase() = 0;
    virtual unsigned int GetByteCodeSize() = 0;
    virtual AptConstantPool GetConstantPool() = 0;
    virtual void SetupBeforeExecution(AptScriptFunctionState* pState, AptValue*);
    virtual void SetArgument(AptValue* pValue, int nIndex) = 0;
    virtual void CleanupAfterExecution(AptScriptFunctionState* pState);

    bool ExistsInLocalScope(EAStringC* pVarName)
    {
        if (!spFrameStack)
        {
            if (mpCreatorScope)
            {
                return mpCreatorScope->ExistsInLocalScope(pVarName);
            }
            return false;
        }
        return spFrameStack->ExistsInLocalScope(pVarName);
    }

    void SetInLocalScope(EAStringC* pVarName, AptValue* pValue)
    {
        if (!spFrameStack)
        {
            CreateFrameStack();
        }
        spFrameStack->SetInLocalScope(pVarName, pValue);
    }

    bool SetWhereExistsInScopeChain(EAStringC* pVarName, AptValue* pValue)
    {
        if (!spFrameStack)
        {
            if (mpCreatorScope)
            {
                return mpCreatorScope->SetWhereExistsInScopeChain(pVarName, pValue);
            }
            return false;
        }
        return spFrameStack->SetWhereExistsInScopeChain(pVarName, pValue);
    }

    AptValue* GetInScopeChain(EAStringC* pVarName)
    {
        if (!spFrameStack)
        {
            if (mpCreatorScope)
            {
                return mpCreatorScope->GetInScopeChain(pVarName);
            }
            return NULL;
        }
        return spFrameStack->GetInScopeChain(pVarName);
    }

    void CreateFrameStack()
    {
        if (mnFrameStackReserve)
        {
            spFrameStack = new AptFrameStack(mpCreatorScope, mnFrameStackReserve);
        }
        else
        {
            spFrameStack = new AptFrameStack(mpCreatorScope);
        }
        spFrameStack->AddRef(APT_SOURCE_LOCATION(214));
    }

    virtual void CreatingNestedFunction()
    {
        if (!spFrameStack)
        {
            CreateFrameStack();
        }
    }

    static void InitializeStaticData(const AptInitParmsT& aptInitParms);
    static void ShutdownStaticData();
    static void* PushStaticData();
    static void PopStaticData(void* pPushValue);

    AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType,
                          AptScriptFunctionBase* pCreatorFunction,
                          AptCIH* pCurCIH,
                          bool bNeedsPrototype);
    AptScriptFunctionBase(AptVirtualFunctionTable_Indices eType, AptScriptFunctionBase* pOrigFunc, AptCIH* pCurCIH);

    static AptValue* GetRegisterValue(int nIndex);
    static void SetRegisterValue(int nIndex, AptValue* pValue);

    AptCIH* mpCIH;
    AptCIH* mpParentAnim;

    static AptValue** spRegBlockBase;
    static int snRegisterBlockSize;
    static AptValue** spRegBlockCurrentFrameBase;
    static int snRegBlockCurrentFrameCount;
    static AptFrameStack* spFrameStack;
    static const int MAX_REGISTERS_IN_FUNCTION;

protected:
    AptFrameStack* mpCreatorScope;
    unsigned short mnFrameStackReserve;
};

class AptScriptFunction1 : public AptScriptFunctionBase
{
public:
    virtual ~AptScriptFunction1();
    virtual const char* GetName() const { return mpFunction->szName; }
    virtual unsigned int GetNumArguments() { return mpFunction->nParams; }
    virtual const unsigned char* GetByteCodeBase() { return (const unsigned char*)(mpFunction + 1); }
    virtual unsigned int GetByteCodeSize() { return mpFunction->nCodeSize; }
    virtual AptConstantPool GetConstantPool() { return mpFunction->constantPool; }

    virtual void SetArgument(AptValue* pValue, int nIndex)
    {
        if (!spFrameStack)
        {
            CreateFrameStack();
        }

        EAStringC strParam(mpFunction->aszParams[nIndex]);
        spFrameStack->SetInLocalScope(&strParam, pValue);
    }

    AptScriptFunction1(AptScriptFunctionBase* pCreatorFunction,
                       const AptAction_DefineFunction* _pFunction,
                       AptCIH* pCIH);
    AptScriptFunction1(AptScriptFunction1* pOrigFunc, AptCIH* pCIH);

    virtual AptScriptFunctionBase* Duplicate(AptCIH* pCurCIH) { return new AptScriptFunction1(this, pCurCIH); }

protected:
    const AptAction_DefineFunction* mpFunction;
};

class AptScriptFunction2 : public AptScriptFunctionBase
{
public:
    virtual ~AptScriptFunction2();
    virtual const char* GetName() const { return mpFunction->szName; }
    virtual unsigned int GetNumArguments() { return mpFunction->nParams; }
    virtual const unsigned char* GetByteCodeBase() { return (const unsigned char*)(mpFunction + 1); }
    virtual unsigned int GetByteCodeSize() { return mpFunction->nCodeSize; }
    virtual AptConstantPool GetConstantPool() { return mpFunction->constantPool; }
    virtual void SetupBeforeExecution(AptScriptFunctionState* pState, AptValue* pContext);

    virtual void SetArgument(AptValue* pValue, int nIndex)
    {
        if (mpFunction->aszParams[nIndex].nRegister)
        {
            SetRegisterValue(mpFunction->aszParams[nIndex].nRegister, pValue);
            return;
        }

        if (!spFrameStack)
        {
            CreateFrameStack();
        }

        EAStringC sName(mpFunction->aszParams[nIndex].szParamName);
        spFrameStack->SetInLocalScope(&sName, pValue);
    }

    virtual void CleanupAfterExecution(AptScriptFunctionState* pState);

    AptScriptFunction2(AptScriptFunctionBase* pCreatorFunction,
                       const AptAction_DefineFunction2* _pFunction,
                       AptCIH* pCIH);
    AptScriptFunction2(AptScriptFunction2* pOrigFunc, AptCIH* pCIH);

    virtual AptScriptFunctionBase* Duplicate(AptCIH* pCurCIH) { return new AptScriptFunction2(this, pCurCIH); }

protected:
    const AptAction_DefineFunction2* mpFunction;
};

class AptScriptFunctionByteCodeBlock : public AptScriptFunctionBase
{
public:
    virtual const char* GetName() const { return mpName; }
    virtual unsigned int GetNumArguments() { return 0; }
    virtual const unsigned char* GetByteCodeBase() { return mpByteCodeBase; }
    virtual unsigned int GetByteCodeSize() { return mnByteCodeSize; }
    virtual AptConstantPool GetConstantPool() { return mConstantPool; }
    virtual void SetArgument(AptValue*, int) {}

    AptScriptFunctionByteCodeBlock(const unsigned char* pBytecodeBase,
                                   int blockSize,
                                   AptConstantPool constantPool,
                                   const char* pName,
                                   AptCIH* pCIH,
                                   AptScriptFunctionBase* pCreator);
    virtual AptScriptFunctionBase* Duplicate(AptCIH*) { return NULL; }
    virtual ~AptScriptFunctionByteCodeBlock() {}

protected:
    const unsigned char* mpByteCodeBase;
    const int mnByteCodeSize;
    const char* mpName;
    AptConstantPool mConstantPool;
};

#endif
