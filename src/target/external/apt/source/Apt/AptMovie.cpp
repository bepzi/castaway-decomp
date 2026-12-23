#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/aptframe.h"
#include "target/external/apt/source/Apt/Display/aptcontrol.h"
#include "target/external/apt/source/Apt/apteventactionset.h"
#include "target/external/apt/source/Apt/apteventactionblock.h"
#include "target/external/apt/source/Apt/_Apt.inl"

void AptMovie::resolve(unsigned char* pBase, AptConstFile* aConstantFile, int* pnCurrentConstantIndex)
{
    phLabels = new AptNativeHash(2);
    APT_RESOLVE_POINTER(AptFrame*, aFrames, pBase);

    for (int i = 0; i < nFrames; i++)
    {
        APT_RESOLVE_POINTER(AptControl**, aFrames[i].apControls, pBase);

        for (int j = 0; j < aFrames[i].nControls; j++)
        {
            APT_RESOLVE_POINTER(AptControl*, aFrames[i].apControls[j], pBase);

            switch (aFrames[i].apControls[j]->eType)
            {
                case AptControlType_DoAction:
                    APT_RESOLVE_POINTER(unsigned char*, aFrames[i].apControls[j]->action.actions.aActionStream, pBase);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->action.actions.aActionStream, pBase,
                                                        aConstantFile, pnCurrentConstantIndex);
                    break;

                case AptControlType_DoInitAction:
                    APT_RESOLVE_POINTER(unsigned char*, aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                        pBase);
                    AptActionInterpreter::resolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                                        pBase, aConstantFile, pnCurrentConstantIndex);
                    break;

                case AptControlType_PlaceObject2:
                {
                    APT_RESOLVE_POINTER(char*, aFrames[i].apControls[j]->placeObject2.szName, pBase);
                    APT_RESOLVE_POINTER(AptEventActionSet*, aFrames[i].apControls[j]->placeObject2.pActions, pBase);

                    AptEventActionSet* pActions = aFrames[i].apControls[j]->placeObject2.pActions;
                    if (!pActions)
                    {
                        break;
                    }

                    APT_RESOLVE_POINTER(AptEventActionBlock*, pActions->aEventActions, pBase);
                    for (int k = 0; k < pActions->nEventActions; k++)
                    {
                        APT_RESOLVE_POINTER(unsigned char*, pActions->aEventActions[k].actions.aActionStream, pBase);
                        AptActionInterpreter::resolveStream(pActions->aEventActions[k].actions.aActionStream, pBase,
                                                            aConstantFile, pnCurrentConstantIndex);
                    }
                    break;
                }

                case AptControlType_FrameLabel:
                {
                    APT_RESOLVE_POINTER(char*, aFrames[i].apControls[j]->frameLabel.szLabel, pBase);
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
                    APT_UNRESOLVE_POINTER(unsigned char*, aFrames[i].apControls[j]->action.actions.aActionStream,
                                          pBase);
                    break;

                case AptControlType_DoInitAction:
                    AptActionInterpreter::unresolveStream(aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                                          pBase, pnCurrentConstantIndex);
                    APT_UNRESOLVE_POINTER(unsigned char*, aFrames[i].apControls[j]->initAction.actions.aActionStream,
                                          pBase);

                    if (aFrames[i].apControls[j]->initAction.nSpriteID < 0)
                    {
                        aFrames[i].apControls[j]->initAction.nSpriteID =
                            -aFrames[i].apControls[j]->initAction.nSpriteID;
                    }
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
                            APT_UNRESOLVE_POINTER(unsigned char*, pActions->aEventActions[k].actions.aActionStream,
                                                  pBase);
                        }

                        APT_UNRESOLVE_POINTER(AptEventActionBlock*, pActions->aEventActions, pBase);
                    }

                    APT_UNRESOLVE_POINTER(char*, aFrames[i].apControls[j]->placeObject2.szName, pBase);
                    APT_UNRESOLVE_POINTER(AptEventActionSet*, aFrames[i].apControls[j]->placeObject2.pActions, pBase);
                    break;
                }

                case AptControlType_FrameLabel:
                    APT_UNRESOLVE_POINTER(char*, aFrames[i].apControls[j]->frameLabel.szLabel, pBase);
                    break;
            }

            APT_UNRESOLVE_POINTER(AptControl*, aFrames[i].apControls[j], pBase);
        }

        APT_UNRESOLVE_POINTER(AptControl**, aFrames[i].apControls, pBase);
    }

    APT_UNRESOLVE_POINTER(AptFrame*, aFrames, pBase);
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
                AptControlPlaceObject2* pPlaceObject2 = &pControl->placeObject2;
                pPseudoDisplayList->FindInst(pControl->placeObject2.nDepth, &pPrev, &pItem);

                if (pControl->placeObject2.nCharacterID != -1)
                {
                    pCharacter = pSprInst->pData->pCharacter->pParentAnim->animation
                                     .apCharacters[pControl->placeObject2.nCharacterID];
                }

                // POTENTIAL RETAIL BUG: flag check always true
                if (pItem && pControl->placeObject2.nCharacterID == -1 &&
                    (pControl->placeObject2.eFlags & AptPlaceObjectFlag_Move | AptPlaceObjectFlag_CXForm |
                     AptPlaceObjectFlag_Ratio | AptPlaceObjectFlag_Actions))
                {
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
            case AptControlType_DoAction:
            case AptControlType_FrameLabel:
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
        if (pControl->eType != AptControlType_DoInitAction || pControl->initAction.nSpriteID < 0)
        {
            continue;
        }

        AptActionSetup oActionSetup;
        void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
        AptCharacterAnimationInst* pAnimInst = pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL;
        gAptActionInterpreter.runStream(pControl->initAction.actions.aActionStream, pInst, -1, pAnimInst);
        pControl->initAction.nSpriteID = -pControl->initAction.nSpriteID;
        gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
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

            case AptControlType_DoAction:
            case AptControlType_FrameLabel:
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
        if (pControl->eType != AptControlType_DoAction)
        {
            continue;
        }

        AptActionSetup oActionSetup;
        void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
        AptCharacterAnimationInst* pAnimInst = pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL;
        gAptActionInterpreter.runStream(pControl->action.actions.aActionStream, pInst, -1, pAnimInst);
        gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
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
    return pFrame ? pFrame->toInteger() : -1;
}
