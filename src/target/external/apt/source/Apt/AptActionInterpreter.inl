#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTACTIONINTERPRETER_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTACTIONINTERPRETER_INL

#include "target/external/apt/source/Apt/_AptActions.h"

#include "target/external/apt/source/Apt/_AptBasePtrStack.h"
#include "target/external/apt/source/Apt/_AptValuePtrStack.h"
#include "target/external/apt/source/Apt/AptObject/aptconstantpool.h"
#include "target/external/apt/source/Apt/AptValue/AptLookup.h"
#include "target/external/apt/source/Apt/AptValue/AptRegister.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"

inline AptValue* AptActionInterpreter::stackAt(int nIndex) const { return stack.At(nIndex); }

inline void AptActionInterpreter::stackPushIndirect(AptValue* const pValue)
{
    AptValue* pPushValue;
    if (pValue->isLookup())
    {
        pPushValue = constantPool.apItems[pValue->c_lookup()->nLookup];
    }
    else if (pValue->isRegister())
    {
        int iRegNum = pValue->c_register()->nVal;
        pPushValue = AptScriptFunctionBase::GetRegisterValue(iRegNum);
    }
    else
    {
        pPushValue = pValue;
    }
    stack.Push(pPushValue);
}

inline void AptActionInterpreter::stackPush(AptValue* pValue) { stack.Push(pValue); }

inline void AptActionInterpreter::stackPushNoInc(AptValue* pValue) { stack.PushNoInc(pValue); }

inline void AptActionInterpreter::stackPopNoDec() { stack.PopNoDec(); }

inline void AptActionInterpreter::stackPopAndPush(int nCount, AptValue* pValue) { stack.PopAndPush(nCount, pValue); }

inline void AptActionInterpreter::stackPop() { stack.Pop(); }

inline void AptActionInterpreter::stackPop(int nCount) { stack.Pop(nCount); }

inline void AptActionInterpreter::stackSafePop(int nCount) { stack.SafePop(nCount); }

#endif
