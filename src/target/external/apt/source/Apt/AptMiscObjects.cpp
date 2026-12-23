#include "target/external/apt/source/Apt/_Apt.h"
#include "common/base/core/e_debug.h"
#include <string.h>
#include "target/external/apt/source/Apt/AptKeyMembers.h"
#include "target/external/apt/source/Apt/AptMathMembers.h"
#include "target/external/apt/source/Apt/AptLoadVarsMembers.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include "target/external/apt/source/Apt/AptStageMembers.h"
#include "target/external/apt/source/Apt/_Apt.inl"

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

static const float kRandRange = 4294967296.0f;

static const int kNumButtonActionCodes = AptInputType_Escape + 1;
static const int BUTTONACTIONCODE_TO_KEYCODE[kNumButtonActionCodes] = {
    AptKeyCode_None,   AptKeyCode_Left,   AptKeyCode_Right, AptKeyCode_Home,      AptKeyCode_End,
    AptKeyCode_Insert, AptKeyCode_Delete, AptKeyCode_None,  AptKeyCode_Backspace, AptKeyCode_None,
    AptKeyCode_None,   AptKeyCode_None,   AptKeyCode_None,  AptKeyCode_Enter,     AptKeyCode_Up,
    AptKeyCode_Down,   AptKeyCode_PgUp,   AptKeyCode_PgDn,  AptKeyCode_Tab,       AptKeyCode_Escape
};

AptNativeFunction* AptMathObj::psMethod_sin = NULL;
AptNativeFunction* AptMathObj::psMethod_cos = NULL;
AptNativeFunction* AptMathObj::psMethod_atan2 = NULL;
AptNativeFunction* AptMathObj::psMethod_round = NULL;
AptNativeFunction* AptMathObj::psMethod_min = NULL;
AptNativeFunction* AptMathObj::psMethod_max = NULL;
AptNativeFunction* AptMathObj::psMethod_abs = NULL;
AptNativeFunction* AptMathObj::psMethod_acos = NULL;
AptNativeFunction* AptMathObj::psMethod_asin = NULL;
AptNativeFunction* AptMathObj::psMethod_atan = NULL;
AptNativeFunction* AptMathObj::psMethod_ceil = NULL;
AptNativeFunction* AptMathObj::psMethod_exp = NULL;
AptNativeFunction* AptMathObj::psMethod_floor = NULL;
AptNativeFunction* AptMathObj::psMethod_log = NULL;
AptNativeFunction* AptMathObj::psMethod_pow = NULL;
AptNativeFunction* AptMathObj::psMethod_random = NULL;
AptNativeFunction* AptMathObj::psMethod_sqrt = NULL;
AptNativeFunction* AptMathObj::psMethod_tan = NULL;

AptNativeFunction* AptKey::psMethod_isDown = NULL;
AptNativeFunction* AptKey::psMethod_isToggled = NULL;
AptNativeFunction* AptKey::psMethod_getCode = NULL;
AptNativeFunction* AptKey::psMethod_getAscii = NULL;
AptNativeFunction* AptKey::psMethod_getController = NULL;
AptNativeFunction* AptKey::psMethod_addListener = NULL;
AptNativeFunction* AptKey::psMethod_removeListener = NULL;
AptNativeFunction* AptKey::psMethod_getAnalogStickInfo = NULL;

AptNativeFunction* AptLoadVars::psMethod_load = NULL;
AptNativeFunction* AptLoadVars::psMethod_send = NULL;
AptNativeFunction* AptLoadVars::psMethod_sendAndLoad = NULL;
AptNativeFunction* AptLoadVars::psMethod_getBytesTotal = NULL;
AptNativeFunction* AptLoadVars::psMethod_getBytesLoaded = NULL;
AptNativeFunction* AptLoadVars::psMethod_toString = NULL;

AptNativeFunction* AptError::psMethod_toString = NULL;

AptNativeFunction* AptStage::psMethod_addListener = NULL;
AptNativeFunction* AptStage::psMethod_removeListener = NULL;

void AptMathObj::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_sin, 116);
    APT_RELEASE_NATIVE(psMethod_cos, 117);
    APT_RELEASE_NATIVE(psMethod_atan2, 118);
    APT_RELEASE_NATIVE(psMethod_round, 119);
    APT_RELEASE_NATIVE(psMethod_min, 120);
    APT_RELEASE_NATIVE(psMethod_max, 121);
    APT_RELEASE_NATIVE(psMethod_abs, 123);
    APT_RELEASE_NATIVE(psMethod_acos, 124);
    APT_RELEASE_NATIVE(psMethod_asin, 125);
    APT_RELEASE_NATIVE(psMethod_atan, 126);
    APT_RELEASE_NATIVE(psMethod_ceil, 127);
    APT_RELEASE_NATIVE(psMethod_exp, 128);
    APT_RELEASE_NATIVE(psMethod_floor, 129);
    APT_RELEASE_NATIVE(psMethod_log, 130);
    APT_RELEASE_NATIVE(psMethod_pow, 131);
    APT_RELEASE_NATIVE(psMethod_random, 132);
    APT_RELEASE_NATIVE(psMethod_sqrt, 133);
    APT_RELEASE_NATIVE(psMethod_tan, 134);
}

AptValue* AptMathObj::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    MathMembers* pProp = pContext ? MathMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case MathMember_sin:
                APT_NATIVE_METHOD(psMethod_sin, sMethod_sin, 167);
            case MathMember_cos:
                APT_NATIVE_METHOD(psMethod_cos, sMethod_cos, 171);
            case MathMember_atan2:
                APT_NATIVE_METHOD(psMethod_atan2, sMethod_atan2, 175);
            case MathMember_round:
                APT_NATIVE_METHOD(psMethod_round, sMethod_round, 179);
            case MathMember_min:
                APT_NATIVE_METHOD(psMethod_min, sMethod_min, 183);
            case MathMember_max:
                APT_NATIVE_METHOD(psMethod_max, sMethod_max, 187);
            case MathMember_abs:
                APT_NATIVE_METHOD(psMethod_abs, sMethod_abs, 191);
            case MathMember_acos:
                APT_NATIVE_METHOD(psMethod_acos, sMethod_acos, 195);
            case MathMember_asin:
                APT_NATIVE_METHOD(psMethod_asin, sMethod_asin, 199);
            case MathMember_atan:
                APT_NATIVE_METHOD(psMethod_atan, sMethod_atan, 203);
            case MathMember_ceil:
                APT_NATIVE_METHOD(psMethod_ceil, sMethod_ceil, 207);
            case MathMember_exp:
                APT_NATIVE_METHOD(psMethod_exp, sMethod_exp, 211);
            case MathMember_floor:
                APT_NATIVE_METHOD(psMethod_floor, sMethod_floor, 215);
            case MathMember_log:
                APT_NATIVE_METHOD(psMethod_log, sMethod_log, 219);
            case MathMember_pow:
                APT_NATIVE_METHOD(psMethod_pow, sMethod_pow, 223);
            case MathMember_random:
                APT_NATIVE_METHOD(psMethod_random, sMethod_random, 227);
            case MathMember_sqrt:
                APT_NATIVE_METHOD(psMethod_sqrt, sMethod_sqrt, 231);
            case MathMember_tan:
                APT_NATIVE_METHOD(psMethod_tan, sMethod_tan, 235);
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

AptValue* AptMathObj::sMethod_random(AptValue*, int) { return AptFloat::Create(AptRand() / kRandRange); }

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
    APT_RELEASE_NATIVE(psMethod_isDown, 424);
    APT_RELEASE_NATIVE(psMethod_isToggled, 425);
    APT_RELEASE_NATIVE(psMethod_getCode, 426);
    APT_RELEASE_NATIVE(psMethod_getController, 427);
    APT_RELEASE_NATIVE(psMethod_addListener, 428);
    APT_RELEASE_NATIVE(psMethod_removeListener, 429);
    APT_RELEASE_NATIVE(psMethod_getAnalogStickInfo, 430);
    APT_RELEASE_NATIVE(psMethod_getAscii, 431);
}

AptValue* AptKey::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    KeyMembers* pProp =
        (pContext && pContext->isKey()) ? KeyMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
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
                APT_NATIVE_METHOD(psMethod_isDown, sMethod_isDown, 534);
            case KeyMember_isToggled:
                APT_NATIVE_METHOD(psMethod_isToggled, sMethod_isToggled, 538);
            case KeyMember_getCode:
                APT_NATIVE_METHOD(psMethod_getCode, sMethod_getCode, 542);
            case KeyMember_getController:
                APT_NATIVE_METHOD(psMethod_getController, sMethod_getController, 546);
            case KeyMember_addListener:
                APT_NATIVE_METHOD(psMethod_addListener, sMethod_addListener, 550);
            case KeyMember_removeListener:
                APT_NATIVE_METHOD(psMethod_removeListener, sMethod_removeListener, 554);
            case KeyMember_getAnalogStickInfo:
                APT_NATIVE_METHOD(psMethod_getAnalogStickInfo, sMethod_getAnalogStickInfo, 558);
            case KeyMember_getAscii:
                APT_NATIVE_METHOD(psMethod_getAscii, sMethod_getAscii, 562);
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
    int nController = (gAptActionInterpreter.input >> kAptInputControllerShift) & kAptInputControllerMask;
    nController -= AptInputController_Gamepad0;
    return AptInteger::Create(nController);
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
        if (pParam->isCIH(false) && ((AptCIH*)pParam)->getZombieState() != AptZombieState_None)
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

    AptObject* pObject = new AptObject(AptVFT_Object, AptNativeHash::DEFAULT_SIZE);
    nInt -= AptInputController_Gamepad0;
    AptInteger* pController = AptInteger::Create(nInt);
    pObject->Set(StringPool::GetString(SC_controller), pController);

    EAStringC pTmpStr("fXAxisValue");
    if (eType == AptInputType_LeftAnalogStick)
    {
        AptFloat* pfXAxis = AptFloat::Create(gpPool->gAStickLeft.fXAxisValue);
        AptFloat* pfYAxis = AptFloat::Create(gpPool->gAStickLeft.fYAxisValue);
        pObject->Set(&pTmpStr, pfXAxis);
        pTmpStr = "fYAxisValue";
        pObject->Set(&pTmpStr, pfYAxis);
    }
    else if (eType == AptInputType_RightAnalogStick)
    {
        AptFloat* pfXAxis = AptFloat::Create(gpPool->gAStickRight.fXAxisValue);
        AptFloat* pfYAxis = AptFloat::Create(gpPool->gAStickRight.fYAxisValue);
        pTmpStr = "fXAxisValue";
        pObject->Set(&pTmpStr, pfXAxis);
        pTmpStr = "fYAxisValue";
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
                APT_NATIVE_METHOD(psMethod_load, sMethod_load, 1013);
            case LoadVarsMember_send:
                APT_NATIVE_METHOD(psMethod_send, sMethod_send, 1017);
            case LoadVarsMember_sendAndLoad:
                APT_NATIVE_METHOD(psMethod_sendAndLoad, sMethod_sendAndLoad, 1021);
            case LoadVarsMember_getBytesTotal:
                APT_NATIVE_METHOD(psMethod_getBytesTotal, sMethod_getBytesTotal, 1025);
            case LoadVarsMember_getBytesLoaded:
                APT_NATIVE_METHOD(psMethod_getBytesLoaded, sMethod_getBytesLoaded, 1029);
            case LoadVarsMember_loaded:
                return AptBoolean::Create(iIsLoaded != 0);
            case LoadVarsMember_toString:
                APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, 1038);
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
    APT_RELEASE_NATIVE(psMethod_load, 1095);
    APT_RELEASE_NATIVE(psMethod_send, 1096);
    APT_RELEASE_NATIVE(psMethod_sendAndLoad, 1097);
    APT_RELEASE_NATIVE(psMethod_getBytesTotal, 1098);
    APT_RELEASE_NATIVE(psMethod_getBytesLoaded, 1099);
    APT_RELEASE_NATIVE(psMethod_toString, 1100);
}

AptValue* AptLoadVars::sMethod_load(AptValue* pThis, int nParams)
{
    pThis->c_loadvars()->iIsLoaded = 0;
    if (nParams <= 0 || nParams > 1)
    {
        return AptBoolean::Create(false);
    }

    AptValue* pUrl = gAptActionInterpreter.stackAt(0);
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
                               false);
    return AptBoolean::Create(true);
}

AptValue* AptLoadVars::sMethod_sendAndLoad(AptValue* pThis, int nParams)
{
    pThis->c_loadvars()->iIsLoaded = 0;
    if (nParams <= 0 || nParams > 3)
    {
        return AptBoolean::Create(false);
    }

    AptValue* pUrl = gAptActionInterpreter.stackAt(0);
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
                               true);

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
        APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, 1263);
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

void AptError::CleanNativeFunctions() { APT_RELEASE_NATIVE(psMethod_toString, 1325); }

void AptStage::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_removeListener, 1360);
    APT_RELEASE_NATIVE(psMethod_addListener, 1361);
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
                E_ASSERT(pContext);
                break;
            case StageMember_removeListener:
                break;
        }
    }

    return NULL;
}

AptValue* AptStage::sMethod_addListener(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptStage::sMethod_removeListener(AptValue*, int) { return gpUndefinedValue; }
