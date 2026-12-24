#include "target/external/apt/source/Apt/_Apt.h"
#include <ctype.h>
#include <stdlib.h>
#include "common/base/core/e_math.h"
#include "target/external/apt/source/Apt/_Apt.inl"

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

static const float kInvalidScore = -1.0f;
static const float kWorstScore = 1000000000.0f;
static const float kOtherAxisWeight = 10.0f;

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
                return kInvalidScore;
            }
            return EABS(yDiff) + kOtherAxisWeight * EABS(xDiff);

        case AptInputType_Down:
            if (yDiff <= 0)
            {
                return kInvalidScore;
            }
            return EABS(yDiff) + kOtherAxisWeight * EABS(xDiff);

        case AptInputType_Left:
            if (xDiff >= 0)
            {
                return kInvalidScore;
            }
            return EABS(xDiff) + kOtherAxisWeight * EABS(yDiff);

        case AptInputType_Right:
            if (xDiff <= 0)
            {
                return kInvalidScore;
            }
            return EABS(xDiff) + kOtherAxisWeight * EABS(yDiff);

        default:
            return kInvalidScore;
    }
}

static AptCIH* _getBestButton(AptInputType eType, AptCIH* pCIH, AptCIH* pInstStart)
{
    if (!pCIH)
    {
        return NULL;
    }

    float fBestScore = kWorstScore;
    float fCurScore;
    AptHashItem* pItem;
    int nFocusX = 0;
    int nFocusY = 0;
    int nX;
    int nY;
    AptCIH* pNewInst = NULL;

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
        if (pInstStart == pInst || (!pInst->isSpriteInstBase(false) && !pInst->isButtonInst(false)))
        {
            continue;
        }

        if (!_getCharacterGridPosition(pItem->Key, &nX, &nY) || gpPool->isInputMasked(pInst))
        {
            continue;
        }

        if (!pInstStart)
        {
            pNewInst = pInst;
            break;
        }

        fCurScore = _getButtonScore(eType, nFocusX, nFocusY, nX, nY);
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
    {
        flags |= AptEventFlag_Release;
    }
    if (nCondFlag & AptButtonTransition_OverUpToOverDown)
    {
        flags |= AptEventFlag_Press;
    }
    if (nCondFlag & AptButtonTransition_OutDownToIdle)
    {
        flags |= AptEventFlag_ReleaseOutside;
    }
    if (nCondFlag & AptButtonTransition_IdleToOverUp)
    {
        flags |= AptEventFlag_RollOver;
    }
    if (nCondFlag & AptButtonTransition_OverUpToIdle)
    {
        flags |= AptEventFlag_RollOut;
    }
    if (nCondFlag & AptButtonTransition_OutDownToOverDown)
    {
        flags |= AptEventFlag_DragOver;
    }
    if (nCondFlag & AptButtonTransition_OverDownToOutDown)
    {
        flags |= AptEventFlag_DragOut;
    }
    return flags;
}

void AptAnimationPoolData::_doButtonActions(AptCIH* pInst, int nTransition)
{
    AptCharacter* pChar = pInst->pData->pCharacter;

    int i;
    for (i = 0; i < pChar->button.nActionConditions; i++)
    {
        if (pChar->button.aActionConditions[i].nConditions & nTransition)
        {
            addActionBack(&pChar->button.aActionConditions[i].actions, pInst->pParent, gNullInput);
        }
    }

    int nEventFlag = _ActionConditionFlagToActionEventFlags(nTransition);
    if (pInst->GetNativeHashVirtual()->HasEventHandler(nEventFlag))
    {
        for (i = 0; i < _nInputFlags; i++)
        {
            if (!(nEventFlag & _aInputFlags[i].nFlag))
            {
                continue;
            }

            AptValue* pValue = pInst->getNativeHash()->Lookup(StringPool::GetString(_aInputFlags[i].eName));
            if (pValue)
            {
                gpPool->addFunctionFront(pInst, pValue, 0,
                                         ((_aInputFlags[i].nInputState & kAptInputStateMask) << kAptInputStateShift) |
                                             (AptInputController_Mouse << kAptInputControllerShift) |
                                             kAptInputKindButton);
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
        pFocusButton->Release(APT_SOURCE_LOCATION(360));
    }
    pFocusButton = NULL;

    int nCount = 0;
    for (i = 0; i < buttonSet.capacity(); i++)
    {
        if (nCount == buttonSet.mnElements)
        {
            break;
        }

        if (!buttonSet.maElements[i])
        {
            continue;
        }

        if (!buttonSet.maElements[i]->mMyName.IsEmpty() &&
            _getCharacterGridPosition(buttonSet.maElements[i]->mMyName, &nX, &nY))
        {
            pFocusButton = buttonSet.maElements[i];
            pFocusButton->AddRef(APT_SOURCE_LOCATION(377));
            break;
        }
        nCount++;
    }

    if (pFocusButton)
    {
        pFocusButton->gotoState(AptCharacterButtonRecordState_Over);
        _doButtonActions(pFocusButton, AptButtonTransition_IdleToOverUp);
    }
}

static void _transformVertex(const AptMatrix* pMatrix, const float* pVertex, float* pResult)
{
    pResult[0] = pMatrix->a * pVertex[0] + pMatrix->c * pVertex[1] + pMatrix->tx;
    pResult[1] = pMatrix->b * pVertex[0] + pMatrix->d * pVertex[1] + pMatrix->ty;
}

static float _getEdgeSide(const float* pStart, const float* pEnd, float fX, float fY)
{ return (pEnd[0] - pStart[0]) * (fY - pStart[1]) - (pEnd[1] - pStart[1]) * (fX - pStart[0]); }

static bool _isPointInTriangle(float fX, float fY, const float* pA, const float* pB, const float* pC)
{
    float fSideA = _getEdgeSide(pA, pB, fX, fY);
    float fSideB = _getEdgeSide(pB, pC, fX, fY);
    float fSideC = _getEdgeSide(pC, pA, fX, fY);
    if (fSideA >= 0.0f && fSideB >= 0.0f && fSideC >= 0.0f)
    {
        return true;
    }
    return fSideA <= 0.0f && fSideB <= 0.0f && fSideC <= 0.0f;
}

AptCIH* AptAnimationPoolData::_getButtonUnderMouse()
{
    float afVertices[3][2];

    for (int i = mBILCount - 1; i >= 0; i--)
    {
        ButtonHitTestRecord* pRecord = &aButtonInstanceList[i];
        if (isInputMasked(pRecord->pCIH))
        {
            continue;
        }

        AptCharacterButton* pButton = &pRecord->pCIH->pData->pCharacter->button;
        const short* pIndex = pButton->mHitTestIndexTable;
        for (int j = 0; j < pButton->mHitTestTriangles; j++)
        {
            for (int k = 0; k < 3; k++)
            {
                _transformVertex(&pRecord->matrix, &pButton->mHitTestVertexTable[2 * *pIndex++], afVertices[k]);
            }

            if (_isPointInTriangle(nXMousePos, nYMousePos, afVertices[0], afVertices[1], afVertices[2]))
            {
                return pRecord->pCIH;
            }
        }
    }

    return NULL;
}

void AptAnimationPoolData::ProcessInputSet(AptInputType eType,
                                           AptInputState eState,
                                           unsigned int input,
                                           AptInputController,
                                           bool)
{
    AptCIH* pInst;
    AptCIH* pButton;
    bool bQueuedKeyPress = false;

    int nCount = 0;
    for (int i = 0; i < inputSet.capacity(); i++)
    {
        if (nCount == inputSet.mnElements)
        {
            break;
        }

        pInst = inputSet.maElements[i];
        if (!pInst || gpPool->isInputMasked(pInst))
        {
            continue;
        }

        switch (eState)
        {
            case AptInputState_Pressed:
                if (((input & kAptInputKindMask) == kAptInputKindButton &&
                     (AptInputType)(input >> kAptInputTypeShift) == AptInputType_RightAnalogStick) ||
                    (AptInputType)(input >> kAptInputTypeShift) == AptInputType_LeftAnalogStick)
                {
                    pInst->queueClipEvents(AptEventFlag_KeyDown, input, false);
                }
                else if ((input & kAptInputKindMask) == kAptInputKindButton)
                {
                    pInst->queueClipEvents(AptEventFlag_KeyDown, input, false);
                    if (!bQueuedKeyPress)
                    {
                        bQueuedKeyPress = pInst->queueClipEvents(AptEventFlag_KeyPress, input, true);
                    }
                }
                break;

            case AptInputState_Released:
                if ((input & kAptInputKindMask) == kAptInputKindButton)
                {
                    pInst->queueClipEvents(AptEventFlag_KeyUp, input, false);
                }
                break;
        }

        nCount++;
    }

    if (eState != AptInputState_Pressed)
    {
        return;
    }
    if (!buttonSet.mnElements)
    {
        return;
    }
    if (bQueuedKeyPress)
    {
        return;
    }

    nCount = 0;
    for (int i = 0; i < buttonSet.capacity(); i++)
    {
        if (nCount == buttonSet.mnElements)
        {
            break;
        }

        pButton = buttonSet.maElements[i];
        if (!pButton || gpPool->isInputMasked(pButton))
        {
            continue;
        }

        AptCharacter* pChar = pButton->pData->pCharacter;
        for (int j = 0; j < pChar->button.nActionConditions; j++)
        {
            if ((pButton->pData->pCharacter->button.aActionConditions[j].nConditions &
                 AptActionConditionBlock::kKeyPressMask) &&
                eType == ((pChar->button.aActionConditions[j].nConditions & AptActionConditionBlock::kKeyPressMask) >>
                          AptActionConditionBlock::kKeyPressShift))
            {
                addActionBack(&pChar->button.aActionConditions[j].actions, pButton->pParent, gNullInput);
                return;
            }
        }

        nCount++;
    }
}

void AptAnimationPoolData::ProcessDrag()
{
    if (!pDragMC || !pDragMC->isCIH(false))
    {
        return;
    }

    float fX = nXMousePos - mDragPos.tx;
    float fY = nYMousePos - mDragPos.ty;
    if (mDragPos.a != kNoDragLimit)
    {
        if (fX < mDragPos.a)
        {
            fX = mDragPos.a;
        }
        else if (fX > mDragPos.c)
        {
            fX = mDragPos.c;
        }

        if (fY < mDragPos.b)
        {
            fY = mDragPos.b;
        }
        else if (fY > mDragPos.d)
        {
            fY = mDragPos.d;
        }
    }

    AptCIH* pInst = pDragMC->c_cih(false);
    pInst->setProceduralProperty(AptProceduralProperty_X, fX, true);
    pInst->setProceduralProperty(AptProceduralProperty_Y, fY, true);
}

void AptAnimationPoolData::ProcessListenerEvents(AptInputType eType,
                                                 AptInputState eState,
                                                 unsigned int input,
                                                 AptInputController eController)
{
    int nCount = 0;
    if ((unsigned int)eState > AptInputState_Released)
    {
        return;
    }

    for (int i = 0; i < listenerSet.capacity(); i++)
    {
        if (nCount == listenerSet.mnElements)
        {
            break;
        }

        AptValue* pListener = listenerSet.maElements[i];
        if (!pListener)
        {
            continue;
        }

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

void AptAnimationPoolData::AddListenerToQueue(AptValue* pValue, int nEventFlags, unsigned int input)
{
    AptCIH* pFuncCIH;

    if (pValue->isCIH(false) && !pValue->c_cih(false)->HasEvent(nEventFlags))
    {
        return;
    }

    AptNativeHash* pHash = pValue->GetNativeHashVirtual();
    if (!pValue->isCIH(false) && !pHash->HasEventHandler(nEventFlags) && pHash->mp__proto__ &&
        !pHash->mp__proto__->GetNativeHashVirtual()->HasEventHandler(nEventFlags))
    {
        return;
    }

    for (int i = 0; i < _nListenerEvents; i++)
    {
        if (!(_aListenerEvents[i].nFlag & nEventFlags))
        {
            continue;
        }

        AptValue* pValue1 = pValue->findChild(StringPool::GetString(_aListenerEvents[i].eName), NULL);
        if (!pValue1 || !pValue1->getIsDefined() || !pValue1->isScriptFunction())
        {
            continue;
        }

        AptScriptFunctionBase* pFuncBase = pValue1->c_scriptfunction();
        pFuncCIH = pFuncBase->mpCIH;
        if (pFuncCIH != pValue)
        {
            pFuncBase = pFuncBase->Duplicate((AptCIH*)pValue);
            pFuncBase->mpParentAnim->decZombieCount();
            pFuncBase->mpParentAnim->Release(APT_SOURCE_LOCATION(1194));
            pFuncBase->mpParentAnim = pFuncCIH;
            pFuncCIH->incZombieCount();
            pFuncBase->mpParentAnim->AddRef(APT_SOURCE_LOCATION(1199));
            pFuncBase->setGCRoot(1);
        }

        gpPool->addFunctionBack((AptCIH*)pValue, pFuncBase, pFuncBase->GetNumArguments(), input);
    }
}

bool AptAnimationPoolData::HandleFocusButton(AptInputType eType, AptInputState eState, AptCIH** ppNewButton)
{
    *ppNewButton = NULL;
    if (!pFocusButton)
    {
        return false;
    }
    if (eState != AptInputState_Pressed)
    {
        return false;
    }

    const EAStringC* pStrText;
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
            pValue->AddRef(APT_SOURCE_LOCATION(1301));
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
        pValue->AddRef(APT_SOURCE_LOCATION(1313));
    }

    if ((pValue->c_cih(false)->isButtonInst(false) || pValue->c_cih(false)->isSpriteInstBase(false)) &&
        !gpPool->isInputMasked(pValue->c_cih(false)))
    {
        *ppNewButton = pValue->c_cih(false);
    }

    pValue->Release(APT_SOURCE_LOCATION(1321));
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
            if (bButtonDown || eState != AptInputState_Pressed)
            {
                break;
            }

            setValidFocusButton();
            if (!pFocusButton)
            {
                break;
            }

            if (!pNewButton)
            {
                pNewButton = _getBestButton(eType, pFocusButton->pParent, pFocusButton);
            }
            else if (pNewButton->isSpriteInstBase(false))
            {
                pNewButton = _getBestButton(eType, pNewButton, NULL);
            }
            if (!pNewButton)
            {
                break;
            }

            pFocusButton->gotoState(AptCharacterButtonRecordState_Up);
            pNewButton->gotoState(AptCharacterButtonRecordState_Over);
            _doButtonActions(pFocusButton, AptButtonTransition_OverUpToIdle);
            _doButtonActions(pNewButton, AptButtonTransition_IdleToOverUp);

            if (pFocusButton)
            {
                pFocusButton->Release(APT_SOURCE_LOCATION(1387));
            }
            pFocusButton = pNewButton;
            if (pNewButton)
            {
                pNewButton->AddRef(APT_SOURCE_LOCATION(1389));
            }
            break;
    }
}

void AptAnimationPoolData::ProcessAptInput(unsigned int input, bool bFirst)
{
    AptInputType eType = (AptInputType)(input >> kAptInputTypeShift);
    AptInputState eState = (AptInputState)((input >> kAptInputStateShift) & kAptInputStateMask);
    AptInputController eController =
        (AptInputController)((input >> kAptInputControllerShift) & kAptInputControllerMask);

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
