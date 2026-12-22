#include <string.h>
#include "target/external/apt/source/Apt/AptCIH.h"

#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"

#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/_AptSet.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptKeyMembers.h"
#include "target/external/apt/source/Apt/AptMathMembers.h"
#include "target/external/apt/source/Apt/AptLoadVarsMembers.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include "target/external/apt/source/Apt/AptStageMembers.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

enum AptKeyCode
{
    AptKeyCode_None = -1,
    AptKeyCode_Backspace = 8,
    AptKeyCode_Tab = 9,
    AptKeyCode_Enter = 13,
    AptKeyCode_Shift = 16,
    AptKeyCode_Control = 17,
    AptKeyCode_CapsLock = 20,
    AptKeyCode_Escape = 27,
    AptKeyCode_Space = 32,
    AptKeyCode_PgUp = 33,
    AptKeyCode_PgDn = 34,
    AptKeyCode_End = 35,
    AptKeyCode_Home = 36,
    AptKeyCode_Left = 37,
    AptKeyCode_Up = 38,
    AptKeyCode_Right = 39,
    AptKeyCode_Down = 40,
    AptKeyCode_Insert = 45,
    AptKeyCode_Delete = 46
};

static const int kNumButtonActionCodes = AptInputType_Escape + 1;
static const int BUTTONACTIONCODE_TO_KEYCODE[kNumButtonActionCodes] = {
    AptKeyCode_None,   AptKeyCode_Left,   AptKeyCode_Right, AptKeyCode_Home,      AptKeyCode_End,
    AptKeyCode_Insert, AptKeyCode_Delete, AptKeyCode_None,  AptKeyCode_Backspace, AptKeyCode_None,
    AptKeyCode_None,   AptKeyCode_None,   AptKeyCode_None,  AptKeyCode_Enter,     AptKeyCode_Up,
    AptKeyCode_Down,   AptKeyCode_PgUp,   AptKeyCode_PgDn,  AptKeyCode_Tab,       AptKeyCode_Escape
};

AptNativeFunction* AptMathObj::psMethod_sin;
AptNativeFunction* AptMathObj::psMethod_cos;
AptNativeFunction* AptMathObj::psMethod_atan2;
AptNativeFunction* AptMathObj::psMethod_round;
AptNativeFunction* AptMathObj::psMethod_min;
AptNativeFunction* AptMathObj::psMethod_max;
AptNativeFunction* AptMathObj::psMethod_abs;
AptNativeFunction* AptMathObj::psMethod_acos;
AptNativeFunction* AptMathObj::psMethod_asin;
AptNativeFunction* AptMathObj::psMethod_atan;
AptNativeFunction* AptMathObj::psMethod_ceil;
AptNativeFunction* AptMathObj::psMethod_exp;
AptNativeFunction* AptMathObj::psMethod_floor;
AptNativeFunction* AptMathObj::psMethod_log;
AptNativeFunction* AptMathObj::psMethod_pow;
AptNativeFunction* AptMathObj::psMethod_random;
AptNativeFunction* AptMathObj::psMethod_sqrt;
AptNativeFunction* AptMathObj::psMethod_tan;

AptNativeFunction* AptKey::psMethod_isDown;
AptNativeFunction* AptKey::psMethod_isToggled;
AptNativeFunction* AptKey::psMethod_getCode;
AptNativeFunction* AptKey::psMethod_getAscii;
AptNativeFunction* AptKey::psMethod_getController;
AptNativeFunction* AptKey::psMethod_addListener;
AptNativeFunction* AptKey::psMethod_removeListener;
AptNativeFunction* AptKey::psMethod_getAnalogStickInfo;

AptNativeFunction* AptLoadVars::psMethod_load;
AptNativeFunction* AptLoadVars::psMethod_send;
AptNativeFunction* AptLoadVars::psMethod_sendAndLoad;
AptNativeFunction* AptLoadVars::psMethod_getBytesTotal;
AptNativeFunction* AptLoadVars::psMethod_getBytesLoaded;
AptNativeFunction* AptLoadVars::psMethod_toString;

AptNativeFunction* AptError::psMethod_toString;

void AptMathObj::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_sin, SOURCE_LINE(116));
    APT_RELEASE_NATIVE(psMethod_cos, SOURCE_LINE(117));
    APT_RELEASE_NATIVE(psMethod_atan2, SOURCE_LINE(118));
    APT_RELEASE_NATIVE(psMethod_round, SOURCE_LINE(119));
    APT_RELEASE_NATIVE(psMethod_min, SOURCE_LINE(120));
    APT_RELEASE_NATIVE(psMethod_max, SOURCE_LINE(121));
    APT_RELEASE_NATIVE(psMethod_abs, SOURCE_LINE(123));
    APT_RELEASE_NATIVE(psMethod_acos, SOURCE_LINE(124));
    APT_RELEASE_NATIVE(psMethod_asin, SOURCE_LINE(125));
    APT_RELEASE_NATIVE(psMethod_atan, SOURCE_LINE(126));
    APT_RELEASE_NATIVE(psMethod_ceil, SOURCE_LINE(127));
    APT_RELEASE_NATIVE(psMethod_exp, SOURCE_LINE(128));
    APT_RELEASE_NATIVE(psMethod_floor, SOURCE_LINE(129));
    APT_RELEASE_NATIVE(psMethod_log, SOURCE_LINE(130));
    APT_RELEASE_NATIVE(psMethod_pow, SOURCE_LINE(131));
    APT_RELEASE_NATIVE(psMethod_random, SOURCE_LINE(132));
    APT_RELEASE_NATIVE(psMethod_sqrt, SOURCE_LINE(133));
    APT_RELEASE_NATIVE(psMethod_tan, SOURCE_LINE(134));
}

AptValue* AptMathObj::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    MathMembers* pProp = pContext ? MathMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case MathMember_sin:
                APT_NATIVE_METHOD(psMethod_sin, sMethod_sin, SOURCE_LINE(167));
            case MathMember_cos:
                APT_NATIVE_METHOD(psMethod_cos, sMethod_cos, SOURCE_LINE(171));
            case MathMember_atan2:
                APT_NATIVE_METHOD(psMethod_atan2, sMethod_atan2, SOURCE_LINE(175));
            case MathMember_round:
                APT_NATIVE_METHOD(psMethod_round, sMethod_round, SOURCE_LINE(179));
            case MathMember_min:
                APT_NATIVE_METHOD(psMethod_min, sMethod_min, SOURCE_LINE(183));
            case MathMember_max:
                APT_NATIVE_METHOD(psMethod_max, sMethod_max, SOURCE_LINE(187));
            case MathMember_abs:
                APT_NATIVE_METHOD(psMethod_abs, sMethod_abs, SOURCE_LINE(191));
            case MathMember_acos:
                APT_NATIVE_METHOD(psMethod_acos, sMethod_acos, SOURCE_LINE(195));
            case MathMember_asin:
                APT_NATIVE_METHOD(psMethod_asin, sMethod_asin, SOURCE_LINE(199));
            case MathMember_atan:
                APT_NATIVE_METHOD(psMethod_atan, sMethod_atan, SOURCE_LINE(203));
            case MathMember_ceil:
                APT_NATIVE_METHOD(psMethod_ceil, sMethod_ceil, SOURCE_LINE(207));
            case MathMember_exp:
                APT_NATIVE_METHOD(psMethod_exp, sMethod_exp, SOURCE_LINE(211));
            case MathMember_floor:
                APT_NATIVE_METHOD(psMethod_floor, sMethod_floor, SOURCE_LINE(215));
            case MathMember_log:
                APT_NATIVE_METHOD(psMethod_log, sMethod_log, SOURCE_LINE(219));
            case MathMember_pow:
                APT_NATIVE_METHOD(psMethod_pow, sMethod_pow, SOURCE_LINE(223));
            case MathMember_random:
                APT_NATIVE_METHOD(psMethod_random, sMethod_random, SOURCE_LINE(227));
            case MathMember_sqrt:
                APT_NATIVE_METHOD(psMethod_sqrt, sMethod_sqrt, SOURCE_LINE(231));
            case MathMember_tan:
                APT_NATIVE_METHOD(psMethod_tan, sMethod_tan, SOURCE_LINE(235));
        }
    }

    return NULL;
}

AptValue* AptMathObj::sMethod_sin(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(sinf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_cos(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(cosf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_atan2(AptValue*, int nParams)
{
    if (nParams < 2)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue* pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(atan2f(pParam0->toFloat(), pParam1->toFloat()));
}

AptValue* AptMathObj::sMethod_round(AptValue*, int nParams)
{
    if (nParams <= 0)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    float fVal = pParam0->toFloat();
    return AptInteger::Create(fVal > 0.0f ? (int)(fVal + 0.5f) : (int)(fVal - 0.5f));
}

AptValue* AptMathObj::sMethod_min(AptValue*, int nParams)
{
    if (nParams < 2)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue* pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(pParam0->toFloat() < pParam1->toFloat() ? pParam0->toFloat() : pParam1->toFloat());
}

AptValue* AptMathObj::sMethod_max(AptValue*, int nParams)
{
    if (nParams < 2)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue* pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(pParam0->toFloat() > pParam1->toFloat() ? pParam0->toFloat() : pParam1->toFloat());
}

AptValue* AptMathObj::sMethod_abs(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    if (pParam0->isInteger())
    {
        return AptInteger::Create(abs(pParam0->toInteger()));
    }
    return AptFloat::Create(fabsf(pParam0->toFloat()));
}

AptValue* AptMathObj::sMethod_acos(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(acosf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_asin(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(asinf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_atan(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(atanf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_ceil(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(ceilf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_exp(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(expf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_floor(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(floorf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_log(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(logf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_pow(AptValue*, int nParams)
{
    if (nParams < 2)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue* pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(powf(pParam0->toFloat(), pParam1->toFloat()));
}

AptValue* AptMathObj::sMethod_random(AptValue*, int) { return AptFloat::Create((float)AptRand() / 4294967296.0f); }

AptValue* AptMathObj::sMethod_sqrt(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(sqrtf(pParam->toFloat()));
}

AptValue* AptMathObj::sMethod_tan(AptValue*, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(tanf(pParam->toFloat()));
}

void AptKey::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_isDown, SOURCE_LINE(424));
    APT_RELEASE_NATIVE(psMethod_isToggled, SOURCE_LINE(425));
    APT_RELEASE_NATIVE(psMethod_getCode, SOURCE_LINE(426));
    APT_RELEASE_NATIVE(psMethod_getController, SOURCE_LINE(427));
    APT_RELEASE_NATIVE(psMethod_addListener, SOURCE_LINE(428));
    APT_RELEASE_NATIVE(psMethod_removeListener, SOURCE_LINE(429));
    APT_RELEASE_NATIVE(psMethod_getAnalogStickInfo, SOURCE_LINE(430));
    APT_RELEASE_NATIVE(psMethod_getAscii, SOURCE_LINE(431));
}

AptValue* AptKey::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    bool bIsKey = false;
    if (pContext && pContext->isKey())
    {
        bIsKey = true;
    }

    KeyMembers* pProp = bIsKey ? KeyMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case KeyMember_BACKSPACE:
                return AptInteger::Create(AptKeyCode_Backspace);
            case KeyMember_CAPSLOCK:
                return AptInteger::Create(AptKeyCode_CapsLock);
            case KeyMember_CONTROL:
                return AptInteger::Create(AptKeyCode_Control);
            case KeyMember_DELETEKEY:
                return AptInteger::Create(AptKeyCode_Delete);
            case KeyMember_DOWN:
                return AptInteger::Create(AptKeyCode_Down);
            case KeyMember_END:
                return AptInteger::Create(AptKeyCode_End);
            case KeyMember_ENTER:
                return AptInteger::Create(AptKeyCode_Enter);
            case KeyMember_ESCAPED:
                return AptInteger::Create(AptKeyCode_Escape);
            case KeyMember_HOME:
                return AptInteger::Create(AptKeyCode_Home);
            case KeyMember_INSERT:
                return AptInteger::Create(AptKeyCode_Insert);
            case KeyMember_LEFT:
                return AptInteger::Create(AptKeyCode_Left);
            case KeyMember_PGDN:
                return AptInteger::Create(AptKeyCode_PgDn);
            case KeyMember_PGUP:
                return AptInteger::Create(AptKeyCode_PgUp);
            case KeyMember_RIGHT:
                return AptInteger::Create(AptKeyCode_Right);
            case KeyMember_SHIFT:
                return AptInteger::Create(AptKeyCode_Shift);
            case KeyMember_SPACE:
                return AptInteger::Create(AptKeyCode_Space);
            case KeyMember_TAB:
                return AptInteger::Create(AptKeyCode_Tab);
            case KeyMember_UP:
                return AptInteger::Create(AptKeyCode_Up);
            case KeyMember_isDown:
                APT_NATIVE_METHOD(psMethod_isDown, sMethod_isDown, SOURCE_LINE(534));
            case KeyMember_isToggled:
                APT_NATIVE_METHOD(psMethod_isToggled, sMethod_isToggled, SOURCE_LINE(538));
            case KeyMember_getCode:
                APT_NATIVE_METHOD(psMethod_getCode, sMethod_getCode, SOURCE_LINE(542));
            case KeyMember_getController:
                APT_NATIVE_METHOD(psMethod_getController, sMethod_getController, SOURCE_LINE(546));
            case KeyMember_addListener:
                APT_NATIVE_METHOD(psMethod_addListener, sMethod_addListener, SOURCE_LINE(550));
            case KeyMember_removeListener:
                APT_NATIVE_METHOD(psMethod_removeListener, sMethod_removeListener, SOURCE_LINE(554));
            case KeyMember_getAnalogStickInfo:
                APT_NATIVE_METHOD(psMethod_getAnalogStickInfo, sMethod_getAnalogStickInfo, SOURCE_LINE(558));
            case KeyMember_getAscii:
                APT_NATIVE_METHOD(psMethod_getAscii, sMethod_getAscii, SOURCE_LINE(562));
        }
    }

    return NULL;
}

AptValue* AptKey::sMethod_isDown(AptValue*, int)
{
    int nInt;
    AptValue* pValue = gAptActionInterpreter.stackAt(0);
    if ((gAptActionInterpreter.input & kAptInputKindMask) == kAptInputKindButton)
    {
        nInt = gAptActionInterpreter.input >> kAptInputTypeShift;
        if (nInt >= AptInputType_ASCII32 && nInt <= AptInputType_ASCII126)
        {
            nInt = toupper(nInt);
        }
        else if (nInt < kNumButtonActionCodes)
        {
            nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
        }

        int lookingForValue = pValue->toInteger();
        return AptBoolean::Create(nInt == lookingForValue);
    }

    return AptBoolean::Create(false);
}

AptValue* AptKey::sMethod_isToggled(AptValue*, int) { return AptBoolean::Create(false); }

AptValue* AptKey::sMethod_getCode(AptValue*, int)
{
    int nInt = gAptActionInterpreter.input >> kAptInputTypeShift;
    if (nInt >= AptInputType_ASCII32 && nInt <= AptInputType_ASCII126)
    {
        nInt = toupper(nInt);
    }
    else if (nInt < kNumButtonActionCodes)
    {
        nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
    }
    return AptInteger::Create(nInt);
}

AptValue* AptKey::sMethod_getAscii(AptValue*, int)
{
    int nInt = gAptActionInterpreter.input >> kAptInputTypeShift;
    AptInputController eController =
        (AptInputController)((gAptActionInterpreter.input >> kAptInputControllerShift) & kAptInputControllerMask);
    if (eController == AptInputController_Keyboard)
    {
        return AptInteger::Create(nInt);
    }

    if (nInt < kNumButtonActionCodes)
    {
        nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
    }
    return AptInteger::Create(nInt);
}

AptValue* AptKey::sMethod_getController(AptValue*, int)
{
    return AptInteger::Create(((gAptActionInterpreter.input >> kAptInputControllerShift) & kAptInputControllerMask) -
                              AptInputController_Gamepad0);
}

AptValue* AptKey::sMethod_addListener(AptValue*, int nParams)
{
    if (nParams != 1)
    {
        return gpUndefinedValue;
    }

    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    if (pParam->getIsDefined())
    {
        if (pParam->isCIH(false) && ((AptCIH*)pParam)->getZombieState())
        {
            return gpUndefinedValue;
        }

        if (!gpPool->listenerSet.has(pParam))
        {
            gpPool->listenerSet.add(pParam);
        }
    }

    return gpUndefinedValue;
}

AptValue* AptKey::sMethod_removeListener(AptValue*, int nParams)
{
    if (nParams != 1)
    {
        return AptBoolean::Create(false);
    }

    AptValue* pParam = gAptActionInterpreter.stackAt(0);
    if (pParam->getIsDefined() && gpPool->listenerSet.has(pParam))
    {
        gpPool->listenerSet.remove(pParam);
        return AptBoolean::Create(true);
    }
    return AptBoolean::Create(false);
}

AptValue* AptKey::sMethod_getAnalogStickInfo(AptValue*, int)
{
    int nInt = 0;
    AptInputType eType = AptInputType_NumInputs;
    if (gAptActionInterpreter.input)
    {
        eType = (AptInputType)(gAptActionInterpreter.input >> kAptInputTypeShift);
        nInt = (gAptActionInterpreter.input >> kAptInputControllerShift) & kAptInputControllerMask;
    }

    AptObject* pObject = new AptObject(AptVFT_Object, 8);
    AptInteger* pController = AptInteger::Create(nInt - AptInputController_Gamepad0);
    pObject->Set(StringPool::GetString(SC_controller), pController);

    EAStringC pTmpStr("fXAxisValue");
    if (eType == AptInputType_LeftAnalogStick)
    {
        AptFloat* pfXAxis = AptFloat::Create(gpPool->gAStickLeft.fXAxisValue);
        AptFloat* pfYAxis = AptFloat::Create(gpPool->gAStickLeft.fYAxisValue);
        pObject->Set(&pTmpStr, pfXAxis);
        pTmpStr = EAStringC("fYAxisValue");
        pObject->Set(&pTmpStr, pfYAxis);
    }
    else if (eType == AptInputType_RightAnalogStick)
    {
        AptFloat* pfXAxis = AptFloat::Create(gpPool->gAStickRight.fXAxisValue);
        AptFloat* pfYAxis = AptFloat::Create(gpPool->gAStickRight.fYAxisValue);
        pTmpStr = EAStringC("fXAxisValue");
        pObject->Set(&pTmpStr, pfXAxis);
        pTmpStr = EAStringC("fYAxisValue");
        pObject->Set(&pTmpStr, pfYAxis);
    }

    return pObject;
}

AptValue* AptLoadVars::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    LoadVarsMembers* pProp = pContext ? LoadVarsMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case LoadVarsMember_load:
                APT_NATIVE_METHOD(psMethod_load, sMethod_load, SOURCE_LINE(1013));
            case LoadVarsMember_send:
                APT_NATIVE_METHOD(psMethod_send, sMethod_send, SOURCE_LINE(1017));
            case LoadVarsMember_sendAndLoad:
                APT_NATIVE_METHOD(psMethod_sendAndLoad, sMethod_sendAndLoad, SOURCE_LINE(1021));
            case LoadVarsMember_getBytesTotal:
                APT_NATIVE_METHOD(psMethod_getBytesTotal, sMethod_getBytesTotal, SOURCE_LINE(1025));
            case LoadVarsMember_getBytesLoaded:
                APT_NATIVE_METHOD(psMethod_getBytesLoaded, sMethod_getBytesLoaded, SOURCE_LINE(1029));
            case LoadVarsMember_loaded:
                return AptBoolean::Create(iIsLoaded != 0);
            case LoadVarsMember_toString:
                APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, SOURCE_LINE(1038));
            case LoadVarsMember_contentType:
            {
                AptString* pString = AptString::Create();
                pString->cpy("application/x-www-form-urlencoded");
                return pString;
            }
        }
    }

    return NULL;
}

AptLoadVars::~AptLoadVars() {}

void AptLoadVars::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_load, SOURCE_LINE(1095));
    APT_RELEASE_NATIVE(psMethod_send, SOURCE_LINE(1096));
    APT_RELEASE_NATIVE(psMethod_sendAndLoad, SOURCE_LINE(1097));
    APT_RELEASE_NATIVE(psMethod_getBytesTotal, SOURCE_LINE(1098));
    APT_RELEASE_NATIVE(psMethod_getBytesLoaded, SOURCE_LINE(1099));
    APT_RELEASE_NATIVE(psMethod_toString, SOURCE_LINE(1100));
}

AptValue* AptLoadVars::sMethod_load(AptValue* pThis, int nParams)
{
    AptValue* pUrl = NULL;
    pThis->c_loadvars()->iIsLoaded = 0;
    if (nParams <= 0 || nParams > 1)
    {
        return AptBoolean::Create(false);
    }

    pUrl = gAptActionInterpreter.stackAt(0);
    EAStringC sBuf;
    pUrl->toString(sBuf);

    AptNativeHash* pObjHash = pThis->GetNativeHashVirtual();
    if (!pObjHash)
    {
        return AptBoolean::Create(false);
    }

    for (AptHashItem* pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        if (!pInitItem->Key.Equal(*StringPool::GetString(SC___proto__)) &&
            !pInitItem->Key.Equal(*StringPool::GetString(SC_prototype)))
        {
            pObjHash->Unset(&pInitItem->Key);
        }
    }

    gAptActionInterpreter.loadVariables(pThis, NULL, &sBuf);
    pThis->c_loadvars()->iIsLoaded = 1;
    return AptBoolean::Create(true);
}

AptValue* AptLoadVars::sMethod_send(AptValue* pThis, int nParams)
{
    if (nParams <= 0 || nParams > 3)
    {
        return AptBoolean::Create(false);
    }

    AptValue* pUrl = gAptActionInterpreter.stackAt(0);
    EAStringC sUrl;
    pUrl->toString(sUrl);

    EAStringC sTarget;
    if (nParams > 1)
    {
        AptValue* pTarget = gAptActionInterpreter.stackAt(1);
        pTarget->toString(sTarget);
    }

    EAStringC sMethod;
    if (nParams > 2)
    {
        AptValue* pMethod = gAptActionInterpreter.stackAt(2);
        pMethod->toString(sMethod);
    }

    EAStringC sProp = pThis->urlEncode();
    gAptFuncs.pfnSendVariables(sUrl.ConstRawPtr(), sTarget.ConstRawPtr(), sMethod.ConstRawPtr(), sProp.ConstRawPtr(),
                               0);
    return AptBoolean::Create(true);
}

AptValue* AptLoadVars::sMethod_sendAndLoad(AptValue* pThis, int nParams)
{
    AptValue* pUrl = NULL;
    pThis->c_loadvars()->iIsLoaded = 0;
    if (nParams <= 0 || nParams > 3)
    {
        return AptBoolean::Create(false);
    }

    pUrl = gAptActionInterpreter.stackAt(0);
    EAStringC sUrl;
    pUrl->toString(sUrl);

    AptValue* pTarget = NULL;
    EAStringC sTarget;
    if (nParams > 1)
    {
        pTarget = gAptActionInterpreter.stackAt(1);
    }

    AptValue* pMethod = NULL;
    EAStringC sMethod;
    if (nParams > 2)
    {
        pMethod = gAptActionInterpreter.stackAt(2);
        pMethod->toString(sMethod);
    }

    EAStringC sProp = pThis->urlEncode();
    gAptFuncs.pfnSendVariables(sUrl.ConstRawPtr(), sTarget.ConstRawPtr(), sMethod.ConstRawPtr(), sProp.ConstRawPtr(),
                               1);

    AptNativeHash* pObjHash = pThis->GetNativeHashVirtual();
    if (!pObjHash)
    {
        return AptBoolean::Create(false);
    }

    for (AptHashItem* pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        if (!pInitItem->Key.Equal(*StringPool::GetString(SC___proto__)) &&
            !pInitItem->Key.Equal(*StringPool::GetString(SC_prototype)))
        {
            pObjHash->Unset(&pInitItem->Key);
        }
    }

    gAptActionInterpreter.loadVariables(pTarget, NULL, NULL);
    pThis->c_loadvars()->iIsLoaded = 1;
    return AptBoolean::Create(true);
}

AptValue* AptLoadVars::sMethod_getBytesTotal(AptValue*, int)
{
    float fFloat = gAptFuncs.pfnGetBytesTotal(NULL, AptGetBytesEnum_LoadVars);
    return AptFloat::Create(fFloat);
}

AptValue* AptLoadVars::sMethod_getBytesLoaded(AptValue*, int)
{
    float fFloat = gAptFuncs.pfnGetBytesLoaded(NULL, AptGetBytesEnum_LoadVars);
    return AptFloat::Create(fFloat);
}

AptValue* AptLoadVars::sMethod_toString(AptValue* pThis, int)
{
    AptString* pRet = AptString::Create();
    pRet->cpy(pThis->urlEncode().ConstRawPtr());
    return pRet;
}

AptValue* AptError::objectMemberLookup(AptValue* const, const AptNativeString* const pName) const
{
    if (pName->Equal("message"))
    {
        AptString* t = AptString::Create();
        t->cpy(msMessage);
        return t;
    }
    if (pName->Equal("name"))
    {
        AptString* t = AptString::Create();
        t->cpy(msName);
        return t;
    }
    if (pName->Equal("toString"))
    {
        APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, SOURCE_LINE(1263));
    }

    return NULL;
}

bool AptError::objectMemberSet(AptValue*, const EAStringC* const pName, AptValue* const pValue)
{
    if (pName->Equal("message"))
    {
        EAStringC t;
        pValue->toString(t);
        msMessage.Duplicate(t);
        return true;
    }
    if (pName->Equal("name"))
    {
        EAStringC t;
        pValue->toString(t);
        msName.Duplicate(t);
        return true;
    }

    return false;
}

AptError::~AptError() {}

AptValue* AptError::sMethod_toString(AptValue* pThis, int)
{
    AptString* pRet = AptString::Create();
    pRet->cpy(pThis->urlEncode().ConstRawPtr());
    return pRet;
}

void AptError::CleanNativeFunctions() { APT_RELEASE_NATIVE(psMethod_toString, SOURCE_LINE(1325)); }

void AptStage::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_removeListener, SOURCE_LINE(1360));
    APT_RELEASE_NATIVE(psMethod_addListener, SOURCE_LINE(1361));
}

AptValue* AptStage::objectMemberLookup(AptValue* const pContext, const EAStringC* const pName) const
{
    StageMembers* pProp = pContext ? StageMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case StageMember_align:
                return gpUndefinedValue;
            case StageMember_height:
                return AptFloat::Create(gAptFuncs.pfnGetStageHeight());
            case StageMember_width:
                return AptFloat::Create(gAptFuncs.pfnGetStageWidth());
            case StageMember_scaleMode:
                return gpUndefinedValue;
            case StageMember_addListener:
            case StageMember_removeListener:
                break;
        }
    }

    return NULL;
}
