#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/aptframe.h"
#include "target/external/apt/source/Apt/Display/aptcontrol.h"
#include <cstring>
#include "target/external/apt/source/Apt/aptconstfile.h"
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "target/external/apt/source/Apt/_Apt.inl"

static const unsigned int kUnresolvedParentAnim = 0x09876543;

static const int kTagSeparatorIndex = 8;
static const int kTagSwfVersionIndex = 9;
static const int kDefaultSwfVersion = 6;

void AptCharacterAnimation::Fixup(void* pData, AptConstFile* pConstFile, void* pUserData)
{
    int i;
    unsigned char* pBase = (unsigned char*)pData;
    APT_RESOLVE_POINTER(AptCharacter**, apCharacters, pBase);
    APT_RESOLVE_POINTER(AptExport*, aExports, pBase);
    for (i = 0; i < nExports; i++)
    {
        APT_RESOLVE_POINTER(char*, aExports[i].szName, pBase);
    }

    for (i = 0; i < nCharacters; i++)
    {
        APT_RESOLVE_POINTER(AptCharacter*, apCharacters[i], pBase);
        if (!apCharacters[i])
        {
            continue;
        }

        apCharacters[i]->pParentAnim = apCharacters[0];
        switch (apCharacters[i]->eType)
        {
            case AptCharacterType_Shape:
                apCharacters[i]->shape.zID = gAptFuncs.pfnLoadRenderingUnit(pUserData, i);
                break;

            case AptCharacterType_Text:
                APT_RESOLVE_POINTER(char*, apCharacters[i]->text.szInitialText, pBase);
                APT_RESOLVE_POINTER(char*, apCharacters[i]->text.szVariable, pBase);
                break;

            case AptCharacterType_Font:
                APT_RESOLVE_POINTER(char*, apCharacters[i]->font.szName, pBase);
                APT_RESOLVE_POINTER(AptCharacter**, apCharacters[i]->font.apGlyphs, pBase);
                break;

            case AptCharacterType_Button:
                APT_RESOLVE_POINTER(float*, apCharacters[i]->button.mHitTestVertexTable, pBase);
                APT_RESOLVE_POINTER(short*, apCharacters[i]->button.mHitTestIndexTable, pBase);
                APT_RESOLVE_POINTER(AptCharacterButtonRecord*, apCharacters[i]->button.aButtonRecords, pBase);

                APT_RESOLVE_POINTER(AptActionConditionBlock*, apCharacters[i]->button.aActionConditions, pBase);
                for (int j = 0; j < apCharacters[i]->button.nActionConditions; j++)
                {
                    APT_RESOLVE_POINTER(unsigned char*,
                                        apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase);
                    AptActionInterpreter::resolveStream(
                        apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase, pConstFile,
                        &nCurrentConstantIndex);
                }

                APT_RESOLVE_POINTER(AptCharacterButtonSound*, apCharacters[i]->button.pButtonSound, pBase);
                break;

            case AptCharacterType_Sprite:
                apCharacters[i]->sprite.movie.resolve(pBase, pConstFile, &nCurrentConstantIndex);
                break;

            case AptCharacterType_Sound:
            {
                char* szLinkageName = NULL;
                for (int iExport = 0; iExport < nExports; iExport++)
                {
                    if (aExports[iExport].nID == i)
                    {
                        szLinkageName = aExports[iExport].szName;
                    }
                }

                apCharacters[i]->sound.zID = gAptFuncs.pfnLoadSound(pUserData, i, szLinkageName);
                break;
            }

            case AptCharacterType_Bitmap:
                apCharacters[i]->bitmap.zID = gAptFuncs.pfnLoadTexture(pUserData, i);
                break;
            case AptCharacterType_Animation:
                apCharacters[i]->animation.movie.resolve(pBase, pConstFile, &nCurrentConstantIndex);
                break;

            case AptCharacterType_StaticText:
                APT_RESOLVE_POINTER(AptCharacterStaticTextRecords*, apCharacters[i]->statictext.aRecords, pBase);
                for (int j = 0; j < apCharacters[i]->statictext.nFontRecords; j++)
                {
                    APT_RESOLVE_POINTER(AptCharacterGlyphEntry*, apCharacters[i]->statictext.aRecords[j].aGlyphs,
                                        pBase);
                }
                break;

            case AptCharacterType_Morph:
            case AptCharacterType_None:
            case AptCharacterType_Video:
                break;
        }
    }

    APT_RESOLVE_POINTER(AptImport*, aImports, pBase);
    for (i = 0; i < nImports; i++)
    {
        APT_RESOLVE_POINTER(char*, aImports[i].szFile, pBase);
        APT_RESOLVE_POINTER(char*, aImports[i].szName, pBase);
        aImports[i].file = gpLoader->Load(EAStringC(aImports[i].szFile));
    }
}

void AptCharacterAnimation::Resolve(void* pData, AptConstFile* pConstFile, void* pUser)
{
    unsigned char* pBase = (unsigned char*)pConstFile;
    APT_RESOLVE_POINTER(AptConstantTable*, pConstFile->aConstants, pBase);
    nCurrentConstantIndex = 0;
    Fixup(pData, pConstFile, pUser);
    APT_UNRESOLVE_POINTER(AptConstantTable*, pConstFile->aConstants, pBase);
}

int AptCharacterAnimation::UnmapCharacter(AptCharacter* pCharacter)
{
    for (int i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] == pCharacter)
        {
            return i;
        }
    }
    return -1;
}

int AptCharacterAnimation::IsImport(int nID)
{
    for (int i = 0; i < nImports; i++)
    {
        if (aImports[i].nID == nID)
        {
            return i;
        }
    }
    return -1;
}

void AptCharacterAnimation::Unresolve(void* pData)
{
    int i;
    unsigned char* pBase = (unsigned char*)pData;
    nCurrentConstantIndex = 0;
    for (i = 0; i < nCharacters; i++)
    {
        if (!apCharacters[i] || IsImport(i) != -1)
        {
            continue;
        }

        switch (apCharacters[i]->eType)
        {
            case AptCharacterType_Morph:
                apCharacters[i]->morph.pStartCharacter =
                    (AptCharacter*)UnmapCharacter(apCharacters[i]->morph.pStartCharacter);
                apCharacters[i]->morph.pEndCharacter =
                    (AptCharacter*)UnmapCharacter(apCharacters[i]->morph.pEndCharacter);
                break;

            case AptCharacterType_Button:
            {
                AptCharacterButtonSound* pBS = apCharacters[i]->button.pButtonSound;
                if (pBS)
                {
                    if (pBS->pIdleToOverUp)
                    {
                        pBS->pIdleToOverUp = (AptCharacter*)UnmapCharacter(pBS->pIdleToOverUp);
                    }
                    if (pBS->pOverDownToOverUp)
                    {
                        pBS->pOverDownToOverUp = (AptCharacter*)UnmapCharacter(pBS->pOverDownToOverUp);
                    }
                    if (pBS->pOverUpToIdle)
                    {
                        pBS->pOverUpToIdle = (AptCharacter*)UnmapCharacter(pBS->pOverUpToIdle);
                    }
                    if (pBS->pOverUpToOverDown)
                    {
                        pBS->pOverUpToOverDown = (AptCharacter*)UnmapCharacter(pBS->pOverUpToOverDown);
                    }
                }

                APT_UNRESOLVE_POINTER(AptCharacterButtonSound*, apCharacters[i]->button.pButtonSound, pBase);
                break;
            }
        }
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (!apCharacters[i] || IsImport(i) != -1)
        {
            continue;
        }

        switch (apCharacters[i]->eType)
        {
            case AptCharacterType_Sprite:
                apCharacters[i]->sprite.movie.unresolve(pBase, &nCurrentConstantIndex);
                break;
            case AptCharacterType_Shape:
                gAptFuncs.pfnFreeRenderingUnit(apCharacters[i]->shape.zID);
                apCharacters[i]->shape.zID = (void*)i;
                break;

            case AptCharacterType_Button:
            {
                APT_UNRESOLVE_POINTER(float*, apCharacters[i]->button.mHitTestVertexTable, pBase);
                APT_UNRESOLVE_POINTER(short*, apCharacters[i]->button.mHitTestIndexTable, pBase);

                int j;
                for (j = 0; j < apCharacters[i]->button.nButtonRecords; j++)
                {
                    apCharacters[i]->button.aButtonRecords[j].pCharacter =
                        (AptCharacter*)UnmapCharacter(apCharacters[i]->button.aButtonRecords[j].pCharacter);
                }
                APT_UNRESOLVE_POINTER(AptCharacterButtonRecord*, apCharacters[i]->button.aButtonRecords, pBase);

                for (j = 0; j < apCharacters[i]->button.nActionConditions; j++)
                {
                    AptActionInterpreter::unresolveStream(
                        apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase,
                        &nCurrentConstantIndex);
                    APT_UNRESOLVE_POINTER(unsigned char*,
                                          apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase);
                }
                APT_UNRESOLVE_POINTER(AptActionConditionBlock*, apCharacters[i]->button.aActionConditions, pBase);
                break;
            }

            case AptCharacterType_Font:
                APT_UNRESOLVE_POINTER(char*, apCharacters[i]->font.szName, pBase);
                for (int j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                {
                    apCharacters[i]->font.apGlyphs[j] =
                        (AptCharacter*)UnmapCharacter(apCharacters[i]->font.apGlyphs[j]);
                }
                APT_UNRESOLVE_POINTER(AptCharacter**, apCharacters[i]->font.apGlyphs, pBase);
                break;

            case AptCharacterType_Sound:
                gAptFuncs.pfnFreeSound(apCharacters[i]->sound.zID);
                apCharacters[i]->sound.zID = (void*)i;
                break;

            case AptCharacterType_Text:
                APT_UNRESOLVE_POINTER(char*, apCharacters[i]->text.szInitialText, pBase);
                APT_UNRESOLVE_POINTER(char*, apCharacters[i]->text.szVariable, pBase);
                break;

            case AptCharacterType_Bitmap:
                gAptFuncs.pfnFreeTexture(apCharacters[i]->bitmap.zID);
                apCharacters[i]->bitmap.zID = (void*)i;
                break;
            case AptCharacterType_Animation:
                apCharacters[i]->animation.movie.unresolve(pBase, &nCurrentConstantIndex);
                break;

            case AptCharacterType_StaticText:
                for (int j = 0; j < apCharacters[i]->statictext.nFontRecords; j++)
                {
                    APT_UNRESOLVE_POINTER(AptCharacterGlyphEntry*, apCharacters[i]->statictext.aRecords[j].aGlyphs,
                                          pBase);
                }
                APT_UNRESOLVE_POINTER(AptCharacterStaticTextRecords*, apCharacters[i]->statictext.aRecords, pBase);
                break;
        }
    }

    for (i = 0; i < nImports; i++)
    {
        aImports[i].file = AptSharedPtr<AptFile>(NULL);
        apCharacters[aImports[i].nID] = NULL;
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (!apCharacters[i])
        {
            continue;
        }

        apCharacters[i]->pParentAnim = (AptCharacter*)kUnresolvedParentAnim;
        APT_UNRESOLVE_POINTER(AptCharacter*, apCharacters[i], pBase);
    }
    APT_UNRESOLVE_POINTER(AptCharacter**, apCharacters, pBase);

    for (i = 0; i < nImports; i++)
    {
        APT_UNRESOLVE_POINTER(char*, aImports[i].szFile, pBase);
        APT_UNRESOLVE_POINTER(char*, aImports[i].szName, pBase);
    }

    for (i = 0; i < nExports; i++)
    {
        APT_UNRESOLVE_POINTER(char*, aExports[i].szName, pBase);
        if (aExports[i].nID < 0)
        {
            aExports[i].nID = -aExports[i].nID;
        }
    }

    APT_UNRESOLVE_POINTER(AptImport*, aImports, pBase);
    APT_UNRESOLVE_POINTER(AptExport*, aExports, pBase);
    nCurrentConstantIndex = 0;
}

AptCharacterAnimationInst::AptCharacterAnimationInst(AptSharedPtr<AptFile> file)
{
    nLeftoverTime = 0;
    pFile = file;
    pCharacter = file->GetMainCharacter();
}

AptCharacterAnimationInst::~AptCharacterAnimationInst() {}

int AptCharacterAnimationInst::getSwfVersion()
{
    char* sAptTag = (char*)pFile->GetAptData();
    return sAptTag[kTagSeparatorIndex] == ':' ? sAptTag[kTagSwfVersionIndex] - '0' : kDefaultSwfVersion;
}

void AptCharacterAnimationInst::PreDestroy() { displayList.clear(); }

void AptCharacterAnimation::Link(AptCharacter* pMain, void* pUserData)
{
    int i;
    for (i = 0; i < nImports; i++)
    {
        apCharacters[aImports[i].nID] = aImports[i].file->FindExport(aImports[i].szName);
    }

    for (i = 0; i < nCharacters; i++)
    {
        if (!apCharacters[i])
        {
            continue;
        }

        switch (apCharacters[i]->eType)
        {
            case AptCharacterType_Bitmap:
                gAptFuncs.pfnBindTexture(pUserData, i, apCharacters[i]->bitmap.zID);
                break;
            case AptCharacterType_Morph:
                apCharacters[i]->morph.pStartCharacter = apCharacters[(intptr_t)apCharacters[i]->morph.pStartCharacter];
                apCharacters[i]->morph.pEndCharacter = apCharacters[(intptr_t)apCharacters[i]->morph.pEndCharacter];
                break;

            case AptCharacterType_Button:
            {
                for (int j = 0; j < apCharacters[i]->button.nButtonRecords; j++)
                {
                    apCharacters[i]->button.aButtonRecords[j].pCharacter =
                        apCharacters[(intptr_t)apCharacters[i]->button.aButtonRecords[j].pCharacter];
                }

                AptCharacterButtonSound* pBS = apCharacters[i]->button.pButtonSound;
                if (pBS)
                {
                    if (pBS->pIdleToOverUp)
                    {
                        pBS->pIdleToOverUp = apCharacters[(intptr_t)pBS->pIdleToOverUp];
                    }
                    if (pBS->pOverDownToOverUp)
                    {
                        pBS->pOverDownToOverUp = apCharacters[(intptr_t)pBS->pOverDownToOverUp];
                    }
                    if (pBS->pOverUpToIdle)
                    {
                        pBS->pOverUpToIdle = apCharacters[(intptr_t)pBS->pOverUpToIdle];
                    }
                    if (pBS->pOverUpToOverDown)
                    {
                        pBS->pOverUpToOverDown = apCharacters[(intptr_t)pBS->pOverUpToOverDown];
                    }
                }
                break;
            }

            case AptCharacterType_Font:
                for (int j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                {
                    apCharacters[i]->font.apGlyphs[j] = apCharacters[(intptr_t)apCharacters[i]->font.apGlyphs[j]];
                }
                break;
        }
    }
}

AptAnimationPoolData::AptAnimationPoolData(const AptInitParmsT& aptInitParms)
    : buttonSet(aptInitParms.iButtonSetSize)
    , listenerSet(aptInitParms.iListenerSetSize)
    , inputSet(aptInitParms.iInputSetSize)
{
    m_iMaxNewMovieClips = aptInitParms.iMaxNewMovieClipsPerFrame;
    m_iMaxIntervalTimers = aptInitParms.iMaxIntervalFunctions;
    m_iMaxQueuedInputs = aptInitParms.iMaxQueuedInputs;
    m_iButtonInstanceListSize = aptInitParms.iMaxButtonInstances;

    apNewInsts = (AptCIH**)gpNonGCPoolManager->Allocate(m_iMaxNewMovieClips * sizeof(AptCIH*));
    m_pAptActionPool = new AptActionQueueC(aptInitParms.iActionPoolSize);
    if (m_iButtonInstanceListSize == 0)
    {
        aButtonInstanceList = NULL;
    }
    else
    {
        aButtonInstanceList = new ButtonHitTestRecord[m_iButtonInstanceListSize];
    }

    aIntervalTimers = new AptIntervalTimer[m_iMaxIntervalTimers];
    aQueuedInputs = (unsigned int*)gpNonGCPoolManager->Allocate(m_iMaxQueuedInputs * sizeof(*aQueuedInputs));

    nNewInsts = 0;
    nQueuedInputs = 0;
    pFocusButton = NULL;
    bButtonDown = false;
    mBILCount = 0;
    nXMousePos = 0;
    nYMousePos = 0;
    nIntervalTimers = 0;
    pInputMask = NULL;
    pDragMC = gpUndefinedValue;
    pOnPress = gpUndefinedValue;
    pOnRollOver = gpUndefinedValue;
    pTopMostSprite = gpUndefinedValue;
}

AptAnimationPoolData::~AptAnimationPoolData()
{
    gpNonGCPoolManager->Deallocate(aQueuedInputs, m_iMaxQueuedInputs * sizeof(unsigned int));
    delete[] aIntervalTimers;
    if (aButtonInstanceList)
    {
        delete[] aButtonInstanceList;
    }
    gpNonGCPoolManager->Deallocate(apNewInsts, m_iMaxNewMovieClips * sizeof(AptCIH*));
    delete m_pAptActionPool;
}

void AptAnimationPoolData::PreDestroy()
{
    int i;
    int nCount = buttonSet.mnElements;
    for (i = 0; i < buttonSet.capacity(); i++)
    {
        if (!buttonSet.maElements[i])
        {
            continue;
        }

        buttonSet.remove(buttonSet.maElements[i]);
        nCount--;
        if (nCount == 0)
        {
            break;
        }
    }

    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
    {
        if (!aIntervalTimers[i].bValid)
        {
            continue;
        }

        aIntervalTimers[i].pCBFunction->Release(APT_SOURCE_LOCATION(744));
        for (int j = 0; j < aIntervalTimers[i].pParams.size(); j++)
        {
            aIntervalTimers[i].cleanParams();
        }
        aIntervalTimers[i].bValid = false;
        nIntervalTimers--;
    }

    for (i = 0; i < listenerSet.capacity(); i++)
    {
        if (!listenerSet.maElements[i])
        {
            continue;
        }

        if (listenerSet.maElements[i])
        {
            listenerSet.maElements[i]->Release(APT_SOURCE_LOCATION(761));
        }
        listenerSet.maElements[i] = NULL;
    }

    clearBIL();
    displayList.PreDestroy();
}

void AptAnimationPoolData::tickIntervalTimers(int nMilliseconds)
{
    int i;
    int iCount = nIntervalTimers;
    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
    {
        if (!aIntervalTimers[i].bValid)
        {
            continue;
        }

        aIntervalTimers[i].fCurTime -= nMilliseconds;
        if (aIntervalTimers[i].fCurTime < 0.0f)
        {
            AptValue* pFuncValue = aIntervalTimers[i].pCBFunction;
            AptCIH* pCIH = pFuncValue->isScriptFunction() ? pFuncValue->c_scriptfunction()->mpCIH : NULL;
            if (pFuncValue &&
                (pFuncValue->isNativeFunction() || (pCIH && !pCIH->isUndefined() && !pCIH->isLevelInst())))
            {
                AptValue* pContext =
                    aIntervalTimers[i].pContext != gpUndefinedValue ? aIntervalTimers[i].pContext : pCIH;
                int nParams = aIntervalTimers[i].pParams.size();

                AptActionSetup oActionSetup;
                void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
                for (int j = 0; j < nParams; j++)
                {
                    gAptActionInterpreter.stackPush(aIntervalTimers[i].pParams.at(j));
                }
                gAptActionInterpreter.callFunction(pContext, pFuncValue, nParams);
                gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
                gAptActionInterpreter.stack.Pop(gAptActionInterpreter.stack.GetSize());

                aIntervalTimers[i].fCurTime += aIntervalTimers[i].fInterval;
            }
            else
            {
                aIntervalTimers[i].pCBFunction->Release(APT_SOURCE_LOCATION(907));
                aIntervalTimers[i].cleanParams();
                aIntervalTimers[i].bValid = false;
                nIntervalTimers--;
            }
        }

        iCount--;
        if (iCount == 0)
        {
            break;
        }
    }
}

void AptAnimationPoolData::_tickNewInsts()
{
    for (int i = 0; i < nNewInsts; i++)
    {
        if (apNewInsts[i]->isButtonInst(false))
        {
            AptCharacterButtonInst* pButtonInst = apNewInsts[i]->getButtonInst();
            if (pButtonInst->nState == AptCharacterButtonRecordState_None)
            {
                apNewInsts[i]->gotoState(AptCharacterButtonRecordState_Up);
            }
        }
        else if (apNewInsts[i]->isSpriteInst(false))
        {
            AptCharacterSpriteInst* pSprInst = apNewInsts[i]->getSpriteInst();
            if (pSprInst->nFrame == -1)
            {
                apNewInsts[i]->tick();
            }
        }

        apNewInsts[i]->Release(APT_SOURCE_LOCATION(945));
    }

    nNewInsts = 0;
}

void AptAnimationPoolData::runActions()
{
    AptActionQueueC* pCurrentPool = GetActionPool();
    AptActionQueueC::AptActionPool* pCur = pCurrentPool->GetFirstItem();
    while (!pCurrentPool->IsLastItem(pCur))
    {
        pCurrentPool->SetCurItem(pCur);
        if (pCur->eActionType == AAT_ACTION)
        {
            gAptActionInterpreter.input = pCur->input;
            if (!pCur->action.pCIH->isUndefined() && !pCur->action.pCIH->isLevelInst() &&
                (pCur->action.nFrame >= 0 || !pCur->action.pCIH->pData ||
                 -pCur->action.nFrame == pCur->action.pCIH->getSpriteInstBase()->nFrame))
            {
                AptActionSetup oActionSetup;
                void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
                AptCharacterAnimationInst* pAnimInst =
                    pCur->action.pCIH ? pCur->action.pCIH->getRootAnimation()->getAnimationInst() : NULL;
                gAptActionInterpreter.runStream(pCur->action.pBlock->aActionStream, pCur->action.pCIH, -1, pAnimInst);
                gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

                _tickNewInsts();
            }
        }
        else if (pCur->eActionType == AAT_FUNCTION)
        {
            gAptActionInterpreter.input = pCur->input;
            gAptActionInterpreter.thisStack.push(pCur->function.pContext);

            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            gAptActionInterpreter.callFunction(pCur->function.pContext, pCur->function.pFuncDef,
                                               pCur->function.nParams);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

            gAptActionInterpreter.thisStack.pop();
            gAptActionInterpreter.stack.Pop();
        }

        if (gAptActionInterpreter.stack.GetSize() > 0)
        {
            gAptActionInterpreter.stackPop();
        }

        if (pCurrentPool->IsLastItemOrBeyond(pCur))
        {
            break;
        }

        pCur = pCurrentPool->GetNextItem(pCur);
    }

    _tickNewInsts();
    pCurrentPool->ClearActions();
}

void AptAnimationPoolData::addInput(unsigned int input)
{
    if (nQueuedInputs >= m_iMaxQueuedInputs)
    {
        return;
    }
    if (nQueuedInputs > 0 && aQueuedInputs[nQueuedInputs - 1] == input)
    {
        return;
    }

    aQueuedInputs[nQueuedInputs] = input;
    nQueuedInputs++;

    if (gbSavedInputsEnabled)
    {
        AptSavedInputRecordInput inputRecord;
        inputRecord.nTick = gnCurTick;
        inputRecord.nInput = input;
        gAptFuncs.pfnDebugAddSavedInput(&inputRecord, sizeof(inputRecord));
    }
}

void AptAnimationPoolData::addInput(AptInputType eType, AptInputState eState, AptInputController eController)
{
    addInput((eType << kAptInputTypeShift) | kAptInputKindButton |
             ((eState & kAptInputStateMask) << kAptInputStateShift) |
             ((eController & kAptInputControllerMask) << kAptInputControllerShift));
}

void AptAnimationPoolData::removeTimerFunctions(AptCIH* pAnimCIH)
{
    int nCount = nIntervalTimers;
    if (!nCount)
    {
        return;
    }

    for (int i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
    {
        if (!aIntervalTimers[i].bValid)
        {
            continue;
        }

        if (pAnimCIH->getCharacterInst() && aIntervalTimers[i].pCBFunction->isScriptFunction() &&
            (!aIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->pData ||
             aIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->getCharacterInst() ==
                 pAnimCIH->getCharacterInst()))
        {
            aIntervalTimers[i].pCBFunction->Release(APT_SOURCE_LOCATION(1279));
            aIntervalTimers[i].cleanParams();
            aIntervalTimers[i].bValid = false;
            nIntervalTimers--;
        }

        nCount--;
        if (nCount == 0)
        {
            break;
        }
    }
}

void AptAnimationPoolData::clearBIL()
{
    for (int i = 0; i < mBILCount; i++)
    {
        aButtonInstanceList[i].pCIH->Release(APT_SOURCE_LOCATION(1300));
    }
    mBILCount = 0;
}

void AptAnimationPoolData::appendButtonToBIL(AptCIH* pCIH, AptMatrix* pMatrix)
{
    aButtonInstanceList[mBILCount].pCIH = pCIH;
    pCIH->AddRef(APT_SOURCE_LOCATION(1308));
    aButtonInstanceList[mBILCount].matrix = *pMatrix;
    mBILCount++;
}

void AptAnimationPoolData::removeFromBIL(AptCIH* pBI)
{
    for (int i = 0; i <= mBILCount - 1; i++)
    {
        if (pBI != aButtonInstanceList[i].pCIH)
        {
            continue;
        }

        pBI->Release(APT_SOURCE_LOCATION(1320));
        // POTENTIAL RETAIL BUG: moves one entry too many
        memmove(&aButtonInstanceList[i], &aButtonInstanceList[i + 1], (mBILCount - i) * sizeof(ButtonHitTestRecord));
        mBILCount--;
    }
}

bool AptAnimationPoolData::isInputMasked(AptCIH* pCIH)
{
    if (!pInputMask)
    {
        return false;
    }

    for (AptCIH* pTemp = pCIH; pTemp; pTemp = pTemp->pParent)
    {
        if (pTemp == pInputMask)
        {
            return false;
        }
    }
    return true;
}

int AptCharacterAnimation::GetIDFromImportFile(int nImportIndex)
{
    AptCharacter* pImportChar = aImports[nImportIndex].file.Get()->GetMainCharacter();
    for (int i = 0; i < pImportChar->animation.nExports; i++)
    {
        if (!strcmp(aImports[nImportIndex].szName, pImportChar->animation.aExports[i].szName))
        {
            return pImportChar->animation.aExports[i].nID;
        }
    }
    return -1;
}

void AptCharacterAnimation::ExecuteInitActions(AptCIH* pInst, int nID)
{
    AptCharacterAnimation* pTmpAnim = this;
    AptMovie* pMov = &pInst->pData->pCharacter->sprite.movie;
    int nImportIndex = IsImport(nID);
    if (nImportIndex != -1)
    {
        nID = GetIDFromImportFile(nImportIndex);
        if (nID != -1)
        {
            pTmpAnim = &aImports[nImportIndex].file.Get()->GetMainCharacter()->animation;
            pMov = &pTmpAnim->apCharacters[nID]->sprite.movie;
        }
    }

    if (pMov->nFrames > 0)
    {
        for (int i = 0; i < pMov->aFrames[0].nControls; i++)
        {
            if (pMov->aFrames[0].apControls[i]->eType == AptControlType_PlaceObject2 &&
                pMov->aFrames[0].apControls[i]->placeObject2.nCharacterID != -1)
            {
                pTmpAnim->ExecuteInitAction(pInst, pMov->aFrames[0].apControls[i]->placeObject2.nCharacterID);
            }
        }
    }

    if (nID != -1)
    {
        pTmpAnim->ExecuteInitAction(pInst, nID);
    }
}

void AptCharacterAnimation::ExecuteInitAction(AptCIH* pInst, int nID)
{
    for (int i = 0; i < movie.aFrames[0].nControls; i++)
    {
        AptControl* pInitTagControl = movie.aFrames[0].apControls[i];
        if (pInitTagControl->eType != AptControlType_DoInitAction || pInitTagControl->initAction.nSpriteID != nID)
        {
            continue;
        }

        ExportClassDefinitionAssets(pInst);

        AptActionSetup oActionSetup;
        void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
        AptCharacterAnimationInst* pAnimInst = pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL;
        gAptActionInterpreter.runStream(movie.aFrames[0].apControls[i]->initAction.actions.aActionStream, pInst, -1,
                                        pAnimInst);
        gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);

        pInitTagControl->initAction.nSpriteID = -pInitTagControl->initAction.nSpriteID;
        return;
    }
}

void AptCharacterAnimation::ExportClassDefinitionAssets(AptCIH* pInst)
{
    for (int j = 0; j < nExports; j++)
    {
        if (aExports[j].nID < 0)
        {
            return;
        }

        if (!std::strstr(aExports[j].szName, "__Packages."))
        {
            continue;
        }

        int nID = aExports[j].nID;
        for (int k = 0; k < movie.aFrames[0].nControls; k++)
        {
            AptControl* pInitTC = movie.aFrames[0].apControls[k];
            if (pInitTC->eType != AptControlType_DoInitAction || pInitTC->initAction.nSpriteID != nID)
            {
                continue;
            }

            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            AptCharacterAnimationInst* pAnimInst = pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL;
            gAptActionInterpreter.runStream(movie.aFrames[0].apControls[k]->initAction.actions.aActionStream, pInst, -1,
                                            pAnimInst);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
            break;
        }

        aExports[j].nID = -aExports[j].nID;
    }
}

void AptAnimationPoolData::RegisterReferences()
{
    if (pFocusButton)
    {
        AptValue::sReferenceRegistrationCb(NULL, pFocusButton, "AptAnimationPoolData::pFocusButton");
    }
    if (pInputMask)
    {
        AptValue::sReferenceRegistrationCb(NULL, pInputMask, "AptAnimationPoolData::pInputMask");
    }

    for (int i = 0; i < nNewInsts; i++)
    {
        AptValue::sReferenceRegistrationCb(NULL, apNewInsts[i], "AptAnimationPoolData::apNewInsts");
    }

    int nButton;
    for (nButton = 0; nButton < mBILCount; nButton++)
    {
        AptValue::sReferenceRegistrationCb(NULL, aButtonInstanceList[nButton].pCIH,
                                           "AptAnimationPoolData::aButtonInstanceList[i].pCIH");
    }

    nButton = buttonSet.capacity();
    for (int i = 0; i < nButton; i++)
    {
        if (buttonSet.maElements[i])
        {
            AptValue::sReferenceRegistrationCb(NULL, buttonSet.maElements[i],
                                               "AptAnimationPoolData::buttonSet.aElements");
        }
    }

    int nLoopCount = listenerSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        if (listenerSet.maElements[i])
        {
            AptValue::sReferenceRegistrationCb(NULL, listenerSet.maElements[i],
                                               "AptAnimationPoolData::listenerSet.aElements");
        }
    }

    nLoopCount = inputSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        if (inputSet.maElements[i])
        {
            AptValue::sReferenceRegistrationCb(NULL, inputSet.maElements[i],
                                               "AptAnimationPoolData::inputSet.aElements");
        }
    }

    if (displayList.pState)
    {
        displayList.pState->RegisterReferences(NULL);
    }
    m_pAptActionPool->RegisterReferences();

    for (int i = 0; i < GetMaxIntervalTimers(); i++)
    {
        if (!aIntervalTimers[i].bValid)
        {
            continue;
        }

        AptValue::sReferenceRegistrationCb(NULL, aIntervalTimers[i].pCBFunction,
                                           "AptAnimationPoolData::aIntervalTimers[i].pCBFunction");

        int nParams = aIntervalTimers[i].pParams.size();
        for (int j = 0; j < nParams; j++)
        {
            AptValue* pValue = aIntervalTimers[i].pParams.at(j);
            AptValue::sReferenceRegistrationCb(NULL, pValue, "AptAnimationPoolData::aIntervalTimers[i].pParams");
        }
    }
}

void AptActionQueueC::ClearActions()
{
    AptActionPool* pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION)
        {
            pCur->action.pCIH->Release(APT_SOURCE_LOCATION(1655));
        }
        else if (pCur->eActionType == AAT_FUNCTION)
        {
            pCur->function.pContext->Release(APT_SOURCE_LOCATION(1659));
            pCur->function.pFuncDef->Release(APT_SOURCE_LOCATION(1660));
        }

        pCur->eActionType = AAT_NONE;
        pCur = GetNextItem(pCur);
    }

    m_pStartDeque = m_pEndDeque = m_aActionPool;
}

void AptActionQueueC::AddActionBack(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
{
    AptActionPool* pTempItem = IncrementDequeLocation(m_pEndDeque);
    if (pTempItem == m_pStartDeque)
    {
        return;
    }

    m_pEndDeque->eActionType = AAT_ACTION;
    m_pEndDeque->action.nFrame = pCIH->getSpriteInstBase()->nGotoAnded;
    m_pEndDeque->action.pBlock = pActionBlock;
    m_pEndDeque->action.pCIH = pCIH;
    pCIH->AddRef(APT_SOURCE_LOCATION(1707));
    m_pEndDeque->input = input;
    m_pEndDeque = pTempItem;
}

void AptActionQueueC::AddActionFront(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
{
    AptActionPool* pTempItem = DecrementDequeLocation(m_pStartDeque);
    if (pTempItem == m_pEndDeque)
    {
        return;
    }

    m_pStartDeque = pTempItem;
    m_pStartDeque->action.nFrame = pCIH->getSpriteInstBase()->nGotoAnded;
    m_pStartDeque->eActionType = AAT_ACTION;
    m_pStartDeque->action.pBlock = pActionBlock;
    m_pStartDeque->action.pCIH = pCIH;
    pCIH->AddRef(APT_SOURCE_LOCATION(1759));
    m_pStartDeque->input = input;
}

void AptActionQueueC::AddFunctionBack(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
{
    AptActionPool* pTempItem = IncrementDequeLocation(m_pEndDeque);
    if (pTempItem == m_pStartDeque)
    {
        return;
    }

    m_pEndDeque->eActionType = AAT_FUNCTION;
    m_pEndDeque->input = input;
    m_pEndDeque->function.pContext = pContext;
    m_pEndDeque->function.pContext->AddRef(APT_SOURCE_LOCATION(1809));
    m_pEndDeque->function.pFuncDef = pFuncDef;
    m_pEndDeque->function.pFuncDef->AddRef(APT_SOURCE_LOCATION(1811));
    m_pEndDeque->function.nParams = nParams;
    m_pEndDeque = pTempItem;
}

void AptActionQueueC::AddFunctionFront(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
{
    AptActionPool* pTempItem = DecrementDequeLocation(m_pStartDeque);
    if (pTempItem == m_pEndDeque)
    {
        return;
    }

    m_pStartDeque = pTempItem;
    m_pStartDeque->eActionType = AAT_FUNCTION;
    m_pStartDeque->input = input;
    m_pStartDeque->function.pContext = pContext;
    m_pStartDeque->function.pContext->AddRef(APT_SOURCE_LOCATION(1863));
    m_pStartDeque->function.pFuncDef = pFuncDef;
    m_pStartDeque->function.pFuncDef->AddRef(APT_SOURCE_LOCATION(1865));
    m_pStartDeque->function.nParams = nParams;
}

void AptActionQueueC::RemoveActionFor(AptCIH* pCIH)
{
    AptActionPool* pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION && pCur->action.pCIH == pCIH)
        {
            if (pCur == GetCurItem())
            {
                pCur = GetNextItem(pCur);
                continue;
            }

            if (pCur < m_pEndDeque)
            {
                pCIH->Release(APT_SOURCE_LOCATION(1917));
                memmove(pCur, pCur + 1, (m_pEndDeque - pCur - 1) * sizeof(AptActionPool));
                m_pEndDeque = DecrementDequeLocation(m_pEndDeque);
                return;
            }
            if (pCur > m_pStartDeque)
            {
                pCIH->Release(APT_SOURCE_LOCATION(1924));
                memmove(m_pStartDeque + 1, m_pStartDeque, (pCur - m_pStartDeque) * sizeof(AptActionPool));
                m_pStartDeque = IncrementDequeLocation(m_pStartDeque);
                return;
            }
            if (pCur == m_pStartDeque)
            {
                // POTENTIAL RETAIL BUG: missing Release
                m_pStartDeque = IncrementDequeLocation(m_pStartDeque);
                return;
            }
        }

        pCur = GetNextItem(pCur);
    }
}

int AptActionQueueC::GetDequeSize() const
{
    int iDelta = m_pEndDeque - m_pStartDeque;
    if (iDelta >= 0)
    {
        return iDelta;
    }
    return iDelta + m_iActionPoolSize;
}

AptActionQueueC::AptActionPool* AptActionQueueC::GetDequeLocation(int nIndex) const
{
    int iOffset = m_pStartDeque - m_aActionPool;
    iOffset += nIndex;
    iOffset %= m_iActionPoolSize;
    if (iOffset >= 0)
    {
        return &m_aActionPool[iOffset];
    }
    iOffset += m_iActionPoolSize;
    return &m_aActionPool[iOffset];
}

void AptActionQueueC::RegisterReferences()
{
    int nLoopCount = GetDequeSize();
    for (int i = 0; i < nLoopCount; i++)
    {
        AptActionPool* pActionPool = GetDequeLocation(i);
        if (pActionPool->eActionType == AAT_ACTION)
        {
            AptValue::sReferenceRegistrationCb(NULL, pActionPool->action.pCIH, "AptAnimationPoolData::action.pCIH");
        }
        else if (pActionPool->eActionType == AAT_FUNCTION)
        {
            AptValue::sReferenceRegistrationCb(NULL, pActionPool->function.pContext,
                                               "AptAnimationPoolData::function.pContext");
            AptValue::sReferenceRegistrationCb(NULL, pActionPool->function.pFuncDef,
                                               "AptAnimationPoolData::function.pFuncDef");
        }
    }
}
