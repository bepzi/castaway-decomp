#include "target/external/apt/source/Apt/AptCIH.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/AptNativeHash.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"

struct InputFlagT
{
    int nFlag;
    StringCode eName;
    int nInputState;
};

static const int _nInputFlags = 7;
static InputFlagT _aInputFlags[_nInputFlags] = {
    { AptEventFlag_Release, SC_onRelease, AptInputState_Released },
    { AptEventFlag_Press, SC_onPress, AptInputState_Pressed },
    { AptEventFlag_ReleaseOutside, SC_onReleaseOutside, AptInputState_Released },
    { AptEventFlag_RollOver, SC_onRollOver, AptInputState_Released },
    { AptEventFlag_RollOut, SC_onRollOut, AptInputState_Released },
    { AptEventFlag_DragOver, SC_onDragOver, AptInputState_Pressed },
    { AptEventFlag_DragOut, SC_onDragOut, AptInputState_Pressed },
};

struct ListenerEventType
{
    int nFlag;
    StringCode eName;
};

static const int _nListenerEvents = 6;
static ListenerEventType _aListenerEvents[_nListenerEvents] = {
    { AptEventFlag_KeyUp, SC_onKeyUp },         { AptEventFlag_KeyDown, SC_onKeyDown },
    { AptEventFlag_MouseDown, SC_onMouseDown }, { AptEventFlag_MouseUp, SC_onMouseUp },
    { AptEventFlag_MouseMove, SC_onMouseMove }, { AptEventFlag_MouseWheel, SC_onMouseWheel },
};

#include <ctype.h>
#include "target/external/apt/source/Apt/string/EAString.inl"
static bool _getCharacterGridPosition(const EAStringC& strText, int* pX, int* pY)
{
    if (strText.IsEmpty())
    {
        return false;
    }
    const char* pStr = strText.c_str();
    int len = strText.Size();
    const char* szPtr = pStr + (len - 1);
    if (!isdigit(*szPtr))
    {
        return false;
    }
    while (isdigit(*szPtr))
    {
        szPtr--;
    }
    if (pY)
    {
        *pY = atoi(szPtr + 1);
    }
    if (*szPtr-- != '_')
    {
        return false;
    }
    if (!isdigit(*szPtr))
    {
        return false;
    }
    while (isdigit(*szPtr))
    {
        szPtr--;
    }
    if (pX)
    {
        *pX = atoi(szPtr + 1);
    }
    return true;
}

static float _getButtonScore(AptInputType eType, int nCurX, int nCurY, int nX, int nY)
{
    int yDiff = nY - nCurY;
    int xDiff = nX - nCurX;
    switch (eType)
    {
        case AptInputType_Up:
            if (yDiff >= 0)
            {
                return -1.0f;
            }
            return (yDiff < 0 ? -yDiff : yDiff) + 10.0f * (xDiff < 0 ? -xDiff : xDiff);
        case AptInputType_Down:
            if (yDiff <= 0)
            {
                return -1.0f;
            }
            return (yDiff < 0 ? -yDiff : yDiff) + 10.0f * (xDiff < 0 ? -xDiff : xDiff);
        case AptInputType_Left:
            if (xDiff >= 0)
            {
                return -1.0f;
            }
            return (xDiff < 0 ? -xDiff : xDiff) + 10.0f * (yDiff < 0 ? -yDiff : yDiff);
        case AptInputType_Right:
            if (xDiff <= 0)
            {
                return -1.0f;
            }
            return (xDiff < 0 ? -xDiff : xDiff) + 10.0f * (yDiff < 0 ? -yDiff : yDiff);
        default:
            return -1.0f;
    }
}

static AptCIH* _getBestButton(AptInputType eType, AptCIH* pCIH, AptCIH* pInstStart)
{
    if (!pCIH)
    {
        return NULL;
    }
    AptHashItem* pItem;
    int nFocusX = 0;
    int nFocusY = 0;
    AptCIH* pNewInst = NULL;
    float fBestScore = 1000000000.0f;
    if (pInstStart)
    {
        _getCharacterGridPosition(pInstStart->mMyName, &nFocusX, &nFocusY);
    }
    for (pItem = pCIH->pData->GetNativeHash()->GetFirstItem(); pItem;
         pItem = pCIH->pData->GetNativeHash()->GetNextItem(pItem))
    {
        AptValue* pValue = pItem->mValue;
        if (!pValue->isCIH(false))
        {
            continue;
        }
        AptCIH* pInst = pValue->c_cih(false);
        if (pInstStart == pInst)
        {
            continue;
        }
        if (!pInst->isSpriteInstBase(false) && !pInst->isButtonInst(false))
        {
            continue;
        }
        int nX;
        int nY;
        if (!_getCharacterGridPosition(pItem->Key, &nX, &nY))
        {
            continue;
        }
        if (gpPool->isInputMasked(pInst))
        {
            continue;
        }
        if (!pInstStart)
        {
            pNewInst = pInst;
            break;
        }
        float fCurScore = _getButtonScore(eType, nFocusX, nFocusY, nX, nY);
        if (fCurScore >= 0.0f && fCurScore < fBestScore)
        {
            pNewInst = pInst;
            fBestScore = fCurScore;
        }
    }
    if (pNewInst)
    {
        if (pNewInst->isSpriteInst(false))
        {
            return _getBestButton(eType, pNewInst, NULL);
        }
        return pNewInst;
    }
    return _getBestButton(eType, pCIH->pParent, pCIH);
}

int _ActionConditionFlagToActionEventFlags(int nCondFlag)
{
    int flags = 0;
    if (nCondFlag & AptButtonTransition_OverDownToOverUp)
        flags |= AptEventFlag_Release;
    if (nCondFlag & AptButtonTransition_OverUpToOverDown)
        flags |= AptEventFlag_Press;
    if (nCondFlag & AptButtonTransition_OutDownToIdle)
        flags |= AptEventFlag_ReleaseOutside;
    if (nCondFlag & AptButtonTransition_IdleToOverUp)
        flags |= AptEventFlag_RollOver;
    if (nCondFlag & AptButtonTransition_OverUpToIdle)
        flags |= AptEventFlag_RollOut;
    if (nCondFlag & AptButtonTransition_OutDownToOverDown)
        flags |= AptEventFlag_DragOver;
    if (nCondFlag & AptButtonTransition_OverDownToOutDown)
        flags |= AptEventFlag_DragOut;
    return flags;
}

void AptAnimationPoolData::_doButtonActions(AptCIH* pInst, int nTransition)
{
    AptCharacter* pChar = pInst->pData->pCharacter;
    int i;
    for (i = 0; i < pChar->button.nActionConditions; i++)
    {
        if (nTransition & pChar->button.aActionConditions[i].nConditions)
        {
            addActionBack(&pChar->button.aActionConditions[i].actions, pInst->pParent, gNullInput);
        }
    }
    int nEventFlag = _ActionConditionFlagToActionEventFlags(nTransition);
    if (pInst->GetNativeHashVirtual()->HasEventHandler(nEventFlag))
    {
        for (i = 0; i < _nInputFlags; i++)
        {
            if (nEventFlag & _aInputFlags[i].nFlag)
            {
                AptValue* pValue = pInst->getNativeHash()->Lookup(StringPool::GetString(_aInputFlags[i].eName));
                if (pValue)
                {
                    gpPool->addFunctionFront(pInst, pValue, 0, ((_aInputFlags[i].nInputState & 0x7F) << 10) | 5);
                }
            }
        }
    }
    if (pChar->button.pButtonSound)
    {
        switch (nTransition)
        {
            case AptButtonTransition_OverUpToIdle:
                if (pChar->button.pButtonSound->pOverUpToIdle)
                {
                    gAptFuncs.pfnStartSound(pChar->button.pButtonSound->pOverUpToIdle->sound.zID, NULL);
                }
                break;
            case AptButtonTransition_IdleToOverUp:
                if (pChar->button.pButtonSound->pIdleToOverUp)
                {
                    gAptFuncs.pfnStartSound(pChar->button.pButtonSound->pIdleToOverUp->sound.zID, NULL);
                }
                break;
            case AptButtonTransition_OverUpToOverDown:
                if (pChar->button.pButtonSound->pOverUpToOverDown)
                {
                    gAptFuncs.pfnStartSound(pChar->button.pButtonSound->pOverUpToOverDown->sound.zID, NULL);
                }
                break;
            case AptButtonTransition_OverDownToOverUp:
                if (pChar->button.pButtonSound->pOverDownToOverUp)
                {
                    gAptFuncs.pfnStartSound(pChar->button.pButtonSound->pOverDownToOverUp->sound.zID, NULL);
                }
                break;
        }
    }
    runActions();
}

void AptAnimationPoolData::setValidFocusButton()
{
    int nX;
    int nY;
    int i;
    if (pFocusButton && _getCharacterGridPosition(pFocusButton->mMyName, &nX, &nY))
    {
        return;
    }
    if (pFocusButton)
    {
        pFocusButton->gotoState(AptCharacterButtonRecordState_Up);
        _doButtonActions(pFocusButton, AptButtonTransition_OverUpToIdle);
    }
    if (pFocusButton)
    {
        pFocusButton->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(360));
    }
    pFocusButton = NULL;
    int nCount = 0;
    for (i = 0; i < buttonSet.capacity(); i++)
    {
        if (nCount == buttonSet.mnElements)
        {
            break;
        }
        if (buttonSet.maElements[i])
        {
            if (!buttonSet.maElements[i]->mMyName.IsEmpty())
            {
                if (_getCharacterGridPosition(buttonSet.maElements[i]->mMyName, &nX, &nY))
                {
                    pFocusButton = buttonSet.maElements[i];
                    pFocusButton->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(377));
                    break;
                }
            }
            nCount++;
        }
    }
    if (pFocusButton)
    {
        pFocusButton->gotoState(AptCharacterButtonRecordState_Over);
        _doButtonActions(pFocusButton, AptButtonTransition_IdleToOverUp);
    }
}

void AptAnimationPoolData::ProcessInputSet(AptInputType eType,
                                           AptInputState eState,
                                           unsigned int input,
                                           AptInputController,
                                           bool)
{
    AptCIH* pInst;
    AptCIH* pButton;
    AptActionConditionBlock* aConds;
    bool bQueuedKeyPress = false;
    int nCount = 0;
    for (int i = 0; i < inputSet.capacity(); i++)
    {
        if (nCount == inputSet.mnElements)
        {
            break;
        }
        pInst = inputSet.maElements[i];
        if (pInst)
        {
            if (!gpPool->isInputMasked(pInst))
            {
                switch (eState)
                {
                    case AptInputState_Pressed:
                        if (((input & 3) == 1 && (int)(input >> 17) == AptInputType_RightAnalogStick) ||
                            (int)(input >> 17) == AptInputType_LeftAnalogStick)
                        {
                            pInst->queueClipEvents(AptEventFlag_KeyDown, input, 0);
                        }
                        else if ((input & 3) == 1)
                        {
                            pInst->queueClipEvents(AptEventFlag_KeyDown, input, 0);
                            if (!bQueuedKeyPress)
                            {
                                bQueuedKeyPress = pInst->queueClipEvents(AptEventFlag_KeyPress, input, 1);
                            }
                        }
                        break;
                    case AptInputState_Released:
                        if ((input & 3) == 1)
                        {
                            pInst->queueClipEvents(AptEventFlag_KeyUp, input, 0);
                        }
                        break;
                }
                nCount++;
            }
        }
    }
    if (eState == AptInputState_Pressed && buttonSet.mnElements && !bQueuedKeyPress)
    {
        nCount = 0;
        for (int i = 0; i < buttonSet.capacity(); i++)
        {
            if (nCount == buttonSet.mnElements)
            {
                break;
            }
            pButton = buttonSet.maElements[i];
            if (pButton)
            {
                if (!gpPool->isInputMasked(pButton))
                {
                    AptCharacter* pChar = pButton->pData->pCharacter;
                    for (int j = 0; j < pChar->button.nActionConditions; j++)
                    {
                        aConds = pChar->button.aActionConditions;
                        if (aConds[j].nConditions & 0xFE00)
                        {
                            if (eType == ((aConds[j].nConditions >> 9) & 0x7F))
                            {
                                addActionBack(&aConds[j].actions, pButton->pParent, gNullInput);
                                return;
                            }
                        }
                    }
                    nCount++;
                }
            }
        }
    }
}

void AptAnimationPoolData::ProcessListenerEvents(AptInputType eType,
                                                 AptInputState eState,
                                                 unsigned int input,
                                                 AptInputController eController)
{
    int nCount = 0;
    if ((unsigned int)eState <= AptInputState_Released)
    {
        for (int i = 0; i < listenerSet.capacity(); i++)
        {
            if (nCount == listenerSet.mnElements)
            {
                break;
            }
            AptValue* pListener = listenerSet.maElements[i];
            if (pListener)
            {
                switch (eState)
                {
                    case AptInputState_Pressed:
                        AddListenerToQueue(pListener, AptEventFlag_KeyDown, input);
                        break;
                    case AptInputState_Released:
                        AddListenerToQueue(pListener, AptEventFlag_KeyUp, input);
                        break;
                }
                nCount++;
            }
        }
    }
}

void AptAnimationPoolData::AddListenerToQueue(AptValue* pValue, int nEventFlags, unsigned int input)
{
    if (pValue->isCIH(false) && !pValue->c_cih(false)->HasEvent(nEventFlags))
    {
        return;
    }
    {
        AptNativeHash* pHash = pValue->GetNativeHashVirtual();
        if (!pValue->isCIH(false) && !pHash->HasEventHandler(nEventFlags) && pHash->mp__proto__ &&
            !pHash->mp__proto__->GetNativeHashVirtual()->HasEventHandler(nEventFlags))
        {
            return;
        }
    }
    for (int i = 0; i < _nListenerEvents; i++)
    {
        if (nEventFlags & _aListenerEvents[i].nFlag)
        {
            AptValue* pValue1 = pValue->findChild(StringPool::GetString(_aListenerEvents[i].eName), NULL);
            if (pValue1 && pValue1->getIsDefined() && pValue1->isScriptFunction())
            {
                AptScriptFunctionBase* pFuncBase = pValue1->c_scriptfunction();
                pValue1 = pFuncBase->mpCIH;
                if (pValue1 != pValue)
                {
                    pFuncBase = pFuncBase->Duplicate((AptCIH*)pValue);
                    pFuncBase->mpParentAnim->decZombieCount();
                    pFuncBase->mpParentAnim->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1194));
                    pFuncBase->mpParentAnim = (AptCIH*)pValue1;
                    ((AptCIH*)pValue1)->incZombieCount();
                    pFuncBase->mpParentAnim->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1199));
                    pFuncBase->setGCRoot(1);
                }
                gpPool->addFunctionBack((AptCIH*)pValue, pFuncBase, pFuncBase->GetNumArguments(), input);
            }
        }
    }
}

bool AptAnimationPoolData::HandleFocusButton(AptInputType eType, AptInputState eState, AptCIH** ppNewButton)
{
    const EAStringC* pStrText;
    *ppNewButton = NULL;
    if (!pFocusButton)
    {
        return false;
    }
    if (eState != AptInputState_Pressed)
    {
        return false;
    }
    switch (eType)
    {
        case AptInputType_Up:
            pStrText = StringPool::GetString(SC__up);
            break;
        case AptInputType_Down:
            pStrText = StringPool::GetString(SC__down);
            break;
        case AptInputType_Left:
            pStrText = StringPool::GetString(SC__left);
            break;
        case AptInputType_Right:
            pStrText = StringPool::GetString(SC__right);
            break;
        default:
            return false;
    }
    AptCIH* pParent = pFocusButton->pParent;
    AptValue* pValue = pParent->getCharacterInst()->GetNativeHash()->Lookup(pStrText);
    if (!pValue)
    {
        return false;
    }
    if (pValue->isString())
    {
        EAStringC sVar;
        AptValue* pObject;
        AptActionInterpreter::getContext(pParent, NULL, pValue->c_string()->GetInternalString(), &pObject, sVar);
        if (pObject)
        {
            AptCIH* pInst = pObject->c_cih(false);
            if (sVar.Size() == 0 && (pInst->isButtonInst(false) || pInst->isSpriteInstBase(false)))
            {
                *ppNewButton = pInst;
            }
            else if (sVar.Size() > 0 && pInst->isSpriteInstBase(false))
            {
                AptValue* pValue2 = pInst->pData->GetNativeHash()->Lookup(&sVar);
                if (pValue2)
                {
                    pValue = pValue2;
                }
            }
        }
    }
    if (pValue->isScriptFunction())
    {
        AptActionSetup oActionSetup;
        void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
        gAptActionInterpreter.callFunction(pParent, pValue, 0);
        gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
        AptValue* pReturnedValue = gAptActionInterpreter.stackAt(0);
        pValue = pReturnedValue;
        if (pValue->isCIH(false))
        {
            pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1301));
            gAptActionInterpreter.stackPop();
        }
        else
        {
            gAptActionInterpreter.stackPop();
            return true;
        }
    }
    else
    {
        pValue->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1313));
    }
    if ((pValue->c_cih(false)->isButtonInst(false) || pValue->c_cih(false)->isSpriteInstBase(false)) &&
        !gpPool->isInputMasked(pValue->c_cih(false)))
    {
        *ppNewButton = pValue->c_cih(false);
    }
    pValue->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1321));
    return false;
}

void AptAnimationPoolData::HandleAutoNav(AptCIH* pNewButton, AptInputType eType, AptInputState eState)
{
    switch (eType)
    {
        case AptInputType_Left:
        case AptInputType_Right:
        case AptInputType_Up:
        case AptInputType_Down:
            if (!bButtonDown && eState == AptInputState_Pressed)
            {
                setValidFocusButton();
                if (pFocusButton)
                {
                    if (!pNewButton)
                    {
                        pNewButton = _getBestButton(eType, pFocusButton->pParent, pFocusButton);
                    }
                    else if (pNewButton->isSpriteInstBase(false))
                    {
                        pNewButton = _getBestButton(eType, pNewButton, NULL);
                    }
                    if (pNewButton)
                    {
                        pFocusButton->gotoState(AptCharacterButtonRecordState_Up);
                        pNewButton->gotoState(AptCharacterButtonRecordState_Over);
                        _doButtonActions(pFocusButton, AptButtonTransition_OverUpToIdle);
                        _doButtonActions(pNewButton, AptButtonTransition_IdleToOverUp);
                        if (pFocusButton)
                        {
                            pFocusButton->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1387));
                        }
                        pFocusButton = pNewButton;
                        if (pNewButton)
                        {
                            pNewButton->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1389));
                        }
                    }
                }
            }
            break;
    }
}

void AptAnimationPoolData::ProcessAptInput(unsigned int input, bool bFirst)
{
    AptInputType eType = (AptInputType)(int)(input >> 17);
    AptInputState eState = (AptInputState)((input >> 10) & 0x7F);
    AptInputController eController = (AptInputController)((input >> 2) & 0xFF);
    AptCIH* pNewButton = NULL;
    ProcessInputSet(eType, eState, input, eController, bFirst);
    ProcessListenerEvents(eType, eState, input, eController);
    if (!HandleFocusButton(eType, eState, &pNewButton))
    {
        HandleAutoNav(pNewButton, eType, eState);
    }
}

void AptAnimationPoolData::ProcessInputs()
{
    for (int i = 0; i < nQueuedInputs; i++)
    {
        ProcessAptInput(aQueuedInputs[i], i == 0);
    }
    nQueuedInputs = 0;
}
