#include "target/external/apt/source/Apt/AptCIH.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_AptLoad.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_AptSet.h"
#include "target/external/apt/source/Apt/_AptValuePtrStack.h"
#include "target/external/apt/source/Apt/AptCIH.h"

#include "target/external/apt/source/Apt/aptcharacter.h"
#include "target/external/apt/source/Apt/aptimport.h"
#include "target/external/apt/source/Apt/aptexport.h"
#include "target/external/apt/source/Apt/aptframe.h"
#include "target/external/apt/source/Apt/Display/aptcontrol.h"
#include <cstring>
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/AptObject/AptScriptFunction.h"
#include "target/external/apt/source/Apt/Display/AptDisplayListState.h"
#include "target/external/apt/source/Apt/aptconstfile.h"
#include "target/external/apt/source/Apt/aptsavedinputrecord.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

void AptCharacterAnimation::Fixup(void* pData, AptConstFile* pConstFile, void* pUserData)
{
    int i;
    unsigned char* pBase = (unsigned char*)pData;
    if (apCharacters)
        apCharacters = (AptCharacter**)((char*)pBase + (int)apCharacters);
    if (aExports)
        aExports = (AptExport*)((char*)pBase + (int)aExports);
    for (i = 0; i < nExports; i++)
    {
        if (aExports[i].szName)
            aExports[i].szName = (char*)pBase + (int)aExports[i].szName;
    }
    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i])
            apCharacters[i] = (AptCharacter*)((char*)pBase + (int)apCharacters[i]);
        if (apCharacters[i])
        {
            apCharacters[i]->pParentAnim = apCharacters[0];
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Shape:
                    apCharacters[i]->shape.zID = gAptFuncs.pfnLoadRenderingUnit(pUserData, i);
                    break;
                case AptCharacterType_Text:
                    if (apCharacters[i]->text.szInitialText)
                        apCharacters[i]->text.szInitialText = (char*)pBase + (int)apCharacters[i]->text.szInitialText;
                    if (apCharacters[i]->text.szVariable)
                        apCharacters[i]->text.szVariable = (char*)pBase + (int)apCharacters[i]->text.szVariable;
                    break;
                case AptCharacterType_Font:
                    if (apCharacters[i]->font.szName)
                        apCharacters[i]->font.szName = (char*)pBase + (int)apCharacters[i]->font.szName;
                    if (apCharacters[i]->font.apGlyphs)
                        apCharacters[i]->font.apGlyphs =
                            (AptCharacter**)((char*)pBase + (int)apCharacters[i]->font.apGlyphs);
                    break;
                case AptCharacterType_Button:
                    if (apCharacters[i]->button.mHitTestVertexTable)
                        apCharacters[i]->button.mHitTestVertexTable =
                            (float*)((char*)pBase + (int)apCharacters[i]->button.mHitTestVertexTable);
                    if (apCharacters[i]->button.mHitTestIndexTable)
                        apCharacters[i]->button.mHitTestIndexTable =
                            (short*)((char*)pBase + (int)apCharacters[i]->button.mHitTestIndexTable);
                    if (apCharacters[i]->button.aButtonRecords)
                        apCharacters[i]->button.aButtonRecords =
                            (AptCharacterButtonRecord*)((char*)pBase + (int)apCharacters[i]->button.aButtonRecords);
                    if (apCharacters[i]->button.aActionConditions)
                        apCharacters[i]->button.aActionConditions =
                            (AptActionConditionBlock*)((char*)pBase + (int)apCharacters[i]->button.aActionConditions);
                    for (int j = 0; j < apCharacters[i]->button.nActionConditions; j++)
                    {
                        if (apCharacters[i]->button.aActionConditions[j].actions.aActionStream)
                            apCharacters[i]->button.aActionConditions[j].actions.aActionStream =
                                (unsigned char*)((char*)pBase + (int)apCharacters[i]
                                                                    ->button.aActionConditions[j]
                                                                    .actions.aActionStream);
                        AptActionInterpreter::resolveStream(
                            apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase, pConstFile,
                            &nCurrentConstantIndex);
                    }
                    if (apCharacters[i]->button.pButtonSound)
                        apCharacters[i]->button.pButtonSound =
                            (AptCharacterButtonSound*)((char*)pBase + (int)apCharacters[i]->button.pButtonSound);
                    break;
                case AptCharacterType_Sprite:
                    apCharacters[i]->sprite.movie.resolve(pBase, pConstFile, &nCurrentConstantIndex);
                    break;
                case AptCharacterType_Sound:
                {
                    char* szLinkageName = NULL;
                    for (int iExport = 0; iExport < nExports; iExport++)
                    {
                        if (i == aExports[iExport].nID)
                            szLinkageName = aExports[iExport].szName;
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
                    if (apCharacters[i]->statictext.aRecords)
                        apCharacters[i]->statictext.aRecords =
                            (AptCharacterStaticTextRecords*)((char*)pBase + (int)apCharacters[i]->statictext.aRecords);
                    for (int j = 0; j < apCharacters[i]->statictext.nFontRecords; j++)
                    {
                        if (apCharacters[i]->statictext.aRecords[j].aGlyphs)
                            apCharacters[i]->statictext.aRecords[j].aGlyphs =
                                (AptCharacterGlyphEntry*)((char*)pBase +
                                                          (int)apCharacters[i]->statictext.aRecords[j].aGlyphs);
                    }
                    break;
                case AptCharacterType_Morph:
                case AptCharacterType_None:
                case AptCharacterType_Video:
                    break;
            }
        }
    }
    if (aImports)
        aImports = (AptImport*)((char*)pBase + (int)aImports);
    for (i = 0; i < nImports; i++)
    {
        if (aImports[i].szFile)
            aImports[i].szFile = (char*)pBase + (int)aImports[i].szFile;
        if (aImports[i].szName)
            aImports[i].szName = (char*)pBase + (int)aImports[i].szName;
        aImports[i].file = gpLoader->Load(EAStringC(aImports[i].szFile));
    }
}

void AptCharacterAnimation::Resolve(void* pData, AptConstFile* pConstFile, void* pUser)
{
    unsigned char* pBase = (unsigned char*)pConstFile;
    if (pConstFile->aConstants)
        pConstFile->aConstants = (AptConstantTable*)((char*)pBase + (int)pConstFile->aConstants);
    nCurrentConstantIndex = 0;
    Fixup(pData, pConstFile, pUser);
    if (pConstFile->aConstants)
        pConstFile->aConstants = (AptConstantTable*)((unsigned char*)pConstFile->aConstants - pBase);
}

int AptCharacterAnimation::UnmapCharacter(AptCharacter* pCharacter)
{
    for (int i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] == pCharacter)
            return i;
    }
    return -1;
}

int AptCharacterAnimation::IsImport(int nID)
{
    for (int i = 0; i < nImports; i++)
    {
        if (nID == aImports[i].nID)
            return i;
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
        if (apCharacters[i] && IsImport(i) == -1)
        {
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
                            pBS->pIdleToOverUp = (AptCharacter*)UnmapCharacter(pBS->pIdleToOverUp);
                        if (pBS->pOverDownToOverUp)
                            pBS->pOverDownToOverUp = (AptCharacter*)UnmapCharacter(pBS->pOverDownToOverUp);
                        if (pBS->pOverUpToIdle)
                            pBS->pOverUpToIdle = (AptCharacter*)UnmapCharacter(pBS->pOverUpToIdle);
                        if (pBS->pOverUpToOverDown)
                            pBS->pOverUpToOverDown = (AptCharacter*)UnmapCharacter(pBS->pOverUpToOverDown);
                    }
                    if (apCharacters[i]->button.pButtonSound)
                        apCharacters[i]->button.pButtonSound =
                            (AptCharacterButtonSound*)((unsigned char*)apCharacters[i]->button.pButtonSound - pBase);
                    break;
                }
            }
        }
    }
    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i] && IsImport(i) == -1)
        {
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
                    int j;
                    if (apCharacters[i]->button.mHitTestVertexTable)
                        apCharacters[i]->button.mHitTestVertexTable =
                            (float*)((unsigned char*)apCharacters[i]->button.mHitTestVertexTable - pBase);
                    if (apCharacters[i]->button.mHitTestIndexTable)
                        apCharacters[i]->button.mHitTestIndexTable =
                            (short*)((unsigned char*)apCharacters[i]->button.mHitTestIndexTable - pBase);
                    for (j = 0; j < apCharacters[i]->button.nButtonRecords; j++)
                    {
                        apCharacters[i]->button.aButtonRecords[j].pCharacter =
                            (AptCharacter*)UnmapCharacter(apCharacters[i]->button.aButtonRecords[j].pCharacter);
                    }
                    if (apCharacters[i]->button.aButtonRecords)
                        apCharacters[i]->button.aButtonRecords =
                            (AptCharacterButtonRecord*)((unsigned char*)apCharacters[i]->button.aButtonRecords - pBase);
                    for (j = 0; j < apCharacters[i]->button.nActionConditions; j++)
                    {
                        AptActionInterpreter::unresolveStream(
                            apCharacters[i]->button.aActionConditions[j].actions.aActionStream, pBase,
                            &nCurrentConstantIndex);
                        if (apCharacters[i]->button.aActionConditions[j].actions.aActionStream)
                            apCharacters[i]->button.aActionConditions[j].actions.aActionStream =
                                (unsigned char*)(apCharacters[i]->button.aActionConditions[j].actions.aActionStream -
                                                 pBase);
                    }
                    if (apCharacters[i]->button.aActionConditions)
                        apCharacters[i]->button.aActionConditions =
                            (AptActionConditionBlock*)((unsigned char*)apCharacters[i]->button.aActionConditions -
                                                       pBase);
                    break;
                }
                case AptCharacterType_Font:
                    if (apCharacters[i]->font.szName)
                        apCharacters[i]->font.szName = (char*)((unsigned char*)apCharacters[i]->font.szName - pBase);
                    for (int j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                    {
                        apCharacters[i]->font.apGlyphs[j] =
                            (AptCharacter*)UnmapCharacter(apCharacters[i]->font.apGlyphs[j]);
                    }
                    if (apCharacters[i]->font.apGlyphs)
                        apCharacters[i]->font.apGlyphs =
                            (AptCharacter**)((unsigned char*)apCharacters[i]->font.apGlyphs - pBase);
                    break;
                case AptCharacterType_Sound:
                    gAptFuncs.pfnFreeSound(apCharacters[i]->sound.zID);
                    apCharacters[i]->sound.zID = (void*)i;
                    break;
                case AptCharacterType_Text:
                    if (apCharacters[i]->text.szInitialText)
                        apCharacters[i]->text.szInitialText =
                            (char*)((unsigned char*)apCharacters[i]->text.szInitialText - pBase);
                    if (apCharacters[i]->text.szVariable)
                        apCharacters[i]->text.szVariable =
                            (char*)((unsigned char*)apCharacters[i]->text.szVariable - pBase);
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
                        if (apCharacters[i]->statictext.aRecords[j].aGlyphs)
                            apCharacters[i]->statictext.aRecords[j].aGlyphs =
                                (AptCharacterGlyphEntry*)((unsigned char*)apCharacters[i]
                                                              ->statictext.aRecords[j]
                                                              .aGlyphs -
                                                          pBase);
                    }
                    if (apCharacters[i]->statictext.aRecords)
                        apCharacters[i]->statictext.aRecords =
                            (AptCharacterStaticTextRecords*)((unsigned char*)apCharacters[i]->statictext.aRecords -
                                                             pBase);
                    break;
            }
        }
    }
    for (i = 0; i < nImports; i++)
    {
        aImports[i].file = AptSharedPtr<AptFile>(NULL);
        apCharacters[aImports[i].nID] = NULL;
    }
    for (i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i])
        {
            apCharacters[i]->pParentAnim = (AptCharacter*)0x09876543;
            if (apCharacters[i])
                apCharacters[i] = (AptCharacter*)((unsigned char*)apCharacters[i] - pBase);
        }
    }
    if (apCharacters)
        apCharacters = (AptCharacter**)((unsigned char*)apCharacters - pBase);
    for (i = 0; i < nImports; i++)
    {
        if (aImports[i].szFile)
            aImports[i].szFile = (char*)((unsigned char*)aImports[i].szFile - pBase);
        if (aImports[i].szName)
            aImports[i].szName = (char*)((unsigned char*)aImports[i].szName - pBase);
    }
    for (i = 0; i < nExports; i++)
    {
        if (aExports[i].szName)
            aExports[i].szName = (char*)((unsigned char*)aExports[i].szName - pBase);
        if (aExports[i].nID < 0)
            aExports[i].nID = -aExports[i].nID;
    }
    if (aImports)
        aImports = (AptImport*)((unsigned char*)aImports - pBase);
    if (aExports)
        aExports = (AptExport*)((unsigned char*)aExports - pBase);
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
    if (sAptTag[8] == ':')
        return sAptTag[9] - '0';
    return 6;
}

void AptCharacterAnimationInst::PreDestroy() { displayList.clear(); }

void AptCharacterAnimation::Link(AptCharacter* pMain, void* pUserData)
{
    for (int i = 0; i < nImports; i++)
    {
        apCharacters[aImports[i].nID] = aImports[i].file->FindExport(aImports[i].szName);
    }
    for (int i = 0; i < nCharacters; i++)
    {
        if (apCharacters[i])
        {
            switch (apCharacters[i]->eType)
            {
                case AptCharacterType_Bitmap:
                    gAptFuncs.pfnBindTexture(pUserData, i, apCharacters[i]->bitmap.zID);
                    break;
                case AptCharacterType_Morph:
                    apCharacters[i]->morph.pStartCharacter = apCharacters[(int)apCharacters[i]->morph.pStartCharacter];
                    apCharacters[i]->morph.pEndCharacter = apCharacters[(int)apCharacters[i]->morph.pEndCharacter];
                    break;
                case AptCharacterType_Button:
                {
                    for (int j = 0; j < apCharacters[i]->button.nButtonRecords; j++)
                    {
                        apCharacters[i]->button.aButtonRecords[j].pCharacter =
                            apCharacters[(int)apCharacters[i]->button.aButtonRecords[j].pCharacter];
                    }
                    AptCharacterButtonSound* pBS = apCharacters[i]->button.pButtonSound;
                    if (pBS)
                    {
                        if (pBS->pIdleToOverUp)
                            pBS->pIdleToOverUp = apCharacters[(int)pBS->pIdleToOverUp];
                        if (pBS->pOverDownToOverUp)
                            pBS->pOverDownToOverUp = apCharacters[(int)pBS->pOverDownToOverUp];
                        if (pBS->pOverUpToIdle)
                            pBS->pOverUpToIdle = apCharacters[(int)pBS->pOverUpToIdle];
                        if (pBS->pOverUpToOverDown)
                            pBS->pOverUpToOverDown = apCharacters[(int)pBS->pOverUpToOverDown];
                    }
                    break;
                }
                case AptCharacterType_Font:
                    for (int j = 0; j < apCharacters[i]->font.nGlyphs; j++)
                    {
                        apCharacters[i]->font.apGlyphs[j] = apCharacters[(int)apCharacters[i]->font.apGlyphs[j]];
                    }
                    break;
            }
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
        delete[] aButtonInstanceList;
    gpNonGCPoolManager->Deallocate(apNewInsts, m_iMaxNewMovieClips * sizeof(AptCIH*));
    delete m_pAptActionPool;
}

void AptAnimationPoolData::PreDestroy()
{
    int i;
    int nCount = buttonSet.mnElements;
    for (i = 0; i < buttonSet.capacity(); i++)
    {
        if (buttonSet.maElements[i])
        {
            buttonSet.remove(buttonSet.maElements[i]);
            nCount--;
            if (nCount == 0)
                break;
        }
    }
    for (i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
    {
        if (aIntervalTimers[i].bValid)
        {
            aIntervalTimers[i].pCBFunction->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(744));
            for (int j = 0; j < aIntervalTimers[i].pParams.size(); j++)
            {
                aIntervalTimers[i].cleanParams();
            }
            aIntervalTimers[i].bValid = 0;
            nIntervalTimers--;
        }
    }
    for (i = 0; i < listenerSet.capacity(); i++)
    {
        if (listenerSet.maElements[i])
        {
            if (listenerSet.maElements[i])
                listenerSet.maElements[i]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(761));
            listenerSet.maElements[i] = NULL;
        }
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
        if (aIntervalTimers[i].bValid)
        {
            aIntervalTimers[i].fCurTime -= nMilliseconds;
            if (aIntervalTimers[i].fCurTime < 0.0f)
            {
                AptValue* pFuncValue = aIntervalTimers[i].pCBFunction;
                AptCIH* pCIH = pFuncValue->isScriptFunction() ? pFuncValue->c_scriptfunction()->mpCIH : NULL;
                if (pFuncValue &&
                    (pFuncValue->isNativeFunction() || (pCIH && !pCIH->isUndefined() && !pCIH->isLevelInst())))
                {
                    AptValue* pContext =
                        aIntervalTimers[i].pContext != (AptValue*)gpUndefinedValue ? aIntervalTimers[i].pContext : pCIH;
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
                    aIntervalTimers[i].pCBFunction->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(907));
                    aIntervalTimers[i].cleanParams();
                    aIntervalTimers[i].bValid = 0;
                    nIntervalTimers--;
                }
            }
            iCount--;
            if (iCount == 0)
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
        apNewInsts[i]->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(945));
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
                gAptActionInterpreter.runStream(
                    pCur->action.pBlock->aActionStream, pCur->action.pCIH, -1,
                    pCur->action.pCIH ? pCur->action.pCIH->getRootAnimation()->getAnimationInst() : NULL);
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
            break;
        pCur = pCurrentPool->GetNextItem(pCur);
    }
    _tickNewInsts();
    pCurrentPool->ClearActions();
}


void AptAnimationPoolData::addInput(unsigned int input)
{
    if (nQueuedInputs < m_iMaxQueuedInputs)
    {
        if (nQueuedInputs > 0)
        {
            if (aQueuedInputs[nQueuedInputs - 1] == input)
            {
                return;
            }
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
}

void AptAnimationPoolData::addInput(AptInputType eType, AptInputState eState, AptInputController eController)
{ addInput((eType << 17) | 1 | ((eState << 10) & 0x1FC00) | ((eController << 2) & 0x3FC)); }

void AptAnimationPoolData::removeTimerFunctions(AptCIH* pAnimCIH)
{
    int nCount = nIntervalTimers;
    if (nCount)
    {
        for (int i = 0; i < gpPool->GetMaxIntervalTimers(); i++)
        {
            if (aIntervalTimers[i].bValid)
            {
                if (pAnimCIH->getCharacterInst() && aIntervalTimers[i].pCBFunction->isScriptFunction() &&
                    (!aIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->pData ||
                     aIntervalTimers[i].pCBFunction->c_scriptfunction()->mpCIH->getCharacterInst() ==
                         pAnimCIH->getCharacterInst()))
                {
                    aIntervalTimers[i].pCBFunction->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1279));
                    aIntervalTimers[i].cleanParams();
                    aIntervalTimers[i].bValid = 0;
                    nIntervalTimers--;
                }
                nCount--;
                if (nCount == 0)
                    break;
            }
        }
    }
}

void AptAnimationPoolData::clearBIL()
{
    for (int i = 0; i < mBILCount; i++)
    {
        aButtonInstanceList[i].pCIH->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1300));
    }
    mBILCount = 0;
}

void AptAnimationPoolData::appendButtonToBIL(AptCIH* pCIH, AptMatrix* pMatrix)
{
    aButtonInstanceList[mBILCount].pCIH = pCIH;
    pCIH->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1308));
    aButtonInstanceList[mBILCount].matrix = *pMatrix;
    mBILCount++;
}

void AptAnimationPoolData::removeFromBIL(AptCIH* pBI)
{
    for (int i = 0; i <= mBILCount - 1; i++)
    {
        if (pBI == aButtonInstanceList[i].pCIH)
        {
            pBI->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1320));
            memmove(&aButtonInstanceList[i], &aButtonInstanceList[i + 1],
                    (mBILCount - i) * sizeof(ButtonHitTestRecord));
            mBILCount--;
        }
    }
}

bool AptAnimationPoolData::isInputMasked(AptCIH* pCIH)
{
    if (!pInputMask)
        return false;
    for (AptCIH* pTemp = pCIH; pTemp; pTemp = pTemp->pParent)
    {
        if (pTemp == pInputMask)
            return false;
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
        if (pInitTagControl->eType == AptControlType_DoInitAction && pInitTagControl->initAction.nSpriteID == nID)
        {
            ExportClassDefinitionAssets(pInst);
            AptActionSetup oActionSetup;
            void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
            gAptActionInterpreter.runStream(movie.aFrames[0].apControls[i]->initAction.actions.aActionStream, pInst, -1,
                                            pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL);
            gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
            pInitTagControl->initAction.nSpriteID = -pInitTagControl->initAction.nSpriteID;
            return;
        }
    }
}

void AptCharacterAnimation::ExportClassDefinitionAssets(AptCIH* pInst)
{
    for (int j = 0; j < nExports; j++)
    {
        if (aExports[j].nID < 0)
            break;
        if (std::strstr(aExports[j].szName, "__Packages."))
        {
            int nID = aExports[j].nID;
            for (int k = 0; k < movie.aFrames[0].nControls; k++)
            {
                AptControl* pInitTC = movie.aFrames[0].apControls[k];
                if (pInitTC->eType == AptControlType_DoInitAction && pInitTC->initAction.nSpriteID == nID)
                {
                    AptActionSetup oActionSetup;
                    void* pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);
                    gAptActionInterpreter.runStream(movie.aFrames[0].apControls[k]->initAction.actions.aActionStream,
                                                    pInst, -1,
                                                    pInst ? pInst->getRootAnimation()->getAnimationInst() : NULL);
                    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
                    break;
                }
            }
            aExports[j].nID = -aExports[j].nID;
        }
    }
}

void AptAnimationPoolData::RegisterReferences()
{
    if (pFocusButton)
        AptValue::sReferenceRegistrationCb(NULL, pFocusButton, "AptAnimationPoolData::pFocusButton");
    if (pInputMask)
        AptValue::sReferenceRegistrationCb(NULL, pInputMask, "AptAnimationPoolData::pInputMask");
    for (int i = 0; i < nNewInsts; i++)
    {
        AptValue::sReferenceRegistrationCb(NULL, apNewInsts[i], "AptAnimationPoolData::apNewInsts");
    }
    for (int i = 0; i < mBILCount; i++)
    {
        AptValue::sReferenceRegistrationCb(NULL, aButtonInstanceList[i].pCIH,
                                           "AptAnimationPoolData::aButtonInstanceList[i].pCIH");
    }
    int nLoopCount = buttonSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        if (buttonSet.maElements[i])
            AptValue::sReferenceRegistrationCb(NULL, buttonSet.maElements[i],
                                               "AptAnimationPoolData::buttonSet.aElements");
    }
    nLoopCount = listenerSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        if (listenerSet.maElements[i])
            AptValue::sReferenceRegistrationCb(NULL, listenerSet.maElements[i],
                                               "AptAnimationPoolData::listenerSet.aElements");
    }
    nLoopCount = inputSet.capacity();
    for (int i = 0; i < nLoopCount; i++)
    {
        if (inputSet.maElements[i])
            AptValue::sReferenceRegistrationCb(NULL, inputSet.maElements[i],
                                               "AptAnimationPoolData::inputSet.aElements");
    }
    if (displayList.pState)
        displayList.pState->RegisterReferences(NULL);
    m_pAptActionPool->RegisterReferences();
    for (int i = 0; i < GetMaxIntervalTimers(); i++)
    {
        if (aIntervalTimers[i].bValid)
        {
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
}

void AptActionQueueC::ClearActions()
{
    AptActionPool* pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION)
        {
            pCur->action.pCIH->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1655));
        }
        else if (pCur->eActionType == AAT_FUNCTION)
        {
            pCur->function.pContext->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1659));
            pCur->function.pFuncDef->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1660));
        }
        pCur->eActionType = AAT_NONE;
        pCur = GetNextItem(pCur);
    }
    m_pStartDeque = m_pEndDeque = m_aActionPool;
}

void AptActionQueueC::AddActionBack(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
{
    AptActionPool* pTempItem = IncrementDequeLocation(m_pEndDeque);
    if (pTempItem != m_pStartDeque)
    {
        m_pEndDeque->eActionType = AAT_ACTION;
        m_pEndDeque->action.nFrame = pCIH->getSpriteInstBase()->nGotoAnded;
        m_pEndDeque->action.pBlock = pActionBlock;
        m_pEndDeque->action.pCIH = pCIH;
        pCIH->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1707));
        m_pEndDeque->input = input;
        m_pEndDeque = pTempItem;
    }
}

void AptActionQueueC::AddActionFront(AptActionBlock* pActionBlock, AptCIH* pCIH, unsigned int input)
{
    AptActionPool* pTempItem = DecrementDequeLocation(m_pStartDeque);
    if (pTempItem != m_pEndDeque)
    {
        m_pStartDeque = pTempItem;
        m_pStartDeque->action.nFrame = pCIH->getSpriteInstBase()->nGotoAnded;
        m_pStartDeque->eActionType = AAT_ACTION;
        m_pStartDeque->action.pBlock = pActionBlock;
        m_pStartDeque->action.pCIH = pCIH;
        pCIH->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1759));
        m_pStartDeque->input = input;
    }
}

void AptActionQueueC::AddFunctionBack(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
{
    AptActionPool* pTempItem = IncrementDequeLocation(m_pEndDeque);
    if (pTempItem != m_pStartDeque)
    {
        m_pEndDeque->eActionType = AAT_FUNCTION;
        m_pEndDeque->input = input;
        m_pEndDeque->function.pContext = pContext;
        m_pEndDeque->function.pContext->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1809));
        m_pEndDeque->function.pFuncDef = pFuncDef;
        m_pEndDeque->function.pFuncDef->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1811));
        m_pEndDeque->function.nParams = nParams;
        m_pEndDeque = pTempItem;
    }
}

void AptActionQueueC::AddFunctionFront(AptCIH* pContext, AptValue* pFuncDef, int nParams, unsigned int input)
{
    AptActionPool* pTempItem = DecrementDequeLocation(m_pStartDeque);
    if (pTempItem != m_pEndDeque)
    {
        m_pStartDeque = pTempItem;
        m_pStartDeque->eActionType = AAT_FUNCTION;
        m_pStartDeque->input = input;
        m_pStartDeque->function.pContext = pContext;
        m_pStartDeque->function.pContext->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1863));
        m_pStartDeque->function.pFuncDef = pFuncDef;
        m_pStartDeque->function.pFuncDef->AddRef(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1865));
        m_pStartDeque->function.nParams = nParams;
    }
}

void AptActionQueueC::RemoveActionFor(AptCIH* pCIH)
{
    AptActionPool* pCur = GetFirstItem();
    while (!IsLastItem(pCur))
    {
        if (pCur->eActionType == AAT_ACTION)
        {
            if (pCur->action.pCIH == pCIH)
            {
                if (pCur == GetCurItem())
                {
                    pCur = GetNextItem(pCur);
                    continue;
                }
                if (pCur < m_pEndDeque)
                {
                    pCIH->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1917));
                    memmove(pCur, pCur + 1, (m_pEndDeque - pCur - 1) * sizeof(*pCur));
                    m_pEndDeque = DecrementDequeLocation(m_pEndDeque);
                    return;
                }
                else if (pCur > m_pStartDeque)
                {
                    pCIH->Release(__PRETTY_FUNCTION__, __FILE__, SOURCE_LINE(1924));
                    memmove(m_pStartDeque + 1, m_pStartDeque, (pCur - m_pStartDeque) * sizeof(AptActionPool));
                    m_pStartDeque = IncrementDequeLocation(m_pStartDeque);
                    return;
                }
                else if (pCur == m_pStartDeque)
                {
                    m_pStartDeque = IncrementDequeLocation(m_pStartDeque);
                    return;
                }
            }
        }
        pCur = GetNextItem(pCur);
    }
}

int AptActionQueueC::GetDequeSize() const
{
    int iDelta = m_pEndDeque - m_pStartDeque;
    if (iDelta >= 0)
        return iDelta;
    return iDelta + m_iActionPoolSize;
}

AptActionQueueC::AptActionPool* AptActionQueueC::GetDequeLocation(int nIndex) const
{
    int iOffset = m_pStartDeque - m_aActionPool;
    iOffset += nIndex;
    iOffset %= m_iActionPoolSize;
    if (iOffset >= 0)
        return &m_aActionPool[iOffset];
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
