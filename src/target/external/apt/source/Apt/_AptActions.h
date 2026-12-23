#ifndef TARGET_EXTERNAL_APT_SOURCE_APT__APTACTIONS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT__APTACTIONS_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/aptconstantpool.h"
#include "target/external/apt/source/Apt/_AptActions_enums.h"
#include "target/external/apt/source/Apt/_AptBasePtrStack.h"
#include "target/external/apt/source/Apt/_AptValuePtrStack.h"
#include "target/external/apt/source/Apt/string/EAString.h"

enum AptDefinefunction2FlagsType
{
    AptDefinefunction2FlagsType_PreloadThis = 0,
    AptDefinefunction2FlagsType_SuppressThis = 1,
    AptDefinefunction2FlagsType_PreloadArguments = 2,
    AptDefinefunction2FlagsType_SuppressArguments = 3,
    AptDefinefunction2FlagsType_PreloadSuper = 4,
    AptDefinefunction2FlagsType_SuppressSuper = 5,
    AptDefinefunction2FlagsType_PreloadRoot = 6,
    AptDefinefunction2FlagsType_PreloadParent = 7,
    AptDefinefunction2FlagsType_PreloadGlobal = 8
};

struct AptRegisterParam;
class AptValue;

struct AptAction_Push
{ AptConstantPool items; };

struct AptAction_PushString
{ char* szStringToBePushed; };

struct AptAction_GetUrl
{
    char* szUrl;
    char* szWin;
};

struct AptAction_SetTarget
{ char* szTarget; };

struct AptAction_GotoFrame
{ int nFrame; };

struct AptAction_GotoFrame2
{ int bPlay; };

struct AptAction_GotoLabel
{ char* szLabel; };

struct AptAction_BranchAddress
{ int nTargetDelta; };

struct AptAction_StoreRegister
{ int nRegister; };

struct AptAction_With
{ unsigned char* pEnd; };

struct AptAction_DefineFunction2
{
    int getDF2Flag(AptDefinefunction2FlagsType eFlag) const { return nFlags & (1 << eFlag); }

    const char* szName;
    int nParams;
    signed short nRegisterCount;
    signed short nFlags;
    AptRegisterParam* aszParams;
    int nCodeSize;
    mutable AptConstantPool constantPool;
};

struct AptAction_TryCatchFinallyBlock
{
    enum Flag
    {
        kFlagCatchBlock = 1 << 0,
        kFlagFinallyBlock = 1 << 1,
        kFlagCatchInRegister = 1 << 2
    };

    bool hasCatchBlock() const { return (uFlags & kFlagCatchBlock) != 0; }
    bool hasFinallyBlock() const { return (uFlags & kFlagFinallyBlock) != 0; }
    bool putCaughtObjectInRegister() const { return (uFlags & kFlagCatchInRegister) != 0; }
    const unsigned char* getTryBlockBase() const { return (const unsigned char*)(this + 1); }
    const unsigned char* getCatchBlockBase() const { return (const unsigned char*)(this + 1) + uTryCodeSize; }
    const unsigned char* getFinallyBlockBase() const
    { return (const unsigned char*)(this + 1) + uTryCodeSize + uCatchCodeSize; }
    unsigned int uTryCodeSize;
    unsigned int uCatchCodeSize;
    unsigned int uFinallyCodeSize;

private:
    unsigned char uFlags;
    unsigned char uAlignment1;
    unsigned char uAlignment2;

public:
    unsigned char uCaughtRegister;
    char* szCaughtVarName;
};

struct AptActionSetup
{
};
class AptCIH;
struct AptCharacterInst;
struct AptConstFile;
struct AptInitParmsT;
class AptObject;
class AptScriptFunctionBase;
class AptValue;

struct AptActionInterpreter
{
    struct LocalContextT;
    struct LocalContextT
    {
        const unsigned char* pInstruction;
        AptCIH* pCurrentContext;
        AptValue* pCurWith;
        unsigned char* pRemoveWithAt;
        AptValue* pSuper;
        bool bEncounteredReturn;
        AptCharacterInst* pParentCharacter;
    };

    void stackPop();
    AptValue* stackAt(int nIndex) const;
    void stackPush(AptValue* pValue);
    void initialize(const AptInitParmsT& aptInitParms);
    void shutdown();
    static void _parseStream(unsigned char* aStream,
                             unsigned char* pBase,
                             AptConstFile* aConstantFile,
                             int* pnCurrentConstantIndex);
    static void unresolveStream(unsigned char* aStream, unsigned char* pBase, int* pnCurrentConstantIndex);
    static void resolveStream(unsigned char* aStream,
                              unsigned char* pBase,
                              AptConstFile* aConstantFile,
                              int* pnCurrentConstantIndex);
    void loadVariables(AptValue* pContext, AptValue* pWith, const EAStringC* pURL);
    static AptValue* getObject(AptValue* pCurrentContext, AptValue* pWith, const EAStringC* pPathName);
    static bool getContext(AptValue* pCurrentContext,
                           AptValue* pWith,
                           const EAStringC* pVarName,
                           AptValue** ppContext,
                           EAStringC& sName);
    static bool getContext(AptValue* pCurrentContext,
                           AptValue* pWith,
                           const EAStringC* pVarName,
                           AptValue** ppContext,
                           char* szName);
    bool setVariable(AptValue* pCurrentContext,
                     AptValue* pWith,
                     const EAStringC* pVarName,
                     AptValue* pValue,
                     int bGlobal,
                     int bLookInFunctionScope,
                     int bIsMember);
    static AptValue* cbCallMethod_setInterval(AptValue* pContext, int nParams);
    static AptValue* cbCallMethod_clearInterval(AptValue*, int);
    static void clearAllIntervals();
    static AptValue* cbCallMethod_isNaN(AptValue*, int nParams);
    static AptValue* cbCallMethod_unescape(AptValue*, int);
    static AptValue* cbCallMethod_escape(AptValue*, int nParams);
    static AptValue* cbCallMethod_boolean(AptValue*, int nParams);
    static AptValue* cbCallMethod_ASSetPropFlags(AptValue*, int);
    static void getName2(AptCIH* pCIH, EAStringC& sBuf);
    static void getName(AptCIH* pCIH, EAStringC& sBuf);
    AptValue* _doCloneSprite(AptCIH* pCurrentContext,
                             AptValue* pWith,
                             AptValue* pSource,
                             AptValue* pTarget,
                             int nDepthInt,
                             AptValue* pInitObject);
    AptValue* getVariable(AptValue* pCurrentContext,
                          AptValue* pWith,
                          const EAStringC* pVarName,
                          int bGlobal,
                          int bLookInFunctionScope,
                          int bIsMember);
    static void valueToObject(AptValue* pCurrentContext, AptValue* pWith, AptValue* pVal, AptValue** ppInst);
    void callFunction(AptValue* pContext, AptValue* pFuncDef, int nStackParams);
    void callFunction(AptValue* pContext, AptValue* pFuncDef);
    void* PrepareForExecution(AptActionSetup*);
    void CleanupAfterExecution(void* pPassedValue, AptActionSetup*);
    AptObject* _createObject(AptValue* pCurrentContext,
                             AptValue* pWith,
                             const AptNativeString* szObject,
                             int nParams = 0,
                             bool bRunConstructor = true);
    void _doEnumerate(AptValue* pCurrentContext, AptValue* pCurWith);
    const unsigned char* runStream(const unsigned char* aActionStream,
                                   AptCIH* pCurrentContext,
                                   int nMaxStreamBytes = -1,
                                   AptCharacterInst* pParentCharacter = 0);
    const char* urlDecode(const char* szURL, EAStringC& sKey, EAStringC& sValue);
    bool isFSCommand(const char* szCommand);
    int doFSCommand(const char* szCommand, const char* szParams);
    static void _FunctionAptActionEnd(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionNextFrame(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPrevFrame(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPlay(AptActionInterpreter* pInterpreter,
                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStop(AptActionInterpreter* pInterpreter,
                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionToggleQuality(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionStopSounds(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionAdd(AptActionInterpreter* pInterpreter,
                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSubtract(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionMultiply(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDivide(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionEquals(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionLessThan(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionAnd(AptActionInterpreter* pInterpreter,
                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionOr(AptActionInterpreter* pInterpreter,
                                     AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionNot(AptActionInterpreter* pInterpreter,
                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringEquals(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringLength(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSubString(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPop(AptActionInterpreter* pInterpreter,
                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionToInteger(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetVariable(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSetVariable(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSetTarget2(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringAdd(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetProperty(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSetProperty(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCloneSprite(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionRemoveSprite(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionTrace(AptActionInterpreter* pInterpreter,
                                        AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStartDragMovie(AptActionInterpreter* pInterpreter,
                                                 AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStopDragMovie(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringLessThan(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionRandom(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionMBLength(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionCharToAscii(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionAsciiToChar(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetTimer(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionMBSubString(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionMBCharToAscii(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionMBAsciiToChar(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionDelete(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDelete2(AptActionInterpreter* pInterpreter,
                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDefineLocal(AptActionInterpreter* pInterpreter,
                                              AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallFunction(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionReturn(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionModulo(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionNewObject(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDefineLocal2(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionInitArray(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionInitObject(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionTypeOf(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionTargetPath(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionEnumerate(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionAdd2(AptActionInterpreter* pInterpreter,
                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionLessThan2(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionEquals2(AptActionInterpreter* pInterpreter,
                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionToNumber(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionToString(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushDuplicate(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStackSwap(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetMember(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionSetMember(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionIncrement(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDecrement(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallMethod(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionNewMethod(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionEnumerate2(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitAnd(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitOr(AptActionInterpreter* pInterpreter,
                                        AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitXor(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitLShift(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitRShift(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBitURShift(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionStrictEquals(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGreater(AptActionInterpreter* pInterpreter,
                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGotoFrame(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetUrl(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStoreRegister(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDefineDictionary(AptActionInterpreter* pInterpreter,
                                                   AptActionInterpreter::LocalContextT* pContext);
    static void _FunctionAptActionWaitForFrame(AptActionInterpreter*, AptActionInterpreter::LocalContextT*);
    static void _FunctionAptActionSetTarget(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGotoLabel(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionWith(AptActionInterpreter* pInterpreter,
                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPush(AptActionInterpreter* pInterpreter,
                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGetUrl2(AptActionInterpreter* pInterpreter,
                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDefineFunction(AptActionInterpreter* pInterpreter,
                                                 AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDefineFunction2(AptActionInterpreter* pInterpreter,
                                                  AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBranchIfTrue(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallFrame(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionGotoFrame2(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBranchAlways(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushThis(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushGlobal(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPush0(AptActionInterpreter* pInterpreter,
                                        AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPush1(AptActionInterpreter* pInterpreter,
                                        AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushTrue(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushFalse(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushNULL(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushUndefined(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallFuncAndPop(AptActionInterpreter* pInterpreter,
                                                 AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallFuncSetVar(AptActionInterpreter* pInterpreter,
                                                 AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallMethodPop(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCallMethodSetVar(AptActionInterpreter* pInterpreter,
                                                   AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushThisVariable(AptActionInterpreter* pInterpreter,
                                                   AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushGlobalVariable(AptActionInterpreter* pInterpreter,
                                                     AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushZeroSetVar(AptActionInterpreter* pInterpreter,
                                                 AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushString(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringDictByte(AptActionInterpreter* pInterpreter,
                                                     AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringDictWord(AptActionInterpreter* pInterpreter,
                                                     AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringGetVar(AptActionInterpreter* pInterpreter,
                                                   AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringGetMember(AptActionInterpreter* pInterpreter,
                                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringSetVar(AptActionInterpreter* pInterpreter,
                                                   AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushStringSetMember(AptActionInterpreter* pInterpreter,
                                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringDictByteGetVar(AptActionInterpreter* pInterpreter,
                                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionStringDictByteGetMember(AptActionInterpreter* pInterpreter,
                                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDictCallFuncPop(AptActionInterpreter* pInterpreter,
                                                  AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDictCallFuncSetVar(AptActionInterpreter* pInterpreter,
                                                     AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDictCallMethodPop(AptActionInterpreter* pInterpreter,
                                                    AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionDictCallMethodSetVar(AptActionInterpreter* pInterpreter,
                                                       AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushFloat(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushByte(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushWord(AptActionInterpreter* pInterpreter,
                                           AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionPushDWord(AptActionInterpreter* pInterpreter,
                                            AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionBranchIfFalse(AptActionInterpreter* pInterpreter,
                                                AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionExtends(AptActionInterpreter* pInterpreter,
                                          AptActionInterpreter::LocalContextT* pLocalContext);
    static bool isObjectOfType(AptValue* pObject, AptValue* pInterface);
    static void _FunctionAptActionInstanceOf(AptActionInterpreter* pInterpreter,
                                             AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionCastOp(AptActionInterpreter* pInterpreter,
                                         AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionImplementsOp(AptActionInterpreter* pInterpreter,
                                               AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionTry(AptActionInterpreter* pInterpreter,
                                      AptActionInterpreter::LocalContextT* pLocalContext);
    static void _FunctionAptActionThrow(AptActionInterpreter* pInterpreter,
                                        AptActionInterpreter::LocalContextT* pLocalContext);
    bool hasThrownValue() const { return mpThrownValue != NULL; }
    bool doUnwindStack() const { return hasThrownValue(); }
    AptValue* getThrownValue() const { return mpThrownValue; }
    void throwValue(AptValue* pThrown)
    {
        pThrown->AddRef(APT_SOURCE_LOCATION(657));
        mpThrownValue = pThrown;
    }
    void clearThrownValue()
    {
        mpThrownValue->Release(APT_SOURCE_LOCATION(663));
        mpThrownValue = NULL;
    }
    void stackSafePop(int nCount);
    void stackPushNoInc(AptValue* pValue);
    void stackPopNoDec();
    void stackPop(int nCount);
    void stackPopAndPush(int nCount, AptValue* pValue);
    void stackPushIndirect(AptValue* pValue);

    struct FunctionTable
    { void (*mFunctionPointer)(AptActionInterpreter* const, AptActionInterpreter::LocalContextT* const); };

    static FunctionTable sGlobalTable[LastAptAction];

    AptBasePtrStack<AptValue> stack;
    AptValuePtrStack<AptValue> withStack;
    AptValuePtrStack<AptValue> setTargetStack;
    AptValuePtrStack<AptValue> thisStack;
    AptScriptFunctionBase* mpCurrentFunction;
    AptConstantPool constantPool;
    unsigned int input;
    AptValue* apRegisters[4];
    int nThisCount;

private:
    AptValue* mpThrownValue;
    int mnStackFrameBase;

public:
    bool bShutDown;
};

extern AptActionInterpreter gAptActionInterpreter;

#endif
