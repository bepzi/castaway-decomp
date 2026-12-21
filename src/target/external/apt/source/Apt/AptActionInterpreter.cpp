#include "target/external/apt/source/Apt/AptCIH.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptValue/AptRegister.h"
#include "target/external/apt/source/Apt/AptValue/AptLookup.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/_AptValuePtrStack.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/_AptBasePtrStack.h"
#include "target/external/apt/source/Apt/_AptActions.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/include/apt/AptValue/AptBoolean.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/include/apt/AptValue/AptInteger.h"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/include/apt/AptValue/AptFloat.h"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/AptFrameStack.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"
#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/external/apt/source/Apt/AptObject/AptMovieClip.h"
#include "target/external/apt/source/Apt/AptObject/AptGlobalObject.inl"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/apthashitem.h"
#include <string.h>
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptObject/AptGlobalObject.h"
#include "target/external/apt/source/Apt/AptObject/AptXml.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptColour.h"
#include "target/external/apt/source/Apt/aptconstfile.h"
#include "target/external/apt/source/Apt/aptconstanttable.h"
#include "target/external/apt/source/Apt/aptregisterparam.h"
#include "target/external/apt/source/Apt/AptObject/aptaction_definefunction.h"
#include "target/external/apt/source/Apt/_AptLoad.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"
void _escape(EAStringC& sEsc);
void _unEscape(EAStringC& sEsc);

const char* FSCOMMAND = "FSCommand:";
static StringCode gaszPropertyNames[22] = {
    SC__x,          SC__y,     SC__xscale,      SC__yscale,    SC__currentframe, SC__totalframes,  SC__alpha,
    SC__visible,    SC__width, SC__height,      SC__rotation,  SC__target,       SC__framesloaded, SC__name,
    SC__droptarget, SC__url,   SC__highquality, SC__focusrect, SC__soundbuftime, SC__quality,      SC__xmouse,
    SC__ymouse
};
AptActionInterpreter gAptActionInterpreter;

void AptActionInterpreter::initialize(const AptInitParmsT& aptInitParms)
{
    stack.Init(aptInitParms.iStackSize);
    withStack.init(aptInitParms.iCallStackDepth);
    setTargetStack.init(aptInitParms.iCallStackDepth);
    thisStack.init(aptInitParms.iCallStackDepth);
    bShutDown = false;
    mnStackFrameBase = 0;
    AptScriptFunctionBase::InitializeStaticData(aptInitParms);
}

void AptActionInterpreter::shutdown()
{
    stack.Shutdown();
    withStack.shutdown();
    setTargetStack.shutdown();
    thisStack.shutdown();
    AptScriptFunctionBase::ShutdownStaticData();
}

#define APT_FIXUP(T, slot, base)                                      \
    if (bUnresolve)                                                   \
    {                                                                 \
        if (slot)                                                     \
            slot = (T*)((unsigned char*)slot - (unsigned char*)base); \
    }                                                                 \
    else                                                              \
    {                                                                 \
        if (slot)                                                     \
            slot = (T*)((char*)base + (int)slot);                     \
    }
#define APT_OPERAND(T)                                                   \
    (T*)(pInstruction = (unsigned char*)(((int)pInstruction + 3) & ~3)); \
    pInstruction += sizeof(T)
void AptActionInterpreter::_parseStream(unsigned char* aStream,
                                        unsigned char* pBase,
                                        AptConstFile* aConstantFile,
                                        int* pnCurrentConstantIndex)
{
    int bUnresolve = aConstantFile == NULL;
    unsigned char* pInstruction = aStream;
    gpValuesToRelease->ReleaseValues();
    for (;;)
    {
        Actions eAction = (Actions)*pInstruction++;
        if (eAction == AptActionEnd)
        {
            break;
        }
        switch (eAction)
        {
            case AptActionInvalid:
            case LastAptAction:
            case AptActionEnd:
            case AptActionNextFrame:
            case AptActionPrevFrame:
            case AptActionPlay:
            case AptActionStop:
            case AptActionToggleQuality:
            case AptActionStopSounds:
            case AptActionAdd:
            case AptActionSubtract:
            case AptActionMultiply:
            case AptActionDivide:
            case AptActionEquals:
            case AptActionLessThan:
            case AptActionAnd:
            case AptActionOr:
            case AptActionNot:
            case AptActionStringEquals:
            case AptActionStringLength:
            case AptActionSubString:
            case AptActionPop:
            case AptActionToInteger:
            case AptActionGetVariable:
            case AptActionSetVariable:
            case AptActionSetTarget2:
            case AptActionStringAdd:
            case AptActionGetProperty:
            case AptActionSetProperty:
            case AptActionCloneSprite:
            case AptActionRemoveSprite:
            case AptActionTrace:
            case AptActionStartDragMovie:
            case AptActionStopDragMovie:
            case AptActionStringLessThan:
            case AptActionCastOp:
            case AptActionImplementsOp:
            case AptActionThrow:
            case AptActionRandom:
            case AptActionMBLength:
            case AptActionCharToAscii:
            case AptActionAsciiToChar:
            case AptActionGetTimer:
            case AptActionMBSubString:
            case AptActionMBCharToAscii:
            case AptActionMBAsciiToChar:
            case AptActionDelete:
            case AptActionDelete2:
            case AptActionDefineLocal:
            case AptActionCallFunction:
            case AptActionReturn:
            case AptActionModulo:
            case AptActionNewObject:
            case AptActionDefineLocal2:
            case AptActionInitArray:
            case AptActionInitObject:
            case AptActionTypeOf:
            case AptActionTargetPath:
            case AptActionEnumerate:
            case AptActionAdd2:
            case AptActionLessThan2:
            case AptActionEquals2:
            case AptActionToNumber:
            case AptActionToString:
            case AptActionPushDuplicate:
            case AptActionStackSwap:
            case AptActionGetMember:
            case AptActionSetMember:
            case AptActionIncrement:
            case AptActionDecrement:
            case AptActionCallMethod:
            case AptActionNewMethod:
            case AptActionInstanceOf:
            case AptActionEnumerate2:
            case AptActionPushThis:
            case AptActionPushGlobal:
            case AptActionPush0:
            case AptActionPush1:
            case AptActionCallFuncAndPop:
            case AptActionCallFuncSetVar:
            case AptActionCallMethodPop:
            case AptActionCallMethodSetVar:
            case AptActionBitAnd:
            case AptActionBitOr:
            case AptActionBitXor:
            case AptActionBitLShift:
            case AptActionBitRShift:
            case AptActionBitURShift:
            case AptActionStrictEquals:
            case AptActionGreater:
            case AptActionExtends:
            case AptActionPushThisVariable:
            case AptActionPushGlobalVariable:
            case AptActionPushZeroSetVar:
            case AptActionPushTrue:
            case AptActionPushFalse:
            case AptActionPushNULL:
            case AptActionPushUndefined:
            case AptActionWaitForFrame:
            case AptActionGetUrl2:
            case AptActionCallFrame:
                break;
            case AptActionDictCallFuncPop:
                pInstruction += 1;
                break;
            case AptActionPushStringDictByte:
            case AptActionStringDictByteGetVar:
            case AptActionStringDictByteGetMember:
            case AptActionDictCallFuncSetVar:
            case AptActionDictCallMethodPop:
            case AptActionDictCallMethodSetVar:
            case AptActionPushByte:
                pInstruction += 1;
                break;
            case AptActionPushStringDictWord:
            case AptActionPushWord:
                pInstruction += 2;
                break;
            case AptActionPushFloat:
            case AptActionPushDWord:
                pInstruction += 4;
                break;
            case AptActionPushString:
            case AptActionPushStringGetVar:
            case AptActionPushStringGetMember:
            case AptActionPushStringSetVar:
            case AptActionPushStringSetMember:
            {
                AptAction_PushString* pData = APT_OPERAND(AptAction_PushString);
                APT_FIXUP(char, pData->szStringToBePushed, pBase);
                break;
            }
            case AptActionDefineDictionary:
            case AptActionPush:
            {
                AptAction_Push* pData = APT_OPERAND(AptAction_Push);
                if (!bUnresolve)
                {
                    if (pData->items.apItems)
                        pData->items.apItems = (AptValue**)((char*)pBase + (int)pData->items.apItems);
                }
                if (bUnresolve)
                {
                    for (int i = 0; i < pData->items.nItems; i++)
                    {
                        AptValue* pValue = pData->items.apItems[i];
                        if (pValue->isString())
                        {
                            StringPool::RemoveFromPool(pValue->c_string());
                        }
                        else
                        {
                            pValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(453));
                        }
                        pData->items.apItems[i] = (AptValue*)*pnCurrentConstantIndex;
                        *pnCurrentConstantIndex = *pnCurrentConstantIndex + 1;
                        if (i % 16 == 0)
                        {
                            gpValuesToRelease->ReleaseValues();
                        }
                    }
                }
                else
                {
                    for (int i = 0; i < pData->items.nItems; i++)
                    {
                        int nConstTableIndex = (int)pData->items.apItems[i];
                        *pnCurrentConstantIndex = *pnCurrentConstantIndex + 1;
                        AptVirtualFunctionTable_Indices eType = aConstantFile->aConstants[nConstTableIndex].eType;
                        AptValue* pAtom = NULL;
                        if (eType == AptVFT_StringValue)
                        {
                            unsigned char* pBase = (unsigned char*)aConstantFile;
                            if (aConstantFile->aConstants[nConstTableIndex].szString)
                                aConstantFile->aConstants[nConstTableIndex].szString =
                                    (char*)pBase + (int)aConstantFile->aConstants[nConstTableIndex].szString;
                            pAtom = (AptValue*)StringPool::GetFromPool(
                                aConstantFile->aConstants[nConstTableIndex].szString);
                            if (aConstantFile->aConstants[nConstTableIndex].szString)
                                aConstantFile->aConstants[nConstTableIndex].szString =
                                    (char*)((unsigned char*)aConstantFile->aConstants[nConstTableIndex].szString -
                                            pBase);
                        }
                        else if (eType == AptVFT_Float)
                        {
                            pAtom = (AptValue*)AptFloat::Create(aConstantFile->aConstants[nConstTableIndex].fFloat);
                        }
                        else if (eType == AptVFT_Integer)
                        {
                            pAtom = (AptValue*)AptInteger::Create(aConstantFile->aConstants[nConstTableIndex].nInteger);
                        }
                        else if (eType == AptVFT_Lookup)
                        {
                            pAtom = new AptLookup(aConstantFile->aConstants[nConstTableIndex].nLookup);
                        }
                        else if (eType == AptVFT_Boolean)
                        {
                            pAtom = (AptValue*)AptBoolean::Create(
                                aConstantFile->aConstants[nConstTableIndex].bBoolean != 0);
                        }
                        else if (eType == AptVFT_Register)
                        {
                            pAtom = new AptRegister(aConstantFile->aConstants[nConstTableIndex].nRegister);
                        }
                        else if (eType == AptVFT_None)
                        {
                            pAtom = gpUndefinedValue;
                        }
                        pData->items.apItems[i] = pAtom;
                        if (!pAtom->isString())
                        {
                            pAtom->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(527));
                        }
                        if (i % 16 == 0)
                        {
                            gpValuesToRelease->ReleaseValues();
                        }
                    }
                }
                if (bUnresolve)
                {
                    if (pData->items.apItems)
                        pData->items.apItems = (AptValue**)((unsigned char*)pData->items.apItems - pBase);
                }
                break;
            }
            case AptActionBranchAlways:
            case AptActionBranchIfTrue:
            case AptActionBranchIfFalse:
                pInstruction = (unsigned char*)(((int)pInstruction + 3) & ~3);
                pInstruction += 4;
                break;
            case AptActionGetUrl:
            {
                AptAction_GetUrl* pData = APT_OPERAND(AptAction_GetUrl);
                APT_FIXUP(char, pData->szUrl, pBase);
                APT_FIXUP(char, pData->szWin, pBase);
                break;
            }
            case AptActionGotoFrame:
                pInstruction = (unsigned char*)(((int)pInstruction + 3) & ~3);
                pInstruction += 4;
                break;
            case AptActionGotoFrame2:
                pInstruction = (unsigned char*)(((int)pInstruction + 3) & ~3);
                pInstruction += 4;
                break;
            case AptActionSetTarget:
            {
                AptAction_SetTarget* pData = APT_OPERAND(AptAction_SetTarget);
                APT_FIXUP(char, pData->szTarget, pBase);
                break;
            }
            case AptActionGotoLabel:
            {
                AptAction_GotoLabel* pData = APT_OPERAND(AptAction_GotoLabel);
                APT_FIXUP(char, pData->szLabel, pBase);
                break;
            }
            case AptActionDefineFunction:
            {
                AptAction_DefineFunction* pData = APT_OPERAND(AptAction_DefineFunction);
                APT_FIXUP(const char, pData->szName, pBase);
                if (!bUnresolve)
                {
                    if (pData->aszParams)
                        pData->aszParams = (char**)((char*)pBase + (int)pData->aszParams);
                }
                for (int i = 0; i < pData->nParams; i++)
                {
                    APT_FIXUP(char, pData->aszParams[i], pBase);
                }
                if (bUnresolve)
                {
                    if (pData->aszParams)
                        pData->aszParams = (char**)((unsigned char*)pData->aszParams - pBase);
                }
                if (bUnresolve)
                {
                    pData->constantPool.nItems = 0x98765432;
                    pData->constantPool.apItems = (AptValue**)0x12345678;
                }
                break;
            }
            case AptActionStoreRegister:
                pInstruction = (unsigned char*)(((int)pInstruction + 3) & ~3);
                pInstruction += 4;
                break;
            case AptActionWith:
            {
                AptAction_With* pData = APT_OPERAND(AptAction_With);
                if (bUnresolve)
                {
                    pData->pEnd = (unsigned char*)(pData->pEnd - pInstruction);
                }
                else
                {
                    pData->pEnd = (unsigned char*)((char*)pInstruction + (int)pData->pEnd);
                }
                break;
            }
            case AptActionDefineFunction2:
            {
                AptAction_DefineFunction2* pData = APT_OPERAND(AptAction_DefineFunction2);
                APT_FIXUP(const char, pData->szName, pBase);
                if (!bUnresolve)
                {
                    if (pData->aszParams)
                        pData->aszParams = (AptRegisterParam*)((char*)pBase + (int)pData->aszParams);
                }
                for (int i = 0; i < pData->nParams; i++)
                {
                    APT_FIXUP(char, pData->aszParams[i].szParamName, pBase);
                }
                if (bUnresolve)
                {
                    if (pData->aszParams)
                        pData->aszParams = (AptRegisterParam*)((unsigned char*)pData->aszParams - pBase);
                }
                if (bUnresolve)
                {
                    pData->constantPool.nItems = 0x98765432;
                    pData->constantPool.apItems = (AptValue**)0x12345678;
                }
                break;
            }
            case AptActionTry:
            {
                AptAction_TryCatchFinallyBlock* pData = APT_OPERAND(AptAction_TryCatchFinallyBlock);
                if (!pData->putCaughtObjectInRegister())
                {
                    APT_FIXUP(char, pData->szCaughtVarName, pBase);
                }
                break;
            }
        }
        gpValuesToRelease->ReleaseValues();
    }
}
#undef APT_OPERAND
#undef APT_FIXUP

void AptActionInterpreter::unresolveStream(unsigned char* aStream, unsigned char* pBase, int* pnCurrentConstantIndex)
{ _parseStream(aStream, pBase, NULL, pnCurrentConstantIndex); }

void AptActionInterpreter::resolveStream(unsigned char* aStream,
                                         unsigned char* pBase,
                                         AptConstFile* aConstantFile,
                                         int* pnCurrentConstantIndex)
{ _parseStream(aStream, pBase, aConstantFile, pnCurrentConstantIndex); }

void AptActionInterpreter::loadVariables(AptValue* pContext, AptValue* pWith, const EAStringC* pURL)
{
    AptValue* pValue = pURL == NULL ? gAptFuncs.pfnLoadVariablesNULL() : gAptFuncs.pfnLoadVariables(pURL->c_str());
    EAStringC* s = NULL;
    if (pValue->isString())
    {
        s = &pValue->c_string()->str;
    }
    else
    {
        pValue->toString(*s);
    }
    const char* szCur = s->c_str();
    EAStringC sKey;
    EAStringC sValue;
    for (;;)
    {
        szCur = urlDecode(szCur, sKey, sValue);
        if (!szCur)
        {
            break;
        }
        if (!sKey.IsEmpty())
        {
            AptString* pVariable = AptString::Create();
            pVariable->str = sValue;
            setVariable(pContext, pWith, &sKey, pVariable, 1, 1, 0);
        }
    }
}

EAStringC* AptCopyString(AptString* pString, const EAStringC* pValue)
{
    pString->cpy(pValue);
    return pString->GetInternalString();
}

AptValue* AptActionInterpreter::getObject(AptValue* pCurrentContext, AptValue* pWith, const EAStringC* pPathName)
{
    EAStringC sVar;
    AptValue* pContext;
    if (pPathName->Size() == 0)
    {
        return pCurrentContext;
    }
    getContext(pCurrentContext, pWith, pPathName, &pContext, sVar);
    if (pContext)
    {
        AptValue* pValue = pContext->findChild(&sVar, pWith);
        if (pValue && pValue->ContainsNativeHashVirtual())
        {
            return pValue;
        }
    }
    return NULL;
}

bool AptActionInterpreter::getContext(AptValue* pCurrentContext,
                                      AptValue* pWith,
                                      const EAStringC* pVarName,
                                      AptValue** ppContext,
                                      EAStringC& sName)
{
    const char* pBuffer = pVarName->c_str();
    bool bSimple = true;
    for (;;)
    {
        char cCar = *pBuffer++;
        if (!cCar)
        {
            break;
        }
        if (cCar < '0')
        {
            bSimple = false;
            break;
        }
        if (cCar == ':')
        {
            bSimple = false;
            break;
        }
    }
    if (bSimple && !pWith)
    {
        sName = *pVarName;
        *ppContext = pCurrentContext;
        return false;
    }
    char szBuf[256];
    bool bRet = getContext(pCurrentContext, pWith, pVarName, ppContext, szBuf);
    sName = EAStringC(szBuf);
    return bRet;
}

bool AptActionInterpreter::getContext(AptValue* pCurrentContext,
                                      AptValue* pWith,
                                      const EAStringC* pVarName,
                                      AptValue** ppContext,
                                      char* szName)
{
    const char* pCurChar;
    bool bId = false;
    const char* szVarName = pVarName->c_str();
    *szName = 0;
    if (*szVarName == '/')
    {
        pCurChar = szVarName + 1;
        bId = true;
        *ppContext = pCurrentContext = gpPool->displayList.pState->pHead->pNext;
    }
    else
    {
        *ppContext = pCurrentContext;
        pCurChar = szVarName;
    }
    char szNextDir[256];
    char* pNextDir = szNextDir;
    for (;;)
    {
        switch (*pCurChar)
        {
            case '.':
                if (pCurChar[1] == '.')
                {
                    *pNextDir++ = *pCurChar;
                    *pNextDir++ = pCurChar[1];
                    pCurChar += 2;
                    break;
                }
                if (pCurChar[1] == 0)
                {
                    *ppContext = NULL;
                    return bId;
                }
                *pNextDir = 0;
                {
                    EAStringC strNextDir(szNextDir);
                    pCurrentContext = pCurrentContext->findChild(&strNextDir, pWith);
                }
                pWith = NULL;
                if (!pCurrentContext)
                {
                    *ppContext = NULL;
                    return bId;
                }
                pCurChar++;
                pNextDir = szNextDir;
                break;
            case ':':
            {
                *pNextDir = 0;
                AptValue* pNewContext;
                {
                    EAStringC strNextDir(szNextDir);
                    pNewContext = pCurrentContext->findChild(&strNextDir, pWith);
                }
                pWith = NULL;
                if (pNewContext)
                {
                    *ppContext = pNewContext;
                    strcpy(szName, pCurChar + 1);
                    return bId;
                }
                pCurChar++;
                pNextDir = szNextDir;
                break;
            }
            case 0:
                *pNextDir = 0;
                *ppContext = pWith ? pWith : pCurrentContext;
                strcpy(szName, szNextDir);
                return bId;
            default:
                *pNextDir++ = *pCurChar++;
                break;
        }
    }
}

bool AptActionInterpreter::setVariable(AptValue* pCurrentContext,
                                       AptValue* pWith,
                                       const EAStringC* pVarName,
                                       AptValue* pValue,
                                       int bGlobal,
                                       int bLookInFunctionScope,
                                       int bIsMember)
{
    AptValue* pContext;
    EAStringC sVar;
    if (!bIsMember)
    {
        getContext(pCurrentContext, pWith, pVarName, &pContext, sVar);
    }
    else
    {
        pContext = pCurrentContext;
        sVar = *pVarName;
    }
    if (!pContext)
    {
        return false;
    }
    if (pContext->isCIH(false) && pContext->c_cih(false)->isShapeInst())
    {
        return false;
    }
    if (!pContext->isUndefined())
    {
        if (pContext->objectMemberSet(pContext, &sVar, pValue))
        {
            return true;
        }
    }
    if (bGlobal)
    {
        if (bLookInFunctionScope && mpCurrentFunction && mpCurrentFunction->SetWhereExistsInScopeChain(&sVar, pValue))
        {
            return true;
        }
        AptNativeHash* pNativeHash = pContext->GetNativeHashVirtual();
        if (pNativeHash)
        {
            pNativeHash->Set(&sVar, pValue);
            pNativeHash->UpdateObjectMethods(pContext, &sVar, !pValue || pValue->isUndefined());
            if (pContext == gpGlobalObjectPrototype && pValue->isScriptFunction())
            {
                pValue->GetNativeHashVirtual()->GetPrototype()->GetNativeHashVirtual()->Set__Proto__(NULL);
            }
        }
        else if (!pContext->isCIH(false) && mpCurrentFunction && !bIsMember)
        {
            AptNativeHash* pThisNativeHash = mpCurrentFunction->mpParentAnim->GetNativeHashVirtual();
            if (pThisNativeHash)
            {
                pThisNativeHash->Set(&sVar, pValue);
            }
        }
        else if (pContext->isCIH(false) && pContext->c_cih(false)->isButtonInst(false))
        {
            AptNativeHash* pParentNativeHash = pContext->c_cih(false)->pParent->getNativeHash();
            if (pParentNativeHash)
            {
                pParentNativeHash->Set(&sVar, pValue);
            }
        }
    }
    else if (mpCurrentFunction)
    {
        mpCurrentFunction->SetInLocalScope(&sVar, pValue);
    }
    else
    {
        AptNativeHash* pNativeHash = pContext->GetNativeHashVirtual();
        if (pNativeHash)
        {
            pNativeHash->Set(&sVar, pValue);
            pNativeHash->UpdateObjectMethods(pContext, &sVar, !pValue || pValue->isUndefined());
        }
    }
    return true;
}

AptValue* AptActionInterpreter::cbCallMethod_setInterval(AptValue* pContext, int nParams)
{
    AptValue* pCBValue = gAptActionInterpreter.stackAt(0);
    AptValue* pIntervalValue = gAptActionInterpreter.stackAt(1);
    int i;
    int nParamStart = 2;
    if (pCBValue->isUndefined())
    {
        return AptInteger::Create(0);
    }
    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
    {
        if (!gpPool->aIntervalTimers[i].bValid)
        {
            gpPool->nIntervalTimers++;
            gpPool->aIntervalTimers[i].bValid = 1;
            gpPool->aIntervalTimers[i].pContext = gpUndefinedValue;
            if (!pCBValue->isScriptFunction() && !pCBValue->isNativeFunction())
            {
                AptValue* pTemp = pCBValue;
                pIntervalValue = gAptActionInterpreter.stackAt(2);
                AptString* pStringLevel1 = (AptString*)gAptActionInterpreter.stackAt(1);
                pCBValue = pTemp->findChild(pStringLevel1->GetInternalString(), NULL);
                if (!pCBValue)
                {
                    pCBValue = pContext->findChild(pStringLevel1->GetInternalString(), NULL);
                }
                nParamStart = 3;
                gpPool->aIntervalTimers[i].pContext = pTemp;
            }
            gpPool->aIntervalTimers[i].pCBFunction = pCBValue;
            gpPool->aIntervalTimers[i].pCBFunction->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1383));
            gpPool->aIntervalTimers[i].fInterval = pIntervalValue->toFloat();
            gpPool->aIntervalTimers[i].fCurTime = gpPool->aIntervalTimers[i].fInterval;
            if (nParams > nParamStart)
            {
                for (int j = 0; j < nParams - nParamStart; j++)
                {
                    gpPool->aIntervalTimers[i].pParams.push(gAptActionInterpreter.stackAt(j + nParamStart));
                }
            }
            break;
        }
    }
    return AptInteger::Create(i);
}

AptValue* AptActionInterpreter::cbCallMethod_clearInterval(AptValue*, int)
{
    AptValue* pIndex = gAptActionInterpreter.stackAt(0);
    if (!pIndex->isUndefined())
    {
        int nIndex = pIndex->toInteger();
        if (gpPool->aIntervalTimers[nIndex].bValid)
        {
            gpPool->aIntervalTimers[nIndex].pCBFunction->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1417));
            gpPool->aIntervalTimers[nIndex].bValid = 0;
            gpPool->aIntervalTimers[nIndex].cleanParams();
            gpPool->nIntervalTimers--;
        }
    }
    return gpUndefinedValue;
}

inline bool _isNaN(AptValue* pValue);
AptValue* AptActionInterpreter::cbCallMethod_isNaN(AptValue*, int nParams)
{
    if (nParams == 0)
    {
        return AptBoolean::Create(true);
    }
    AptValue* pValue = gAptActionInterpreter.stackAt(0);
    return AptBoolean::Create(_isNaN(pValue));
}

inline bool _isNaN(AptValue* pValue)
{
    if (pValue->isInteger() || pValue->isFloat())
    {
        return false;
    }
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        if (szBuf.Size() == 0)
        {
            return true;
        }
        if (szBuf[0] == '0' && szBuf.Size() > 2 && szBuf[1] == 'x')
        {
            char* pBuf;
            strtol(szBuf.c_str(), &pBuf, 16);
            if (!*pBuf)
            {
                return false;
            }
        }
        bool bFloat = false;
        char cl = szBuf[szBuf.Size() - 1];
        if (cl != '-' && cl != '+' && cl != 'e' && cl != '.' && !isdigit(cl))
        {
            return true;
        }
        int i;
        if (szBuf[0] == '.' || szBuf[0] == '-' || szBuf[0] == '+' || isdigit(szBuf[0]))
        {
            i = 1;
        }
        else
        {
            return true;
        }
        for (; i < szBuf.Size(); i++)
        {
            if (szBuf[i] == '.' && !bFloat)
            {
                bFloat = true;
                continue;
            }
            if (szBuf[i] == 'e' && i != 1)
            {
                if (i == 2 && (szBuf[0] == '+' || szBuf[0] == '-'))
                {
                    return true;
                }
                if (i + 1 < szBuf.Size())
                {
                    cl = szBuf[i + 1];
                    if (cl == '-' || cl == '+' || isdigit(cl))
                    {
                        i++;
                        continue;
                    }
                    return true;
                }
                continue;
            }
            if (!isdigit(szBuf[i]))
            {
                return true;
            }
        }
        return false;
    }
    if (pValue->isUndefined() || pValue->isNone())
    {
        if (AptGetSwfVersion() == 7)
        {
            return true;
        }
        return false;
    }
    return true;
}

AptValue* AptActionInterpreter::cbCallMethod_unescape(AptValue*, int)
{
    AptString* pRetValue = AptString::Create();
    AptValue* pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        _unEscape(szBuf);
        pRetValue->str = szBuf;
    }
    return pRetValue;
}

AptValue* AptActionInterpreter::cbCallMethod_escape(AptValue*, int nParams)
{
    AptString* pRetValue = AptString::Create();
    if (!nParams)
    {
        return pRetValue;
    }
    AptValue* pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        _escape(szBuf);
        pRetValue->str += szBuf;
    }
    return pRetValue;
}

AptValue* AptActionInterpreter::cbCallMethod_boolean(AptValue*, int nParams)
{
    if (!nParams)
    {
        return gpUndefinedValue;
    }
    AptValue* pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isCIH(false) || pValue->isObject())
    {
        return AptBoolean::Create(true);
    }
    if (pValue == gpUndefinedValue)
    {
        return AptBoolean::Create(false);
    }
    if (!pValue->isFloat() && !pValue->isInteger())
    {
        if (!_isNaN(pValue))
        {
            if (pValue->toFloat())
            {
                return AptBoolean::Create(true);
            }
        }
        return AptBoolean::Create(false);
    }
    if (pValue->isBoolean())
    {
        return AptBoolean::Create(pValue->c_boolean()->GetBool());
    }
    if (pValue->isFloat() || pValue->isInteger())
    {
        if (pValue->toFloat())
        {
            return AptBoolean::Create(true);
        }
        return AptBoolean::Create(false);
    }
    return AptBoolean::Create(false);
}

AptValue* AptActionInterpreter::cbCallMethod_ASSetPropFlags(AptValue*, int) { return gpUndefinedValue; }

enum NameStringType
{
    NST_SLASH = 0,
    NST_DOT = 1
};

static void _getNameString(AptCIH* pContext, EAStringC& sBuf, NameStringType eType)
{
    const char* szSeparator = eType == NST_SLASH ? "/" : ".";
    AptCIH* pParent = pContext->pParent;
    if (!pParent)
    {
        if ((eType == NST_SLASH && pContext->nDepth) || eType == NST_DOT)
        {
            char szTemp[16];
            sprintf(szTemp, "_level%d", pContext->nDepth);
            sBuf = EAStringC(szTemp);
        }
    }
    else
    {
        _getNameString(pParent, sBuf, eType);
        if (!pContext->mMyName.IsEmpty())
        {
            sBuf += szSeparator + pContext->mMyName;
        }
        else
        {
            int nInstanceNumber = pContext->nDepth;
            EAStringC sNewName;
            sBuf += szSeparator;
            sNewName.Format("instance%ld", nInstanceNumber);
            sBuf += sNewName;
            pContext->mMyName = sNewName;
            pParent->getCharacterInst()->GetNativeHash()->Set(&sNewName, pContext);
        }
    }
}

void AptActionInterpreter::getName2(AptCIH* pCIH, EAStringC& sBuf)
{
    sBuf = EAStringC("");
    _getNameString(pCIH, sBuf, NST_SLASH);
    if (sBuf.Size() == 0)
    {
        sBuf = EAStringC("/");
    }
}

void AptActionInterpreter::getName(AptCIH* pCIH, EAStringC& sBuf)
{
    sBuf = EAStringC("");
    _getNameString(pCIH, sBuf, NST_DOT);
}

AptValue* AptActionInterpreter::_doCloneSprite(AptCIH* pCurrentContext,
                                               AptValue* pWith,
                                               AptValue* pSource,
                                               AptValue* pTarget,
                                               int nDepthInt,
                                               AptValue* pInitObject)
{
    AptValue* pSourceContext = NULL;
    AptValue* pRef = NULL;
    valueToObject(pCurrentContext, pWith, pSource, &pSourceContext);
    EAStringC sBuf;
    pTarget->toString(sBuf);
    if (pSourceContext)
    {
        AptCIH* pSourceCIH = pSourceContext->c_cih(false);
        if (!pSourceCIH->pParent)
        {
            return gpUndefinedValue;
        }
        pRef = pSourceCIH->pParent->getSpriteInstBase()->displayList.placeObject(
            NULL, nDepthInt, pSourceCIH->getSpriteInstBase()->pCharacter, &sBuf, pSourceCIH->pParent, 1, -1,
            &pSourceCIH->cxform, &pSourceCIH->matrix,
            pSourceCIH->isSpriteInstBase(false) ? pSourceCIH->getSpriteInstBase()->pClipActions : NULL,
            pSourceCIH->isMorphInst() ? pSourceCIH->getMorphInst()->fRatio : 0.0f, pInitObject);
        if (pSourceCIH->getSpriteInstBase()->bCreatedDynamic == 1)
        {
            AptCIH* pNewText = NULL;
            AptCIH* pPrev = NULL;
            pSourceCIH->pParent->getSpriteInstBase()->displayList.pState->findInst(nDepthInt, &sBuf, &pPrev, &pNewText);
            if (pNewText->isCIH(false))
            {
                pNewText->getSpriteInst()->bCreatedDynamic = 1;
            }
        }
        gpPool->_tickNewInsts();
    }
    if (pRef)
    {
        return pRef;
    }
    return gpUndefinedValue;
}

AptValue* AptActionInterpreter::getVariable(AptValue* pCurrentContext,
                                            AptValue* pWith,
                                            const EAStringC* pVarName,
                                            int bGlobal,
                                            int bLookInFunctionScope,
                                            int bIsMember)
{
    AptValue* pContext;
    EAStringC sVar;
    if (*pVarName->c_str() == '$')
    {
        AptString* pString = AptString::Create();
        pString->cpy(pVarName);
        return pString;
    }
    bool bRet = false;
    AptValue* pRet;
    if (!bIsMember)
    {
        bRet = getContext(pCurrentContext, pWith, pVarName, &pContext, sVar);
    }
    else
    {
        pContext = pCurrentContext;
        sVar = *pVarName;
    }
    if (sVar.IsEmpty())
    {
        if (pContext)
        {
            return pContext;
        }
        return gpUndefinedValue;
    }
    if (bRet == true && pContext)
    {
        pRet = pContext->findChild(&sVar, pWith);
        if (pRet)
        {
            return pRet;
        }
    }
    if (bLookInFunctionScope && mpCurrentFunction)
    {
        pRet = mpCurrentFunction->GetInScopeChain(&sVar);
        if (pRet)
        {
            return pRet;
        }
    }
    if (!pContext || pContext->isUndefined())
    {
        if (pWith)
        {
            return getVariable(pCurrentContext, NULL, pVarName, bGlobal, 1, 0);
        }
        return gpUndefinedValue;
    }
    pRet = pContext->objectMemberLookup(pContext, &sVar);
    if (pRet)
    {
        return pRet;
    }
    pRet = pContext->findChild(&sVar, pWith);
    if (pRet)
    {
        return pRet;
    }
    if (pWith)
    {
        return getVariable(pCurrentContext, NULL, pVarName, bGlobal, 1, 0);
    }
    if (!pContext->isCIH(false) && mpCurrentFunction && !bIsMember)
    {
        AptNativeHash* pThisNativeHash = mpCurrentFunction->mpParentAnim->GetNativeHashVirtual();
        if (pThisNativeHash)
        {
            pRet = pThisNativeHash->Lookup(&sVar);
            if (pRet)
            {
                return pRet;
            }
        }
    }
    if (gAptFuncs.pfnUninitializedVarAccess)
    {
        gAptFuncs.pfnUninitializedVarAccess(pVarName->c_str());
    }
    return gpUndefinedValue;
}

void AptActionInterpreter::valueToObject(AptValue* pCurrentContext, AptValue* pWith, AptValue* pVal, AptValue** ppInst)
{
    if (pVal->isCIH(false) || pVal->ContainsNativeHashVirtual())
    {
        *ppInst = pVal;
    }
    else if (pVal->isString())
    {
        *ppInst = getObject(pCurrentContext, pWith, pVal->c_string()->GetInternalString());
    }
}

void AptActionInterpreter::callFunction(AptValue* pContext, AptValue* pFuncDef, int nStackParams)
{
    int i;
    int nStackElementsPre = stack.GetSize() - nStackParams;
    if (pFuncDef && pFuncDef->isNativeFunction())
    {
        AptConstantPool origConstantPool = constantPool;
        AptValue* pRetValue = pFuncDef->c_nativefunction()->pFunc(pContext, nStackParams);
        stack.PopAndPush(nStackParams, pRetValue);
        constantPool = origConstantPool;
    }
    else if (pFuncDef && pFuncDef->isScriptFunction())
    {
        AptConstantPool origConstantPool = constantPool;
        AptScriptFunctionBase* pPreviousFunction = mpCurrentFunction;
        mpCurrentFunction = pFuncDef->c_scriptfunction();
        constantPool = mpCurrentFunction->GetConstantPool();
        if (mpCurrentFunction->mpCIH->isUndefined() ||
            (mpCurrentFunction->mpCIH->isLevelInst() && mpCurrentFunction->mpCIH->getZombieState() == 0) ||
            (mpCurrentFunction->mpCIH->isLevelInst() && mpCurrentFunction->mpCIH->getZombieState() == 2))
        {
            stack.Pop(nStackParams);
            stack.PushNoInc(gpUndefinedValue);
            mpCurrentFunction->mpCIH = (AptCIH*)gpUndefinedValue;
        }
        else
        {
            AptScriptFunctionState pFuncState;
            thisStack.push(pContext);
            mpCurrentFunction->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(2137));
            mpCurrentFunction->SetupBeforeExecution(&pFuncState, pContext);
            int nExpectedArgs = mpCurrentFunction->GetNumArguments();
            int nMin = nExpectedArgs < nStackParams ? nExpectedArgs : nStackParams;
            for (i = 0; i < nMin; i++)
            {
                AptValue* pParam = stack.At(i);
                mpCurrentFunction->SetArgument(pParam, i);
            }
            for (; i < nExpectedArgs; i++)
            {
                mpCurrentFunction->SetArgument(gpUndefinedValue, i);
            }
            stack.Pop(nStackParams);
            AptCIH* pRoot = mpCurrentFunction->mpParentAnim->getRootAnimation();
            runStream(mpCurrentFunction->GetByteCodeBase(), mpCurrentFunction->mpCIH,
                      mpCurrentFunction->GetByteCodeSize(),
                      pRoot ? (AptCharacterInst*)pRoot->getAnimationInst() : NULL);
            mpCurrentFunction->CleanupAfterExecution(&pFuncState);
            mpCurrentFunction->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(2171));
            thisStack.pop();
        }
        mpCurrentFunction = pPreviousFunction;
        constantPool = origConstantPool;
    }
    else
    {
        stack.Pop(nStackParams);
        stack.PushNoInc(gpUndefinedValue);
    }
    int nStackElementsPost = stack.GetSize();
    if (doUnwindStack())
    {
        if (nStackElementsPost > nStackElementsPre)
        {
            stack.Pop(nStackElementsPost - nStackElementsPre);
        }
    }
}

void* AptActionInterpreter::PrepareForExecution(AptActionSetup*) { return AptScriptFunctionBase::PushStaticData(); }

void AptActionInterpreter::CleanupAfterExecution(void* pPassedValue, AptActionSetup*)
{
    if (hasThrownValue())
    {
        AptValue* pThrown = getThrownValue();
        EAStringC ans;
        pThrown->toString(ans);
        clearThrownValue();
    }
    AptScriptFunctionBase::PopStaticData(pPassedValue);
}

AptObject* AptActionInterpreter::_createObject(AptValue* pCurrentContext,
                                               AptValue* pWith,
                                               const AptNativeString* szObject,
                                               int nParams,
                                               bool bRunConstructor)
{
    AptObject* pObject = NULL;
    AptValue* pConstructor = getVariable(pCurrentContext, pWith, szObject, 1, 1, 0);
    if (!pConstructor->isUndefined() && pConstructor->CanCreateScriptObject())
    {
        if (szObject->EqualNoCase("Sound"))
        {
            pObject = new AptSound(pCurrentContext->c_cih(false));
        }
        else if (szObject->EqualNoCase("Array"))
        {
            AptArray* pArray = new AptArray();
            pObject = pArray;
            if (nParams == 1 && ((stackAt(0)->isInteger() && stackAt(0)->toInteger() >= 0) ||
                                 (stackAt(0)->isFloat() && std::fmod(stackAt(0)->toFloat(), 1.0f) == 0.0f)))
            {
                int nElements = stackAt(0)->toInteger();
                pArray->set(nElements - 1, gpUndefinedValue);
            }
            else
            {
                for (int i = 0; i < nParams; i++)
                {
                    pArray->set(i, stackAt(i));
                }
            }
        }
        else if (szObject->EqualNoCase("String"))
        {
            EAStringC sBuf;
            AptString* pString = AptString::Create();
            if (nParams == 1)
            {
                stackAt(0)->toString(sBuf);
            }
            pString->str = sBuf;
            pConstructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_String));
            pObject = new AptStringObject(pString);
        }
        else if (szObject->EqualNoCase("Date"))
        {
            pObject =
                new AptDate(nParams > 0 ? stackAt(0)->toInteger() : -1, nParams > 1 ? stackAt(1)->toInteger() : -1,
                            nParams > 2 ? stackAt(2)->toInteger() : -1, nParams > 3 ? stackAt(3)->toInteger() : -1,
                            nParams > 4 ? stackAt(4)->toInteger() : -1, nParams > 5 ? stackAt(5)->toInteger() : -1,
                            nParams > 6 ? stackAt(6)->toInteger() : -1);
        }
        else if (szObject->EqualNoCase("TextFormat"))
        {
            pObject = new AptTextFormat(
                nParams > 0 ? stackAt(0) : gpUndefinedValue, nParams > 1 ? stackAt(1)->toFloat() : -1.0f,
                nParams > 2 ? stackAt(2)->toInteger() : -1, nParams > 3 ? stackAt(3)->toInteger() : -1,
                nParams > 4 ? stackAt(4)->toInteger() : -1, nParams > 5 ? stackAt(5)->toInteger() : -1,
                nParams > 6 ? stackAt(6)->toInteger() : 0, nParams > 7 ? stackAt(7)->toInteger() : 0,
                nParams > 8 ? stackAt(8) : gpUndefinedValue, nParams > 9 ? stackAt(9)->toInteger() : -1,
                nParams > 10 ? stackAt(10)->toInteger() : -1, nParams > 11 ? stackAt(11)->toInteger() : -1,
                nParams > 12 ? stackAt(12)->toInteger() : -1);
        }
        else if (szObject->EqualNoCase("Color"))
        {
            AptValue* pValue = stackAt(0);
            if (pValue->isString())
            {
                AptValue* pCIH = getObject(pCurrentContext, NULL, pValue->c_string()->GetInternalString());
                pObject = new AptScriptColour(pCIH);
            }
            else
            {
                pObject = new AptScriptColour(pValue);
            }
        }
        else if (szObject->EqualNoCase("MovieClip"))
        {
            pObject = new AptMovieClip();
        }
        else if (szObject->EqualNoCase("XML"))
        {
            if (nParams == 1)
            {
                pObject = new AptXml(stackAt(0));
            }
            else
            {
                pObject = new AptXml(NULL);
            }
        }
        else if (szObject->EqualNoCase("LoadVars"))
        {
            pObject = new AptLoadVars();
        }
        else if (szObject->EqualNoCase("Error"))
        {
            if (nParams == 1)
            {
                EAStringC sMessage;
                stackAt(0)->toString(sMessage);
                pObject = new AptError(sMessage);
            }
            else
            {
                pObject = new AptError();
            }
        }
        else
        {
            pObject = new AptObject(AptVFT_Object, 8);
        }
        pObject->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(2553));
        AptNativeHash* pNativeHash = pConstructor->GetNativeHashVirtual();
        AptValue* pConstructorPrototype = pNativeHash->GetPrototype();
        if (!pConstructorPrototype)
        {
            pConstructorPrototype = new AptPrototype();
            ((AptPrototype*)pConstructorPrototype)->SetSuperConstructor(pConstructor);
            pNativeHash->SetPrototype(pConstructorPrototype);
        }
        pObject->setHasClass(1);
        pObject->setInMainInst(1);
        pObject->Set__Proto__(pConstructorPrototype);
        if (pConstructor->isObject() || pConstructor->isScriptFunction())
        {
            int nImplementedObjects;
            AptArray* prototypes = ((AptObject*)pConstructor)->GetImplementedObjects(&nImplementedObjects);
            if (nImplementedObjects > 0)
            {
                pObject->SetImplementedObjects(prototypes, nImplementedObjects);
            }
        }
        if (bRunConstructor)
        {
            thisStack.push(pObject);
            callFunction(pObject, pConstructor, nParams);
            stack.Pop();
            thisStack.pop();
        }
        pObject->setInMainInst(0);
    }
    else
    {
        stackSafePop(nParams);
    }
    return pObject;
}

void AptActionInterpreter::_doEnumerate(AptValue* pCurrentContext, AptValue* pCurWith)
{
    AptValue* pObject = stackAt(0);
    if (pObject->isString())
    {
        pObject = getVariable(pCurrentContext, pCurWith, pObject->c_string()->GetInternalString(), 1, 1, 0);
    }
    stackPopNoDec();
    stackPushNoInc(gpUndefinedValue);
    AptNativeHash* pNativeHash = pObject->GetNativeHashVirtual();
    while (pNativeHash)
    {
        for (AptHashItem* pItem = pNativeHash->GetFirstItem(); pItem; pItem = pNativeHash->GetNextItem(pItem))
        {
            if (!pItem->Key.EqualNoCase(*StringPool::GetString(SC___proto__)) &&
                !pItem->Key.EqualNoCase(*StringPool::GetString(SC_prototype)))
            {
                AptString* pString = AptString::Create();
                pString->cpy(&pItem->Key);
                stackPush(pString);
            }
        }
        AptValue* pProto = pNativeHash->Get__Proto__();
        pNativeHash = pProto ? pProto->GetNativeHashVirtual() : NULL;
    }
    pObject->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(2667));
}

static AptString* _concatAsStrings(AptValue* pA, AptValue* pB)
{
    AptString* pBA = AptString::Create();
    if (pB->isString())
    {
        pBA->str = pB->c_string()->str;
    }
    else
    {
        pB->toString(pBA->str);
    }
    if (pA->isString())
    {
        pBA->str += pA->c_string()->str;
    }
    else
    {
        EAStringC sTemp;
        pA->toString(sTemp);
        pBA->str += sTemp;
    }
    return pBA;
}

AptActionInterpreter::FunctionTable AptActionInterpreter::sGlobalTable[185] = {
    { AptActionInterpreter::_FunctionAptActionEnd },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionNextFrame },
    { AptActionInterpreter::_FunctionAptActionPrevFrame },
    { AptActionInterpreter::_FunctionAptActionPlay },
    { AptActionInterpreter::_FunctionAptActionStop },
    { AptActionInterpreter::_FunctionAptActionToggleQuality },
    { AptActionInterpreter::_FunctionAptActionStopSounds },
    { AptActionInterpreter::_FunctionAptActionAdd },
    { AptActionInterpreter::_FunctionAptActionSubtract },
    { AptActionInterpreter::_FunctionAptActionMultiply },
    { AptActionInterpreter::_FunctionAptActionDivide },
    { AptActionInterpreter::_FunctionAptActionEquals },
    { AptActionInterpreter::_FunctionAptActionLessThan },
    { AptActionInterpreter::_FunctionAptActionAnd },
    { AptActionInterpreter::_FunctionAptActionOr },
    { AptActionInterpreter::_FunctionAptActionNot },
    { AptActionInterpreter::_FunctionAptActionStringEquals },
    { AptActionInterpreter::_FunctionAptActionStringLength },
    { AptActionInterpreter::_FunctionAptActionSubString },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionPop },
    { AptActionInterpreter::_FunctionAptActionToInteger },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionGetVariable },
    { AptActionInterpreter::_FunctionAptActionSetVariable },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionSetTarget2 },
    { AptActionInterpreter::_FunctionAptActionStringAdd },
    { AptActionInterpreter::_FunctionAptActionGetProperty },
    { AptActionInterpreter::_FunctionAptActionSetProperty },
    { AptActionInterpreter::_FunctionAptActionCloneSprite },
    { AptActionInterpreter::_FunctionAptActionRemoveSprite },
    { AptActionInterpreter::_FunctionAptActionTrace },
    { AptActionInterpreter::_FunctionAptActionStartDragMovie },
    { AptActionInterpreter::_FunctionAptActionStopDragMovie },
    { AptActionInterpreter::_FunctionAptActionStringLessThan },
    { AptActionInterpreter::_FunctionAptActionThrow },
    { AptActionInterpreter::_FunctionAptActionCastOp },
    { AptActionInterpreter::_FunctionAptActionImplementsOp },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionRandom },
    { AptActionInterpreter::_FunctionAptActionMBLength },
    { AptActionInterpreter::_FunctionAptActionCharToAscii },
    { AptActionInterpreter::_FunctionAptActionAsciiToChar },
    { AptActionInterpreter::_FunctionAptActionGetTimer },
    { AptActionInterpreter::_FunctionAptActionMBSubString },
    { AptActionInterpreter::_FunctionAptActionMBCharToAscii },
    { AptActionInterpreter::_FunctionAptActionMBAsciiToChar },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionDelete },
    { AptActionInterpreter::_FunctionAptActionDelete2 },
    { AptActionInterpreter::_FunctionAptActionDefineLocal },
    { AptActionInterpreter::_FunctionAptActionCallFunction },
    { AptActionInterpreter::_FunctionAptActionReturn },
    { AptActionInterpreter::_FunctionAptActionModulo },
    { AptActionInterpreter::_FunctionAptActionNewObject },
    { AptActionInterpreter::_FunctionAptActionDefineLocal2 },
    { AptActionInterpreter::_FunctionAptActionInitArray },
    { AptActionInterpreter::_FunctionAptActionInitObject },
    { AptActionInterpreter::_FunctionAptActionTypeOf },
    { AptActionInterpreter::_FunctionAptActionTargetPath },
    { AptActionInterpreter::_FunctionAptActionEnumerate },
    { AptActionInterpreter::_FunctionAptActionAdd2 },
    { AptActionInterpreter::_FunctionAptActionLessThan2 },
    { AptActionInterpreter::_FunctionAptActionEquals2 },
    { AptActionInterpreter::_FunctionAptActionToNumber },
    { AptActionInterpreter::_FunctionAptActionToString },
    { AptActionInterpreter::_FunctionAptActionPushDuplicate },
    { AptActionInterpreter::_FunctionAptActionStackSwap },
    { AptActionInterpreter::_FunctionAptActionGetMember },
    { AptActionInterpreter::_FunctionAptActionSetMember },
    { AptActionInterpreter::_FunctionAptActionIncrement },
    { AptActionInterpreter::_FunctionAptActionDecrement },
    { AptActionInterpreter::_FunctionAptActionCallMethod },
    { AptActionInterpreter::_FunctionAptActionNewMethod },
    { AptActionInterpreter::_FunctionAptActionInstanceOf },
    { AptActionInterpreter::_FunctionAptActionEnumerate2 },
    { AptActionInterpreter::_FunctionAptActionPushThis },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionPushGlobal },
    { AptActionInterpreter::_FunctionAptActionPush0 },
    { AptActionInterpreter::_FunctionAptActionPush1 },
    { AptActionInterpreter::_FunctionAptActionCallFuncAndPop },
    { AptActionInterpreter::_FunctionAptActionCallFuncSetVar },
    { AptActionInterpreter::_FunctionAptActionCallMethodPop },
    { AptActionInterpreter::_FunctionAptActionCallMethodSetVar },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionBitAnd },
    { AptActionInterpreter::_FunctionAptActionBitOr },
    { AptActionInterpreter::_FunctionAptActionBitXor },
    { AptActionInterpreter::_FunctionAptActionBitLShift },
    { AptActionInterpreter::_FunctionAptActionBitRShift },
    { AptActionInterpreter::_FunctionAptActionBitURShift },
    { AptActionInterpreter::_FunctionAptActionStrictEquals },
    { AptActionInterpreter::_FunctionAptActionGreater },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionExtends },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionPushThisVariable },
    { AptActionInterpreter::_FunctionAptActionPushGlobalVariable },
    { AptActionInterpreter::_FunctionAptActionPushZeroSetVar },
    { AptActionInterpreter::_FunctionAptActionPushTrue },
    { AptActionInterpreter::_FunctionAptActionPushFalse },
    { AptActionInterpreter::_FunctionAptActionPushNULL },
    { AptActionInterpreter::_FunctionAptActionPushUndefined },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionGotoFrame },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionGetUrl },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionStoreRegister },
    { AptActionInterpreter::_FunctionAptActionDefineDictionary },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionWaitForFrame },
    { AptActionInterpreter::_FunctionAptActionSetTarget },
    { AptActionInterpreter::_FunctionAptActionGotoLabel },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionDefineFunction2 },
    { AptActionInterpreter::_FunctionAptActionTry },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionWith },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionPush },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionBranchAlways },
    { AptActionInterpreter::_FunctionAptActionGetUrl2 },
    { AptActionInterpreter::_FunctionAptActionDefineFunction },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionBranchIfTrue },
    { AptActionInterpreter::_FunctionAptActionCallFrame },
    { AptActionInterpreter::_FunctionAptActionGotoFrame2 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionPushString },
    { AptActionInterpreter::_FunctionAptActionPushStringDictByte },
    { AptActionInterpreter::_FunctionAptActionPushStringDictWord },
    { AptActionInterpreter::_FunctionAptActionPushStringGetVar },
    { AptActionInterpreter::_FunctionAptActionPushStringGetMember },
    { AptActionInterpreter::_FunctionAptActionPushStringSetVar },
    { AptActionInterpreter::_FunctionAptActionPushStringSetMember },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { AptActionInterpreter::_FunctionAptActionStringDictByteGetVar },
    { AptActionInterpreter::_FunctionAptActionStringDictByteGetMember },
    { AptActionInterpreter::_FunctionAptActionDictCallFuncPop },
    { AptActionInterpreter::_FunctionAptActionDictCallFuncSetVar },
    { AptActionInterpreter::_FunctionAptActionDictCallMethodPop },
    { AptActionInterpreter::_FunctionAptActionDictCallMethodSetVar },
    { AptActionInterpreter::_FunctionAptActionPushFloat },
    { AptActionInterpreter::_FunctionAptActionPushByte },
    { AptActionInterpreter::_FunctionAptActionPushWord },
    { AptActionInterpreter::_FunctionAptActionPushDWord },
    { AptActionInterpreter::_FunctionAptActionBranchIfFalse },
};

const unsigned char* AptActionInterpreter::runStream(const unsigned char* aActionStream,
                                                     AptCIH* pCurrentContext,
                                                     int nMaxStreamBytes,
                                                     AptCharacterInst* pParentCharacter)
{
    LocalContextT context;
    Actions eAction;
    if (nMaxStreamBytes == -1)
    {
        thisStack.push(pCurrentContext);
    }
    context.pCurrentContext = pCurrentContext;
    context.pCurWith = NULL;
    context.pInstruction = aActionStream;
    context.pRemoveWithAt = NULL;
    context.pSuper = getVariable(pCurrentContext, NULL, StringPool::GetString(SC_super), 1, 1, 0);
    context.bEncounteredReturn = false;
    context.pParentCharacter = pParentCharacter;
    int nPrevoiousStackFrameBase = mnStackFrameBase;
    mnStackFrameBase = stack.GetSize();
    while (!doUnwindStack())
    {
        if (context.pRemoveWithAt && context.pInstruction == context.pRemoveWithAt)
        {
            context.pCurWith->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(2983));
            context.pCurWith = NULL;
            context.pRemoveWithAt = NULL;
        }
        eAction = (Actions)*context.pInstruction++;
        if (context.bEncounteredReturn)
        {
            break;
        }
        if (nMaxStreamBytes >= 0 && context.pInstruction - aActionStream > nMaxStreamBytes)
        {
            stackPush(gpUndefinedValue);
            break;
        }
        if (eAction == AptActionEnd)
        {
            if (nMaxStreamBytes >= 0)
            {
                stackPush(gpUndefinedValue);
            }
            break;
        }
        sGlobalTable[eAction].mFunctionPointer(this, &context);
    }
    int nStackSizePost = stack.GetSize();
    if (nMaxStreamBytes >= 0 && nStackSizePost > mnStackFrameBase)
    {
        stack.Pop(nStackSizePost - mnStackFrameBase - 1);
    }
    else if (nStackSizePost > mnStackFrameBase)
    {
        stack.Pop(nStackSizePost - mnStackFrameBase);
    }
    mnStackFrameBase = nPrevoiousStackFrameBase;
    if (nMaxStreamBytes == -1)
    {
        thisStack.pop();
    }
    int iStackSize = stack.GetSize();
    bool bRelease = false;
    if (iStackSize == 0)
    {
        bRelease = true;
    }
    else if (iStackSize == 1 && stack.At(0) == gpUndefinedValue)
    {
        bRelease = true;
    }
    if (bRelease)
    {
        if (gpValuesToRelease->GetNumValues())
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
    return context.pInstruction;
}

void _escape(EAStringC& sEsc)
{
    char strBuffer[6] = { 0 };
    char strBuffer1[2] = { 0 };
    EAStringC sUnescapedCopy;
    sUnescapedCopy.Reserve(sEsc.Size() * 3);
    const char* pBuffer = sEsc.c_str();
    strBuffer1[1] = 0;
    for (;;)
    {
        unsigned char cChar = *pBuffer++;
        if (!cChar)
        {
            break;
        }
        if (!isascii(cChar) || !isalnum(cChar))
        {
            sprintf(strBuffer, "%%%X", cChar);
            sUnescapedCopy += strBuffer;
        }
        else
        {
            strBuffer1[0] = cChar;
            sUnescapedCopy += strBuffer1;
        }
    }
    sEsc = sUnescapedCopy;
}

char _escape2Char(char a, const char b)
{
    char sBuf[3];
    if (!isxdigit(a))
    {
        return b;
    }
    sBuf[0] = a;
    sBuf[1] = b;
    sBuf[2] = 0;
    unsigned long x = strtoul(sBuf, NULL, 16);
    return x;
}

void _unEscape(EAStringC& sEsc)
{
    char strBuffer[2] = "*";
    EAStringC sUnescapedCopy;
    sUnescapedCopy.Reserve(sEsc.Size());
    const char* pBuffer = sEsc.c_str();
    for (;;)
    {
        unsigned char cChar = *pBuffer++;
        if (!cChar)
        {
            break;
        }
        if (cChar == '+')
        {
            strBuffer[0] = ' ';
        }
        else if (cChar == '%' && pBuffer[0])
        {
            strBuffer[0] = _escape2Char(pBuffer[0], pBuffer[1]);
            pBuffer += 2;
        }
        else
        {
            strBuffer[0] = cChar;
        }
        sUnescapedCopy += strBuffer;
    }
    sEsc = sUnescapedCopy;
}

const char* AptActionInterpreter::urlDecode(const char* szURL, EAStringC& sKey, EAStringC& sValue)
{
    const char* szCur = szURL;
    const char* szEquals = NULL;
    sKey.Clear();
    sValue.Clear();
    while (szCur && *szCur && *szCur != '&')
    {
        if (*szCur == '=')
        {
            szEquals = szCur;
        }
        szCur++;
    }
    if (szEquals)
    {
        sKey.Append(szURL, szEquals - szURL);
        _unEscape(sKey);
        sValue.Append(szEquals + 1, szCur - (szEquals + 1));
        _unEscape(sValue);
        if (*szCur == '&')
        {
            szCur++;
        }
    }
    else
    {
        szCur = NULL;
    }
    return szCur;
}

bool AptActionInterpreter::isFSCommand(const char* szCommand)
{ return strncmp(szCommand, FSCOMMAND, strlen(FSCOMMAND)) == 0; }

int AptActionInterpreter::doFSCommand(const char* szCommand, const char* szParams)
{
    gAptFuncs.pfnCommand((char*)szCommand + strlen(FSCOMMAND), (char*)szParams);
    return 1;
}

void AptActionInterpreter::_FunctionAptActionEnd(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionNextFrame(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptCIH* pCIH = pLocalContext->pCurrentContext->c_cih(false);
    pCIH->jumpToFrame(pCIH->getSpriteInstBase()->nFrame + 1);
    pCIH->getSpriteInstBase()->bIsPlaying = 0;
}

void AptActionInterpreter::_FunctionAptActionPrevFrame(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptCIH* pCIH = pLocalContext->pCurrentContext->c_cih(false);
    pCIH->jumpToFrame(pCIH->getSpriteInstBase()->nFrame - 1);
    pCIH->getSpriteInstBase()->bIsPlaying = 0;
}

void AptActionInterpreter::_FunctionAptActionPlay(AptActionInterpreter* const pInterpreter,
                                                  AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptCIH* pCurrentContext = pLocalContext->pCurrentContext;
    if (!pCurrentContext->isUndefined() && !pCurrentContext->isLevelInst())
    {
        if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH(false))
        {
            pLocalContext->pCurWith->c_cih(false)->getSpriteInstBase()->bIsPlaying = 1;
            return;
        }
        if (pLocalContext->pCurrentContext->isCIH(false))
        {
            pCurrentContext->c_cih(false)->getSpriteInstBase()->bIsPlaying = 1;
        }
    }
}

void AptActionInterpreter::_FunctionAptActionStop(AptActionInterpreter* const pInterpreter,
                                                  AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptCIH* pCurrentContext = pLocalContext->pCurrentContext;
    if (!pCurrentContext->isUndefined() && !pCurrentContext->isLevelInst() && pCurrentContext->pData)
    {
        pCurrentContext->c_cih(false)->getSpriteInstBase()->bIsPlaying = 0;
    }
}

void AptActionInterpreter::_FunctionAptActionToggleQuality(AptActionInterpreter*, AptActionInterpreter::LocalContextT*)
{
}

void AptActionInterpreter::_FunctionAptActionStopSounds(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionAdd(AptActionInterpreter* const pInterpreter,
                                                 AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iA + iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fA + fB);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionSubtract(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iB - iA);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fB - fA);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionMultiply(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iA * iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fA * fB);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionDivide(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        float fFloat1 = pA->toFloat();
        float fFloat2 = pB->toFloat();
        pResult = fFloat1 == 0.0f ? (AptValue*)gpUndefinedValue : AptFloat::Create(fFloat2 / fFloat1);
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionEquals(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA == iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fabsf(fA - fB) < 0.001);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionLessThan(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iB < iA);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fB < fA);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionAnd(AptActionInterpreter* const pInterpreter,
                                                 AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA && iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fA != 0.0f && fB != 0.0f);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionOr(AptActionInterpreter* const pInterpreter,
                                                AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA || iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fA != 0.0f || fB != 0.0f);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionNot(AptActionInterpreter* const pInterpreter,
                                                 AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pRetValue = AptBoolean::Create(!pValue->toBool());
    pInterpreter->stackPop();
    pInterpreter->stackPush(pRetValue);
}

void AptActionInterpreter::_FunctionAptActionStringEquals(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    int nResult = 0;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined())
        {
            nResult = 1;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        switch (nResult)
        {
            case 0:
                break;
            case 1:
                pResult = gpUndefinedValue;
                break;
            case 2:
                pResult = AptBoolean::Create(true);
                break;
        }
    }
    if (!pResult)
    {
        EAStringC sAString;
        EAStringC sBString;
        pA->toString(sAString);
        pB->toString(sBString);
        if (sAString == sBString)
        {
            nResult = 1;
        }
        pResult = AptBoolean::Create(nResult);
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionStringLength(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    EAStringC sAString;
    pA->toString(sAString);
    AptInteger* pResult = AptInteger::Create(sAString.GetLength());
    pInterpreter->stackPop(1);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionSubString(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pCount = pInterpreter->stackAt(0);
    AptValue* pIndex = pInterpreter->stackAt(1);
    AptValue* pStr = pInterpreter->stackAt(2);
    int nCount = pCount->toInteger();
    int nIndex = pIndex->toInteger() - 1;
    if (nIndex < 0)
    {
        nIndex = 0;
    }
    EAStringC sString;
    pStr->toString(sString);
    AptString* pSubStr = AptString::Create();
    if (nCount == 0)
    {
        pSubStr->str.Clear();
    }
    else if (nCount < 0)
    {
        pSubStr->str = sString.UTF8_Mid(nIndex);
    }
    else
    {
        pSubStr->str = sString.UTF8_Mid(nIndex, nCount);
    }
    pInterpreter->stackPop(3);
    pInterpreter->stackPush(pSubStr);
}

void AptActionInterpreter::_FunctionAptActionPop(AptActionInterpreter* const pInterpreter,
                                                 AptActionInterpreter::LocalContextT* const pLocalContext)
{
    int stackElements = pInterpreter->stack.GetSize();
    if (stackElements > pInterpreter->mnStackFrameBase)
    {
        pInterpreter->stackPop();
    }
    if (stackElements == 1)
    {
        if (gpValuesToRelease->GetNumValues())
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
}

void AptActionInterpreter::_FunctionAptActionToInteger(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pValue->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nInt = pValue->toInteger();
        pResult = AptInteger::Create(nInt);
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionGetVariable(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pName = pInterpreter->stackAt(0);
    if (!pName->isUndefined())
    {
        EAStringC sBuf;
        pName->toString(sBuf);
        AptValue* pValue =
            pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sBuf, 1, 1, 0);
        pInterpreter->stackPop();
        pInterpreter->stackPush(pValue);
    }
}

void AptActionInterpreter::_FunctionAptActionSetVariable(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    EAStringC sBuf;
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pName = pInterpreter->stackAt(1);
    pName->toString(sBuf);
    pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sBuf, pValue, 1, 1, 0);
    pInterpreter->stackPop(2);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionSetTarget2(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pObject = pInterpreter->stackAt(0);
    EAStringC sBuf;
    pObject->toString(sBuf);
    if (sBuf.Size() == 0)
    {
        if (pLocalContext->pCurWith)
        {
            pLocalContext->pCurWith->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(4323));
        }
        pLocalContext->pCurWith = NULL;
    }
    else
    {
        AptValue* pTarget = getObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sBuf);
        pLocalContext->pRemoveWithAt = NULL;
        pLocalContext->pCurWith = pTarget;
        pTarget->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(4333));
    }
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionStringAdd(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    if (AptGetSwfVersion() == 7)
    {
        AptString* sUndef = AptString::Create();
        sUndef->cpy(*StringPool::GetString(SC_Undefined));
        if (pA->isUndefined())
        {
            pA = sUndef;
        }
        if (pB->isUndefined())
        {
            pB = sUndef;
        }
    }
    AptValue* pResult = _concatAsStrings(pA, pB);
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionGetProperty(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pIndex = pInterpreter->stackAt(0);
    AptValue* pTarget = pInterpreter->stackAt(1);
    AptValue* pObject;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget, &pObject);
    if (pObject)
    {
        int nInt = pIndex->toInteger();
        AptValue* pPropValue = pInterpreter->getVariable(pObject, pLocalContext->pCurWith,
                                                         StringPool::GetString(gaszPropertyNames[nInt]), 1, 1, 0);
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(pPropValue);
        return;
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(gpUndefinedValue);
}

void AptActionInterpreter::_FunctionAptActionSetProperty(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pIndex = pInterpreter->stackAt(1);
    AptValue* pTarget = pInterpreter->stackAt(2);
    AptValue* pObject;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget, &pObject);
    int nInt = pIndex->toInteger();
    if (pObject)
    {
        pInterpreter->setVariable(pObject, pLocalContext->pCurWith, StringPool::GetString(gaszPropertyNames[nInt]),
                                  pValue, 1, 1, 0);
    }
    pInterpreter->stackPop(3);
}

void AptActionInterpreter::_FunctionAptActionCloneSprite(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pDepth = pInterpreter->stackAt(0);
    AptValue* pTarget = pInterpreter->stackAt(1);
    AptValue* pSource = pInterpreter->stackAt(2);
    int nDepthInt = pDepth->toInteger();
    pInterpreter->_doCloneSprite(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pSource, pTarget, nDepthInt,
                                 NULL);
    pInterpreter->stackPop(3);
}

void AptActionInterpreter::_FunctionAptActionRemoveSprite(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pPath = pInterpreter->stackAt(0);
    if (!pPath->isUndefined())
    {
        AptValue* pObject;
        valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pPath, &pObject);
        if (pObject && pObject->isCIH(false))
        {
            AptCIH* pCIH = pObject->c_cih(false);
            AptCharacterSpriteInstBase* pParentInst = pCIH->pParent->getSpriteInstBase();
            pParentInst->displayList.removeClonedObject(pCIH);
        }
    }
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionTrace(AptActionInterpreter* const pInterpreter,
                                                   AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptString* sUndef = NULL;
    EAStringC sStr;
    if (AptGetSwfVersion() == 7)
    {
        if (pValue->isUndefined())
        {
            sUndef = AptString::Create();
            sUndef->cpy(*StringPool::GetString(SC_Undefined));
            sUndef->toString(sStr);
        }
    }
    if (!sUndef)
    {
        pValue->toString(sStr);
    }
    EAStringC sTraceStr("AptTrace: ");
    sTraceStr += sStr;
    sTraceStr += "\n";
    gAptFuncs.pfnDebugPrint("%s", sTraceStr.ConstRawPtr());
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionStartDragMovie(AptActionInterpreter* const pInterpreter,
                                                            AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pTarget = pInterpreter->stackAt(0);
    if (pTarget->isString())
    {
        AptValue* pContext = NULL;
        EAStringC sVar;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget->c_string()->GetInternalString(),
                   &pContext, sVar);
        pTarget = pInterpreter->getVariable(pContext, pLocalContext->pCurWith, &sVar, 1, 1, 0);
    }
    int nParams = 3;
    pTarget->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(4638));
    gpPool->pDragMC = pTarget;
    gpPool->mDragPos.tx = 0.0f;
    gpPool->mDragPos.ty = 0.0f;
    gpPool->mDragPos.a = -9999.0f;
    gpPool->mDragPos.b = -9999.0f;
    gpPool->mDragPos.c = -9999.0f;
    gpPool->mDragPos.d = -9999.0f;
    if (!pInterpreter->stackAt(1)->isInteger())
    {
        gpPool->mDragPos.tx = gpPool->nXMousePos - pTarget->c_cih(false)->matrix.tx;
        gpPool->mDragPos.ty = gpPool->nYMousePos - pTarget->c_cih(false)->matrix.ty;
    }
    if (pInterpreter->stackAt(2)->isInteger())
    {
        nParams += 4;
        gpPool->mDragPos.d = pInterpreter->stackAt(3)->toFloat();
        gpPool->mDragPos.c = pInterpreter->stackAt(4)->toFloat();
        gpPool->mDragPos.b = pInterpreter->stackAt(5)->toFloat();
        gpPool->mDragPos.a = pInterpreter->stackAt(6)->toFloat();
    }
    pInterpreter->stackPop(nParams);
}

void AptActionInterpreter::_FunctionAptActionStopDragMovie(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{
    if (gpPool->pDragMC)
    {
        gpPool->pDragMC->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(4686));
    }
    gpPool->pDragMC = gpUndefinedValue;
}

void AptActionInterpreter::_FunctionAptActionStringLessThan(AptActionInterpreter*, AptActionInterpreter::LocalContextT*)
{
}

void AptActionInterpreter::_FunctionAptActionRandom(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pMax = pInterpreter->stackAt(0);
    int nRand;
    if (pMax->isUndefined())
    {
        nRand = 0;
    }
    else
    {
        nRand = AptRand() % pMax->toInteger();
    }
    AptInteger* pRand = AptInteger::Create(nRand);
    pInterpreter->stackPop();
    pInterpreter->stackPush(pRand);
}

void AptActionInterpreter::_FunctionAptActionMBLength(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionCharToAscii(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionAsciiToChar(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pVal = pInterpreter->stackAt(0);
    if (!pVal->isUndefined())
    {
        AptString* pTargetString = AptString::Create();
        pTargetString->str = EAStringC((unsigned int)pVal->toInteger(), 1);
        pInterpreter->stackPop();
        pInterpreter->stackPush(pTargetString);
    }
    else
    {
        pInterpreter->stackPop();
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionGetTimer(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(AptInteger::Create(gnCurTick)); }

void AptActionInterpreter::_FunctionAptActionMBSubString(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionMBCharToAscii(AptActionInterpreter*, AptActionInterpreter::LocalContextT*)
{
}

void AptActionInterpreter::_FunctionAptActionMBAsciiToChar(AptActionInterpreter*, AptActionInterpreter::LocalContextT*)
{
}

void AptActionInterpreter::_FunctionAptActionDelete(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pName = pInterpreter->stackAt(0);
    AptValue* pObject = pInterpreter->stackAt(1);
    if (pObject->ContainsNativeHashVirtual())
    {
        EAStringC sBuf;
        pName->toString(sBuf);
        pInterpreter->setVariable(pObject, pLocalContext->pCurWith, &sBuf, NULL, 1, 1, 0);
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(AptInteger::Create(1));
}

void AptActionInterpreter::_FunctionAptActionDelete2(AptActionInterpreter* const pInterpreter,
                                                     AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pName = pInterpreter->stackAt(0);
    EAStringC sBuf;
    pName->toString(sBuf);
    pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sBuf, NULL, 1, 1, 0);
    pInterpreter->stackPop();
    pInterpreter->stackPush(AptInteger::Create(1));
}

void AptActionInterpreter::_FunctionAptActionDefineLocal(AptActionInterpreter* const pInterpreter,
                                                         AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pVariable = pInterpreter->stackAt(1);
    if (pInterpreter->mpCurrentFunction)
    {
        pInterpreter->mpCurrentFunction->SetInLocalScope(pVariable->c_string()->GetInternalString(), pValue);
    }
    else
    {
        pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith,
                                  pVariable->c_string()->GetInternalString(), pValue, 0, 1, 0);
    }
    pInterpreter->stackPop(2);
}

void AptActionInterpreter::_FunctionAptActionCallFunction(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pName = pInterpreter->stackAt(0);
    AptValue* pParams = pInterpreter->stackAt(1);
    EAStringC sVar;
    int nParams = pParams->toInteger();
    AptValue* pFunctionValue = pName;
    AptValue* pContext = NULL;
    if (pFunctionValue->isArray())
    {
        pFunctionValue = pFunctionValue->c_array()->get(0);
    }
    if (pFunctionValue->isString())
    {
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith,
                   pFunctionValue->c_string()->GetInternalString(), &pContext, sVar);
        pFunctionValue = pInterpreter->getVariable(pContext, pLocalContext->pCurWith, &sVar, 1, 1, 0);
    }
    pFunctionValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(5116));
    pInterpreter->stackPop(2);
    pInterpreter->callFunction(pContext ? pContext : pLocalContext->pCurrentContext, pFunctionValue, nParams);
    pFunctionValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(5144));
}

void AptActionInterpreter::_FunctionAptActionReturn(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{ pLocalContext->bEncounteredReturn = true; }

void AptActionInterpreter::_FunctionAptActionModulo(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        float fFloat1 = pA->toFloat();
        pResult = fFloat1 == 0.0f ? (AptValue*)gpUndefinedValue : AptFloat::Create(fmodf(pB->toFloat(), fFloat1));
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionNewObject(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pObjectName = pInterpreter->stackAt(0);
    AptValue* pParams = pInterpreter->stackAt(1);
    EAStringC sObject;
    pObjectName->toString(sObject);
    int nParams = pParams->toInteger();
    pInterpreter->stackPop(2);
    AptObject* pObject =
        pInterpreter->_createObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sObject, nParams);
    if (pObject)
    {
        pInterpreter->stackPush(pObject);
        pObject->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(5287));
    }
    else
    {
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionDefineLocal2(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptScriptFunctionBase* pFunction;
    AptValue* pVariable = pInterpreter->stackAt(0);
    EAStringC* pName = pVariable->c_string()->GetInternalString();
    pFunction = pInterpreter->mpCurrentFunction;
    if (pFunction)
    {
        if (!pFunction->ExistsInLocalScope(pName))
        {
            pFunction->SetInLocalScope(pName, gpUndefinedValue);
        }
    }
    else
    {
        AptValue* pOldValue =
            pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pName, 0, 1, 0);
        if (pOldValue->isUndefined())
        {
            pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pName, gpUndefinedValue,
                                      0, 1, 0);
        }
    }
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionInitArray(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pNumElements = pInterpreter->stackAt(0);
    int nNumElements = pNumElements->toInteger();
    pInterpreter->stackPop();
    AptArray* pArray = new AptArray();
    pArray->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(5372));
    for (int i = 0; i < nNumElements; i++)
    {
        pArray->set(i, pInterpreter->stackAt(i));
    }
    pInterpreter->stackSafePop(nNumElements);
    pInterpreter->stackPushNoInc(pArray);
}

void AptActionInterpreter::_FunctionAptActionInitObject(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pNumElements = pInterpreter->stackAt(0);
    int nNumElements = pNumElements->toInteger();
    pInterpreter->stackPop();
    AptObject* pObject = pInterpreter->_createObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith,
                                                     StringPool::GetString(SC_Object));
    if (pObject)
    {
        int i;
        int stkReg;
        for (i = 0, stkReg = 0; i < nNumElements; i++, stkReg += 2)
        {
            AptValue* pValue = pInterpreter->stackAt(stkReg);
            AptValue* pName = pInterpreter->stackAt(stkReg + 1);
            EAStringC sBuf;
            pName->toString(sBuf);
            pObject->Set(&sBuf, pValue);
        }
        pInterpreter->stackPop(nNumElements * 2);
        pInterpreter->stackPush(pObject);
        pObject->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(5443));
        return;
    }
    pInterpreter->stackSafePop(nNumElements * 2);
    pInterpreter->stackPush(gpUndefinedValue);
}

void AptActionInterpreter::_FunctionAptActionTypeOf(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptString* pString = AptString::Create();
    if (pValue->getIsDefined())
    {
        if (pValue->isInteger() || pValue->isFloat())
        {
            pString->cpy(*StringPool::GetString(SC_Number));
        }
        else if (pValue->isBoolean())
        {
            pString->cpy(*StringPool::GetString(SC_Boolean));
        }
        else if (pValue->isString())
        {
            pString->cpy(*StringPool::GetString(SC_String));
        }
        else if (pValue->isObject() || pValue->isArray())
        {
            pString->cpy(*StringPool::GetString(SC_Object));
        }
        else if (pValue->isCIH(false))
        {
            if (pValue->c_cih(false)->isSpriteInst(false) || pValue->c_cih(false)->isAnimationInst(false))
            {
                pString->cpy(*StringPool::GetString(SC_MovieClip));
            }
            else if (pValue->c_cih(false)->isLevelInst())
            {
                pString->cpy(*StringPool::GetString(SC_Undefined));
            }
            else
            {
                pString->cpy(*StringPool::GetString(SC_Object));
            }
        }
        else if (pValue->isNone())
        {
            pString->cpy(*StringPool::GetString(SC_null));
        }
        else if (pValue->isUndefined())
        {
            pString->cpy(*StringPool::GetString(SC_Undefined));
        }
        else if (pValue->isScriptFunction() || pValue->isNativeFunction())
        {
            pString->cpy(*StringPool::GetString(SC_Function));
        }
    }
    else
    {
        pString->cpy(*StringPool::GetString(SC_Undefined));
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pString);
}

void AptActionInterpreter::_FunctionAptActionTargetPath(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    EAStringC sBuf;
    AptValue* pObject = pInterpreter->stackAt(0);
    AptValue* pContext;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pObject, &pContext);
    if (pContext)
    {
        if (pContext->isCIH(false))
        {
            getName(pContext->c_cih(false), sBuf);
        }
        else
        {
            sBuf = EAStringC("");
        }
        AptString* pTargetString = AptString::Create();
        pTargetString->str = sBuf;
        pInterpreter->stackPop();
        pInterpreter->stackPush(pTargetString);
    }
    else
    {
        pInterpreter->stackPop();
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionEnumerate(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->_doEnumerate(pLocalContext->pCurrentContext, pLocalContext->pCurWith); }

void AptActionInterpreter::_FunctionAptActionAdd2(AptActionInterpreter* const pInterpreter,
                                                  AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    int nSwfVersion = AptGetSwfVersion();
    if (pA->isString() || pB->isString())
    {
        if (nSwfVersion == 7)
        {
            if (pA->isUndefined())
            {
                pA = AptString::Create();
                pA->c_string()->cpy(*StringPool::GetString(SC_Undefined));
            }
            if (pB->isUndefined())
            {
                pB = AptString::Create();
                pB->c_string()->cpy(*StringPool::GetString(SC_Undefined));
            }
        }
        AptString* pBA = _concatAsStrings(pA, pB);
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(pBA);
        return;
    }
    if ((pA->isInteger() || pB->isInteger()) && !pA->isFloat() && !pB->isFloat())
    {
        if (nSwfVersion == 7)
        {
            if (pA->isUndefined() || pB->isUndefined())
            {
                pInterpreter->stackPop(2);
                pInterpreter->stackPush(gpUndefinedValue);
                return;
            }
        }
        int nInt1 = pA->toInteger();
        int nInt2 = pB->toInteger();
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(AptInteger::Create(nInt1 + nInt2));
        return;
    }
    if (nSwfVersion == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
    }
    float fFloat1 = pA->toFloat();
    float fFloat2 = pB->toFloat();
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(AptFloat::Create(fFloat1 + fFloat2));
}

void AptActionInterpreter::_FunctionAptActionLessThan2(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    int nResult;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
    }
    if (pA->isString() && pB->isString())
    {
        nResult =
            strcmp(pB->c_string()->GetInternalString()->c_str(), pA->c_string()->GetInternalString()->c_str()) < 0;
    }
    else
    {
        if (_isNaN(pA) || _isNaN(pB))
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
        if (pA->isFloat() || pB->isFloat())
        {
            nResult = pB->toFloat() < pA->toFloat();
        }
        else
        {
            nResult = pB->toInteger() < pA->toInteger();
        }
    }
    AptBoolean* pResult = AptBoolean::Create(nResult);
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

void AptActionInterpreter::_FunctionAptActionEquals2(AptActionInterpreter* const pInterpreter,
                                                     AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    int nResult = 0;
    if (pA->getVtblIndex() == AptVFT_CharacterLevelInst)
    {
        pA = gpUndefinedValue;
    }
    if (pB->getVtblIndex() == AptVFT_CharacterLevelInst)
    {
        pB = gpUndefinedValue;
    }
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined())
        {
            nResult = 1;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        if (nResult > 0)
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(AptBoolean::Create(nResult == 2));
            return;
        }
    }
    if (((pA->isInteger() || pA->isFloat() || pA->isBoolean() || pA->isString()) &&
         (pB->isInteger() || pB->isFloat() || pB->isBoolean() || pB->isString())) ||
        pA->getVtblIndex() == pB->getVtblIndex())
    {
        if (pA->isUndefined())
        {
            nResult = 1;
        }
        else if (pA->isInteger() && pB->isInteger())
        {
            nResult = pA->toInteger() == pB->toInteger();
        }
        else if (pA->isFloat() && pB->isFloat())
        {
            nResult = pA->toFloat() == pB->toFloat();
        }
        else if (pA->isString() && pB->isString())
        {
            if (*pB->c_string()->GetInternalString() == *pA->c_string()->GetInternalString())
            {
                nResult = 1;
            }
        }
        else if (((pA->isInteger() || pA->isFloat()) && !_isNaN(pB)) ||
                 ((pB->isInteger() || pB->isFloat()) && !_isNaN(pA)))
        {
            bool fStrAIsFloat = false;
            bool fStrBIsFloat = false;
            if (pA->isString() || pA->isFloat())
            {
                if (pA->isFloat() || pA->c_string()->GetInternalString()->Find('.', 0) != -1)
                {
                    fStrAIsFloat = true;
                }
            }
            if (pB->isString() || pB->isFloat())
            {
                if (pB->isFloat() || pB->c_string()->GetInternalString()->Find('.', 0) != -1)
                {
                    fStrBIsFloat = true;
                }
            }
            if (pA->isInteger())
            {
                int nA = pA->toInteger();
                if (fStrBIsFloat)
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(nA - fB) < 0.001f;
                }
                else
                {
                    int nB = pB->toInteger();
                    nResult = nA == nB;
                }
            }
            else if (pB->isInteger())
            {
                int nB = pB->toInteger();
                if (fStrAIsFloat)
                {
                    float fA = pA->toFloat();
                    nResult = fabsf(fA - nB) < 0.001f;
                }
                else
                {
                    int nA = pA->toInteger();
                    nResult = nA == nB;
                }
            }
            else
            {
                float fA = pA->toFloat();
                float fB = pB->toFloat();
                nResult = fabsf(fA - fB) < 0.001f;
            }
        }
        else if (pA->isString() && !pB->isBoolean())
        {
            EAStringC sAString;
            EAStringC sBString;
            pA->toString(sAString);
            pB->toString(sBString);
            nResult = sAString == sBString;
        }
        else if (pA->isBoolean() && !pB->isString())
        {
            nResult = pA->toInteger() == pB->toInteger();
        }
        else
        {
            nResult = pA == pB;
        }
    }
    else if (pA->isUndefined() && pB->isUndefined())
    {
        nResult = 1;
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(AptBoolean::Create(nResult));
}

void AptActionInterpreter::_FunctionAptActionToNumber(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    if (!pValue->isFloat() && !pValue->isInteger())
    {
        AptValue* pNew = gpUndefinedValue;
        if (!_isNaN(pValue))
        {
            if (AptGetSwfVersion() == 7)
            {
                if (pValue->isUndefined())
                {
                    pInterpreter->stackPop();
                    pInterpreter->stackPush(pNew);
                    return;
                }
            }
            EAStringC sBuf;
            pValue->toString(sBuf);
            int place = sBuf.UTF8_Find(".", 0);
            if (place != -1 && place != sBuf.Size())
            {
                pNew = AptFloat::Create(pValue->toFloat());
            }
            else
            {
                pNew = AptInteger::Create(pValue->toInteger());
            }
        }
        pInterpreter->stackPop();
        pInterpreter->stackPush(pNew);
    }
}

void AptActionInterpreter::_FunctionAptActionToString(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    if (!pValue->isString())
    {
        if (AptGetSwfVersion() == 7)
        {
            if (pValue->isUndefined())
            {
                AptString* pUndef = AptString::Create();
                pUndef->cpy(*StringPool::GetString(SC_Undefined));
                pInterpreter->stackPop();
                pInterpreter->stackPush(pUndef);
                return;
            }
        }
        EAStringC sBuf;
        pValue->toString(sBuf);
        pInterpreter->stackPop();
        AptString* pStr = AptString::Create();
        pStr->str = sBuf;
        pInterpreter->stackPush(pStr);
    }
}

void AptActionInterpreter::_FunctionAptActionPushDuplicate(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    pInterpreter->stackPush(pValue);
}

void AptActionInterpreter::_FunctionAptActionStackSwap(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue1 = pInterpreter->stackAt(0);
    AptValue* pValue2 = pInterpreter->stackAt(1);
    pInterpreter->stackPopNoDec();
    pInterpreter->stackPopNoDec();
    pInterpreter->stackPushNoInc(pValue1);
    pInterpreter->stackPushNoInc(pValue2);
}

void AptActionInterpreter::_FunctionAptActionGetMember(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pName = pInterpreter->stackAt(0);
    AptValue* pObject = pInterpreter->stackAt(1);
    if (pObject->isUndefined() || pName->isUndefined())
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(gpUndefinedValue);
        return;
    }
    if (pObject->isArray() && (pName->isInteger() || pName->isFloat()))
    {
        AptArray* pArray = pObject->c_array();
        AptValue* pValue = pArray->get(pName->toInteger());
        pInterpreter->stackPopAndPush(2, pValue);
        return;
    }
    if (pObject->isExtern())
    {
        AptValue* pValue = gAptFuncs.pfnGetExternVariable(pName->c_string()->GetInternalString()->c_str());
        pInterpreter->stackPopAndPush(2, pValue);
        return;
    }
    EAStringC sBuf;
    pName->toString(sBuf);
    AptValue* pValue = pInterpreter->getVariable(pObject, NULL, &sBuf, 1, 0, 1);
    pInterpreter->stackPopAndPush(2, pValue);
}

void AptActionInterpreter::_FunctionAptActionSetMember(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->stackAt(0);
    AptValue* pName = pInterpreter->stackAt(1);
    AptValue* pObject = pInterpreter->stackAt(2);
    if (pObject->isArray() && (pName->isInteger() || pName->isFloat()))
    {
        AptArray* pArray = pObject->c_array();
        pArray->set(pName->toInteger(), pValue);
    }
    else if (pObject->ContainsNativeHashVirtual() || pObject->isCIH(false))
    {
        EAStringC sBuf;
        pName->toString(sBuf);
        pInterpreter->setVariable(pObject, pLocalContext->pCurWith, &sBuf, pValue, 1, 0, 1);
        if (sBuf == *StringPool::GetString(SC___proto__) && (pObject->isObject() || pObject->isCIH(false)))
        {
            pObject->setHasClass(1);
        }
    }
    else if (pObject->isExtern())
    {
        EAStringC sBuf;
        pValue->toString(sBuf);
        gAptFuncs.pfnSetExternVariable((char*)(const char*)*pName->c_string()->GetInternalString(),
                                       (char*)(const char*)sBuf);
    }
    pInterpreter->stackPop(3);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionIncrement(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pNumber = pInterpreter->stackAt(0);
    AptValue* pNew = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pNumber->isUndefined())
        {
            pNew = gpUndefinedValue;
        }
    }
    if (!pNew)
    {
        if (pNumber->isInteger())
        {
            pNew = AptInteger::Create(pNumber->toInteger() + 1);
        }
        else
        {
            pNew = AptFloat::Create(pNumber->toFloat() + 1.0f);
        }
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pNew);
}

void AptActionInterpreter::_FunctionAptActionDecrement(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pNumber = pInterpreter->stackAt(0);
    AptValue* pNew = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pNumber->isUndefined())
        {
            pNew = gpUndefinedValue;
        }
    }
    if (!pNew)
    {
        if (pNumber->isInteger())
        {
            pNew = AptInteger::Create(pNumber->toInteger() - 1);
        }
        else
        {
            pNew = AptFloat::Create(pNumber->toFloat() - 1.0f);
        }
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pNew);
}

void AptActionInterpreter::_FunctionAptActionCallMethod(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pFunction = pInterpreter->stackAt(0);
    AptValue* pObject = pInterpreter->stackAt(1);
    AptValue* pParams = pInterpreter->stackAt(2);
    int nParams = pParams->toInteger();
    EAStringC sFunction;
    bool bPushed = false;
    AptValue* pFunctionValue = NULL;
    if (pFunction == gpUndefinedValue)
    {
        sFunction = EAStringC("super");
        if (pObject->isPrototype())
        {
            pFunctionValue = pObject->c_prototype()->GetSuperConstructor();
        }
        else
        {
            pFunctionValue = pObject;
        }
    }
    else
    {
        pFunction->toString(sFunction);
    }
    if (!pObject->isUndefined())
    {
        AptValue* pObjectSave = pObject;
        pInterpreter->thisStack.push(pLocalContext->pCurrentContext);
        pInterpreter->stackPop();
        pInterpreter->stackPopNoDec();
        pInterpreter->stackPopNoDec();
        if (!pFunctionValue || pFunctionValue == gpUndefinedValue)
        {
            pFunctionValue = pInterpreter->getVariable(pObject, NULL, &sFunction, 1, 1, 0);
        }
        if (!pFunctionValue || pFunctionValue->isUndefined())
        {
            if (sFunction.EqualNoCase("apply") || sFunction.EqualNoCase("call"))
            {
                pFunctionValue = pObject;
                if (pParams->isInteger() || pParams->isFloat())
                {
                    if (nParams > 0)
                    {
                        pObject = pInterpreter->stackAt(0);
                        if (!pObject || pObject->isUndefined())
                        {
                            pObject = gpUndefinedValue;
                        }
                        pInterpreter->stackPop();
                        nParams--;
                    }
                    else
                    {
                        pObject = gpUndefinedValue;
                    }
                }
                else
                {
                    pObject = pParams;
                    AptValue* pActualParams = pInterpreter->stackAt(0);
                    nParams = pActualParams->toInteger();
                    if (nParams > 1)
                    {
                        AptValue* pThisObj = pInterpreter->stackAt(1);
                        if (pThisObj && !pThisObj->isUndefined())
                        {
                            pObject = pThisObj;
                        }
                        pInterpreter->stackPop();
                        nParams--;
                    }
                    pInterpreter->stackPop();
                }
                if (sFunction.EqualNoCase("apply"))
                {
                    AptValue* pValue1 = pInterpreter->stackAt(0);
                    if (pValue1->isArray())
                    {
                        pInterpreter->stackPop();
                        AptArray* pArrayObj = pValue1->c_array();
                        int nLength = pArrayObj->length();
                        nParams = nParams + nLength - 1;
                        for (int i = nLength - 1; i >= 0; i--)
                        {
                            pInterpreter->stackPush(pArrayObj->GetAt(i));
                        }
                    }
                }
            }
        }
        AptValue* pThisObj = pObject;
        if (pThisObj->getHasClass())
        {
            bool bIsGood = true;
            AptValue* pTmpPushValue = pThisObj;
            if (pInterpreter->withStack.size() == 0)
            {
                if (pThisObj == pLocalContext->pSuper)
                {
                    EAStringC pTmpStr("this");
                    pTmpPushValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, NULL, &pTmpStr, 1, 1, 0);
                }
            }
            else if (pInterpreter->withStack.size() != 0)
            {
                AptValue* pWithStkTop = pInterpreter->withStack.top();
                if (!pThisObj->isCIH(false) || pThisObj->c_cih(false)->pParent != pWithStkTop)
                {
                    if (pThisObj != pWithStkTop)
                    {
                        AptNativeHash* pNativeHash = pWithStkTop->GetNativeHashVirtual();
                        while (pNativeHash)
                        {
                            AptValue* pValue = pNativeHash->Get__Proto__();
                            if (pValue && pValue == pThisObj)
                            {
                                bIsGood = false;
                                break;
                            }
                            pNativeHash = pValue ? pValue->GetNativeHashVirtual() : NULL;
                        }
                    }
                }
            }
            if (bIsGood == true)
            {
                bPushed = true;
                if (pTmpPushValue->isObject())
                {
                    pTmpPushValue->c_object()->setInMainInst(1);
                }
                pInterpreter->withStack.push(pTmpPushValue);
            }
        }
        bool bStayAlive = false;
        if (pThisObj->getRefCount() == 1)
        {
            pThisObj->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6689));
            bStayAlive = true;
        }
        if (pThisObj->isMCInParentChain())
        {
            if (pThisObj == gpGlobalMovieclipPrototype)
            {
                pThisObj = pInterpreter->thisStack.at(1);
            }
            if (pThisObj == pLocalContext->pSuper)
            {
                if (pFunctionValue->isScriptFunction())
                {
                    AptScriptFunctionBase* pFuncBase = pFunctionValue->c_scriptfunction();
                    AptCIH* pOldCIH = pFuncBase->mpCIH;
                    pFuncBase->mpCIH = pLocalContext->pCurrentContext;
                    pInterpreter->callFunction(pThisObj, pFunctionValue, nParams);
                    pFuncBase->mpCIH = pOldCIH;
                }
                else
                {
                    pInterpreter->callFunction(pThisObj, pFunctionValue, nParams);
                }
            }
            else
            {
                pInterpreter->callFunction(pThisObj, pFunctionValue, nParams);
            }
        }
        else
        {
            pInterpreter->callFunction(pThisObj, pFunctionValue, nParams);
        }
        if (bPushed == true)
        {
            AptValue* pTmpTopVal = pInterpreter->withStack.top();
            if (pTmpTopVal->isObject())
            {
                pTmpTopVal->c_object()->setInMainInst(0);
            }
            pInterpreter->withStack.pop();
        }
        if (bStayAlive)
        {
            pThisObj->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6770));
        }
        if (pInterpreter->stack.Top() != gpUndefinedValue && pThisObj->isArray() &&
            (sFunction.EqualNoCase("pop") || sFunction.EqualNoCase("shift")))
        {
            pInterpreter->stack.Top()->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6788));
        }
        pInterpreter->thisStack.pop();
        pObjectSave->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6794));
        pParams->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6795));
    }
    else
    {
        pInterpreter->stackPop(nParams + 3);
        pInterpreter->stackPushNoInc(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionNewMethod(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pMethodName = pInterpreter->stackAt(0);
    AptValue* pScriptObjectName = pInterpreter->stackAt(1);
    AptValue* pParams = pInterpreter->stackAt(2);
    EAStringC sObject;
    pMethodName->toString(sObject);
    int nParams = pParams->toInteger();
    pInterpreter->stackPop();
    pInterpreter->stackPopNoDec();
    pInterpreter->stackPop();
    AptObject* pObject = pInterpreter->_createObject(pScriptObjectName, pLocalContext->pCurWith, &sObject, nParams);
    pScriptObjectName->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6866));
    if (pObject)
    {
        pInterpreter->stackPush(pObject);
        pObject->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(6872));
    }
    else
    {
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionEnumerate2(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->_doEnumerate(pLocalContext->pCurrentContext, pLocalContext->pCurWith); }

void AptActionInterpreter::_FunctionAptActionBitAnd(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA & nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

void AptActionInterpreter::_FunctionAptActionBitOr(AptActionInterpreter* const pInterpreter,
                                                   AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA | nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

void AptActionInterpreter::_FunctionAptActionBitXor(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA ^ nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

void AptActionInterpreter::_FunctionAptActionBitLShift(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pShiftCount = pInterpreter->stackAt(0);
    AptValue* pValue = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pValue->isUndefined() || pShiftCount->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nShiftCount = pShiftCount->toInteger();
        int nValue = pValue->toInteger();
        pResult = AptInteger::Create(nValue << nShiftCount);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

void AptActionInterpreter::_FunctionAptActionBitRShift(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pShiftCount = pInterpreter->stackAt(0);
    AptValue* pValue = pInterpreter->stackAt(1);
    AptValue* pResult = NULL;
    if (AptGetSwfVersion() == 7)
    {
        if (pValue->isUndefined() || pShiftCount->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (!pResult)
    {
        int nShiftCount = pShiftCount->toInteger();
        int nValue = pValue->toInteger();
        pResult = AptInteger::Create(nValue >> nShiftCount);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

void AptActionInterpreter::_FunctionAptActionBitURShift(AptActionInterpreter*, AptActionInterpreter::LocalContextT*) {}

void AptActionInterpreter::_FunctionAptActionStrictEquals(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    int nResult = 0;
    if (pA->getVtblIndex() == AptVFT_CharacterLevelInst)
    {
        pA = gpUndefinedValue;
    }
    if (pB->getVtblIndex() == AptVFT_CharacterLevelInst)
    {
        pB = gpUndefinedValue;
    }
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined())
        {
            nResult = 1;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        if (nResult > 0)
        {
            pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult == 2));
            return;
        }
    }
    if (((pA->isInteger() || pA->isFloat()) && (pB->isInteger() || pB->isFloat())) ||
        pA->getVtblIndex() == pB->getVtblIndex())
    {
        switch (pA->getVtblIndex())
        {
            case AptVFT_StringValue:
            case AptVFT_StringObject:
                if (pB->c_string()->GetInternalString()->EqualNoCase(*pA->c_string()->GetInternalString()))
                {
                    nResult = 1;
                }
                break;
            case AptVFT_Float:
            {
                float fA = pA->toFloat();
                if (pB->isInteger())
                {
                    int nB = pB->toInteger();
                    nResult = fabsf(fA - nB) < 0.001f;
                }
                else
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(fA - fB) < 0.001f;
                }
                break;
            }
            case AptVFT_Boolean:
            case AptVFT_Integer:
            {
                int nA = pA->toInteger();
                if (pB->isInteger())
                {
                    int nB = pB->toInteger();
                    nResult = nA == nB;
                }
                else
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(nA - fB) < 0.001f;
                }
                break;
            }
            default:
                nResult = pA == pB;
                break;
        }
    }
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult));
}

void AptActionInterpreter::_FunctionAptActionGreater(AptActionInterpreter* const pInterpreter,
                                                     AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    int nResult;
    if (AptGetSwfVersion() == 7)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
    }
    if (pA->isString() && pB->isString())
    {
        nResult =
            strcmp(pA->c_string()->GetInternalString()->c_str(), pB->c_string()->GetInternalString()->c_str()) < 0;
    }
    else if (pA->isFloat() || pB->isFloat())
    {
        nResult = pB->toFloat() > pA->toFloat();
    }
    else
    {
        nResult = pB->toInteger() > pA->toInteger();
    }
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult));
}

void AptActionInterpreter::_FunctionAptActionGotoFrame(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_GotoFrame* pData = (const AptAction_GotoFrame*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptCIH* pCIH = NULL;
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH(false))
    {
        pCIH = pLocalContext->pCurWith->c_cih(false);
    }
    else if (pLocalContext->pCurrentContext->isCIH(false))
    {
        pCIH = pLocalContext->pCurrentContext->c_cih(false);
    }
    if (pCIH)
    {
        pCIH->jumpToFrame(pData->nFrame);
        pCIH->getSpriteInstBase()->bIsPlaying = 0;
    }
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionGetUrl(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_GetUrl* pData = (const AptAction_GetUrl*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    if (pInterpreter->isFSCommand(pData->szUrl))
    {
        pInterpreter->doFSCommand(pData->szUrl, pData->szWin);
        return;
    }
    char szAptFilename[256];
    strcpy(szAptFilename, pData->szUrl);
    int nLength = strlen(szAptFilename);
    if ((szAptFilename[nLength - 1] == 'f' || szAptFilename[nLength - 1] == 'F') &&
        (szAptFilename[nLength - 2] == 'w' || szAptFilename[nLength - 2] == 'W') &&
        (szAptFilename[nLength - 3] == 's' || szAptFilename[nLength - 3] == 'S') && szAptFilename[nLength - 4] == '.')
    {
        szAptFilename[nLength - 4] = 0;
        gpLinker->Load(EAStringC(szAptFilename), EAStringC(pData->szWin));
    }
    else if (nLength == 0)
    {
        gpLinker->Load(EAStringC(""), EAStringC(pData->szWin));
    }
}

void AptActionInterpreter::_FunctionAptActionStoreRegister(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_StoreRegister* pData =
        (const AptAction_StoreRegister*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptScriptFunctionBase::SetRegisterValue(pData->nRegister, pInterpreter->stackAt(0));
}

void AptActionInterpreter::_FunctionAptActionDefineDictionary(AptActionInterpreter* pInterpreter,
                                                              AptActionInterpreter::LocalContextT* pContext)
{
    const AptAction_Push* pData = (const AptAction_Push*)(((int)pContext->pInstruction + 3) & ~3);
    pContext->pInstruction = (const unsigned char*)(pData + 1);
    pInterpreter->constantPool = pData->items;
}

void AptActionInterpreter::_FunctionAptActionWaitForFrame(AptActionInterpreter*, AptActionInterpreter::LocalContextT*)
{
}

void AptActionInterpreter::_FunctionAptActionSetTarget(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_SetTarget* pData = (const AptAction_SetTarget*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    if (!pData->szTarget[0])
    {
        if (pLocalContext->pCurWith)
        {
            pLocalContext->pCurWith->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(7574));
        }
        pLocalContext->pCurWith = NULL;
        return;
    }
    EAStringC strTarget(pData->szTarget);
    AptValue* pTarget;
    const char* p = pData->szTarget;
    if (*p == '.' || *p == '/')
    {
        AptCIH* t = pLocalContext->pCurrentContext;
        while (p[0] == '.' && p[1] == '.' && t->pParent)
        {
            t = t->pParent;
            p += 2;
        }
        pTarget = t;
    }
    else
    {
        strTarget.TrimRight("/");
        pTarget = getObject(pLocalContext->pCurrentContext, NULL, &strTarget);
    }
    pLocalContext->pRemoveWithAt = NULL;
    pLocalContext->pCurWith = pTarget;
    pTarget->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(7605));
}

void AptActionInterpreter::_FunctionAptActionGotoLabel(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_GotoLabel* pData = (const AptAction_GotoLabel*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    EAStringC pLabelName(pData->szLabel);
    AptCIH* pTarget;
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH(false))
    {
        pTarget = pLocalContext->pCurWith->c_cih(false);
    }
    else
    {
        pTarget = pLocalContext->pCurrentContext;
    }
    int nFrame = pTarget->getSpriteInstBase()->pCharacter->sprite.movie.labelToFrame(&pLabelName);
    if (nFrame >= 0)
    {
        pTarget->jumpToFrame(nFrame);
        pTarget->getSpriteInstBase()->bIsPlaying = 0;
    }
}

void AptActionInterpreter::_FunctionAptActionWith(AptActionInterpreter* const pInterpreter,
                                                  AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_With* pData = (const AptAction_With*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptValue* pWithValue = pInterpreter->stackAt(0);
    if (pWithValue->isUndefined())
    {
        pLocalContext->pCurWith = NULL;
        pLocalContext->pInstruction = pData->pEnd;
    }
    else
    {
        AptValue* pWith;
        valueToObject(pLocalContext->pCurrentContext, NULL, pWithValue, &pWith);
        pLocalContext->pRemoveWithAt = pData->pEnd;
        (pLocalContext->pCurWith = pWith)->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(7694));
    }
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionPush(AptActionInterpreter* const pInterpreter,
                                                  AptActionInterpreter::LocalContextT* const pLocalContext)
{
    pLocalContext->pInstruction = (const unsigned char*)(((int)pLocalContext->pInstruction + 3) & ~3);
    const AptAction_Push* pData = (const AptAction_Push*)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_Push);
    for (int i = 0; i < pData->items.nItems; i++)
    {
        pInterpreter->stackPushIndirect(pData->items.apItems[i]);
    }
}

void AptActionInterpreter::_FunctionAptActionGetUrl2(AptActionInterpreter* const pInterpreter,
                                                     AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pA = pInterpreter->stackAt(0);
    AptValue* pB = pInterpreter->stackAt(1);
    EAStringC sAString;
    EAStringC sBString;
    pB->toString(sBString);
    if (pInterpreter->isFSCommand(sBString.ConstRawPtr()))
    {
        pA->toString(sAString);
        pInterpreter->doFSCommand(sBString.ConstRawPtr(), sAString.ConstRawPtr());
    }
    else
    {
        int nLength = sBString.Size();
        EAStringC sBuf;
        AptValue* pContext;
        if (nLength == 0 ||
            ((sBString[nLength - 1] == 'f' || sBString[nLength - 1] == 'F') &&
             (sBString[nLength - 2] == 'w' || sBString[nLength - 2] == 'W') &&
             (sBString[nLength - 3] == 's' || sBString[nLength - 3] == 'S') && sBString[nLength - 4] == '.'))
        {
            pA->toString(sAString);
            sBuf = sBString;
            if (sBuf.Size() >= 4)
            {
                sBuf.Delete(sBuf.Size() - 4, 4);
            }
            AptValue* pVal =
                pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sAString, 1, 1, 0);
            if (pVal->isCIH(false))
            {
                getName(pVal->c_cih(false), sAString);
            }
            pInterpreter->stackPop(2);
            gpLinker->Load(sBuf, sAString);
            return;
        }
        if (pA->isString())
        {
            pContext = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith,
                                                 pA->c_string()->GetInternalString(), 1, 1, 0);
        }
        else
        {
            pContext = pA;
        }
        pInterpreter->loadVariables(pContext, pLocalContext->pCurWith, &sBString);
    }
    pInterpreter->stackPop(2);
}

void AptActionInterpreter::_FunctionAptActionDefineFunction(AptActionInterpreter* const pInterpreter,
                                                            AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_DefineFunction* pData =
        (const AptAction_DefineFunction*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    pLocalContext->pInstruction += pData->nCodeSize;
    pData->constantPool = pInterpreter->constantPool;
    EAStringC strName(pData->szName);
    AptCIH* pCIH = pLocalContext->pCurrentContext;
    AptScriptFunction1* pFunction = new AptScriptFunction1(pInterpreter->mpCurrentFunction, pData, pCIH);
    if (pData->szName[0] == '\0')
    {
        pInterpreter->stackPush(pFunction);
    }
    else
    {
        strName = EAStringC(pData->szName);
        pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &strName, pFunction, 1, 1,
                                  0);
    }
}

void AptActionInterpreter::_FunctionAptActionDefineFunction2(AptActionInterpreter* const pInterpreter,
                                                             AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_DefineFunction2* pData =
        (const AptAction_DefineFunction2*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    pLocalContext->pInstruction += pData->nCodeSize;
    pData->constantPool = pInterpreter->constantPool;
    AptCIH* pCIH = pLocalContext->pCurrentContext;
    AptScriptFunction2* pFunction = new AptScriptFunction2(pInterpreter->mpCurrentFunction, pData, pCIH);
    if (pData->szName[0] == '\0')
    {
        pInterpreter->stackPush(pFunction);
        return;
    }
    EAStringC strName(pData->szName);
    pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &strName, pFunction, 1, 1, 0);
}

void AptActionInterpreter::_FunctionAptActionBranchIfTrue(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_BranchAddress* pData =
        (const AptAction_BranchAddress*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptValue* pCondition = pInterpreter->stackAt(0);
    if (pCondition->toBool() == true)
    {
        pLocalContext->pInstruction += pData->nTargetDelta;
    }
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionCallFrame(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pFrame = pInterpreter->stackAt(0);
    int nFrame = -1;
    if (pFrame->isString())
    {
        AptValue* pLabelContext;
        EAStringC sName;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pFrame->c_string()->GetInternalString(),
                   &pLabelContext, sName);
        nFrame = pLabelContext->c_cih(false)->getCharacterInst()->pCharacter->sprite.movie.labelToFrame(&sName);
    }
    else if (pFrame->isInteger())
    {
        nFrame = pFrame->toInteger();
    }
    pInterpreter->stackPop();
    if (nFrame != -1)
    {
        pLocalContext->pCurrentContext->getCharacterInst()->pCharacter->sprite.movie.runFrameActions(
            pLocalContext->pCurrentContext, nFrame);
    }
}

void AptActionInterpreter::_FunctionAptActionGotoFrame2(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_GotoFrame2* pData = (const AptAction_GotoFrame2*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptValue* pFrame = pInterpreter->stackAt(0);
    AptCIH* pCIH = NULL;
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH(false))
    {
        pCIH = pLocalContext->pCurWith->c_cih(false);
    }
    else if (pLocalContext->pCurrentContext->isCIH(false))
    {
        pCIH = pLocalContext->pCurrentContext->c_cih(false);
    }
    int nFrame = -1;
    if (pFrame->isString())
    {
        AptValue* pLabelContext;
        EAStringC sName;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pFrame->c_string()->GetInternalString(),
                   &pLabelContext, sName);
        if (pLabelContext->isCIH(false) && pLabelContext->c_cih(false)->isSpriteInstBase(false))
        {
            nFrame = pLabelContext->c_cih(false)->getSpriteInstBase()->pCharacter->sprite.movie.labelToFrame(&sName);
        }
    }
    else if (pFrame->isInteger())
    {
        nFrame = pFrame->toInteger();
    }
    if (nFrame != -1)
    {
        pCIH->jumpToFrame(nFrame);
        pCIH->getSpriteInstBase()->bIsPlaying = pData->bPlay != 0;
    }
    pInterpreter->stackPop();
}

void AptActionInterpreter::_FunctionAptActionBranchAlways(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_BranchAddress* pData =
        (const AptAction_BranchAddress*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    pLocalContext->pInstruction += pData->nTargetDelta;
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionPushThis(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptString* pString = AptString::Create();
    pString->str = *StringPool::GetString(SC_this);
    pInterpreter->stackPush(pString);
}

void AptActionInterpreter::_FunctionAptActionPushGlobal(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptString* pString = AptString::Create();
    pString->str = *StringPool::GetString(SC__global);
    pInterpreter->stackPush(pString);
}

void AptActionInterpreter::_FunctionAptActionPush0(AptActionInterpreter* const pInterpreter,
                                                   AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(AptInteger::Create(0)); }

void AptActionInterpreter::_FunctionAptActionPush1(AptActionInterpreter* const pInterpreter,
                                                   AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(AptInteger::Create(1)); }

void AptActionInterpreter::_FunctionAptActionPushTrue(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(AptBoolean::Create(true)); }

void AptActionInterpreter::_FunctionAptActionPushFalse(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(AptBoolean::Create(false)); }

void AptActionInterpreter::_FunctionAptActionPushNULL(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(gpUndefinedValue); }

void AptActionInterpreter::_FunctionAptActionPushUndefined(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush(gpUndefinedValue); }

void AptActionInterpreter::_FunctionAptActionCallFuncAndPop(AptActionInterpreter* const pInterpreter,
                                                            AptActionInterpreter::LocalContextT* const pLocalContext)
{
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionCallFuncSetVar(AptActionInterpreter* const pInterpreter,
                                                            AptActionInterpreter::LocalContextT* const pLocalContext)
{
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionCallMethodPop(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionCallMethodSetVar(AptActionInterpreter* const pInterpreter,
                                                              AptActionInterpreter::LocalContextT* const pLocalContext)
{
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionPushThisVariable(AptActionInterpreter* const pInterpreter,
                                                              AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith,
                                                 StringPool::GetString(SC_this), 1, 1, 0);
    pInterpreter->stackPush(pValue);
}

void AptActionInterpreter::_FunctionAptActionPushGlobalVariable(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{ pInterpreter->stackPush((AptValue*)gpGlobalGlobalObject); }

void AptActionInterpreter::_FunctionAptActionPushZeroSetVar(AptActionInterpreter* const pInterpreter,
                                                            AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptInteger* pInteger = AptInteger::Create(0);
    pInterpreter->stackPush(pInteger);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
}

void AptActionInterpreter::_FunctionAptActionPushString(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_PushString* pData = (const AptAction_PushString*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptString* pString = AptString::Create();
    pString->str = EAStringC(pData->szStringToBePushed);
    pInterpreter->stackPush(pString);
}

void AptActionInterpreter::_FunctionAptActionPushStringDictByte(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
}

void AptActionInterpreter::_FunctionAptActionPushStringDictWord(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const unsigned char* pI = pLocalContext->pInstruction;
    union
    {
        unsigned short uDictionary;
        struct
        {
            char c0;
            char c1;
        } S;
    } Var;
    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[Var.uDictionary]);
}

void AptActionInterpreter::_FunctionAptActionPushStringGetVar(AptActionInterpreter* const pInterpreter,
                                                              AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_PushString* pData = (const AptAction_PushString*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    gstrTempString = EAStringC(pData->szStringToBePushed);
    AptValue* pValue =
        pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &gstrTempString, 1, 1, 0);
    pInterpreter->stackPush(pValue);
}

void AptActionInterpreter::_FunctionAptActionPushStringGetMember(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_PushString* pData = (const AptAction_PushString*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptString* pString = AptString::Create();
    pString->str = EAStringC(pData->szStringToBePushed);
    pInterpreter->stackPush(pString);
    _FunctionAptActionGetMember(pInterpreter, pLocalContext);
}

void AptActionInterpreter::_FunctionAptActionPushStringSetVar(AptActionInterpreter* const pInterpreter,
                                                              AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_PushString* pData = (const AptAction_PushString*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptString* pString = AptString::Create();
    pString->str = EAStringC(pData->szStringToBePushed);
    pInterpreter->stackPush(pString);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
}

void AptActionInterpreter::_FunctionAptActionPushStringSetMember(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const AptAction_PushString* pData = (const AptAction_PushString*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptString* pString = AptString::Create();
    pString->str = EAStringC(pData->szStringToBePushed);
    pInterpreter->stackPush(pString);
    _FunctionAptActionSetMember(pInterpreter, pLocalContext);
}

void AptActionInterpreter::_FunctionAptActionStringDictByteGetVar(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue* pValue = pInterpreter->getVariable(
        pLocalContext->pCurrentContext, pLocalContext->pCurWith,
        pInterpreter->constantPool.apItems[uDictionary]->c_string()->GetInternalString(), 1, 1, 0);
    pInterpreter->stackPush(pValue);
}

void AptActionInterpreter::_FunctionAptActionStringDictByteGetMember(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
    _FunctionAptActionGetMember(pInterpreter, pLocalContext);
}

void AptActionInterpreter::_FunctionAptActionDictCallFuncPop(AptActionInterpreter* const pInterpreter,
                                                             AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionDictCallFuncSetVar(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionDictCallMethodPop(AptActionInterpreter* const pInterpreter,
                                                               AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionDictCallMethodSetVar(
    AptActionInterpreter* const pInterpreter,
    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(pInterpreter->constantPool.apItems[uDictionary]);
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionPushFloat(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const unsigned char* pI = pLocalContext->pInstruction;
    union
    {
        float fValue;
        struct
        {
            char c0;
            char c1;
            char c2;
            char c3;
        } S;
    } Var;
    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    Var.S.c2 = *pI++;
    Var.S.c3 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptFloat::Create(Var.fValue));
}

void AptActionInterpreter::_FunctionAptActionPushByte(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    signed char c = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(AptInteger::Create(c));
}

void AptActionInterpreter::_FunctionAptActionPushWord(AptActionInterpreter* const pInterpreter,
                                                      AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const unsigned char* pI = pLocalContext->pInstruction;
    union
    {
        signed short nValue;
        struct
        {
            unsigned char c0;
            unsigned char c1;
        } S;
    } Var;
    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptInteger::Create(Var.nValue));
}

void AptActionInterpreter::_FunctionAptActionPushDWord(AptActionInterpreter* const pInterpreter,
                                                       AptActionInterpreter::LocalContextT* const pLocalContext)
{
    const unsigned char* pI = pLocalContext->pInstruction;
    volatile union
    {
        int nValue;
        struct
        {
            unsigned char c0;
            unsigned char c1;
            unsigned char c2;
            unsigned char c3;
        } S;
    } Var;
    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    Var.S.c2 = *pI++;
    Var.S.c3 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptInteger::Create(Var.nValue));
}

void AptActionInterpreter::_FunctionAptActionBranchIfFalse(AptActionInterpreter* const pInterpreter,
                                                           AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptAction_BranchAddress* pData = (AptAction_BranchAddress*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pData + 1);
    AptValue* pCondition = pInterpreter->stackAt(0);
    if (!pCondition->toBool())
    {
        pLocalContext->pInstruction += pData->nTargetDelta;
    }
    pInterpreter->stackPop();
    if (gpValuesToRelease->GetNumValues() && pInterpreter->stack.GetSize() == 0)
    {
        gpValuesToRelease->ReleaseValues();
    }
}

void AptActionInterpreter::_FunctionAptActionExtends(AptActionInterpreter* const pInterpreter,
                                                     AptActionInterpreter::LocalContextT* const pLocalContext)
{
    AptValue* pSuperClass = pInterpreter->stackAt(0);
    AptValue* pSubClass = pInterpreter->stackAt(1);
    if (pSuperClass->ContainsNativeHashVirtual() && pSubClass->isScriptFunction())
    {
        AptNativeHash* pSuperHash = pSuperClass->GetNativeHashVirtual();
        AptNativeHash* pSubHash = pSubClass->GetNativeHashVirtual();
        AptValue* pSuperPrototype = pSuperHash->GetPrototype();
        AptValue* pSubPrototype = pSubHash->GetPrototype();
        if (!pSuperPrototype)
        {
            pSuperPrototype = new AptPrototype();
            pSuperHash->SetPrototype(pSuperPrototype);
        }
        if (!pSubPrototype)
        {
            pSubPrototype = new AptPrototype();
            pSubHash->SetPrototype(pSubPrototype);
        }
        pSubPrototype->c_prototype()->SetSuperConstructor(pSuperClass);
        pSuperClass->setHasClass(1);
        pSubClass->setHasClass(1);
        pSubPrototype->GetNativeHashVirtual()->Set__Proto__(pSuperPrototype);
    }
    pInterpreter->stackPop(2);
}

bool AptActionInterpreter::isObjectOfType(AptValue* pObject, AptValue* pInterface)
{
    bool bIsOfType = false;
    if (pObject->ContainsNativeHashVirtual() && pInterface->ContainsNativeHashVirtual())
    {
        AptValue* pFuncPrototype = pInterface->GetNativeHashVirtual()->GetPrototype();
        if (pObject->isCIH(false))
        {
            for (AptValue* pProto = pObject->GetNativeHashVirtual()->Get__Proto__(); pProto;
                 pProto = pProto->GetNativeHashVirtual()->Get__Proto__())
            {
                if (pProto == pFuncPrototype)
                {
                    bIsOfType = true;
                }
            }
        }
        else if (((AptObject*)pObject)->DoesImplementObject(pFuncPrototype))
        {
            bIsOfType = true;
        }
    }
    else if (!pObject->isScriptFunction() && !pObject->isObject())
    {
        if (pObject->getVtblIndex() == pInterface->getVtblIndex())
        {
            bIsOfType = true;
        }
    }
    return bIsOfType;
}

void AptActionInterpreter::_FunctionAptActionInstanceOf(AptActionInterpreter* const pInterpreter,
                                                        AptActionInterpreter::LocalContextT* const pLocalContext)
{
    if (pInterpreter->stack.GetSize() < 2)
    {
        pInterpreter->stackPopAndPush(pInterpreter->stack.GetSize(), gpUndefinedValue);
        return;
    }
    AptValue* pObject = pInterpreter->stackAt(0);
    AptValue* pInterface = pInterpreter->stackAt(1);
    bool retVal = isObjectOfType(pObject, pInterface);
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(retVal));
}

void AptActionInterpreter::_FunctionAptActionCastOp(AptActionInterpreter* const pInterpreter,
                                                    AptActionInterpreter::LocalContextT* const pLocalContext)
{
    if (pInterpreter->stack.GetSize() < 2)
    {
        pInterpreter->stackPopAndPush(pInterpreter->stack.GetSize(), gpUndefinedValue);
        return;
    }
    AptValue* pObject = pInterpreter->stackAt(0);
    AptValue* pInterface = pInterpreter->stackAt(1);
    if (isObjectOfType(pObject, pInterface))
    {
        pInterpreter->stackPopAndPush(2, pObject);
    }
    else
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPushNoInc(gpUndefinedValue);
    }
}

void AptActionInterpreter::_FunctionAptActionImplementsOp(AptActionInterpreter* const pInterpreter,
                                                          AptActionInterpreter::LocalContextT* const pLocalContext)
{
    EAStringC sTemp;
    AptValue* pObject = pInterpreter->stackAt(0);
    AptValue* pTemp = pInterpreter->stackAt(1);
    int nInterfaces = pTemp->toInteger();
    if (!pObject->isScriptFunction() && !pObject->isNativeFunction())
    {
        pInterpreter->stackPop(nInterfaces + 2);
        return;
    }
    AptArray* pA = new AptArray();
    for (int i = 0; i < nInterfaces; i++)
    {
        AptNativeHash* pNativeHash = pInterpreter->stackAt(i + 2)->GetNativeHashVirtual();
        AptValue* pFuncPrototype = pNativeHash->GetPrototype();
        if (!pFuncPrototype)
        {
            pFuncPrototype = new AptPrototype();
            pNativeHash->SetPrototype(pFuncPrototype);
        }
        pA->set(i, pFuncPrototype);
    }
    if (pObject->GetNativeHashVirtual())
    {
        EAStringC sTmp("__INTERFACES__");
        pObject->GetNativeHashVirtual()->Set(&sTmp, pA);
    }
    pInterpreter->stackPop(nInterfaces + 2);
}

void AptActionInterpreter::_FunctionAptActionTry(AptActionInterpreter* const pInterpreter,
                                                 AptActionInterpreter::LocalContextT* const pLocalContext)
{
    unsigned int nPreStackSize = pInterpreter->stack.GetSize();
    const AptAction_TryCatchFinallyBlock* pTry =
        (const AptAction_TryCatchFinallyBlock*)(((int)pLocalContext->pInstruction + 3) & ~3);
    pLocalContext->pInstruction = (const unsigned char*)(pTry + 1);
    pLocalContext->pInstruction += pTry->uTryCodeSize;
    pLocalContext->pInstruction += pTry->uCatchCodeSize;
    pLocalContext->pInstruction += pTry->uFinallyCodeSize;
    pInterpreter->runStream(pTry->getTryBlockBase(), pLocalContext->pCurrentContext, pTry->uTryCodeSize,
                            pLocalContext->pParentCharacter);
    if (pInterpreter->hasThrownValue() && pTry->hasCatchBlock())
    {
        AptValue* pThrown = pInterpreter->getThrownValue();
        if (pTry->putCaughtObjectInRegister())
        {
            AptScriptFunctionBase::SetRegisterValue(pTry->uCaughtRegister, pThrown);
        }
        else
        {
            EAStringC strParam(pTry->szCaughtVarName);
            if (pInterpreter->mpCurrentFunction)
            {
                pInterpreter->mpCurrentFunction->SetInLocalScope(&strParam, pThrown);
            }
            else
            {
                pInterpreter->setVariable(pLocalContext->pCurrentContext, NULL, &strParam, pThrown, 1, 1, 0);
            }
        }
        pInterpreter->clearThrownValue();
        pInterpreter->runStream(pTry->getCatchBlockBase(), pLocalContext->pCurrentContext, pTry->uCatchCodeSize,
                                pLocalContext->pParentCharacter);
    }
    if (pTry->hasFinallyBlock())
    {
        AptValue* pThrown = pInterpreter->getThrownValue();
        if (pThrown)
        {
            pThrown->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(9701));
            pInterpreter->clearThrownValue();
        }
        pInterpreter->runStream(pTry->getFinallyBlockBase(), pLocalContext->pCurrentContext, pTry->uFinallyCodeSize,
                                pLocalContext->pParentCharacter);
        if (pThrown && !pInterpreter->hasThrownValue())
        {
            pInterpreter->throwValue(pThrown);
            pThrown->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(9711));
        }
    }
    unsigned int nPostStackSize = pInterpreter->stack.GetSize();
    if (nPostStackSize > nPreStackSize)
    {
        pInterpreter->stack.Pop(nPostStackSize - nPreStackSize);
    }
}

void AptActionInterpreter::_FunctionAptActionThrow(AptActionInterpreter* const pInterpreter,
                                                   AptActionInterpreter::LocalContextT* const pLocalContext)
{
    pInterpreter->throwValue(pInterpreter->stackAt(0));
    pInterpreter->stackPop();
}
