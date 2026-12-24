#include "target/external/apt/source/Apt/_Apt.h"
#include "common/base/core/e_debug.h"
#include "target/external/apt/source/Apt/aptncxform.h"
#include "target/external/apt/source/Apt/Display/aptcontrol.h"
#include "target/external/apt/source/Apt/apteventactionset.h"
#include "target/external/apt/source/Apt/apteventactionblock.h"
#include "target/external/apt/source/Apt/Display/AptRenderingContext.h"
#include "target/external/apt/source/Apt/_Apt.inl"
#if defined(EA_PLATFORM_PS2)
#include "target/external/apt/source/Apt/ps2/AptMathVU0.h"
#endif

AptPseudoData_t::AptPseudoData_t(AptControl* pNewControl, int nFrame, AptCharacter* pNewCharacter)
{
    nFrameCreated = nFrame;
    eFlags = pNewControl->placeObject2.eFlags;
    pCharacter = pNewCharacter;
    nClipDepth = pNewControl->placeObject2.nClipDepth;

    AptControlPlaceObject2* pPlaceObject2 = &pNewControl->placeObject2;
    if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix)
    {
        matrix = &pPlaceObject2->matrix;
    }
    else
    {
        matrix = NULL;
    }

    ncxform = (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ? &pPlaceObject2->ncxform : NULL;
    pActions = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ? pPlaceObject2->pActions : NULL;
    fRatio = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Ratio) ? pPlaceObject2->fRatio : 0.0f;
}

AptPseudoCIH_t::AptPseudoCIH_t(AptControl* pNewControl, int nFrame, int nNewDepth, AptCharacter* pNewCharacter)
{
    pControl = pNewControl;
    nDepth = nNewDepth;
    if (pNewControl && pNewControl->eType == AptControlType_PlaceObject2)
    {
        pControlInfo = new AptPseudoData_t(pNewControl, nFrame, pNewCharacter);
    }
    else
    {
        pControlInfo = NULL;
    }

    pNext = NULL;
    pPrev = NULL;
}

void AptPseudoDisplayList::ClearList()
{
    AptPseudoCIH_t* pTmpNext = pHead->pNext;
    while (pTmpNext)
    {
        AptPseudoCIH_t* pTmp = pTmpNext->pNext;
        delete pTmpNext;
        pTmpNext = pTmp;
    }
}

void AptPseudoDisplayList::FindInst(int nDepth, AptPseudoCIH_t** ppPrev, AptPseudoCIH_t** ppItem)
{
    AptPseudoCIH_t* pCur = pHead->pNext;
    AptPseudoCIH_t* pLast = pHead;
    while (pCur && pCur->nDepth < nDepth)
    {
        pLast = pCur;
        pCur = pCur->pNext;
    }

    if (pCur && pCur->nDepth == nDepth)
    {
        *ppItem = pCur;
    }
    else
    {
        *ppItem = NULL;
    }

    *ppPrev = pLast;
}

void AptPseudoDisplayList::Insert(AptPseudoCIH_t* pItem)
{
    AptPseudoCIH_t* pPrev;
    AptPseudoCIH_t* pOldItem;
    FindInst(pItem->nDepth, &pPrev, &pOldItem);
    if (pOldItem)
    {
        Remove(pOldItem);
        FindInst(pItem->nDepth, &pPrev, &pOldItem);
        Insert(pPrev, pItem);
    }
    else
    {
        Insert(pPrev, pItem);
    }
}

void AptPseudoDisplayList::Insert(AptPseudoCIH_t* pPrev, AptPseudoCIH_t* pItem)
{
    pItem->pNext = pPrev->pNext;
    pItem->pPrev = pPrev;
    if (pItem->pNext)
    {
        pItem->pNext->pPrev = pItem;
    }
    pItem->pPrev->pNext = pItem;
}

void AptPseudoDisplayList::Remove(AptPseudoCIH_t* pItem)
{
    if (pItem->pPrev)
    {
        pItem->pPrev->pNext = pItem->pNext;
    }
    if (pItem->pNext)
    {
        pItem->pNext->pPrev = pItem->pPrev;
    }
    delete pItem;
}

void AptDisplayListState::findInst(int nDepth, const EAStringC* pName, AptCIH** ppPrev, AptCIH** ppItem)
{
    AptCIH* pCur = pHead->pNext;
    AptCIH* pLast = pHead;
    if (pName)
    {
        while (pCur)
        {
            if (pCur->isUndefined() && *pName == pCur->mMyName)
            {
                *ppItem = pCur;
                *ppPrev = pLast;
                return;
            }

            pLast = pCur;
            pCur = pCur->pNext;
        }
    }

    pCur = pHead->pNext;
    pLast = pHead;
    while (pCur && pCur->nDepth < nDepth)
    {
        pLast = pCur;
        pCur = pCur->pNext;
    }

    if (pCur && pCur->nDepth == nDepth)
    {
        *ppItem = pCur;
    }
    else
    {
        *ppItem = NULL;
    }

    *ppPrev = pLast;
}

void AptDisplayListState::validateLinks() const
{
    for (AptCIH* pCur = pHead->pNext; pCur; pCur = pCur->pNext)
    {
        E_ASSERT(pCur->pPrev->pNext == pCur);
    }
}

void AptDisplayListState::RegisterReferences(const AptValue* pFrom) const
{
    for (AptCIH* pTemp = pHead; pTemp; pTemp = pTemp->pNext)
    {
        AptValue::sReferenceRegistrationCb(pFrom, pTemp, "AptDisplayListState::DisplayListItem");
    }
}

AptCIH* AptDisplayListState::insert(AptCIH* pPrev, AptCIH* pNewItem)
{
    E_ASSERT(pNewItem->isSpriteInstBase(false) || pNewItem->isButtonInst(false));

    pNewItem->pNext = pPrev->pNext;
    pNewItem->pPrev = pPrev;
    pNewItem->AddRef(APT_SOURCE_LOCATION(477));
    if (pNewItem->pNext)
    {
        pNewItem->pNext->pPrev = pNewItem;
    }
    pNewItem->pPrev->pNext = pNewItem;
    return pNewItem;
}

AptCIH* AptDisplayListState::insert(int nDepth, AptVirtualFunctionTable_Indices eType, AptCharacterInst* pInst)
{
    AptCIH* pPrev;
    AptCIH* pItem;
    AptCIH* pNew = new AptCIH(eType, pInst);
    findInst(nDepth, NULL, &pPrev, &pItem);
    pNew->pData = pInst;
    pNew->nDepth = nDepth;
    return insert(pPrev, pNew);
}

AptCIH* AptDisplayListState::insert(int nDepth, AptCIH* pItem)
{
    AptCIH* pPrev;
    AptCIH* pOldItem;
    findInst(nDepth, NULL, &pPrev, &pOldItem);
    AptCIH* pNewItem = insert(pPrev, pItem);
    pNewItem->nDepth = nDepth;
    return pNewItem;
}

AptCIH* AptDisplayListState::remove(int nDepth)
{
    AptCIH* pPrev;
    AptCIH* pItem;
    findInst(nDepth, NULL, &pPrev, &pItem);
    return remove(pItem);
}

AptCIH* AptDisplayListState::remove(AptCIH* pItem)
{
    if (pItem->pPrev)
    {
        pItem->pPrev->pNext = pItem->pNext;
    }
    if (pItem->pNext)
    {
        pItem->pNext->pPrev = pItem->pPrev;
    }

    pItem->pPrev = NULL;
    pItem->pNext = NULL;
    return pItem;
}

void AptDisplayList::instantiateCharacter(int nTargetDepth,
                                          AptCharacter* pCharacter,
                                          const AptNativeString* const pName,
                                          AptCIH* pParent,
                                          int bForceNewInstance,
                                          int nClipDepth,
                                          AptCIH** ppCIH,
                                          int* pbNeedNewInst)
{
    bool bNeedNewInst = false;
    AptCIH* pItemPrev;
    AptCIH* pItemAtDepth;
    AptCIH* pCurCIH = NULL;

    pState->findInst(nTargetDepth, pName, &pItemPrev, &pItemAtDepth);
    if (pItemAtDepth)
    {
        if (bForceNewInstance)
        {
            if (pItemAtDepth)
            {
                AptDisplayListState::remove(pItemAtDepth);
                removeObject(pItemAtDepth);
                pItemAtDepth = NULL;
            }

            bNeedNewInst = true;
        }
        else if (pItemAtDepth->isUndefined())
        {
            if (pName && *pName == pItemAtDepth->mMyName)
            {
                pItemAtDepth->setIsDefined(true);
                pCurCIH = pItemAtDepth;
            }

            bNeedNewInst = true;
        }
        else
        {
            pCurCIH = pItemAtDepth;
            bNeedNewInst = false;
        }
    }
    else
    {
        bNeedNewInst = true;
    }

    if (bNeedNewInst)
    {
        AptCharacterInst* pInst = NULL;
        AptVirtualFunctionTable_Indices eNewType = AptVFT_CharacterSpriteInst;

        if (pCharacter->eType == AptCharacterType_Sprite)
        {
            AptCharacterSpriteInst* pSprite = new AptCharacterSpriteInst();
            pInst = pSprite;
            pSprite->nFrame = -1;
            eNewType = AptVFT_CharacterSpriteInst;
            pSprite->bJustLoaded = true;
            pSprite->bIsPlaying = true;
        }
        else if (pCharacter->eType == AptCharacterType_Button)
        {
            AptCharacterButtonInst* pButton = new AptCharacterButtonInst();
            pInst = pButton;
            pButton->nState = AptCharacterButtonRecordState_None;
            eNewType = AptVFT_CharacterButtonInst;
        }
        else if (pCharacter->eType == AptCharacterType_Text)
        {
            AptCharacterTextInst* pText = new AptCharacterTextInst();
            pInst = pText;
            pText->pCharacter = pCharacter;
            eNewType = AptVFT_CharacterTextInst;

            pText->nColour = pCharacter->text.nColour;
            pText->fFontSize = pCharacter->text.fFontHeight;
            pText->eAlignment = pCharacter->text.eAlignment;
            pText->nFontID = pCharacter->text.nFontID;
            pText->rBounds.fBottom = pCharacter->text.rBounds.fBottom;
            pText->rBounds.fLeft = pCharacter->text.rBounds.fLeft;
            pText->rBounds.fRight = pCharacter->text.rBounds.fRight;
            pText->rBounds.fTop = pCharacter->text.rBounds.fTop;
        }
        else if (pCharacter->eType == AptCharacterType_StaticText)
        {
            pInst = new AptCharacterStaticTextInst();
            eNewType = AptVFT_CharacterStaticTextInst;
        }
        else if (pCharacter->eType == AptCharacterType_Shape)
        {
            pInst = new AptCharacterShapeInst();
            eNewType = AptVFT_CharacterShapeInst;
        }
        else if (pCharacter->eType == AptCharacterType_Morph)
        {
            pInst = new AptCharacterMorphInst();
            eNewType = AptVFT_CharacterMorphInst;
        }

        if (pParent->isSpriteInstBase(false))
        {
            pInst->nCreatedOnFrame = pParent->getSpriteInstBase()->nFrame;
        }
        else
        {
            pInst->nCreatedOnFrame = -1;
        }

        if (!pCurCIH)
        {
            pCurCIH = pState->insert(nTargetDepth, eNewType, pInst);
        }
        else
        {
            if (nTargetDepth != pCurCIH->nDepth)
            {
                AptDisplayListState::remove(pCurCIH);
                pState->insert(nTargetDepth, pCurCIH);
                pCurCIH->Release(APT_SOURCE_LOCATION(727));
            }
            pCurCIH->pData = pInst;
        }

        if (pParent->isSpriteInstBase(false))
        {
            pCurCIH->nCreatedOnFrame = pInst->nCreatedOnFrame;
        }
        else
        {
            pCurCIH->nCreatedOnFrame = -1;
        }

        if (pName)
        {
            pCurCIH->mMyName = *pName;
            if (!pName->IsEmpty())
            {
                AptValue* pTmper = pParent->getCharacterInst()->GetNativeHash()->Lookup(pName);
                if (!pTmper || !pTmper->isCIH(true))
                {
                    pParent->getCharacterInst()->GetNativeHash()->Set(pName, pCurCIH);
                }
            }
        }

        if (eNewType == AptVFT_CharacterSpriteInst || eNewType == AptVFT_CharacterButtonInst)
        {
            gpPool->apNewInsts[gpPool->nNewInsts++] = pCurCIH;
            pCurCIH->AddRef(APT_SOURCE_LOCATION(761));
        }
        else if (eNewType == AptVFT_CharacterTextInst)
        {
            AptCharacterTextInst* pTextInst = pCurCIH->getTextInst();
            if (pTextInst->pCharacter->text.szInitialText)
            {
                pTextInst->mTextValue = pTextInst->pCharacter->text.szInitialText;
            }
            else
            {
                pTextInst->mTextValue = "";
            }

            if (pTextInst->pCharacter->text.szVariable)
            {
                pTextInst->mVarValue = pTextInst->pCharacter->text.szVariable;
            }
            else
            {
                pTextInst->mVarValue = "";
            }

            pTextInst->SetText(pParent);
            pTextInst->eFlags = AptTextFlag_Text | AptTextFlag_Layout;
        }
    }

    pParent->AddRef(APT_SOURCE_LOCATION(785));
    if (pCurCIH->pParent)
    {
        pCurCIH->pParent->Release(APT_SOURCE_LOCATION(786));
    }
    pCurCIH->pParent = pParent;

    pCurCIH->pData->pCharacter = pCharacter;
    pCurCIH->pData->nClipDepth = nClipDepth;
    if (pCharacter->eType == AptCharacterType_Button)
    {
        pCurCIH->gotoState(AptCharacterButtonRecordState_Up);
    }

    *ppCIH = pCurCIH;
    *pbNeedNewInst = bNeedNewInst;
}

void _convertToCXForm(AptCXForm* pCXForm, AptnCXForm* pnCXForm)
{
    pCXForm->scale[AptColourChannel_Alpha] =
        ((pnCXForm->nScale & kAptColourAlphaMask) >> kAptColourAlphaShift) / 255.0f;
    pCXForm->scale[AptColourChannel_Red] = ((pnCXForm->nScale & kAptColourRedMask) >> kAptColourRedShift) / 255.0f;
    pCXForm->scale[AptColourChannel_Green] =
        ((pnCXForm->nScale & kAptColourGreenMask) >> kAptColourGreenShift) / 255.0f;
    pCXForm->scale[AptColourChannel_Blue] = (pnCXForm->nScale & kAptColourBlueMask) / 255.0f;
    pCXForm->translate[AptColourChannel_Alpha] =
        ((pnCXForm->nBias & kAptColourAlphaMask) >> kAptColourAlphaShift) / 255.0f;
    pCXForm->translate[AptColourChannel_Red] = ((pnCXForm->nBias & kAptColourRedMask) >> kAptColourRedShift) / 255.0f;
    pCXForm->translate[AptColourChannel_Green] =
        ((pnCXForm->nBias & kAptColourGreenMask) >> kAptColourGreenShift) / 255.0f;
    pCXForm->translate[AptColourChannel_Blue] = (pnCXForm->nBias & kAptColourBlueMask) / 255.0f;
}

AptCIH* AptDisplayList::placeObjectNCXForm(AptCIH* pItem,
                                           int nTargetDepth,
                                           AptCharacter* pCharacter,
                                           const EAStringC* pName,
                                           AptCIH* pParent,
                                           int bForceNewInstance,
                                           int nClipDepth,
                                           AptnCXForm* pnCXForm,
                                           AptMatrix* pMatrix,
                                           AptEventActionSet* pActions,
                                           float fRatio)
{
    if (pnCXForm)
    {
        AptCXForm cxform;
        _convertToCXForm(&cxform, pnCXForm);
        return placeObject(pItem, nTargetDepth, pCharacter, pName, pParent, bForceNewInstance, nClipDepth, &cxform,
                           pMatrix, pActions, fRatio, NULL);
    }

    return placeObject(pItem, nTargetDepth, pCharacter, pName, pParent, bForceNewInstance, nClipDepth, NULL, pMatrix,
                       pActions, fRatio, NULL);
}

void AptDisplayList::_addToSetCaches(AptCIH* pItem, int bQueueClipEvents)
{
    AptCharacter* pCharacter = pItem->getCharacterInst()->pCharacter;
    if (pCharacter->eType == AptCharacterType_Button)
    {
        if (!gpPool->buttonSet.has(pItem))
        {
            gpPool->buttonSet.add(pItem);
        }
        return;
    }

    if (pCharacter->eType != AptCharacterType_Sprite)
    {
        return;
    }

    AptCharacterSpriteInstBase* pSprInst = pItem->getSpriteInstBase();
    AptEventActionSet* pClipActions = pSprInst->pClipActions;
    if (!pClipActions)
    {
        return;
    }

    bool bInputEventFound = false;
    for (int i = 0; i < pClipActions->nEventActions; i++)
    {
        if (!(pClipActions->aEventActions[i].nTriggers & AptEventFlag_ClipMask))
        {
            continue;
        }

        pSprInst->SetClipAction(pClipActions->aEventActions[i].nTriggers);
        if (pClipActions->aEventActions[i].nTriggers & AptEventFlag_KeyMask)
        {
            bInputEventFound = true;
        }
    }

    if (bInputEventFound && !gpPool->inputSet.has(pItem))
    {
        gpPool->inputSet.add(pItem);
    }

    if (bQueueClipEvents)
    {
        pSprInst->SetClipAction(AptEventFlag_Initialize | AptEventFlag_Construct);
        pItem->queueClipEvents(AptEventFlag_Initialize);
        pItem->queueClipEvents(AptEventFlag_Construct);
        pSprInst->RemoveClipAction(AptEventFlag_Initialize | AptEventFlag_Construct);
    }
}

AptCIH* AptDisplayList::placeObject(AptCIH* pItem,
                                    int nTargetDepth,
                                    AptCharacter* pCharacter,
                                    const EAStringC* pName,
                                    AptCIH* pParent,
                                    int bForceNewInstance,
                                    int nClipDepth,
                                    AptCXForm* pCXForm,
                                    AptMatrix* pMatrix,
                                    AptEventActionSet* pActions,
                                    float fRatio,
                                    AptValue* pInitObject)
{
    int bNeedNewInst = false;
    if (!pItem)
    {
        instantiateCharacter(nTargetDepth, pCharacter, pName, pParent, bForceNewInstance, nClipDepth, &pItem,
                             &bNeedNewInst);
    }

    if (pItem)
    {
        if (pCXForm)
        {
            pItem->cxform = *pCXForm;
        }
        if (pMatrix)
        {
            pItem->matrix = *pMatrix;
        }
        if (pActions)
        {
            pItem->getSpriteInstBase()->pClipActions = pActions;
        }
        if (pItem->isMorphInst())
        {
            pItem->getMorphInst()->fRatio = fRatio;
        }

        if (bNeedNewInst)
        {
            _addToSetCaches(pItem, true);
        }

        if (pItem->isSpriteInstBase(false))
        {
            if (pInitObject && pInitObject->getIsDefined())
            {
                AptNativeHash* pObjHash = pInitObject->GetNativeHashVirtual();
                for (AptHashItem* pInitItem = pObjHash->GetFirstItem(); pInitItem;
                     pInitItem = pObjHash->GetNextItem(pInitItem))
                {
                    if (pInitItem->Key.Equal(*StringPool::GetString(SC___proto__)) ||
                        pInitItem->Key.Equal(*StringPool::GetString(SC_prototype)))
                    {
                        continue;
                    }

                    gAptActionInterpreter.setVariable(pItem, NULL, &pInitItem->Key, pInitItem->mValue, true, true,
                                                      false);
                }
            }

            pItem->associateInstToClass();
        }
    }

    return pItem;
}

AptCIH* AptDisplayList::placeObject(AptControlPlaceObject2* pPlaceObject2, AptCIH* pParent)
{
    if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Character)
    {
        AptCharacter* pCharacter =
            pParent->pData->pCharacter->pParentAnim->animation.apCharacters[pPlaceObject2->nCharacterID];
        EAStringC strName;
        EAStringC* pName = NULL;
        if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Name)
        {
            strName = pPlaceObject2->szName;
            pName = &strName;
        }

        return placeObjectNCXForm(NULL, pPlaceObject2->nDepth, pCharacter, pName, pParent, false,
                                  pPlaceObject2->nClipDepth,
                                  (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ? &pPlaceObject2->ncxform : NULL,
                                  (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix) ? &pPlaceObject2->matrix : NULL,
                                  (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ? pPlaceObject2->pActions : NULL,
                                  pPlaceObject2->fRatio);
    }
    if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Move)
    {
        AptCIH* pPrev;
        AptCIH* pCur;
        pState->findInst(pPlaceObject2->nDepth, NULL, &pPrev, &pCur);
        if (!pCur)
        {
            AptCharacter* pCharacter =
                pParent->pData->pCharacter->pParentAnim->animation.apCharacters[pPlaceObject2->nCharacterID];
            EAStringC strName;
            EAStringC* pName = NULL;
            if (pPlaceObject2->eFlags & AptPlaceObjectFlag_Name)
            {
                strName = pPlaceObject2->szName;
                pName = &strName;
            }

            return placeObjectNCXForm(
                NULL, pPlaceObject2->nDepth, pCharacter, pName, pParent, false, pPlaceObject2->nClipDepth,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ? &pPlaceObject2->ncxform : NULL,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix) ? &pPlaceObject2->matrix : NULL,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ? pPlaceObject2->pActions : NULL,
                pPlaceObject2->fRatio);
        }
        if (!pCur->getASChanged())
        {
            return placeObjectNCXForm(
                pCur, 0, NULL, NULL, pParent, false, -1,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ? &pPlaceObject2->ncxform : NULL,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix) ? &pPlaceObject2->matrix : NULL,
                (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ? pPlaceObject2->pActions : NULL,
                pPlaceObject2->fRatio);
        }
    }

    return NULL;
}

AptCIH* AptDisplayList::placeObject(AptPseudoCIH_t* pNewItem, AptCIH* pParentSprite)
{
    EAStringC strName;
    EAStringC* pName = NULL;
    if (pNewItem->pControl->placeObject2.eFlags & AptPlaceObjectFlag_Name)
    {
        strName = pNewItem->pControl->placeObject2.szName;
        pName = &strName;
    }

    AptCIH* pCIH = placeObjectNCXForm(NULL, pNewItem->nDepth, pNewItem->pControlInfo->pCharacter, pName, pParentSprite,
                                      true, pNewItem->pControlInfo->nClipDepth, pNewItem->pControlInfo->ncxform,
                                      pNewItem->pControlInfo->matrix, pNewItem->pControlInfo->pActions,
                                      pNewItem->pControlInfo->fRatio);
    pCIH->nCreatedOnFrame = pNewItem->pControlInfo->nFrameCreated;
    return pCIH;
}

void AptDisplayList::removeObject(AptCIH* pItem)
{
    if (!pItem)
    {
        return;
    }
    if (pItem->isUndefined())
    {
        return;
    }

    AptValue* pParent = pItem->pParent;
    if (pParent)
    {
        AptNativeHash* pHash = pParent->GetNativeHashVirtual();
        if (!pItem->mMyName.IsEmpty() && pHash && pHash->Lookup(&pItem->mMyName) == pItem)
        {
            pHash->Unset(&pItem->mMyName);
        }
    }

    AptDisplayListState::remove(pItem);
    pItem->Remove();
}

void AptDisplayList::removeObject(int nDepth)
{
    AptCIH* pPrev;
    AptCIH* pCur;
    pState->findInst(nDepth, NULL, &pPrev, &pCur);
    removeObject(pCur);
}

void AptDisplayList::removeObject(AptControlRemoveObject2* pRemoveObject2) { removeObject(pRemoveObject2->nDepth); }

void AptDisplayList::removeClonedObject(AptCIH* pItem)
{
    AptCIH* pLast = NULL;
    AptCIH* pCur = NULL;
    pState->findInst(pItem->nDepth, NULL, &pLast, &pCur);
    removeObject(pCur);
}

AptDisplayList::AptDisplayList() { pState = new AptDisplayListState; }

AptDisplayList::~AptDisplayList()
{
    clear();
    if (pState)
    {
        delete pState;
    }
}

static void _drawCharacterInst(AptRenderingContext* pRenderingContext,
                               AptCIH* pCIH,
                               AptMaskRenderOperation eMaskOperation)
{
    pRenderingContext->pushColourTransform();
    pRenderingContext->appendColourTransform(&pCIH->cxform);
    pRenderingContext->pushVertexMatrix();
    if (pCIH->isTextInst())
    {
        pCIH->ensureStringAllocated(pCIH->pParent);
    }

    pRenderingContext->appendVertexMatrix(&pCIH->matrix);
    pCIH->render(pRenderingContext, NULL, eMaskOperation);
    pRenderingContext->popVertexMatrix();
    pRenderingContext->popColourTransform();
}

static void _drawCharacterInstOpti(AptRenderingContext* pRenderingContext,
                                   AptCIH* pCIH,
                                   AptMaskRenderOperation eMaskOperation)
{
    AptMath::ClipTransform_t* pOutTransform;
    if (pCIH->isTextInst())
    {
        pCIH->ensureStringAllocated(pCIH->pParent);
    }

    AptMath::ClipTransform_t* pCurTransform = AptMath::ClipStackGetTop();
#if defined(EA_PLATFORM_PS2)
    VU0LoadTransform(pCurTransform);
#endif
    pOutTransform = AptMath::ClipStackPush();
    AptMath::MatConvert(&pOutTransform->Pos44, &pCIH->matrix);
    pOutTransform->vColorMul4 = *(AptMath::Vec4_t*)pCIH->cxform.scale;
    pOutTransform->vColorAdd4 = *(AptMath::Vec4_t*)pCIH->cxform.translate;

#if defined(EA_PLATFORM_PS2)
    VU0ConcatTransform(pOutTransform);
#else
    AptMath::MatMul2d(&pOutTransform->Pos44, &pCurTransform->Pos44, &pOutTransform->Pos44);
    pOutTransform->vColorMul4.vx *= pCurTransform->vColorMul4.vx;
    pOutTransform->vColorMul4.vy *= pCurTransform->vColorMul4.vy;
    pOutTransform->vColorMul4.vz *= pCurTransform->vColorMul4.vz;
    pOutTransform->vColorMul4.vw *= pCurTransform->vColorMul4.vw;
    pOutTransform->vColorAdd4.vx += pCurTransform->vColorAdd4.vx;
    pOutTransform->vColorAdd4.vy += pCurTransform->vColorAdd4.vy;
    pOutTransform->vColorAdd4.vz += pCurTransform->vColorAdd4.vz;
    pOutTransform->vColorAdd4.vw += pCurTransform->vColorAdd4.vw;
#endif

    pCIH->render(pRenderingContext, pOutTransform, eMaskOperation);
    AptMath::ClipStackPop();
}

class SortedArrayMask
{
public:
    static const int kMaxMasks = 32;

    SortedArrayMask() { nElements = 0; }
    ~SortedArrayMask() {}
    void insert(AptCIH* pMask);
    void remove(int index);
    AptCIH* getElement(int index);
    int getNumElements();

private:
    AptCIH* aMasks[kMaxMasks];
    int nElements;
};

inline void SortedArrayMask::insert(AptCIH* pMask)
{
    int i;
    for (i = 0; i < nElements && aMasks[i]->pData->nClipDepth >= pMask->pData->nClipDepth; i++) {}

    for (int j = nElements; j > i; j--)
    {
        aMasks[j] = aMasks[j - 1];
    }

    aMasks[i] = pMask;
    nElements++;
}

inline void SortedArrayMask::remove(int index)
{
    for (; index < nElements - 1; index++)
    {
        aMasks[index] = aMasks[index + 1];
    }
    nElements--;
}

inline AptCIH* SortedArrayMask::getElement(int index) { return aMasks[index]; }

inline int SortedArrayMask::getNumElements() { return nElements; }

void AptDisplayList::showMasks()
{
    SortedArrayMask masks;
    for (AptCIH* pCur = pState->pHead->pNext; pCur; pCur = pCur->pNext)
    {
        if (!pCur->isUndefined() && pCur->pData->nClipDepth >= 0)
        {
            pCur->setProceduralProperty(AptProceduralProperty_Visible, 1.0f, false);
        }
    }
}

void AptDisplayList::render(AptRenderingContext* pRenderingContext, AptMaskRenderOperation eMaskOperation)
{
    AptCIH* pCur = pState->pHead->pNext;
    SortedArrayMask masks;

    void (*pTreeFunc)(AptRenderingContext*, AptCIH*, AptMaskRenderOperation);
    if (gAptOptFlags & AptOptFlag_OptimizedDraw)
    {
        pTreeFunc = _drawCharacterInstOpti;
    }
    else
    {
        pTreeFunc = _drawCharacterInst;
    }

    for (; pCur; pCur = pCur->pNext)
    {
        if (pCur->isUndefined() || pCur->isLevelInst())
        {
            continue;
        }

        if (pCur->pData->nClipDepth >= 0)
        {
            masks.insert(pCur);
            pTreeFunc(pRenderingContext, pCur, AptMaskRenderOperation_Add);
            continue;
        }

        while (masks.getNumElements() > 0 &&
               masks.getElement(masks.getNumElements() - 1)->pData->nClipDepth < pCur->nDepth)
        {
            pTreeFunc(pRenderingContext, masks.getElement(masks.getNumElements() - 1), AptMaskRenderOperation_Subtract);
            masks.remove(masks.getNumElements() - 1);
        }

        pTreeFunc(pRenderingContext, pCur, eMaskOperation);
    }

    while (masks.getNumElements() > 0)
    {
        pTreeFunc(pRenderingContext, masks.getElement(0), AptMaskRenderOperation_Subtract);
        masks.remove(0);
    }
}

void AptDisplayList::_getBoundingRect(AptRenderingContext* pRenderingContext, AptRect* pRect)
{
    for (AptCIH* pCur = pState->pHead->pNext; pCur; pCur = pCur->pNext)
    {
        if (!pCur->isUndefined() && !pCur->isLevelInst() && pCur->pData->nClipDepth < 0)
        {
            pCur->_getBoundingRect(pRenderingContext, pRect);
        }
    }
}

void AptDisplayList::tick()
{
    for (AptCIH* pCur = pState->pHead->pNext; pCur; pCur = pCur->pNext)
    {
        if (pCur->isSpriteInstBase(false) || pCur->isButtonInst(false))
        {
            pCur->tick();
        }
    }
}

void AptDisplayList::clear(bool bClean)
{
    if (!pState)
    {
        return;
    }

    AptCIH* pCur = pState->pHead->pNext;
    while (pCur)
    {
        AptCIH* pNext = pCur->pNext;
        pCur->AddRef(APT_SOURCE_LOCATION(1508));
        removeObject(pCur);
        if (bClean)
        {
            pCur->setGCRoot(0);
            pCur->ClearCIH(true);
        }

        if (gpValuesToRelease->GetNumValues() && !gAptActionInterpreter.stack.GetSize())
        {
            gpValuesToRelease->ReleaseValues();
        }

        pCur->Release(APT_SOURCE_LOCATION(1522));
        pCur = pNext;
    }
}

void AptDisplayList::PreDestroy()
{
    clear();
    SAFE_DELETE(pState);
}

AptDisplayListState* AptDisplayList::getState() { return pState; }

void AptDisplayList::RemoveFromDisplayList(AptNativeHash*, AptCIH* pItem) { removeObject(pItem); }

AptCIH* AptDisplayList::AddToDisplayList(AptNativeHash* pHash, AptPseudoCIHT* pNewControl, AptCIH* pParentCIH)
{
    pParentCIH->pData->pCharacter->pParentAnim->animation.ExecuteInitActions(
        pParentCIH, pNewControl->pControl->placeObject2.nCharacterID);

    AptCIH* pTmp = placeObject(pNewControl, pParentCIH);
    if (!pTmp->mMyName.IsEmpty())
    {
        pHash->Set(&pTmp->mMyName, pTmp);
    }

    gpPool->apNewInsts[gpPool->nNewInsts] = pTmp;
    gpPool->apNewInsts[gpPool->nNewInsts]->AddRef(APT_SOURCE_LOCATION(1628));
    gpPool->nNewInsts++;
    return pTmp;
}

void AptDisplayList::ReplaceDisplyListItem(AptNativeHash* pHash,
                                           AptCIH* pOriginalItem,
                                           AptPseudoCIH_t* pNewItem,
                                           AptCIH* pParent)
{
    if (pNewItem->pControlInfo->pCharacter)
    {
        RemoveFromDisplayList(pHash, pOriginalItem);
        AddToDisplayList(pHash, pNewItem, pParent);
    }
    else if (!pOriginalItem->getASChanged())
    {
        if (pNewItem->pControlInfo->eFlags & AptPlaceObjectFlag_CXForm)
        {
            _convertToCXForm(&pOriginalItem->cxform, pNewItem->pControlInfo->ncxform);
        }
        if (pNewItem->pControlInfo->eFlags & AptPlaceObjectFlag_Matrix)
        {
            pOriginalItem->matrix = *pNewItem->pControlInfo->matrix;
        }
    }
}

void AptDisplayList::mergeState(AptPseudoDisplayList* pNewState, AptNativeHash* pOrigObject, bool bJumpAhead)
{
    AptPseudoCIH_t* pNewControl = pNewState->GetFirstItem();
    AptCIH* pCurrentCIH = pState->pHead->pNext;
    while (pCurrentCIH)
    {
        if (pCurrentCIH->nDepth >= BASE_MOVIE_DEPTH)
        {
            while (pNewControl && pNewControl->nDepth < pCurrentCIH->nDepth)
            {
                if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
                {
                    AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
                }
                pNewControl = pNewControl->pNext;
            }

            break;
        }

        if (pNewControl && pNewControl->nDepth == pCurrentCIH->nDepth)
        {
            if (pCurrentCIH->isSpriteInstBase(false) && pCurrentCIH->getSpriteInstBase()->bCreatedDynamic)
            {
                pCurrentCIH = pCurrentCIH->pNext;
                pNewControl = pNewControl->pNext;
                continue;
            }

            AptCIH* pTmpNext = pCurrentCIH->pNext;
            if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
            {
                if (pNewControl->pControlInfo &&
                    (pNewControl->pControlInfo->nFrameCreated == pCurrentCIH->nCreatedOnFrame ||
                     pCurrentCIH->getVtblIndex() == AptVFT_CharacterAnimationInst))
                {
                    if (!pNewControl->pControlInfo->pCharacter)
                    {
                        if (!pCurrentCIH->getASChanged())
                        {
                            if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_CXForm)
                            {
                                _convertToCXForm(&pCurrentCIH->cxform, pNewControl->pControlInfo->ncxform);
                            }
                            if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_Matrix)
                            {
                                pCurrentCIH->matrix = *pNewControl->pControlInfo->matrix;
                            }
                        }
                    }
                    else
                    {
                        AptVirtualFunctionTable_Indices eVFT =
                            AptPseudoDisplayList::CharTypeToAptVFT(pNewControl->pControlInfo->pCharacter->eType);
                        if ((pCurrentCIH->getVtblIndex() == eVFT &&
                             pNewControl->pControlInfo->pCharacter == pCurrentCIH->pData->pCharacter &&
                             pNewControl->pControlInfo->nFrameCreated == pCurrentCIH->nCreatedOnFrame) ||
                            pCurrentCIH->getVtblIndex() == AptVFT_CharacterAnimationInst)
                        {
                            if (!pCurrentCIH->getASChanged())
                            {
                                if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_CXForm)
                                {
                                    _convertToCXForm(&pCurrentCIH->cxform, pNewControl->pControlInfo->ncxform);
                                }
                                if (pNewControl->pControlInfo->eFlags & AptPlaceObjectFlag_Matrix)
                                {
                                    pCurrentCIH->matrix = *pNewControl->pControlInfo->matrix;
                                }
                            }
                        }
                        else
                        {
                            ReplaceDisplyListItem(pOrigObject, pCurrentCIH, pNewControl, pNewState->GetParentSprite());
                        }
                    }
                }
                else
                {
                    ReplaceDisplyListItem(pOrigObject, pCurrentCIH, pNewControl, pNewState->GetParentSprite());
                }
            }
            else
            {
                RemoveFromDisplayList(pOrigObject, pCurrentCIH);
            }

            pNewControl = pNewControl->pNext;
            pCurrentCIH = pTmpNext;
            continue;
        }

        if (!pNewControl || pNewControl->nDepth > pCurrentCIH->nDepth)
        {
            AptCIH* pCurrentCIHNext = pCurrentCIH->pNext;
            if (!bJumpAhead)
            {
                RemoveFromDisplayList(pOrigObject, pCurrentCIH);
            }

            pCurrentCIH = pCurrentCIHNext;
            continue;
        }

        while (pNewControl)
        {
            if (pNewControl->nDepth >= pCurrentCIH->nDepth)
            {
                break;
            }

            if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
            {
                AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
            }
            pNewControl = pNewControl->pNext;
        }
    }

    if (pNewControl)
    {
        while (pNewControl)
        {
            if (pNewControl->pControl->eType == AptControlType_PlaceObject2)
            {
                AddToDisplayList(pOrigObject, pNewControl, pNewState->GetParentSprite());
            }
            pNewControl = pNewControl->pNext;
        }
    }
}

void AptDisplayList::updateState(AptPseudoDisplayList* pNewState, AptNativeHash* pOrigObject)
{
    AptCIH* pParentCIH = pNewState->GetParentSprite();
    AptCIH* pCurrentCIH = pState->pHead->pNext;
    for (AptPseudoCIH_t* pNewControl = pNewState->GetFirstItem(); pNewControl; pNewControl = pNewControl->pNext)
    {
        while (pCurrentCIH && pCurrentCIH->nDepth < pNewControl->nDepth)
        {
            pCurrentCIH = pCurrentCIH->pNext;
        }

        if (pNewControl->pControl->eType != AptControlType_PlaceObject2)
        {
            if (pCurrentCIH && pCurrentCIH->nDepth == pNewControl->nDepth)
            {
                AptCIH* pNext = pCurrentCIH->pNext;
                RemoveFromDisplayList(pOrigObject, pCurrentCIH);
                pCurrentCIH = pNext;
            }
        }
        else if (pCurrentCIH && pCurrentCIH->nDepth == pNewControl->nDepth)
        {
            AptCIH* pNext = pCurrentCIH->pNext;
            ReplaceDisplyListItem(pOrigObject, pCurrentCIH, pNewControl, pParentCIH);
            pCurrentCIH = pNext;
        }
        else
        {
            AddToDisplayList(pOrigObject, pNewControl, pParentCIH);
        }
    }
}

AptCIH* AptDisplayList::getInstanceAtDepth(int nDepth)
{
    AptCIH* pPrev;
    AptCIH* pItem;
    pState->findInst(nDepth, NULL, &pPrev, &pItem);
    return pItem;
}

void AptDisplayListState::GetMovieclipInfo(AptMovieclipInformation* pMCInfo)
{
    for (AptCIH* pTemp = pHead; pTemp; pTemp = pTemp->pNext)
    {
        pTemp->GetMovieclipInfo(pMCInfo);
    }
}

AptDisplayListState::AptDisplayListState()
{
    pHead = new AptCIH(AptVFT_DisplayListHead, (AptCharacterInst*)kAptListHeadData);
    pHead->setIsDefined(false);
    pHead->setGCRoot(1);
    pHead->AddRef(APT_SOURCE_LOCATION(2182));
    pHead->nDepth = -1;
    pHead->pNext = NULL;
    pHead->pPrev = NULL;
}

AptDisplayListState::~AptDisplayListState()
{
    pHead->pData = NULL;
    pHead->ForceDelete();
}
