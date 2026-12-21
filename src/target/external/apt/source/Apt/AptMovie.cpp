#include "target/external/apt/source/Apt/AptMovie.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptCIH.h"
#include "target/external/apt/source/Apt/aptframe.h"
#include "target/external/apt/source/Apt/Display/aptcontrol.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"

#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/apteventactionset.h"
#include "target/external/apt/source/Apt/apteventactionblock.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/string/EAString.inl"


void AptMovie::resolve(unsigned char* pBase, AptConstFile* aConstantFile, int* pnCurrentConstantIndex)
{
    phLabels = new AptNativeHash(2);
    if (aFrames)
        aFrames = (AptFrame*)((char*)pBase + (int)aFrames);
    for (int i = 0; i < nFrames; i++)
    {
        if (aFrames[i].apControls)
            aFrames[i].apControls = (AptControl**)((char*)pBase + (int)aFrames[i].apControls);
        for (int j = 0; j < aFrames[i].nControls; j++)
        {
            if (aFrames[i].apControls[j])
                aFrames[i].apControls[j] = (AptControl*)((char*)pBase + (int)aFrames[i].apControls[j]);
            switch (aFrames[i].apControls[j]->eType)
            {
                case AptControlType_DoAction:
                    if (aFrames[i].apControls[j]->action.actions.aActionStream)
                        aFrames[i].apControls[j]->action.actions.aActionStream =
                            (unsigned char*)((char*)pBase +
                                             (int)aFrames[i].apControls[j]->action.actions.aActionStream);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->action.actions.aActionStream, pBase,
                                                        aConstantFile, pnCurrentConstantIndex);
                    break;
                case AptControlType_DoInitAction:
                    if (aFrames[i].apControls[j]->initAction.actions.aActionStream)
                        aFrames[i].apControls[j]->initAction.actions.aActionStream =
                            (unsigned char*)((char*)pBase +
                                             (int)aFrames[i].apControls[j]->initAction.actions.aActionStream);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                                        pBase, aConstantFile, pnCurrentConstantIndex);
                    break;
                case AptControlType_PlaceObject2:
                {
                    if (aFrames[i].apControls[j]->placeObject2.szName)
                        aFrames[i].apControls[j]->placeObject2.szName =
                            (char*)pBase + (int)aFrames[i].apControls[j]->placeObject2.szName;
                    if (aFrames[i].apControls[j]->placeObject2.pActions)
                        aFrames[i].apControls[j]->placeObject2.pActions =
                            (AptEventActionSet*)((char*)pBase + (int)aFrames[i].apControls[j]->placeObject2.pActions);
                    AptEventActionSet* pActions = aFrames[i].apControls[j]->placeObject2.pActions;
                    if (pActions)
                    {
                        if (pActions->aEventActions)
                            pActions->aEventActions =
                                (AptEventActionBlock*)((char*)pBase + (int)pActions->aEventActions);
                        for (int k = 0; k < pActions->nEventActions; k++)
                        {
                            if (pActions->aEventActions[k].actions.aActionStream)
                                pActions->aEventActions[k].actions.aActionStream =
                                    (unsigned char*)((char*)pBase +
                                                     (int)pActions->aEventActions[k].actions.aActionStream);
                            AptActionInterpreter::resolveStream(pActions->aEventActions[k].actions.aActionStream, pBase,
                                                                aConstantFile, pnCurrentConstantIndex);
                        }
                    }
                    break;
                }
                case AptControlType_FrameLabel:
                {
                    if (aFrames[i].apControls[j]->frameLabel.szLabel)
                        aFrames[i].apControls[j]->frameLabel.szLabel =
                            (char*)pBase + (int)aFrames[i].apControls[j]->frameLabel.szLabel;
                    EAStringC strLabel(aFrames[i].apControls[j]->frameLabel.szLabel);
                    phLabels->Set(&strLabel, AptInteger::Create(i));
                    break;
                }
            }
        }
    }
}

void AptMovie::unresolve(unsigned char* pBase, int* pnCurrentConstantIndex)
{
    for (int i = 0; i < nFrames; i++)
    {
        for (int j = 0; j < aFrames[i].nControls; j++)
        {
            switch (aFrames[i].apControls[j]->eType)
            {
                case AptControlType_DoAction:
                    AptActionInterpreter::unresolveStream(aFrames[i].apControls[j]->action.actions.aActionStream, pBase,
                                                          pnCurrentConstantIndex);
                    if (aFrames[i].apControls[j]->action.actions.aActionStream)
                        aFrames[i].apControls[j]->action.actions.aActionStream =
                            (unsigned char*)(aFrames[i].apControls[j]->action.actions.aActionStream - pBase);
                    break;
                case AptControlType_DoInitAction:
                    AptActionInterpreter::unresolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                                          pBase, pnCurrentConstantIndex);
                    if (aFrames[i].apControls[j]->initAction.actions.aActionStream)
                        aFrames[i].apControls[j]->initAction.actions.aActionStream =
                            (unsigned char*)(aFrames[i].apControls[j]->initAction.actions.aActionStream - pBase);
                    if (aFrames[i].apControls[j]->initAction.nSpriteID < 0)
                        aFrames[i].apControls[j]->initAction.nSpriteID =
                            -aFrames[i].apControls[j]->initAction.nSpriteID;
                    break;
                case AptControlType_PlaceObject2:
                {
                    AptEventActionSet* pActions = aFrames[i].apControls[j]->placeObject2.pActions;
                    if (pActions)
                    {
                        for (int k = 0; k < pActions->nEventActions; k++)
                        {
                            AptActionInterpreter::unresolveStream(pActions->aEventActions[k].actions.aActionStream,
                                                                  pBase, pnCurrentConstantIndex);
                            if (pActions->aEventActions[k].actions.aActionStream)
                                pActions->aEventActions[k].actions.aActionStream =
                                    (unsigned char*)(pActions->aEventActions[k].actions.aActionStream - pBase);
                        }
                        if (pActions->aEventActions)
                            pActions->aEventActions =
                                (AptEventActionBlock*)((unsigned char*)pActions->aEventActions - pBase);
                    }
                    if (aFrames[i].apControls[j]->placeObject2.szName)
                        aFrames[i].apControls[j]->placeObject2.szName =
                            (char*)((unsigned char*)aFrames[i].apControls[j]->placeObject2.szName - pBase);
                    if (aFrames[i].apControls[j]->placeObject2.pActions)
                        aFrames[i].apControls[j]->placeObject2.pActions =
                            (AptEventActionSet*)((unsigned char*)aFrames[i].apControls[j]->placeObject2.pActions -
                                                 pBase);
                    break;
                }
                case AptControlType_FrameLabel:
                    if (aFrames[i].apControls[j]->frameLabel.szLabel)
                        aFrames[i].apControls[j]->frameLabel.szLabel =
                            (char*)((unsigned char*)aFrames[i].apControls[j]->frameLabel.szLabel - pBase);
                    break;
            }
            if (aFrames[i].apControls[j])
                aFrames[i].apControls[j] = (AptControl*)((unsigned char*)aFrames[i].apControls[j] - pBase);
        }
        if (aFrames[i].apControls)
            aFrames[i].apControls = (AptControl**)((unsigned char*)aFrames[i].apControls - pBase);
    }
    if (aFrames)
        aFrames = (AptFrame*)((unsigned char*)aFrames - pBase);
    if (phLabels)
    {
        phLabels->DestroyGCPointers();
        SAFE_DELETE(phLabels);
    }
}

void AptMovie::DoTemporaryFrameControls(AptPseudoDisplayList* pPseudoDisplayList, int nFrame)
{
    AptCIH* pSprInst = pPseudoDisplayList->GetParentSprite();
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl* pControl = aFrames[nFrame].apControls[i];
        switch (pControl->eType)
        {
            case AptControlType_PlaceObject2:
            {
                AptCharacter* pCharacter = NULL;
                AptPseudoCIH_t* pPrev;
                AptPseudoCIH_t* pItem;
                pPseudoDisplayList->FindInst(pControl->placeObject2.nDepth, &pPrev, &pItem);
                if (pControl->placeObject2.nCharacterID != -1)
                {
                    pCharacter = pSprInst->pData->pCharacter->pParentAnim->animation
                                     .apCharacters[pControl->placeObject2.nCharacterID];
                }
                if (pItem && pControl->placeObject2.nCharacterID == -1 &&
                    (pControl->placeObject2.eFlags & AptPlaceObjectFlag_Move | AptPlaceObjectFlag_CXForm |
                     AptPlaceObjectFlag_Ratio | AptPlaceObjectFlag_Actions))
                {
                    AptControlPlaceObject2* pPlaceObject2 = &pControl->placeObject2;
                    pItem->pControlInfo->matrix = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Matrix) ?
                                                      &pPlaceObject2->matrix :
                                                      pItem->pControlInfo->matrix;
                    pItem->pControlInfo->ncxform = (pPlaceObject2->eFlags & AptPlaceObjectFlag_CXForm) ?
                                                       &pPlaceObject2->ncxform :
                                                       pItem->pControlInfo->ncxform;
                    pItem->pControlInfo->pActions = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Actions) ?
                                                        pPlaceObject2->pActions :
                                                        pItem->pControlInfo->pActions;
                    pItem->pControlInfo->fRatio = (pPlaceObject2->eFlags & AptPlaceObjectFlag_Ratio) ?
                                                      pPlaceObject2->fRatio :
                                                      pItem->pControlInfo->fRatio;
                    pItem->pControlInfo->eFlags |= pPlaceObject2->eFlags;
                }
                else
                {
                    pPseudoDisplayList->Insert(
                        new AptPseudoCIH_t(pControl, nFrame, pControl->placeObject2.nDepth, pCharacter));
                }
                break;
            }
            case AptControlType_RemoveObject2:
                pPseudoDisplayList->Insert(new AptPseudoCIH_t(pControl, nFrame, pControl->removeObject2.nDepth, NULL));
                break;
            case AptControlType_StartSound:
                if (pSprInst && nFrame == 0)
                {
                    gAptFuncs.pfnStartSound(
                        pSprInst->pData->pCharacter->pParentAnim->animation.apCharacters[pControl->startSound.nID]
                            ->sound.zID,
                        NULL);
                }
                break;
            case AptControlType_BackgroundColour:
            case AptControlType_StartSoundStream:
            case AptControlType_DoInitAction:
                break;
        }
    }
}

void AptMovie::doFrameControls(AptDisplayList* pDisplayList, AptCIH* pInst, int nFrame)
{
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl* pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoInitAction && pControl->initAction.nSpriteID >= 0)
        {
            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            gAptActionInterpreter.runStream(pControl->initAction.actions.aActionStream, pInst, -1,
                                            pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL);
            pControl->initAction.nSpriteID = -pControl->initAction.nSpriteID;
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
        }
    }
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl* pControl = aFrames[nFrame].apControls[i];
        switch (pControl->eType)
        {
            case AptControlType_BackgroundColour:
                if (!gbBackgroundColorSet)
                {
                    gAptFuncs.pfnSetBackgroundColour(pControl->backgroundColour.nColour);
                    gbBackgroundColorSet = true;
                }
                break;
            case AptControlType_PlaceObject2:
                pInst->pData->pCharacter->pParentAnim->animation.ExecuteInitActions(
                    pInst, pControl->placeObject2.nCharacterID);
                pDisplayList->placeObject(&pControl->placeObject2, pInst);
                break;
            case AptControlType_RemoveObject2:
                pDisplayList->removeObject(&pControl->removeObject2);
                break;
            case AptControlType_StartSound:
                gAptFuncs.pfnStartSound(
                    pInst->pData->pCharacter->pParentAnim->animation.apCharacters[pControl->startSound.nID]->sound.zID,
                    NULL);
                break;
            case AptControlType_StartSoundStream:
            case AptControlType_DoInitAction:
                break;
        }
    }
}

void AptMovie::runFrameActions(AptCIH* pInst, int nFrame)
{
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl* pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoAction)
        {
            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            gAptActionInterpreter.runStream(pControl->action.actions.aActionStream, pInst, -1,
                                            pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
        }
    }
}

void AptMovie::queueFrameActions(AptCIH* pInst, int nFrame)
{
    for (int i = 0; i < aFrames[nFrame].nControls; i++)
    {
        AptControl* pControl = aFrames[nFrame].apControls[i];
        if (pControl->eType == AptControlType_DoAction)
        {
            gpPool->addActionBack(&pControl->action.actions, pInst, gNullInput);
        }
    }
}

int AptMovie::labelToFrame(const EAStringC* pLabel)
{
    AptValue* pFrame = phLabels->Lookup(pLabel);
    if (pFrame)
        return pFrame->toInteger();
    return -1;
}
