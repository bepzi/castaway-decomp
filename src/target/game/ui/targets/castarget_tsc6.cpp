#include "target/game/ui/targets/castarget_tsc6.h"
#include "common/engine/manager/e_characterman.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_string.h"
#include "target/game/ui/targets/cas_personal_target.h"
#include "target/game/ui/targets/cas_archetype_target.h"
#include "target/game/ui/targets/cas_grid_target.h"
#include "target/game/cas/caseventsetmorphregion.h"
#include "target/game/cas/caseventresetcharacter.h"
#include "target/game/cas/caseventstorecharacter.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_datasetman.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/cas/caseventchangecharacter.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/casnpceditor.h"
#include "target/game/cas/casutils.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uisupport.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/cas/morphutilities.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simcache.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/ui/core/uidb.h"
#include "common/base/core/e_locstring.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/appmain.h"
#include "target/game/esim.h"
#include "target/game/cas/scenes/cassceneingame.h"
#include "target/game/cas/scenes/casscenedefault.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/m2mtarget.h"

const unsigned int CASTargetTSC6::kGRID_SHADERS_IDS[kNUM_GRID_SHADERS] = {
    kShader_cas_csl_icon00, kShader_cas_csl_icon01, kShader_cas_csl_icon02, kShader_cas_csl_icon03,
    kShader_cas_csl_icon04, kShader_cas_csl_icon05, kShader_cas_csl_icon06, kShader_cas_csl_icon07,
    kShader_cas_csl_icon08, kShader_cas_csl_icon09, kShader_cas_csl_icon10, kShader_cas_csl_icon11,
    kShader_cas_csl_icon12, kShader_cas_csl_icon13, kShader_cas_csl_icon14, kShader_cas_csl_icon15,
    kShader_cursor_color
};

ERShader* CASTargetTSC6::s_pGridIconShaders[kNUM_GRID_SHADERS] = { NULL };
ERAnim** CASTargetTSC6::s_pIdleAnimations = NULL;
ERCharacter* CASTargetTSC6::s_pIdleAnimCharacters = NULL;

static const int kCASLocalizableStringSize = 4096;
static const unsigned int kCASRequiredPersonalityPoints = 25;
static const int kCASNumNameWorkOrders = 2;

CASTargetTSC6::CASTargetTSC6(bool skipUI)
    : m_currentScreen(UIScreenID_None)
    , m_lastUnloadedScreen(UIScreenID_None)
    , m_baseScreen(UIScreenID_None)
    , m_currentScreenOption(0)
    , m_prevUIFocus(0)
    , m_curPartUIFocus(0)
    , m_pMediator(NULL)
    , m_pCharState(NULL)
    , m_pCharRenderer(NULL)
    , m_nFlags(0)
    , m_nCurrentChar(0)
    , m_pScene(NULL)
    , m_retConditional(0)
    , m_pNPCEditor(NULL)
    , m_pK2YTarget(NULL)
    , m_pCASPersonalTarget(NULL)
    , m_pCASArchetypeTarget(NULL)
    , m_pCASGridTarget(NULL)
    , m_prevMorphValuef(0.0f)
    , m_nArrowDirection(0)
    , m_nLastClothingItemInstanceID(0)
    , m_DialogNavOption(CAS_NAV_NONE)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(3, "casSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    _globals.SetTransitionType(Globs::kTTSavedGame);
    m_pCharState = new CasSimState*[NghResFile::GetNumSimsPerFamily()];
    // POTENTIAL RETAIL BUG: memsets clear only the first entry
    memset(m_pCharState, 0, sizeof(*m_pCharState));
    m_pCharRenderer = new CasSimRenderer*[NghResFile::GetNumSimsPerFamily()];
    memset(m_pCharRenderer, 0, sizeof(*m_pCharRenderer));

    m_nFlags.setFlag(kFlagHandleInput, true);
    m_nFlags.setFlag(kFlagUnknown11, true);
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif
    m_nFlags.setFlag(kFlagHandleInput, true);
    m_filterId = 0;

    UI_OBJECT_BASE_INIT(CASTargetTSC6, "CASTargetTSC6");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallCMUFlashCommands();
    InstallSetVariableCommand("K2Y_done");

    InitializeToScreen(m_currentScreenState, CASTargetTSC6::CAS_GENDER_SCREEN);
    m_nFlags.clearMask((1 << kFlagHandleInput) - 1);
    Init(skipUI);
}

CASTargetTSC6::~CASTargetTSC6()
{
    while (!IsShutdown()) {}

    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_CAPET_CMU) && !pUISM->IsUIScreenMarkedForUnloading(UIScreenID_CAPET_CMU))
    {
        pUISM->UnloadUIScreen(UIScreenID_CAPET_CMU);
    }

    UIObjectBaseClean();
    if (!_gd.m_pCAFTarget)
    {
        GetSoundPlayer()->PauseMusic();
    }

    if (_gd.m_pCharacterTarget)
    {
        UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeNewGame);
    }

    if (!_gd.m_pCAFTarget)
    {
        UnloadGridIconShaders();
        UnloadIdleAnimations();
    }

    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        SAFE_DELETE(m_pCharState[i]);
        SAFE_DELETE(m_pCharRenderer[i]);
        SetHasCharacterInSlot(i, false);
    }

    SAFE_DELETE_ARR(m_pCharRenderer);
    SAFE_DELETE_ARR(m_pCharState);
    SAFE_DELETE(m_pMediator);
    SAFE_RELEASE(m_pScene);
}

void CASTargetTSC6::Init(bool bSkipUI)
{
    if (!_gd.m_pCAFTarget)
    {
        PreloadGridIconShaders();
        PreloadIdleAnimations();
    }

    GetNeighborhood()->GetSimCache().ClearOneSimFromCache(
        _gd.m_pFamilyConstructData->m_simCustomData[m_nCurrentChar].GetGUID());
    m_pMediator = new CasMediator();
    StartupMediator(bSkipUI);
    GetSoundPlayer()->SetGameMode(snd::kCAS);
    GetSoundPlayer()->ResumeSounds();

    if (!bSkipUI && (_globals.Cheats.m_casEnableSimNpcEditing || _globals.Cheats.m_casEnableIconEditing))
    {
        m_pNPCEditor = new CasNpcEditor();
    }

    if (m_pNPCEditor)
    {
        m_pMediator->AddListener(m_pNPCEditor);
        if (_globals.Cheats.m_casEnableSimNpcEditing)
        {
            m_pNPCEditor->Enable(CasNpcEditor::kEDIT_NPC);
        }
        else if (_globals.Cheats.m_casEnableIconEditing)
        {
            m_pNPCEditor->Enable(CasNpcEditor::kEDIT_ICONS);
        }
    }

    UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourceCreateASim);
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        m_pCharState[i] = NULL;
        m_pCharRenderer[i] = NULL;
    }

    m_nCurrentChar = 0;
    m_strFamilyName.erase();
    SetHasCharacterInSlot(m_nCurrentChar, false);
    ChangeMediator(m_nCurrentChar, NULL);

    if (m_pMediator->GetCasMode() == CasMediator::kCasModeNewGame ||
        m_pMediator->GetCasMode() == CasMediator::kCasModeCAFNewSim)
    {
        UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", NULL));
        UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", NULL));
        UIDB::UIDBSetInt("CAS_gender", SimModelTSC6::ConvertSpeciesToGenderIndex(kCAS_DEFAULT_GENDER));
        if (!bSkipUI)
        {
            m_pMediator->PostEvent(CasEventInitCharacter(*m_pMediator->GetEditSimDescription(), false, 0, false));
        }
    }
    else if (m_pMediator->GetCasMode() == CasMediator::kCasModeInGame ||
             m_pMediator->GetCasMode() == CasMediator::kCasModeCAFEditFashion)
    {
        UIDB::UIDBSetInt("CAS_gender", SimModelTSC6::ConvertSpeciesToGenderIndex(
                                           GetMediator()->GetEditSimDescription()->GetSpecies()));
        InitializeToScreen(m_currentScreenState, CASTargetTSC6::CAS_FASHION_SCREEN);
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && m_pMediator->GetCasMode() == CasMediator::kCasModeInGame)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CASTarget::Init");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
        if (_gpAptViewer)
        {
            _gpAptViewer->AnalogOnlyNavigation(true);
        }
    }
#endif

    if (!bSkipUI)
    {
        m_nFlags.setFlag(kFlagUILoaded);
    }

    m_nFlags.setFlag(kFlagTargetReady, true);
}

bool CASTargetTSC6::IsShutdown()
{
    bool rc = false;
    if (_gd.m_pCAFTarget)
    {
        if (m_shutdownStage == 0)
        {
            m_shutdownStage += 1;
            ShutdownMediator();
            SAFE_DELETE(m_pK2YTarget);
            SAFE_RELEASE(m_pScene);
            UnloadLastScreen();
        }
        else
        {
            UIScreenManager* pUISM = _globals.m_pUIScreenManager;
            if (m_lastUnloadedScreen == UIScreenID_None || !pUISM->IsScreenManaged(m_lastUnloadedScreen))
            {
                m_lastUnloadedScreen = UIScreenID_None;
                rc = true;
            }
        }
    }
    else if (LoadingScreenStateMachine::IsFadedIn())
    {
        if (m_shutdownStage == 0)
        {
            m_shutdownStage += 1;
            ShutdownMediator();
            SAFE_DELETE(m_pK2YTarget);
            SAFE_RELEASE(m_pScene);
            UnloadLastScreen();
        }
        else
        {
            UIScreenManager* pUISM = _globals.m_pUIScreenManager;
            if (m_lastUnloadedScreen == UIScreenID_None || !pUISM->IsScreenManaged(m_lastUnloadedScreen))
            {
                m_lastUnloadedScreen = UIScreenID_None;
                rc = true;
            }
        }
    }

    return rc;
}

void CASTargetTSC6::PreloadGridIconShaders()
{
    for (int i = 0; i < kNUM_GRID_SHADERS; i++)
    {
        s_pGridIconShaders[i] = _shaderman.AddRef(kGRID_SHADERS_IDS[i], NULL, 0);
    }
}

void CASTargetTSC6::UnloadGridIconShaders()
{
    for (int i = 0; i < kNUM_GRID_SHADERS; i++)
    {
        SAFE_DEL_REF(s_pGridIconShaders[i]);
    }
}

void CASTargetTSC6::PreloadIdleAnimations()
{
    UnloadIdleAnimations();
    unsigned int nNumAnimationsPerGender = CasSimRenderer::GetNumAnimationsPerGender();
    s_pIdleAnimations = new ERAnim*[nNumAnimationsPerGender * 2];
    for (unsigned int i = 0; i < nNumAnimationsPerGender; i++)
    {
        s_pIdleAnimations[i] = _animman.AddRef(CasSimRenderer::s_nCasFemaleSimAnimations[i], NULL, 0);
    }

    for (unsigned int i = 0; i < nNumAnimationsPerGender; i++)
    {
        s_pIdleAnimations[nNumAnimationsPerGender + i] =
            _animman.AddRef(CasSimRenderer::s_nCasMaleSimAnimations[i], NULL, 0);
    }

    s_pIdleAnimCharacters = _characterman.AddRef(kCharacter_female_adult, NULL, 0);
}

void CASTargetTSC6::UnloadIdleAnimations()
{
    if (!s_pIdleAnimations)
    {
        return;
    }

    unsigned int nNumAnimationsPerGender = CasSimRenderer::GetNumAnimationsPerGender();
    unsigned int nNumAnimations = nNumAnimationsPerGender * 2;
    for (unsigned int i = 0; i < nNumAnimations; i++)
    {
        SAFE_DEL_REF(s_pIdleAnimations[i]);
    }

    SAFE_DELETE_ARR(s_pIdleAnimations);
    SAFE_DEL_REF(s_pIdleAnimCharacters);
}

void CASTargetTSC6::SetVariable(const char* szVar, const char* szValue)
{
    if (strcmp("CGR_Hit", szVar) == 0)
    {
        SetVariable_CGR_Hit(szValue);
    }
    else if (strcmp("CGR_Delete", szVar) == 0)
    {
        SetVariable_CGR_Delete(szValue);
    }
    else if (strcmp("CMU_Choice", szVar) == 0)
    {
        OnButtonSelect(szValue);
    }
    else if (strcmp("CMU_Highlight", szVar) == 0)
    {
        OnButtonChange(szValue);
    }
    else if (strcmp("CMU_RefreshCallback", szVar) == 0)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (strcmp("CMU_HideCallback", szVar) == 0) {}
    else if (strcmp("CMU_ArrowOption", szVar) == 0)
    {
        HandleArrowButton(szValue);
    }
    else if (strncmp("CMU_morphVal", szVar, 12) == 0)
    {
        SetVariable_CMU_morphVal(szVar, szValue);
    }
    else if (strcmp("CMU_sexSet", szVar) == 0)
    {
        SetVariable_CMU_sexSet(szValue);
    }
    else if (strcmp("CMU_Randomize", szVar) == 0)
    {
        SetVariable_CMU_Randomize(szValue);
    }
    else if (strcmp("K2Y_done", szVar) == 0)
    {
        RemoveKeyboard();
        RestorePreviousFlashScreen(true);
        if (strcmp("prev", szValue) != 0)
        {
            SaveName();
        }
#if defined(EA_PLATFORM_REVOLUTION)
        if (_gpAptViewer)
        {
            _gpAptViewer->AnalogOnlyNavigation(true);
        }
#endif
    }
    else if (strcmp("CHT_Accept", szVar) == 0)
    {
        SetVariable_CHT_Accept(szValue);
    }
    else if (strcmp("CAS_nav", szVar) == 0)
    {
        SetVariable_CAS_nav(szValue);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("CMU_rgKey", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szValue);
    }
    else if (strcmp("CMU_rgOffSetX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szValue));
    }
    else if (strcmp("CMU_rgOffSetY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szValue));
    }
    else if (strcmp("CMU_rgSizeX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szValue));
    }
    else if (strcmp("CMU_rgSizeY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szValue));
    }
    else if (strcmp("CMU_Rollover", szVar) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
}

void CASTargetTSC6::SetVariable_CGR_Hit(const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    int bHitOption = AtoI(szValue);
    if (bHitOption)
    {
        int option = m_pCASGridTarget->GetHighlightedOption();
        if (option == -1)
        {
            return;
        }

        m_nLastClothingItemInstanceID = m_pCASGridTarget->GetHighlightedClothingItemInstanceID();
        InventoryItems* pInventory = CasUtils::GetCASInventory();
        if (pInventory)
        {
            pInventory->GetDyesInInventory(m_nStoredDyesInInventory);
            if (m_nLastClothingItemInstanceID > 0 &&
                !GetNeighborhood()->GetEventFlag(Neighborhood::kEventFlagDyeTutorialShown) &&
                !CasUtils::UseArchetype() && GetMediator()->GetEditSimDescription())
            {
                Character::eBodyPart bodyPart = m_pCASGridTarget->GetCurrentUIFocusBodyPart();
                CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
                if (bodyPart != Character::kSIM_UNUSED_BODY_PART_TSC6 && bodyPart != Character::kINVALID_BODY_PART)
                {
                    SimBodyPart* pSimBodyPart = pSimDesc->GetBodyPart(bodyPart);
                    if (pSimBodyPart->Flags() & Sim::kBodyPartFlagDyeable)
                    {
                        unsigned char nMaxTexture = pSimBodyPart->GetNumPossibleTextureVariations();
                        if (nMaxTexture > 1)
                        {
                            GetNeighborhood()->SetEventFlag(Neighborhood::kEventFlagDyeTutorialShown, true);
                            SpawnOKDialog(_globals.GetNewUIString("cas_dye_tutorial", NULL),
                                          (const unsigned short*)L"");
                        }
                    }
                }
            }
        }

        int changeEvent = 0;
        if (m_pCASGridTarget->ConvertCurUIFocusToChangeEvent(changeEvent))
        {
            if (m_nLastClothingItemInstanceID > 0 && !CasUtils::UseArchetype())
            {
                GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)changeEvent,
                                                                 CasEventChangeCharacter::WEAR_CLOTHING_INSTANCE,
                                                                 m_nLastClothingItemInstanceID, 0, false));
            }
            else
            {
                GetMediator()->PostEvent(CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)changeEvent,
                                                                 CasEventChangeCharacter::SET,
                                                                 m_pCASGridTarget->GetHighlightedOption(), 0, false));
            }
        }

        m_nFlags.setFlag(kFlagGridOverlayOpen, false);
        SAFE_DELETE(m_pCASGridTarget);
        OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_DESIGN_SCREEN, 0);
    }
    else
    {
        m_nFlags.setFlag(kFlagGridOverlayOpen, false);
        SAFE_DELETE(m_pCASGridTarget);
        if (m_currentScreenState.screenName == CAS_FASHION_TOP_SCREEN)
        {
            RestorePreviousFlashScreen(true);
        }
        else
        {
            RefreshFlashUIScreen(m_currentScreenState);
        }
    }
}

void CASTargetTSC6::SetVariable_CGR_Delete(const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    int bHitOption = AtoI(szValue);
    if (bHitOption)
    {
        int option = m_pCASGridTarget->GetHighlightedOption();
        if (option == -1)
        {
            return;
        }

        signed short nInstanceID = m_pCASGridTarget->GetHighlightedClothingItemInstanceID();
        InventoryItems* pInventory = CasUtils::GetCASInventory();
        if (!pInventory)
        {
            return;
        }
        if (!nInstanceID)
        {
            return;
        }

        InventoryItem* pItem = pInventory->GetItemByInstanceID(nInstanceID);
        if (!pItem)
        {
            return;
        }

        ClothingItem* pClothingItem = NULL;
        if (pItem->IsClothing())
        {
            pClothingItem = (ClothingItem*)pItem;
        }

        if (pClothingItem && !pClothingItem->IsWorn())
        {
            SpawnYesNoDialog(CAS_NAV_DELETE_CLOTHING_ITEM,
                             _globals.GetNewUIString("cas_delete_clothing_item_prompt", NULL),
                             (const unsigned short*)L"", 1, NULL);
        }
    }
    else
    {
        m_nFlags.setFlag(kFlagGridOverlayOpen, false);
        SAFE_DELETE(m_pCASGridTarget);
        RefreshFlashUIScreen(m_currentScreenState);
    }
}

void CASTargetTSC6::SetVariable_CMU_morphVal(const char* szVar, const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    char buf[3];
    buf[0] = szVar[13];
    buf[1] = szVar[14];
    buf[2] = 0;
    int slider = AtoI(buf);
    CasEventMorphCharacter::eMorphRegion currMorphRegion =
        ConvertIndexToMorphRegion(m_currentScreenState.screenName, slider);

    Character::eSpecies species = Character::kSimMale;
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (pSimDesc)
    {
        species = pSimDesc->GetSpecies();
    }

    float fMorphValue = 0.0f;
    float fScale = ECLAMP(AtoF(szValue) / 100.0f, 0.0f, 1.0f);
    switch (currMorphRegion)
    {
        case CasEventMorphCharacter::SIM_EYES:
        case CasEventMorphCharacter::SIM_NOSE:
        case CasEventMorphCharacter::SIM_LIPS:
        case CasEventMorphCharacter::SIM_CHIN:
        {
            Sim::eMorphTargetRegion morphTargetParamRegion =
                MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(currMorphRegion);
            fMorphValue = MorphTargetParam::Instance()->ConvertScaleToMorphVal(fScale, species, morphTargetParamRegion);
            break;
        }
        case CasEventMorphCharacter::SIM_TORSO:
        case CasEventMorphCharacter::SIM_ARMS:
        case CasEventMorphCharacter::SIM_HEAD:
        case CasEventMorphCharacter::SIM_LEGS:
        {
            Sim::eLatticeMorphRegion latticeMorphParamRegion =
                LatticeParam::Instance()->ConvertEventRegionToLatticeParamRegion(currMorphRegion);
            fMorphValue = LatticeParam::Instance()->ConvertScaleToMorphVal(fScale, species, latticeMorphParamRegion);
            break;
        }
    }

    if (m_prevMorphRegion != currMorphRegion || m_prevMorphValuef != fMorphValue)
    {
        GetMediator()->PostEvent(CasEventMorphCharacter(currMorphRegion, fMorphValue));
        m_prevMorphRegion = currMorphRegion;
        m_prevMorphValuef = fMorphValue;
    }
}

void CASTargetTSC6::SetVariable_CMU_sexSet(const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }
    if (m_currentScreenState.screenName != CAS_GENDER_SCREEN)
    {
        return;
    }

    SetHandleInput(false);
    EString strCostumeName = CasUtils::GetArchetypeCostumeName(Sim::kCHARACTER_ARCHETYPE_RANGER);
    EString strDatasetName;
    if (strcmp("male", szValue) == 0)
    {
        strDatasetName.Format("am_%s", strCostumeName.c_str());
        ERDataset* pRes = _datasetman.AddRef(strDatasetName.c_str(), NULL, 0);
        if (pRes)
        {
            _datasetman.DelRef(pRes, EResourceManager::DISABLE_CACHING);
        }

        m_nFlags.setFlag(kFlagGenderMale, true);
        m_pMediator->PostEvent(CasEventResetCharacter(Character::kSimMale));
    }
    else
    {
        strDatasetName.Format("af_%s", strCostumeName.c_str());
        ERDataset* pRes = _datasetman.AddRef(strDatasetName.c_str(), NULL, 0);
        if (pRes)
        {
            _datasetman.DelRef(pRes, EResourceManager::DISABLE_CACHING);
        }

        m_nFlags.setFlag(kFlagGenderMale, false);
        m_pMediator->PostEvent(CasEventResetCharacter(Character::kSimFemale));
    }
}

void CASTargetTSC6::SetVariable_CMU_Randomize(const char*)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }
    if (m_currentScreenState.screenName != CAS_GENDER_SCREEN)
    {
        return;
    }
    if (!GetMediator()->GetEditSimDescription())
    {
        return;
    }

    SetHandleInput(false);
    UIAUDIO::Instance()->PlaySound(kSample_ui_randomize);

    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    Character::eSpecies species = m_nFlags[kFlagGenderMale] ? Character::kSimMale : Character::kSimFemale;
    pSimDesc->Randomize(species, true, false);
    GetMediator()->PostEvent(CasEventInitCharacter(*pSimDesc, true, 0, false));
}

void CASTargetTSC6::SetVariable_CHT_Accept(const char*)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }
    if (!m_pCASArchetypeTarget)
    {
        return;
    }

    UIAUDIO::Instance()->PlaySound(kSample_ui_cas_accept);
    ChangeToSelectedArchetype();
}

void CASTargetTSC6::SetVariable_CAS_nav(const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    if (m_pCASPersonalTarget)
    {
        if (m_pCASPersonalTarget->IsTargetInPersonalityMode())
        {
            if (strcmp("prev", szValue) == 0)
            {
                SAFE_DELETE(m_pCASPersonalTarget);
                RefreshCurrentScreen();
                return;
            }

            bool bNavResult;
            unsigned int nTotalPersVal = 0;
            for (signed char i = 0; i < kNumPersonalityTraits; i++)
            {
                nTotalPersVal += m_pCASPersonalTarget->GetSavedPersVal(i);
            }

            if (nTotalPersVal == kCASRequiredPersonalityPoints && GetMediator()->GetEditSimDescription())
            {
                CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
                for (signed char i = 0; i < kNumPersonalityTraits; i++)
                {
                    pSimDesc->PersonalityValue((PersonalityEnum)i) = m_pCASPersonalTarget->GetSavedPersVal(i);
                }

                bNavResult = true;
            }
            else if (nTotalPersVal < kCASRequiredPersonalityPoints)
            {
                SpawnOKDialog(_globals.GetNewUIString("cas_personality_pts_prompt", NULL), (const unsigned short*)L"");
                bNavResult = false;
            }
            else
            {
                bNavResult = false;
            }

            if (!bNavResult)
            {
                return;
            }

            m_pMediator->PostEvent(CasEventStoreCharacter());
            SAFE_DELETE(m_pCASPersonalTarget);
            RefreshCurrentScreen();
        }
        else
        {
            m_pMediator->PostEvent(CasEventStoreCharacter());
            SAFE_DELETE(m_pCASPersonalTarget);
            RefreshCurrentScreen();
        }
    }
    else if (m_pCASArchetypeTarget)
    {
        SAFE_DELETE(m_pCASArchetypeTarget);
        OverlayNewFlashScreenHidePrevious(CASTargetTSC6::CAS_GENDER_SCREEN, 0);
        RefreshCurrentScreen();
    }
}

void CASTargetTSC6::OnButtonSelect(const char* szParams)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    int button_number = AtoI(szParams);
    CASTargetTSC6::eCASMenuButtons button_selected = (CASTargetTSC6::eCASMenuButtons)button_number;
    switch (m_currentScreenState.screenName)
    {
        case CAS_GENDER_SCREEN:
            OnButtonSelect_GenderScreen(button_selected);
            break;
        case CAS_MAIN_SCREEN:
            OnButtonSelect_MainScreen(button_selected);
            break;
        case CAS_BODY_SCREEN:
            OnButtonSelect_BodyScreen(button_selected);
            break;
        case CAS_BODY_MORPH_BODY_SCREEN:
            OnButtonSelect_BodyMorphBodyScreen(button_selected);
            break;
        case CAS_BODY_MORPH_HEAD_SCREEN:
            OnButtonSelect_BodyMorphHeadScreen(button_selected);
            break;
        case CAS_FASHION_SCREEN:
            OnButtonSelect_FashionScreen(button_selected);
            break;
        case CAS_FASHION_HEAD_SCREEN:
            OnButtonSelect_FashionHeadScreen(button_selected);
            break;
        case CAS_FASHION_TOP_SCREEN:
            OnButtonSelect_FashionTopScreen(button_selected);
            break;
        case CAS_FASHION_BOTTOM_SCREEN:
            OnButtonSelect_FashionBottomScreen(button_selected);
            break;
        case CAS_FASHION_ACCESSORIES_SCREEN:
            OnButtonSelect_FashionAccessoriesScreen(button_selected);
            break;
        case CAS_FASHION_DESIGN_SCREEN:
            OnButtonSelect_FashionDesignScreen(button_selected);
            break;
        case CAS_ARCHETYPE_SCREEN:
            break;
        default:
            break;
    }

    BroadcastNewFocus();
}

void CASTargetTSC6::OnButtonSelect_GenderScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_GENDER_CUSTOMIZE:
            OverlayArchetypeScreen();
            break;

        case CAS_BUTTON_BACK:
        default:
            if (_globals.Cheats.m_casEnableSimNpcEditing || _globals.Cheats.m_casEnableIconEditing)
            {
                SpawnYesNoDialog(CAS_NAV_BACK_EXIT, _globals.GetNewUIString("cas_genetics_exit_prompt", NULL),
                                 (const unsigned short*)L"", 1, NULL);
            }
            else
            {
                BackoutAndShutdown(false);
            }
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_MainScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_MAIN_BODY:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_BODY_SCREEN, 0);
            break;
        case CAS_BUTTON_MAIN_FASHION:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_SCREEN, 0);
            break;
        case CAS_BUTTON_MAIN_PERSONALITY:
            OverlayPersonalScreen(true);
            break;
        case CAS_BUTTON_MAIN_NAME:
            OverlayNewFlashScreenHidePrevious(CASTargetTSC6::CAS_NAME_SCREEN, 0);
            LaunchKeyboard();
            break;
        case CAS_BUTTON_MAIN_DONE:
            UIDB::UIDBSetString("FamilyName", UIDB::UIDBGetString("Player1LastName"));
            BackoutAndShutdown(true);
            break;

        case CAS_BUTTON_BACK:
        default:
            if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFEditSim)
            {
                BackoutAndShutdown(false);
            }
            else if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFNewSim)
            {
                OverlayArchetypeScreen();
                RestorePreviousFlashScreen(true);
            }
            else
            {
                RestorePreviousFlashScreen(true);
            }
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_BODY_MORPHBODY:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_BODY_MORPH_BODY_SCREEN, 0);
            break;
        case CAS_BUTTON_BODY_MORPHHEAD:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_BODY_MORPH_HEAD_SCREEN, 0);
            break;
        case CAS_BUTTON_BODY_HAIR:
            OverlayGridScreenHideCurrentScreen();
            break;
        case CAS_BUTTON_BODY_SKINTONE:
        case CAS_BUTTON_BODY_BODYTYPE:
            break;
        case CAS_BUTTON_BACK:
        case CAS_BUTTON_BODY_DONE:
        default:
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyMorphBodyScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_BACK:
            m_pMediator->PostEvent(CasEventResetCharacter((*m_pCharState)->GetSimDescription()->GetSpecies()));
            RestorePreviousFlashScreen(true);
            break;
        case CAS_BUTTON_MORPHBODY_DONE:
        default:
            m_pMediator->PostEvent(CasEventStoreCharacter());
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_BodyMorphHeadScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_BACK:
            m_pMediator->GetSimRenderer()
                ->GetSimModel()
                ->GetSimModelPart(Character::kSIM_HEAD_TSC6)
                ->SetModelFlag(SimModelPart::kModelFlagModified, true);
            m_pMediator->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_NONE));
            m_pMediator->PostEvent(CasEventResetCharacter((*m_pCharState)->GetSimDescription()->GetSpecies()));
            BroadcastNewFocus();
            RestorePreviousFlashScreen(true);
            break;

        case CAS_BUTTON_MORPHHEAD_DONE:
        default:
            m_pMediator->PostEvent(CasEventStoreCharacter());
            m_pMediator->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_NONE));
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_FASHION_HEAD:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_HEAD_SCREEN, 0);
            break;
        case CAS_BUTTON_FASHION_TOPS:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_TOP_SCREEN, 0);
            OnButtonSelect_FashionTopScreen(CASTargetTSC6::CAS_BUTTON_FASHION_TOP_UNDERSHIRTS);
            break;
        case CAS_BUTTON_FASHION_BOTTOMS_SHOES:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_BOTTOM_SCREEN, 0);
            break;
        case CAS_BUTTON_FASHION_ACCESSORIES:
            OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_ACCESSORIES_SCREEN, 0);
            break;

        case CAS_BUTTON_FASHION_DONE:
            if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFEditFashion)
            {
                BackoutAndShutdown(true);
            }
            else if (GetMediator()->GetCasMode() == CasMediator::kCasModeInGame)
            {
                SpawnYesNoDialog(CAS_NAV_EDIT_EXIT, _globals.GetNewUIString("cas_genetics_exit_prompt", NULL),
                                 (const unsigned short*)L"", 1, NULL);
            }
            else
            {
                RestorePreviousFlashScreen(true);
            }
            break;

        case CAS_BUTTON_BACK:
        default:
            if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFEditFashion)
            {
                BackoutAndShutdown(false);
            }
            else if (GetMediator()->GetCasMode() == CasMediator::kCasModeInGame)
            {
                SpawnYesNoDialog(CAS_NAV_FASHION_BACK_EXIT, _globals.GetNewUIString("cas_genetics_exit_prompt", NULL),
                                 (const unsigned short*)L"", 1, NULL);
            }
            else
            {
                RestorePreviousFlashScreen(true);
            }
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionHeadScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (GetMediator()->GetCasMode())
    {
        case CasMediator::kCasModeInGame:
        case CasMediator::kCasModeCAFEditFashion:
            switch (button_selected)
            {
                case CAS_BUTTON_FASHION_HEAD_HAIR:
                case CAS_BUTTON_FASHION_HEAD_HATS:
                case CAS_BUTTON_FASHION_HEAD_GLASSES:
                case CAS_BUTTON_FASHION_HEAD_FACIALTATTOO:
                    OverlayGridScreenHideCurrentScreen();
                    break;

                case CAS_BUTTON_FASHION_HEAD_FACIALFEATURE:
                    if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                    {
                        OverlayGridScreenHideCurrentScreen();
                    }
                    else
                    {
                        RestorePreviousFlashScreen(true);
                    }
                    break;

                case CAS_BUTTON_BACK:
                case CAS_BUTTON_FASHION_HEAD_DONE:
                default:
                    RestorePreviousFlashScreen(true);
                    break;
            }
            break;

        default:
            switch (button_selected)
            {
                case CAS_BUTTON_FASHION_HEAD:
                case CAS_BUTTON_FASHION_HEAD_HATS:
                case CAS_BUTTON_FASHION_HEAD_GLASSES:
                    OverlayGridScreenHideCurrentScreen();
                    break;

                case CAS_BUTTON_FASHION_HEAD_FACIALTATTOO:
                    if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                    {
                        OverlayGridScreenHideCurrentScreen();
                    }
                    else
                    {
                        RestorePreviousFlashScreen(true);
                    }
                    break;

                case CAS_BUTTON_BACK:
                case CAS_BUTTON_FASHION_HEAD_FACIALFEATURE:
                case CAS_BUTTON_FASHION_HEAD_DONE:
                default:
                    RestorePreviousFlashScreen(true);
                    break;
            }
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionTopScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_FASHION_TOP_UNDERSHIRTS:
            OverlayGridScreenHideCurrentScreen();
            break;
        case CAS_BUTTON_BACK:
        case CAS_BUTTON_FASHION_TOP_DONE:
        default:
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionBottomScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_FASHION_BOTTOM_PANTS_SKIRTS:
        case CAS_BUTTON_FASHION_BOTTOM_SHOES:
            OverlayGridScreenHideCurrentScreen();
            break;
        case CAS_BUTTON_BACK:
        case CAS_BUTTON_FASHION_BOTTOM_DONE:
        default:
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionAccessoriesScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_FASHION_ACCESSORIES_ARM:
        case CAS_BUTTON_FASHION_ACCESSORIES_WAIST:
        case CAS_BUTTON_FASHION_ACCESSORIES_JEWELRY:
            OverlayGridScreenHideCurrentScreen();
            break;
        case CAS_BUTTON_BACK:
        case CAS_BUTTON_FASHION_ACCESSORIES_DONE:
        default:
            RestorePreviousFlashScreen(true);
            break;
    }
}

void CASTargetTSC6::OnButtonSelect_FashionDesignScreen(CASTargetTSC6::eCASMenuButtons button_selected)
{
    switch (button_selected)
    {
        case CAS_BUTTON_BACK:
        {
            m_pMediator->PostEvent(CasEventResetCharacter((*m_pCharState)->GetSimDescription()->GetSpecies()));

            InventoryItems* pInventory = CasUtils::GetCASInventory();
            if (pInventory)
            {
                signed short nCurrentDyesInInventory[Sim::kDYE_COLOR_COUNT];
                pInventory->GetDyesInInventory(nCurrentDyesInInventory);
                for (signed short color = 1; color < Sim::kDYE_COLOR_COUNT; color++)
                {
                    signed short nDiff = nCurrentDyesInInventory[color] - m_nStoredDyesInInventory[color];
                    if (nDiff > 0)
                    {
                        pInventory->RemoveTokenItem(pInventory->GetDyeTokenID((Sim::eDyeColor)color), nDiff);
                    }
                    else if (nDiff < 0)
                    {
                        pInventory->AddTokenItem(pInventory->GetDyeTokenID((Sim::eDyeColor)color), -nDiff);
                    }
                }
            }

            RestorePreviousFlashScreen(false);
            OverlayGridScreenHideCurrentScreen();
            break;
        }

        default:
            if (m_currentScreenState.fashionDesignButtons[button_selected] == CAS_BUTTON_CFC_DONE)
            {
                GetMediator()->PostEvent(CasEventStoreCharacter());
                RestorePreviousFlashScreen(true);
                if (m_currentScreenState.screenName == CAS_FASHION_TOP_SCREEN)
                {
                    RestorePreviousFlashScreen(true);
                }
            }
            break;
    }
}

void CASTargetTSC6::OnButtonChange(const char* szParams)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (m_nFlags[kFlagGridOverlayOpen])
    {
        return;
    }
#endif

    int button_number = AtoI(szParams);
    if (m_currentScreenState.screenName == CAS_BODY_MORPH_HEAD_SCREEN)
    {
        switch (button_number)
        {
            case CAS_BUTTON_MORPHHEAD_HEAD:
                GetMediator()->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_HEAD));
                break;
            case CAS_BUTTON_MORPHHEAD_EYES:
                GetMediator()->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_EYES));
                break;
            case CAS_BUTTON_MORPHHEAD_NOSE:
                GetMediator()->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_NOSE));
                break;
            case CAS_BUTTON_MORPHHEAD_MOUTH:
                GetMediator()->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_LIPS));
                break;
            case CAS_BUTTON_MORPHHEAD_JAW:
                GetMediator()->PostEvent(CasEventSetMorphRegion(CasEventMorphCharacter::SIM_CHIN));
                break;
        }
    }

    m_currentScreenState.highlightedButton = button_number;
    BroadcastNewFocus();
}

void CASTargetTSC6::HandleArrowButton(const char* szValue)
{
    if (!m_nFlags[kFlagHandleInput])
    {
        return;
    }

    int option = AtoI(szValue);
    if (option == 1)
    {
        m_nArrowDirection = 1;
    }
    else
    {
        m_nArrowDirection = -1;
    }

    switch (m_currentScreenState.screenName)
    {
        case CAS_GENDER_SCREEN:
        case CAS_MAIN_SCREEN:
        case CAS_BODY_SCREEN:
            switch (m_currentScreenState.highlightedButton)
            {
                case CAS_BUTTON_BODY_SKINTONE:
                    if (option != 0)
                    {
                        GetMediator()->PostEvent(CasEventChangeCharacter(CasEventChangeCharacter::SKIN_COLOR,
                                                                         CasEventChangeCharacter::NEXT, 0, 0, false));
                    }
                    else
                    {
                        GetMediator()->PostEvent(CasEventChangeCharacter(
                            CasEventChangeCharacter::SKIN_COLOR, CasEventChangeCharacter::PREVIOUS, 0, 0, false));
                    }
                    break;

                case CAS_BUTTON_BODY_BODYTYPE:
                    if (option != 0)
                    {
                        GetMediator()->PostEvent(CasEventChangeCharacter(CasEventChangeCharacter::BODY_TYPE,
                                                                         CasEventChangeCharacter::NEXT, 0, 0, false));
                    }
                    else
                    {
                        GetMediator()->PostEvent(CasEventChangeCharacter(
                            CasEventChangeCharacter::BODY_TYPE, CasEventChangeCharacter::PREVIOUS, 0, 0, false));
                    }
                    break;

                case CAS_BUTTON_BODY_MORPHBODY:
                    break;
                default:
                    break;
            }

            m_pMediator->PostEvent(CasEventStoreCharacter());
            break;

        case CAS_FASHION_DESIGN_SCREEN:
        {
            int changeEvent = 0;
            CASTargetTSC6::eCASMenuButtons button =
                m_currentScreenState.fashionDesignButtons[m_currentScreenState.highlightedButton];
            if (ConvertPartUIFocusOptionToChangeEvent(GetCurrentUIFocus(m_UIScreenStack.top()), button, changeEvent))
            {
                if (option != 0)
                {
                    GetMediator()->PostEvent(
                        CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)changeEvent,
                                                CasEventChangeCharacter::NEXT, 0, 0, false));
                }
                else
                {
                    GetMediator()->PostEvent(
                        CasEventChangeCharacter((CasEventChangeCharacter::CharacterPart)changeEvent,
                                                CasEventChangeCharacter::PREVIOUS, 0, 0, false));
                }
            }
            break;
        }

        case CAS_ASPIRATION_SCREEN:
        case CAS_PERSONALITY_SCREEN:
        case CAS_NAME_SCREEN:
        case CAS_ARCHETYPE_SCREEN:
            break;
        default:
            break;
    }
}

char* CASTargetTSC6::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kCAS_UI_STRING_SIZE);
    *retStr = 0;

    if (!strcmp("CMU_exists", szVar) || !strcmp("CAS_exists", szVar) || !strcmp("CGR_exists", szVar))
    {
        if (m_nFlags[kFlagUILoaded])
        {
            strcpy(retStr, "loaded");
        }
    }
    else if (!strcmp("CAS_AllowInput", szVar))
    {
        strcpy(retStr, m_nFlags[kFlagHandleInput] ? "1" : "0");
    }
    else if (!strcmp("CMU_init_choices", szVar))
    {
        strcpy(retStr, m_currentScreenState.buttonStr);
    }
    else if (!strcmp("CGR_deleteEnabled", szVar))
    {
        strcpy(retStr, "0");
        bool bUseArchetype = CasUtils::UseArchetype();
        if (!bUseArchetype && m_pCASGridTarget)
        {
            bool bIsDeletable = m_pCASGridTarget->GetIsHighlightedOptionDeletable();
            if (bIsDeletable)
            {
                signed short nInstanceID = m_pCASGridTarget->GetHighlightedClothingItemInstanceID();
                InventoryItems* pInventory = CasUtils::GetCASInventory();
                if (pInventory && nInstanceID)
                {
                    InventoryItem* pItem = pInventory->GetItemByInstanceID(nInstanceID);
                    if (pItem && pItem->IsClothing())
                    {
                        ClothingItem* pClothingItem = static_cast<ClothingItem*>(pItem);
                        if (pClothingItem && !pClothingItem->IsWorn())
                        {
                            strcpy(retStr, "1");
                        }
                    }
                }
            }
        }
    }
    else if (!strcmp("CMU_hideOnInit", szVar))
    {
        strcpy(retStr, "0");
    }
    else if (!strcmp("CMU_genderMale", szVar))
    {
        if (m_nFlags[kFlagGenderMale])
        {
            strcpy(retStr, "1");
        }
        else
        {
            strcpy(retStr, "0");
        }
    }
    else if (!strncmp("CMU_iniMorph", szVar, 12))
    {
        Snprintf(retStr, kCAS_UI_STRING_SIZE, "%f", 100.0f * GetVariable_CMU_iniMorph(szVar));
    }
    else if (!strncmp("CAS_GetDyeCount", szVar, 15))
    {
        InventoryItems* pInventory = CasUtils::GetCASInventory();
        if (pInventory)
        {
            signed short nCurrentDyesInInventory[Sim::kDYE_COLOR_COUNT];
            pInventory->GetDyesInInventory(nCurrentDyesInInventory);
            Sprintf(retStr, "%hi,%hi,%hi,%hi,%hi,%hi,%hi,%hi", nCurrentDyesInInventory[1], nCurrentDyesInInventory[2],
                    nCurrentDyesInInventory[3], nCurrentDyesInInventory[4], nCurrentDyesInInventory[5],
                    nCurrentDyesInInventory[6], nCurrentDyesInInventory[7], nCurrentDyesInInventory[8]);
        }
        else
        {
            Snprintf(retStr, kCAS_UI_STRING_SIZE, "%s", "?,?,?,?,?,?,?,?");
        }
    }

    E_ASSERT(strlen(retStr) < kCAS_UI_STRING_SIZE);
    return retStr;
}

float CASTargetTSC6::GetVariable_CMU_iniMorph(const char* szVar)
{
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (!pSimDesc)
    {
        return 0.0f;
    }

    char buf[3];
    buf[0] = szVar[13];
    buf[1] = szVar[14];
    buf[2] = 0;
    int slider = AtoI(buf);
    CasEventMorphCharacter::eMorphRegion currMorphRegion =
        ConvertIndexToMorphRegion(m_currentScreenState.screenName, slider);

    float fScale = 0.0f;
    Character::eSpecies species = pSimDesc->GetSpecies();
    switch (currMorphRegion)
    {
        case CasEventMorphCharacter::SIM_TORSO:
        case CasEventMorphCharacter::SIM_ARMS:
        case CasEventMorphCharacter::SIM_HEAD:
        case CasEventMorphCharacter::SIM_LEGS:
        {
            Sim::eLatticeMorphRegion latticeMorphParamRegion =
                LatticeParam::Instance()->ConvertEventRegionToLatticeParamRegion(currMorphRegion);
            fScale = LatticeParam::Instance()->ConvertMorphValToScale(
                pSimDesc->GetLatticeMorphValue(latticeMorphParamRegion), species, latticeMorphParamRegion);
            break;
        }
        case CasEventMorphCharacter::SIM_EYES:
        case CasEventMorphCharacter::SIM_NOSE:
        case CasEventMorphCharacter::SIM_LIPS:
        case CasEventMorphCharacter::SIM_CHIN:
        {
            Sim::eMorphTargetRegion morphTargetParamRegion =
                MorphTargetParam::Instance()->ConvertEventRegionToMorphTargetParamRegion(currMorphRegion);
            fScale = MorphTargetParam::Instance()->ConvertMorphValToScale(
                pSimDesc->GetMorphTargetValue(morphTargetParamRegion), species, morphTargetParamRegion);
            break;
        }
    }

    return fScale;
}

unsigned short* CASTargetTSC6::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kCASLocalizableStringSize * sizeof(*wideStr));
    *wideStr = 0;

    switch (m_currentScreenState.screenName)
    {
        case CAS_GENDER_SCREEN:
            GetLocalizable_GenderScreen(szVar, wideStr);
            break;
        case CAS_MAIN_SCREEN:
            GetLocalizable_MainScreen(szVar, wideStr);
            break;
        case CAS_BODY_SCREEN:
            GetLocalizable_BodyScreen(szVar, wideStr);
            break;
        case CAS_BODY_MORPH_BODY_SCREEN:
            GetLocalizable_BodyMorphBodyScreen(szVar, wideStr);
            break;
        case CAS_BODY_MORPH_HEAD_SCREEN:
            GetLocalizable_BodyMorphHeadScreen(szVar, wideStr);
            break;
        case CAS_FASHION_SCREEN:
            GetLocalizable_FashionScreen(szVar, wideStr);
            break;
        case CAS_FASHION_HEAD_SCREEN:
            GetLocalizable_FashionHeadScreen(szVar, wideStr);
            break;
        case CAS_FASHION_TOP_SCREEN:
            GetLocalizable_FashionTopScreen(szVar, wideStr);
            break;
        case CAS_FASHION_BOTTOM_SCREEN:
            GetLocalizable_FashionBottomScreen(szVar, wideStr);
            break;
        case CAS_FASHION_ACCESSORIES_SCREEN:
            GetLocalizable_FashionAccessoriesScreen(szVar, wideStr);
            break;
        case CAS_FASHION_DESIGN_SCREEN:
            GetLocalizable_FashionDesignScreen(szVar, wideStr);
            break;
        case CAS_BODY_FACIALFEATURE_SCREEN:
        case CAS_ASPIRATION_SCREEN:
        case CAS_PERSONALITY_SCREEN:
        case CAS_NAME_SCREEN:
        case CAS_ARCHETYPE_SCREEN:
            break;
    }

    E_ASSERT(ewcslen(wideStr) < kCASLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kCASLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void CASTargetTSC6::GetLocalizable_GenderScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title", NULL));
        Install2DObject("CMU_titleIcon", kShader_cas_main_icon, 0);
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_personal_gender", NULL));
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_sim_randomize", NULL));
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_sim_customize", NULL));
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_exit", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_MainScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFEditSim)
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_main_edit", NULL));
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_main", NULL));
        }

        Install2DObject("CMU_titleIcon", kShader_cas_main_icon, 0);
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_body, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_fashion", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_fashion, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_personality", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_personality, 0);
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_name", NULL));
        Install2DObject("CMU_buttonIcon03", kShader_name, 0);
    }
    else if (strcmp("CMU_button_04", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("Accept", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_BodyScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        if (m_pCASGridTarget)
        {
            m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_body", NULL));
            Install2DObject("CMU_titleIcon", kShader_body_title, 0);
        }
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_personal_skin", NULL));
    }
    else if (strcmp("CMU_arrNum_00", szVar) == 0)
    {
        char buf[10];
        CasSimDescription* pSimDesc = (*m_pCharState)->GetSimDescription();
        if (pSimDesc)
        {
            Sprintf(buf, "%d/%d", pSimDesc->GetSkinColor() + 1, CasSimDescription::kNumSkinColors);
            UTF8ToUCS2(buf, strlen(buf) + 1, wideStr);
        }
        else
        {
            Sprintf(buf, "1/1");
            UTF8ToUCS2(buf, strlen(buf) + 1, wideStr);
        }
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_select_body", NULL));
    }
    else if (strcmp("CMU_arrNum_01", szVar) == 0)
    {
        char buf[10];
        CasSimDescription* pSimDesc = (*m_pCharState)->GetSimDescription();
        if (pSimDesc)
        {
            Sprintf(buf, "%d/%d", pSimDesc->GetBodyType() + 1, Sim::kNUM_BODYTYPES_CHOOSEABLE);
            UTF8ToUCS2(buf, strlen(buf) + 1, wideStr);
        }
        else
        {
            Sprintf(buf, "1/1");
            UTF8ToUCS2(buf, strlen(buf) + 1, wideStr);
        }
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_bodymorph", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_morph_body, 0);
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_headmorph", NULL));
        Install2DObject("CMU_buttonIcon03", kShader_main_morph_head, 0);
    }
    else if (strcmp("CMU_button_04", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_hair", NULL));
        Install2DObject("CMU_buttonIcon04", kShader_hair, 0);
    }
    else if (strcmp("CMU_button_05", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_BodyMorphBodyScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_bodymorph", NULL));
        Install2DObject("CMU_titleIcon", kShader_morph_body, 0);
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_torso", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_morph_torso, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_arms", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_morph_arms, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_legs", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_morph_legs, 0);
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_BodyMorphHeadScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_headmorph", NULL));
        Install2DObject("CMU_titleIcon", kShader_main_morph_head, 0);
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_head", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_head, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_eyes", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_eyes, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        Install2DObject("CMU_buttonIcon03", kShader_mouth, 0);
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_nose", NULL));
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_mouth", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_nose, 0);
    }
    else if (strcmp("CMU_button_04", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_jaw", NULL));
        Install2DObject("CMU_buttonIcon04", kShader_jaws, 0);
    }
    else if (strcmp("CMU_button_05", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_FashionScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_fashion", NULL));
        Install2DObject("CMU_titleIcon", kShader_fashion_title, 0);
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_head_head", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_fashion_head, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_tops", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_undershirts, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_bottoms", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_pants_skirts, 0);
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_accessories", NULL));
        Install2DObject("CMU_buttonIcon03", kShader_accessories, 0);
    }
    else if (strcmp("CMU_button_04", szVar) == 0)
    {
        switch (GetMediator()->GetCasMode())
        {
            case CasMediator::kCasModeInGame:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_return_to_game", NULL));
                break;
            case CasMediator::kCasModeNewGame:
            default:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
                break;
        }
    }
}

void CASTargetTSC6::GetLocalizable_FashionHeadScreen(const char* szVar, unsigned short* wideStr)
{
    switch (GetMediator()->GetCasMode())
    {
        case CasMediator::kCasModeInGame:
        case CasMediator::kCasModeCAFEditFashion:
            if (strcmp("CMU_title", szVar) == 0)
            {
                if (m_pCASGridTarget)
                {
                    m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_title_head_acc", NULL));
                    Install2DObject("CMU_titleIcon", kShader_fashion_head, 0);
                }
            }
            else if (strcmp("CMU_button_00", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_head_hair", NULL));
                Install2DObject("CMU_buttonIcon00", kShader_hair, 0);
            }
            else if (strcmp("CMU_button_01", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_hat", NULL));
                Install2DObject("CMU_buttonIcon01", kShader_hats, 0);
            }
            else if (strcmp("CMU_button_02", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_glasses", NULL));
                Install2DObject("CMU_buttonIcon02", kShader_glasses, 0);
            }
            else if (strcmp("CMU_button_03", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_male_facial_tattoos", NULL));
                Install2DObject("CMU_buttonIcon03", kShader_tattoo_face, 0);
            }
            else if (strcmp("CMU_button_04", szVar) == 0)
            {
                if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_moustache", NULL));
                    Install2DObject("CMU_buttonIcon04", kShader_facial_hair, 0);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
                }
            }
            else if (strcmp("CMU_button_05", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
            }
            break;

        default:
            if (strcmp("CMU_title", szVar) == 0)
            {
                if (m_pCASGridTarget)
                {
                    m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_title_head_acc", NULL));
                    Install2DObject("CMU_titleIcon", kShader_fashion_head, 0);
                }
            }
            else if (strcmp("CMU_button_00", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_hat", NULL));
                Install2DObject("CMU_buttonIcon00", kShader_hats, 0);
            }
            else if (strcmp("CMU_button_01", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_body_glasses", NULL));
                Install2DObject("CMU_buttonIcon01", kShader_glasses, 0);
            }
            else if (strcmp("CMU_button_02", szVar) == 0)
            {
                if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_male_facial_tattoos", NULL));
                    Install2DObject("CMU_buttonIcon02", kShader_tattoo_face, 0);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_makeup", NULL));
                    Install2DObject("CMU_buttonIcon02", kShader_makeup, 0);
                }
            }
            else if (strcmp("CMU_button_03", szVar) == 0)
            {
                if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_body_moustache", NULL));
                    Install2DObject("CMU_buttonIcon03", kShader_facial_hair, 0);
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
                }
            }
            else if (strcmp("CMU_button_04", szVar) == 0)
            {
                ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
            }
            break;
    }
}

void CASTargetTSC6::GetLocalizable_FashionTopScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        if (m_pCASGridTarget)
        {
            m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_title_torso", NULL));
            Install2DObject("CMU_titleIcon", kShader_undershirts, 0);
        }
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_tops_under", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_undershirts, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_FashionBottomScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        if (m_pCASGridTarget)
        {
            m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_title_bottoms", NULL));
            Install2DObject("CMU_titleIcon", kShader_pants_skirts, 0);
        }
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_body_pants", NULL));
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_body_pants_skirts", NULL));
        }

        Install2DObject("CMU_buttonIcon00", kShader_pants_skirts, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_shoes", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_shoes, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_FashionAccessoriesScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        if (m_pCASGridTarget)
        {
            m_pCASGridTarget->SubGetLocalizable(szVar, wideStr, kCASLocalizableStringSize);
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("cas_title_accessories", NULL));
            Install2DObject("CMU_titleIcon", kShader_accessories, 0);
        }
    }
    else if (strcmp("CMU_button_00", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_acc_arm", NULL));
        Install2DObject("CMU_buttonIcon00", kShader_arm_accessories, 0);
    }
    else if (strcmp("CMU_button_01", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_acc_waist", NULL));
        Install2DObject("CMU_buttonIcon01", kShader_waist_accessories, 0);
    }
    else if (strcmp("CMU_button_02", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_body_jewelry", NULL));
        Install2DObject("CMU_buttonIcon02", kShader_accessories, 0);
    }
    else if (strcmp("CMU_button_03", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_done", NULL));
    }
}

void CASTargetTSC6::GetLocalizable_FashionDesignScreen(const char* szVar, unsigned short* wideStr)
{
    if (strcmp("CMU_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("cas_title_fashion_design", NULL));
    }
    else if (strncmp("CMU_button_", szVar, 11) == 0)
    {
        char buf[3];
        buf[0] = szVar[11];
        buf[1] = szVar[12];
        buf[2] = 0;
        int buttonIndex = AtoI(buf);

        eCASMenuButtons actualButton = m_currentScreenState.fashionDesignButtons[buttonIndex];
        switch (actualButton)
        {
            case CAS_BUTTON_CFC_TORSO:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_torso", NULL));
                break;
            case CAS_BUTTON_CFC_SLEEVES:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_sleeves", NULL));
                break;
            case CAS_BUTTON_CFC_COLLAR:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_collar", NULL));
                break;
            case CAS_BUTTON_CFC_STYLE:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_style", NULL));
                break;
            case CAS_BUTTON_CFC_COLOR:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_color", NULL));
                break;
            case CAS_BUTTON_CFC_MATERIAL:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_material", NULL));
                break;
            case CAS_BUTTON_CFC_ACCESSORY:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_acc", NULL));
                break;
            case CAS_BUTTON_CFC_DONE:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_custo_wear", NULL));
                break;
        }
    }
    else if (strncmp("CMU_arrNum", szVar, 10) == 0)
    {
        char buf[8];
        buf[0] = szVar[11];
        buf[1] = szVar[12];
        buf[2] = 0;
        int buttonIndex = AtoI(buf);

        eCASMenuButtons actualButton = m_currentScreenState.fashionDesignButtons[buttonIndex];
        char outputStr[kCAS_UI_STRING_SIZE];
        PrintCurrentAndMaxOptionString(outputStr, GetCurrentUIFocus(m_UIScreenStack.top()), actualButton);
        UTF8ToUCS2(outputStr, strlen(outputStr) + 1, wideStr);
        wideStr[strlen(outputStr)] = 0;
    }
}

void CASTargetTSC6::InstallCMUFlashCommands()
{
    InstallGetVariableCommand("CMU_exists");
    InstallGetVariableCommand("CAS_exists");
    InstallGetVariableCommand("CGR_exists");
    InstallGetVariableCommand("CMU_init_choices");
    InstallGetVariableCommand("CGR_deleteEnabled");
    InstallGetVariableCommand("CMU_iniMorph_00");
    InstallGetVariableCommand("CMU_iniMorph_01");
    InstallGetVariableCommand("CMU_iniMorph_02");
    InstallGetVariableCommand("CMU_iniMorph_03");
    InstallGetVariableCommand("CMU_iniMorph_04");
    InstallGetVariableCommand("CMU_hideOnInit");
    InstallGetVariableCommand("CMU_genderMale");
    InstallGetVariableCommand("CAS_GetDyeCount");
    InstallGetVariableCommand("CAS_AllowInput");

    InstallSetVariableCommand("CGR_Hit");
    InstallSetVariableCommand("CGR_Delete");
    InstallSetVariableCommand("CMU_SQUARE_BUTTON");
    InstallSetVariableCommand("CMU_Choice");
    InstallSetVariableCommand("CMU_Highlight");
    InstallSetVariableCommand("CMU_ArrowOption");
    InstallSetVariableCommand("CMU_RefreshCallback");
    InstallSetVariableCommand("CMU_HideCallback");
    InstallSetVariableCommand("CAS_nav");
    InstallSetVariableCommand("CMU_morphVal_00");
    InstallSetVariableCommand("CMU_morphVal_01");
    InstallSetVariableCommand("CMU_morphVal_02");
    InstallSetVariableCommand("CMU_morphVal_03");
    InstallSetVariableCommand("CMU_morphVal_04");
    InstallSetVariableCommand("CMU_sexSet");
    InstallSetVariableCommand("CMU_Randomize");
    InstallSetVariableCommand("CHT_Accept");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("CMU_rgKey");
    InstallSetVariableCommand("CMU_rgOffSetX");
    InstallSetVariableCommand("CMU_rgOffSetY");
    InstallSetVariableCommand("CMU_rgSizeX");
    InstallSetVariableCommand("CMU_rgSizeY");
    InstallSetVariableCommand("CMU_Rollover");
#endif

    InstallGetLocalizableCommand("CMU_title");
    InstallGetLocalizableCommand("CMU_button_00");
    InstallGetLocalizableCommand("CMU_button_01");
    InstallGetLocalizableCommand("CMU_button_02");
    InstallGetLocalizableCommand("CMU_button_03");
    InstallGetLocalizableCommand("CMU_button_04");
    InstallGetLocalizableCommand("CMU_button_05");
    InstallGetLocalizableCommand("CMU_button_06");
    InstallGetLocalizableCommand("CMU_button_07");
    InstallGetLocalizableCommand("CMU_arrNum_00");
    InstallGetLocalizableCommand("CMU_arrNum_01");
    InstallGetLocalizableCommand("CMU_arrNum_02");
    InstallGetLocalizableCommand("CMU_arrNum_03");
    InstallGetLocalizableCommand("CMU_arrNum_04");

    InstallAudio("CAS_SndShow", kSample_ui_cas_open);
    InstallAudio("CAS_SndHide", kSample_ui_cas_close);
    InstallAudio("CAS_SndBrowse", kSample_ui_cas_browse);
    InstallAudio("CAS_SndHit", kSample_ui_cas_accept);
    InstallAudio("CAS_SndCancel", kSample_ui_cancel);
    InstallAudio("CAS_SndError", kSample_ui_error);
}

void CASTargetTSC6::HideFlashUIScreen() { AptViewer_CallFunction("cmuHide", NULL, NULL, 0, NULL); }

void CASTargetTSC6::RefreshCurrentScreen()
{
    char highlightedButton[8];
    Sprintf(highlightedButton, "%d", m_currentScreenState.highlightedButton);
    char* const params[2] = { m_currentScreenState.buttonStr, highlightedButton };
#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToGridInteractor.SetMaxItems(m_currentScreenState.numButtons + m_currentScreenState.extraButtons);
#endif
    AptViewer_CallFunction("cmuRefresh", NULL, NULL, 2, params);
}

void CASTargetTSC6::RefreshFlashUIScreen(CASTargetTSC6::CASUIScreenState newScreen)
{
    char highlightedButton[8];
    Sprintf(highlightedButton, "%d", newScreen.highlightedButton);
    char* const params[2] = { newScreen.buttonStr, highlightedButton };
#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToGridInteractor.SetMaxItems(m_currentScreenState.numButtons + m_currentScreenState.extraButtons);
#endif
    AptViewer_CallFunction("cmuRefresh", NULL, NULL, 2, params);
}

void CASTargetTSC6::RestorePreviousFlashScreen(bool bRefresh)
{
    if (m_UIScreenStack.empty())
    {
        return;
    }

    m_currentScreenState = (CASUIScreenState)m_UIScreenStack.top();
    m_UIScreenStack.pop();
#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToGridInteractor.SetMaxItems(m_currentScreenState.numButtons + m_currentScreenState.extraButtons);
#endif

    if (bRefresh)
    {
        RefreshFlashUIScreen(m_currentScreenState);
    }
}

void CASTargetTSC6::InitializeToScreen(CASTargetTSC6::CASUIScreenState& currScreen, CASTargetTSC6::eScreenName screenId)
{
    currScreen.screenName = screenId;
    currScreen.highlightedButton = 0;
    currScreen.numButtons = BuildButtonString(screenId, currScreen.buttonStr, currScreen.fashionDesignButtons);
#if defined(EA_PLATFORM_REVOLUTION)
    currScreen.extraButtons = GetExtraButtons(screenId);
    m_WiiMoteToGridInteractor.SetMaxItems(currScreen.numButtons + currScreen.extraButtons);
#endif
}

void CASTargetTSC6::OverlayNewFlashScreen(CASTargetTSC6::eScreenName screenId, unsigned int highlighted)
{
    CASUIScreenState newScreen;
    for (int i = 0; i < kCAS_MAX_NUM_FASHION_FIELDS; i++)
    {
        m_CurrentFashionChoice[i] = 1;
    }

    newScreen.highlightedButton = highlighted;
    newScreen.screenName = screenId;
    newScreen.numButtons = BuildButtonString(screenId, newScreen.buttonStr, newScreen.fashionDesignButtons);
#if defined(EA_PLATFORM_REVOLUTION)
    newScreen.extraButtons = GetExtraButtons(screenId);
    m_WiiMoteToGridInteractor.SetMaxItems(newScreen.numButtons + newScreen.extraButtons);
#endif

    m_UIScreenStack.push(m_currentScreenState);
    m_currentScreenState = newScreen;
    RefreshFlashUIScreen(m_currentScreenState);
}

void CASTargetTSC6::OverlayNewFlashScreenHidePrevious(CASTargetTSC6::eScreenName screenId, unsigned int highlighted)
{
    CASUIScreenState newScreen;
    newScreen.screenName = screenId;
    newScreen.highlightedButton = highlighted;
    newScreen.numButtons = BuildButtonString(screenId, newScreen.buttonStr, newScreen.fashionDesignButtons);
#if defined(EA_PLATFORM_REVOLUTION)
    newScreen.extraButtons = GetExtraButtons(screenId);
    m_WiiMoteToGridInteractor.SetMaxItems(newScreen.numButtons + newScreen.extraButtons);
#endif

    m_UIScreenStack.push(m_currentScreenState);
    m_currentScreenState = newScreen;
    HideFlashUIScreen();
}

void CASTargetTSC6::OverlayGridScreenHideCurrentScreen()
{
    HideFlashUIScreen();
    m_nFlags.setFlag(kFlagGridOverlayOpen, true);
    m_pCASGridTarget = new CASGridTarget(*m_pMediator);
}

void CASTargetTSC6::OverlayPersonalScreen(bool mode)
{
    HideFlashUIScreen();
    m_pCASPersonalTarget = new CASPersonalTarget(*m_pMediator, mode);
}

void CASTargetTSC6::OverlayArchetypeScreen()
{
    HideFlashUIScreen();
    m_pCASArchetypeTarget = new CASArchetypeTarget(*m_pMediator);
}

int CASTargetTSC6::BuildButtonString(CASTargetTSC6::eScreenName screenId,
                                     char* buttonStr,
                                     CASTargetTSC6::eCASMenuButtons* fashionDesignButtons)
{
    int numButtons = 0;
    switch (screenId)
    {
        case CAS_GENDER_SCREEN:
            buttonStr[0] = CAS_GENDERSELECT_BUTTON;
            buttonStr[1] = CAS_RANDOMIZE_BUTTON;
            buttonStr[2] = CAS_PUSH_BUTTON;
            buttonStr[3] = CAS_END_BUTTON_ARRAY;
            numButtons = 3;
            break;

        case CAS_MAIN_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[3] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[4] = CAS_PUSH_BUTTON;
            buttonStr[5] = CAS_END_BUTTON_ARRAY;
            numButtons = 6;
            break;

        case CAS_BODY_SCREEN:
            buttonStr[0] = CAS_ARROW_BUTTON;
            buttonStr[1] = CAS_ARROW_BUTTON;
            buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[3] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[4] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[5] = CAS_PUSH_BUTTON;
            buttonStr[6] = CAS_END_BUTTON_ARRAY;
            numButtons = 7;
            break;

        case CAS_BODY_MORPH_BODY_SCREEN:
            buttonStr[0] = CAS_MORPH_SLIDER;
            buttonStr[1] = CAS_MORPH_SLIDER;
            buttonStr[2] = CAS_MORPH_SLIDER;
            buttonStr[3] = CAS_PUSH_BUTTON;
            buttonStr[4] = CAS_END_BUTTON_ARRAY;
            numButtons = 5;
            break;

        case CAS_BODY_MORPH_HEAD_SCREEN:
            buttonStr[0] = CAS_MORPH_SLIDER;
            buttonStr[1] = CAS_MORPH_SLIDER;
            buttonStr[2] = CAS_MORPH_SLIDER;
            buttonStr[3] = CAS_MORPH_SLIDER;
            buttonStr[4] = CAS_MORPH_SLIDER;
            buttonStr[5] = CAS_PUSH_BUTTON;
            buttonStr[6] = CAS_END_BUTTON_ARRAY;
            numButtons = 7;
            break;

        case CAS_FASHION_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[3] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[4] = CAS_PUSH_BUTTON;
            buttonStr[5] = CAS_END_BUTTON_ARRAY;
            numButtons = 6;
            break;

        case CAS_FASHION_HEAD_SCREEN:
            switch (GetMediator()->GetCasMode())
            {
                case CasMediator::kCasModeInGame:
                case CasMediator::kCasModeCAFEditFashion:
                    buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
                    buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
                    buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
                    buttonStr[3] = CAS_TEXTWITHSHADER_BUTTON;
                    if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                    {
                        buttonStr[4] = CAS_TEXTWITHSHADER_BUTTON;
                        buttonStr[5] = CAS_PUSH_BUTTON;
                        buttonStr[6] = CAS_END_BUTTON_ARRAY;
                        numButtons = 8;
                    }
                    else
                    {
                        buttonStr[4] = CAS_PUSH_BUTTON;
                        buttonStr[5] = CAS_END_BUTTON_ARRAY;
                        numButtons = 6;
                    }
                    break;

                default:
                    buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
                    buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
                    buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
                    if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                    {
                        buttonStr[3] = CAS_TEXTWITHSHADER_BUTTON;
                        buttonStr[4] = CAS_PUSH_BUTTON;
                        buttonStr[5] = CAS_END_BUTTON_ARRAY;
                        numButtons = 6;
                    }
                    else
                    {
                        buttonStr[3] = CAS_PUSH_BUTTON;
                        buttonStr[4] = CAS_END_BUTTON_ARRAY;
                        numButtons = 5;
                    }
                    break;
            }
            break;

        case CAS_FASHION_TOP_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_PUSH_BUTTON;
            buttonStr[2] = CAS_END_BUTTON_ARRAY;
            numButtons = 3;
            break;

        case CAS_FASHION_BOTTOM_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[2] = CAS_PUSH_BUTTON;
            buttonStr[3] = CAS_END_BUTTON_ARRAY;
            numButtons = 4;
            break;

        case CAS_FASHION_ACCESSORIES_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[2] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[3] = CAS_PUSH_BUTTON;
            buttonStr[4] = CAS_END_BUTTON_ARRAY;
            numButtons = 5;
            break;

        case CAS_FASHION_DESIGN_SCREEN:
            m_nFlags.setFlag(kFlagUnknown18, true);
            if (fashionDesignButtons != NULL)
            {
                numButtons = FashionDesignBuildButtonStr(buttonStr, fashionDesignButtons);
            }
            else
            {
                buttonStr[0] = CAS_END_BUTTON_ARRAY;
                numButtons = 0;
            }
            break;

        case CAS_ASPIRATION_SCREEN:
        case CAS_PERSONALITY_SCREEN:
        case CAS_NAME_SCREEN:
        case CAS_ARCHETYPE_SCREEN:
            buttonStr[0] = CAS_TEXTWITHSHADER_BUTTON;
            buttonStr[1] = CAS_END_BUTTON_ARRAY;
            numButtons = 2;
            break;
    }

    return numButtons;
}

#if defined(EA_PLATFORM_REVOLUTION)
int CASTargetTSC6::GetExtraButtons(CASTargetTSC6::eScreenName screenId)
{
    int extraButtons = 0;
    switch (screenId)
    {
        case CAS_GENDER_SCREEN:
            extraButtons = 1;
            break;
        case CAS_BODY_SCREEN:
            extraButtons = 2;
            break;
        case CAS_BODY_MORPH_BODY_SCREEN:
            extraButtons = 30;
            break;
        case CAS_BODY_MORPH_HEAD_SCREEN:
            extraButtons = 50;
            break;
        case CAS_FASHION_DESIGN_SCREEN:
            extraButtons = 50;
            break;
    }

    return extraButtons;
}
#endif

int CASTargetTSC6::FashionDesignBuildButtonStr(char* buttonStr, CASTargetTSC6::eCASMenuButtons* fashionDesignButtons)
{
    BitFlags<unsigned int> nModFlags;
    int changeEvent;
    int subOption;
    int buttonIndex;
    bool displayDyeCount;
    nModFlags.clear();
    buttonIndex = 0;
    displayDyeCount = false;

    CasSimState* pSimState = GetMediator()->GetSimState();
    CasSimDescription* pSimDesc = pSimState->GetSimDescription();
    int nCurPartFocus = GetCurrentUIFocus(m_currentScreenState);

    for (subOption = 0; subOption < kCAS_MAX_NUM_FASHION_FIELDS; subOption++)
    {
        if (!ConvertPartUIFocusOptionToChangeEvent(nCurPartFocus, subOption, changeEvent))
        {
            continue;
        }

        bool bTestMod = false;
        if (pSimDesc != NULL)
        {
            bTestMod = pSimState->GetSimDescription()->ChangeEventTypeHasMoreThanOneOption(
                (CasEventChangeCharacter::CharacterPart)changeEvent);
        }

        if (!bTestMod || buttonIndex >= kCAS_MAX_NUM_FASHION_FIELDS)
        {
            continue;
        }

        if (subOption == CAS_BUTTON_CFC_MATERIAL)
        {
            Character::eBodyPart bodyPart = ConvertPartUIFocusToBodyPart(nCurPartFocus);
            if (pSimDesc->UseDyesForTextureVariation(bodyPart))
            {
                displayDyeCount = true;
            }
            else
            {
                displayDyeCount = false;
            }
        }

        fashionDesignButtons[buttonIndex] = (CASTargetTSC6::eCASMenuButtons)subOption;
        buttonStr[buttonIndex++] = CAS_ARROW_BUTTON;
    }

    if (displayDyeCount)
    {
        buttonStr[buttonIndex++] = CAS_DYE_INVENTORY;
    }

    fashionDesignButtons[buttonIndex] = CASTargetTSC6::CAS_BUTTON_CFC_DONE;
    buttonStr[buttonIndex++] = CAS_PUSH_BUTTON;
    buttonStr[buttonIndex] = CAS_END_BUTTON_ARRAY;
    return buttonIndex;
}

CasEventMorphCharacter::eMorphRegion CASTargetTSC6::ConvertIndexToMorphRegion(CASTargetTSC6::eScreenName screenId,
                                                                              int index)
{
    switch (screenId)
    {
        case CAS_BODY_MORPH_BODY_SCREEN:
            switch (index)
            {
                case CAS_BUTTON_MORPHBODY_TORSO:
                    return CasEventMorphCharacter::SIM_TORSO;
                case CAS_BUTTON_MORPHBODY_ARMS:
                    return CasEventMorphCharacter::SIM_ARMS;
                case CAS_BUTTON_MORPHBODY_LEGS:
                    return CasEventMorphCharacter::SIM_LEGS;
            }
            break;

        case CAS_BODY_MORPH_HEAD_SCREEN:
            switch (index)
            {
                case CAS_BUTTON_MORPHHEAD_HEAD:
                    return CasEventMorphCharacter::SIM_HEAD;
                case CAS_BUTTON_MORPHHEAD_EYES:
                    return CasEventMorphCharacter::SIM_EYES;
                case CAS_BUTTON_MORPHHEAD_NOSE:
                    return CasEventMorphCharacter::SIM_NOSE;
                case CAS_BUTTON_MORPHHEAD_MOUTH:
                    return CasEventMorphCharacter::SIM_LIPS;
                case CAS_BUTTON_MORPHHEAD_JAW:
                    return CasEventMorphCharacter::SIM_CHIN;
            }
            break;
    }

    return CasEventMorphCharacter::SIM_NONE;
}

bool CASTargetTSC6::ConvertPartUIFocusOptionToChangeEvent(int focus, int option, int& changeEvent)
{
    bool retResult = true;
    switch (focus)
    {
        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
            switch (option)
            {
                case CAS_BUTTON_CFC_COLOR:
                    changeEvent = CasEventChangeCharacter::HAIR_TEXTURE;
                    break;
                case CAS_BUTTON_CFC_ACCESSORY:
                    changeEvent = CasEventChangeCharacter::HAIR_MODEL_CODE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
            switch (option)
            {
                case CAS_BUTTON_CFC_COLOR:
                    changeEvent = CasEventChangeCharacter::FACIAL_FEATURE_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
            switch (option)
            {
                case CAS_BUTTON_CFC_STYLE:
                    changeEvent = CasEventChangeCharacter::HAT_STYLE;
                    break;
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::HAT_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
            switch (option)
            {
                case CAS_BUTTON_CFC_COLOR:
                    changeEvent = CasEventChangeCharacter::GLASSES_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::INNER_LAYER_TORSO_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::LOWERBODY_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::SHOES_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::ARM_ACCESSORY_TEXTURE;
                    break;
                case CAS_BUTTON_CFC_STYLE:
                    changeEvent = CasEventChangeCharacter::ARM_ACCESSORY_STYLE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::BELT_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
            switch (option)
            {
                case CAS_BUTTON_CFC_MATERIAL:
                    changeEvent = CasEventChangeCharacter::NECKLACE_EARRING_TEXTURE;
                    break;
                default:
                    retResult = false;
                    break;
            }
            break;

        default:
            retResult = false;
            break;
    }

    return retResult;
}

Character::eBodyPart CASTargetTSC6::ConvertPartUIFocusToBodyPart(int focus)
{
    switch (focus)
    {
        case CAS_UI_FOCUS_MORPHHEAD_HEAD:
        case CAS_UI_FOCUS_MORPHHEAD_EYES:
        case CAS_UI_FOCUS_MORPHHEAD_MOUTH:
        case CAS_UI_FOCUS_MORPHHEAD_NOSE:
        case CAS_UI_FOCUS_MORPHHEAD_JAW:
        case CAS_UI_FOCUS_FASHION_HEAD:
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO:
            return Character::kSIM_HEAD_TSC6;
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
            return Character::kSIM_FACIALFEATURE_TSC6;
        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
            return Character::kSIM_HAIR_TSC6;
        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
        case CAS_UI_FOCUS_CFC_TORSO:
            return Character::kSIM_TORSO_TSC6;
        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
            return Character::kSIM_LOWERBODY_TSC6;
        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
            return Character::kSIM_SHOES_TSC6;
        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
            return Character::kSIM_HAT_TSC6;
        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
            return Character::kSIM_GLASSES_TSC6;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
            return Character::kSIM_ARM_ACCESSORY_TSC6;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
            return Character::kSIM_BELT_TSC6;
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
            return Character::kSIM_NECKLACE_EARRING_TSC6;
        case CAS_UI_FOCUS_CFC_SLEEVES:
            return Character::kSIM_SLEEVES_TSC6;
    }

    return Character::kSIM_UNUSED_BODY_PART_TSC6;
}

void CASTargetTSC6::PrintCurrentAndMaxOptionString(char* outputStr, int curPartUIFocus, int suboptionNum)
{
    if ((*m_pCharState)->GetSimDescription() == NULL)
    {
        Snprintf(outputStr, kCAS_UI_STRING_SIZE, "1/1");
        return;
    }

    CasSimDescription* pSimDesc = (*m_pCharState)->GetSimDescription();
    int currOption = 0;
    int maxOption = 0;
    Character::eBodyPart bodyPart = ConvertPartUIFocusToBodyPart(curPartUIFocus);

    switch (curPartUIFocus)
    {
        case CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE:
        case CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS:
        case CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS:
        case CAS_UI_FOCUS_FASHION_BOTTOM_SHOES:
        {
            SimBodyPart* pBodyPart = pSimDesc->GetBodyPart(bodyPart);
            switch (suboptionNum)
            {
                case CAS_BUTTON_CFC_SLEEVES:
                case CAS_BUTTON_CFC_STYLE:
                    break;
                case CAS_BUTTON_CFC_COLOR:
                case CAS_BUTTON_CFC_MATERIAL:
                    currOption = pBodyPart->TextureIndex();
                    maxOption = pBodyPart->GetNumPossibleTextureVariations();
                    break;
            }
            break;
        }

        case CAS_UI_FOCUS_BODY_HAIR:
        case CAS_UI_FOCUS_FASHION_HEAD_HAIR:
        {
            SimBodyPart* pBodyPart = pSimDesc->GetBodyPart(bodyPart);
            switch (suboptionNum)
            {
                case CAS_BUTTON_CFC_SLEEVES:
                case CAS_BUTTON_CFC_STYLE:
                    break;
                case CAS_BUTTON_CFC_COLOR:
                case CAS_BUTTON_CFC_MATERIAL:
                    currOption = pBodyPart->TextureIndex();
                    maxOption = pBodyPart->GetNumPossibleTextureVariations();
                    break;

                case CAS_BUTTON_CFC_ACCESSORY:
                    currOption = pBodyPart->ModelCodeIndex();
                    if (currOption >= 1)
                    {
                        currOption -= 1;
                    }

                    maxOption = pBodyPart->GetNumPossibleModelCodes() - 1;
                    break;
            }
            break;
        }

        case CAS_UI_FOCUS_FASHION_HEAD_HATS:
        case CAS_UI_FOCUS_FASHION_HEAD_GLASSES:
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM:
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST:
        case CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY:
        {
            SimBodyPart* pBodyPart = pSimDesc->GetBodyPart(bodyPart);
            switch (suboptionNum)
            {
                case CAS_BUTTON_CFC_ACCESSORY:
                    break;

                case CAS_BUTTON_CFC_STYLE:
                {
                    int nNumPossibleStyles = pBodyPart->GetNumPossibleStyles(pBodyPart->ModelCodeIndex());
                    maxOption = pBodyPart->GetNumValidStyles(pBodyPart->ModelCodeIndex());
                    int nCurrentOption = maxOption - nNumPossibleStyles;
                    nCurrentOption = EMAX(nCurrentOption, 0);
                    currOption = pBodyPart->StyleIndex() - nCurrentOption;
                    break;
                }

                case CAS_BUTTON_CFC_COLOR:
                case CAS_BUTTON_CFC_MATERIAL:
                    currOption = pBodyPart->TextureIndex();
                    maxOption = pBodyPart->GetNumPossibleTextureVariations();
                    break;
            }
            break;
        }
    }

    int nextOption = currOption + 1;
    int displayOption = EWRAP(nextOption, 1, maxOption);
    m_CurrentFashionChoice[m_currentScreenState.highlightedButton] = displayOption;
    Snprintf(outputStr, kCAS_UI_STRING_SIZE, "%d/%d", displayOption, maxOption);
    m_nArrowDirection = 0;
}

void CASTargetTSC6::LaunchKeyboard()
{
    K2YTarget::KeyboardWorkOrder KeyboardWorkorder[kCASNumNameWorkOrders];
    KeyboardWorkorder[0].Initialize("k2y_enter_first_name", UIDB::UIDBGetString("Player1FirstName"),
                                    UIDB::UIDBGetString("Player1FirstName"));
    KeyboardWorkorder[1].Initialize("k2y_enter_last_name", UIDB::UIDBGetString("FamilyName"),
                                    UIDB::UIDBGetString("Player1LastName"));

    SAFE_DELETE(m_pK2YTarget);
    m_pK2YTarget = new K2YTarget();
    m_pMediator->AddListener(m_pK2YTarget);
    m_pK2YTarget->StartUp(KeyboardWorkorder, kCASNumNameWorkOrders, K2YTarget::K2Y_SIM_NAME);
    m_pK2YTarget->SetRouterCompletionString("K2Y_done");
}

void CASTargetTSC6::RemoveKeyboard()
{
    if (m_pK2YTarget && m_pMediator)
    {
        m_pMediator->RemoveListener(m_pK2YTarget);
    }

    SAFE_DELETE(m_pK2YTarget);
}

void CASTargetTSC6::SaveName()
{
    unsigned short* firstName = UIDB::UIDBGetString("Player1FirstName");
    unsigned short* lastName = UIDB::UIDBGetString("Player1LastName");
    UIDB::UIDBSetString("FamilyName", UIDB::UIDBGetString("Player1LastName"));
    ewcsncpy(GetMediator()->GetEditSimDescription()->m_firstName, firstName, CasSimDescription::kMaxNameLength);
    ewcsncpy(GetMediator()->GetEditSimDescription()->m_lastName, lastName, CasSimDescription::kMaxNameLength);
}

void CASTargetTSC6::Update()
{
    if (!m_nFlags[kFlagTargetReady])
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }

    UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
#endif

    if (m_pCASGridTarget)
    {
        m_pCASGridTarget->Update();
    }

    if (m_pCASArchetypeTarget)
    {
        m_pCASArchetypeTarget->Update();
    }

    if (!m_pScene)
    {
        return;
    }

    m_pScene->Update(_dt);
    if (m_pMediator->GetCasMode() == CasMediator::kCasModeFamily)
    {
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pCharRenderer[i])
            {
                m_pCharRenderer[i]->Update(_dt);
            }
        }
    }
    else
    {
        m_pCharRenderer[m_nCurrentChar]->Update(_dt);
    }

    if (m_pNPCEditor)
    {
        m_pNPCEditor->Update(_dt);
    }
}

void CASTargetTSC6::Draw(ERC* prc)
{
    if (!m_pScene)
    {
        return;
    }

    m_pScene->Draw(prc);
    m_pCharRenderer[m_nCurrentChar]->Draw(prc);
    if (!m_pNPCEditor)
    {
        return;
    }

    m_pNPCEditor->Draw(prc);
    if (HasCharacterInSlot(m_nCurrentChar) && m_pCharRenderer[m_nCurrentChar]->GetRenderCharacter())
    {
        m_pCharRenderer[m_nCurrentChar]->DrawFaceImage(prc);
    }
}

void CASTargetTSC6::GotoInitialScreen()
{
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_CAPET_CMU);
#if defined(EA_PLATFORM_REVOLUTION)
    AptViewer_CallFunction("hideAnimatedLoadingClock", NULL, NULL, 0, NULL);
#endif
}

int CASTargetTSC6::GetCurrentUIFocus(CASTargetTSC6::CASUIScreenState screen) const
{
    switch (screen.screenName)
    {
        case CAS_MAIN_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_MAIN_BODY:
                    return CAS_UI_FOCUS_MAIN_BODY;
                case CAS_BUTTON_MAIN_FASHION:
                    return CAS_UI_FOCUS_MAIN_FASHION;
                case CAS_BUTTON_MAIN_PERSONALITY:
                    return CAS_UI_FOCUS_MAIN_PERSONALITY;
                case CAS_BUTTON_MAIN_NAME:
                    return CAS_UI_FOCUS_MAIN_NAME;
                case CAS_BUTTON_MAIN_DONE:
                    return CAS_UI_FOCUS_MAIN_DONE;
            }

        case CAS_BODY_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_BODY_SKINTONE:
                    return CAS_UI_FOCUS_BODY_SKINTONE;
                case CAS_BUTTON_BODY_BODYTYPE:
                    return CAS_UI_FOCUS_BODY_BODYTYPE;
                case CAS_BUTTON_BODY_MORPHBODY:
                    return CAS_UI_FOCUS_BODY_MORPHBODY;
                case CAS_BUTTON_BODY_MORPHHEAD:
                    return CAS_UI_FOCUS_BODY_MORPHHEAD;
                case CAS_BUTTON_BODY_HAIR:
                    return CAS_UI_FOCUS_BODY_HAIR;
                case CAS_BUTTON_BODY_DONE:
                    return CAS_UI_FOCUS_BODY_DONE;
            }

        case CAS_BODY_MORPH_BODY_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_MORPHBODY_TORSO:
                    return CAS_UI_FOCUS_MORPHBODY_TORSO;
                case CAS_BUTTON_MORPHBODY_ARMS:
                    return CAS_UI_FOCUS_MORPHBODY_ARMS;
                case CAS_BUTTON_MORPHBODY_LEGS:
                    return CAS_UI_FOCUS_MORPHBODY_LEGS;
                case CAS_BUTTON_MORPHBODY_DONE:
                    return CAS_UI_FOCUS_MORPHBODY_DONE;
            }

        case CAS_BODY_MORPH_HEAD_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_MORPHHEAD_HEAD:
                    return CAS_UI_FOCUS_MORPHHEAD_HEAD;
                case CAS_BUTTON_MORPHHEAD_EYES:
                    return CAS_UI_FOCUS_MORPHHEAD_EYES;
                case CAS_BUTTON_MORPHHEAD_NOSE:
                    return CAS_UI_FOCUS_MORPHHEAD_NOSE;
                case CAS_BUTTON_MORPHHEAD_MOUTH:
                    return CAS_UI_FOCUS_MORPHHEAD_MOUTH;
                case CAS_BUTTON_MORPHHEAD_JAW:
                    return CAS_UI_FOCUS_MORPHHEAD_JAW;
                case CAS_BUTTON_MORPHHEAD_DONE:
                    return CAS_UI_FOCUS_MORPHHEAD_DONE;
            }

        case CAS_FASHION_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_FASHION_HEAD:
                    return CAS_UI_FOCUS_FASHION_HEAD;
                case CAS_BUTTON_FASHION_TOPS:
                    return CAS_UI_FOCUS_FASHION_TOPS;
                case CAS_BUTTON_FASHION_BOTTOMS_SHOES:
                    return CAS_UI_FOCUS_FASHION_BOTTOMS_SHOES;
                case CAS_BUTTON_FASHION_ACCESSORIES:
                    return CAS_UI_FOCUS_FASHION_ACCESSORIES;
                case CAS_BUTTON_FASHION_DONE:
                    return CAS_UI_FOCUS_FASHION_DONE;
            }

        case CAS_FASHION_HEAD_SCREEN:
            switch (GetMediator()->GetCasMode())
            {
                case CasMediator::kCasModeCAFEditFashion:
                case CasMediator::kCasModeInGame:
                    switch (screen.highlightedButton)
                    {
                        case CAS_BUTTON_FASHION_HEAD_HAIR:
                            return CAS_UI_FOCUS_FASHION_HEAD_HAIR;
                        case CAS_BUTTON_FASHION_HEAD_HATS:
                            return CAS_UI_FOCUS_FASHION_HEAD_HATS;
                        case CAS_BUTTON_FASHION_HEAD_GLASSES:
                            return CAS_UI_FOCUS_FASHION_HEAD_GLASSES;
                        case CAS_BUTTON_FASHION_HEAD_FACIALTATTOO:
                            return CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO;
                        case CAS_BUTTON_FASHION_HEAD_FACIALFEATURE:
                            if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                            {
                                return CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE;
                            }
                            return CAS_UI_FOCUS_FASHION_HEAD_DONE;
                        case CAS_BUTTON_FASHION_HEAD_DONE:
                            return CAS_UI_FOCUS_FASHION_HEAD_DONE;
                    }
                    break;

                default:
                    switch (screen.highlightedButton)
                    {
                        case CAS_BUTTON_FASHION_HEAD_HATS - 1:
                            return CAS_UI_FOCUS_FASHION_HEAD_HATS;
                        case CAS_BUTTON_FASHION_HEAD_GLASSES - 1:
                            return CAS_UI_FOCUS_FASHION_HEAD_GLASSES;
                        case CAS_BUTTON_FASHION_HEAD_FACIALTATTOO - 1:
                            return CAS_UI_FOCUS_FASHION_HEAD_FACIALTATTOO;
                        case CAS_BUTTON_FASHION_HEAD_FACIALFEATURE - 1:
                            if ((*m_pCharState)->GetSimDescription()->GetFlag(kCharacterFlagMale))
                            {
                                return CAS_UI_FOCUS_FASHION_HEAD_FACIALFEATURE;
                            }
                            return CAS_UI_FOCUS_FASHION_HEAD_DONE;
                        case CAS_BUTTON_FASHION_HEAD_DONE - 1:
                            return CAS_UI_FOCUS_FASHION_HEAD_DONE;
                    }
                    break;
            }
            break;

        case CAS_FASHION_TOP_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_FASHION_TOP_UNDERSHIRTS:
                    return CAS_UI_FOCUS_FASHION_TOP_UNDERSHIRTS;
                case CAS_BUTTON_FASHION_TOP_DONE:
                    return CAS_UI_FOCUS_FASHION_TOP_DONE;
            }

        case CAS_FASHION_BOTTOM_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_FASHION_BOTTOM_PANTS_SKIRTS:
                    return CAS_UI_FOCUS_FASHION_BOTTOM_PANTS_SKIRTS;
                case CAS_BUTTON_FASHION_BOTTOM_SHOES:
                    return CAS_UI_FOCUS_FASHION_BOTTOM_SHOES;
                case CAS_BUTTON_FASHION_BOTTOM_DONE:
                    return CAS_UI_FOCUS_FASHION_BOTTOM_DONE;
            }

        case CAS_FASHION_ACCESSORIES_SCREEN:
            switch (screen.highlightedButton)
            {
                case CAS_BUTTON_FASHION_ACCESSORIES_ARM:
                    return CAS_UI_FOCUS_FASHION_ACCESSORIES_ARM;
                case CAS_BUTTON_FASHION_ACCESSORIES_WAIST:
                    return CAS_UI_FOCUS_FASHION_ACCESSORIES_WAIST;
                case CAS_BUTTON_FASHION_ACCESSORIES_JEWELRY:
                    return CAS_UI_FOCUS_FASHION_ACCESSORIES_JEWELRY;
                case CAS_BUTTON_FASHION_ACCESSORIES_DONE:
                    return CAS_UI_FOCUS_FASHION_ACCESSORIES_DONE;
            }

        case CAS_GENDER_SCREEN:
        case CAS_BODY_FACIALFEATURE_SCREEN:
        case CAS_FASHION_DESIGN_SCREEN:
        case CAS_ASPIRATION_SCREEN:
        case CAS_PERSONALITY_SCREEN:
        case CAS_NAME_SCREEN:
        case CAS_ARCHETYPE_SCREEN:
            return CAS_UI_FOCUS_NONE;
    }

    return CAS_UI_FOCUS_NONE;
}

bool CASTargetTSC6::IsViewingMirror() const
{
    switch (m_pMediator->GetCasMode())
    {
        case CasMediator::kCasModeFamily:
            return false;
        default:
            return true;
    }
}

void CASTargetTSC6::EnterCASEditMode(CasSimState* pCharState)
{
    ChangeMediator(0, pCharState);
    UIDB::UIDBSetInt("CAS_gender", SimModelTSC6::kGenderIndexMale);
    if (GetMediator()->GetCasMode() == CasMediator::kCasModeCAFEditFashion)
    {
        OverlayNewFlashScreen(CASTargetTSC6::CAS_FASHION_SCREEN, 0);
    }
    else
    {
        OverlayNewFlashScreen(CASTargetTSC6::CAS_MAIN_SCREEN, 0);
    }
}

void CASTargetTSC6::StartupMediator(bool bSkipUI)
{
    if (m_nFlags[kFlagMediatorStarted])
    {
        return;
    }

    int nCASMode = UIDB::UIDBGetInt("CAS_mode");
    m_pMediator->SetCasMode(nCASMode);

    if (!bSkipUI)
    {
        if (_gd.m_pCAFTarget)
        {
            m_pScene = _gd.m_pCAFTarget->GetScene();
        }
        else
        {
            m_pScene = CreateScene(m_pMediator->GetCasMode());
        }

        if (m_pScene)
        {
            m_pScene->AddRef();
        }

        m_pMediator->SetScene(m_pScene);
        m_pMediator->AddListener(m_pScene);
    }

    m_pMediator->SetNavTarget(this);
    m_pMediator->AddListener(this);
    _globals.m_casIntroCamType = m_pMediator->GetCasMode();

    m_filterId = UIObjectBase::pushAptButtonFilterALL(m_className);
    m_pMediator->SetControllerFilterId(m_filterId, 0);
    m_nFlags.setFlag(kFlagMediatorStarted);
}

void CASTargetTSC6::ShutdownMediator()
{
    if (!m_nFlags[kFlagMediatorStarted])
    {
        return;
    }

    if (m_nFlags[kFlagCharacterListening])
    {
        m_pMediator->RemoveListener(m_pCharRenderer[m_nCurrentChar]);
        m_pMediator->RemoveListener(m_pCharState[m_nCurrentChar]);
    }

    m_pMediator->SetNavTarget(NULL);
    if (m_pK2YTarget)
    {
        m_pMediator->RemoveListener(m_pK2YTarget);
    }

    if (m_pNPCEditor)
    {
        m_pMediator->RemoveListener(m_pNPCEditor);
    }

    m_pMediator->RemoveListener(this);
    if (m_pScene)
    {
        m_pMediator->RemoveListener(m_pScene);
        if (_gd.m_pCAFTarget)
        {
            m_pScene->SetMediator(_gd.m_pCAFTarget->GetMediator());
        }
    }

    m_nFlags.clearFlag(kFlagCharacterListening);
    m_nFlags.clearFlag(kFlagMediatorStarted);
}

void CASTargetTSC6::ChangeMediator(int nSimNum, CasSimState* pCharState)
{
    if (!m_nFlags[kFlagMediatorStarted])
    {
        return;
    }

    if (pCharState)
    {
        m_pMediator->PostEvent(CasEventInitCharacter(*pCharState->GetSimDescription(), false, 0, false));
        m_pCharRenderer[nSimNum]->SetPositionNum(nSimNum);
        m_pCharRenderer[nSimNum]->SetMediator(m_pMediator);
        SetHasCharacterInSlot(nSimNum, true);

        CasSimDescription* pSimDesc = m_pMediator->GetEditSimDescription();
        UIDB::UIDBSetString("Player1FirstName", pSimDesc->m_firstName);

        if (nSimNum == m_nCurrentChar && m_nFlags[kFlagCharacterListening])
        {
            return;
        }
    }
    else if (!m_pCharState[nSimNum] && !m_pCharRenderer[nSimNum])
    {
        m_pCharState[nSimNum] = new CasSimState();
        m_pCharRenderer[nSimNum] = new CasSimRenderer(0, false);
        m_pCharRenderer[nSimNum]->SetPositionNum(nSimNum);
        m_pCharRenderer[nSimNum]->SetMediator(m_pMediator);
    }
    else if (nSimNum == m_nCurrentChar && m_nFlags[kFlagCharacterListening])
    {
        return;
    }

    if (m_nFlags[kFlagCharacterListening])
    {
        m_pMediator->RemoveListener(m_pCharRenderer[m_nCurrentChar]);
        m_pMediator->RemoveListener(m_pCharState[m_nCurrentChar]);
    }

    m_pMediator->AddListener(m_pCharState[nSimNum]);
    m_pMediator->AddListener(m_pCharRenderer[nSimNum]);
    m_pMediator->SetSimState(m_pCharState[nSimNum]);
    m_pMediator->SetSimRenderer(m_pCharRenderer[nSimNum]);
    m_pCharRenderer[m_nCurrentChar]->SetMediator(m_pMediator);
    m_pCharRenderer[nSimNum]->SetMediator(m_pMediator);

    switch (m_pMediator->GetCasMode())
    {
        case CasMediator::kCasModeUnknown2:
            break;
        case CasMediator::kCasModeCAFEditSim:
        case CasMediator::kCasModeCAFEditFashion:
            break;
        case CasMediator::kCasModeCAFNewSim:
        case CasMediator::kCasModeNewGame:
            SetHasCharacterInSlot(nSimNum, true);
            break;

        case CasMediator::kCasModeInGame:
        {
            unsigned int nSlotNum = 0;
            int neighborId = UIDB::UIDBGetInt("CAS_neighborID");
            for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
            {
                if (_gd.m_pFamilyConstructData->m_simCustomData[i].GetNeighborID() == neighborId)
                {
                    nSlotNum = i;
                    break;
                }
            }

            CasSimDescription& simDesc =
                _gd.m_pFamilyConstructData->m_simCustomData[nSlotNum].GetCustomSimDescription();
            m_pMediator->PostEvent(CasEventInitCharacter(simDesc, false, 0, false));
            SetHasCharacterInSlot(nSimNum, true);
            break;
        }

        default:
            break;
    }

    m_nCurrentChar = nSimNum;
    m_nFlags.setFlag(kFlagCharacterListening);
    m_pMediator->PostEvent(CasEventStoreCharacter());
}

CasScene* CASTargetTSC6::CreateScene(int nCASMode) const
{
    CasScene* pScene;
    switch (nCASMode)
    {
        case CasMediator::kCasModeNewGame:
        case CasMediator::kCasModeCreateAFamily:
        case CasMediator::kCasModeCAFNewSim:
        case CasMediator::kCasModeCAFEditSim:
        case CasMediator::kCasModeCAFEditFashion:
            pScene = new CasSceneDefault();
            break;
        case CasMediator::kCasModeInGame:
            pScene = new CasSceneInGame();
            break;
        case CasMediator::kCasModeUnknown4:
        case CasMediator::kCasModeUnknown5:
            return NULL;
        default:
            return NULL;
    }

    if (pScene)
    {
        pScene->Init();
    }

    return pScene;
}

void CASTargetTSC6::BroadcastNewFocus()
{
    int uiFocus = GetCurrentUIFocus(m_currentScreenState);
    if (uiFocus)
    {
        CasEventChangeFocus::FocusArea eventFocus = (CasEventChangeFocus::FocusArea)ConvertUIFocusToEventFocus(uiFocus);
        m_pMediator->PostEvent(CasEventChangeFocus(eventFocus, uiFocus, m_prevUIFocus, m_curPartUIFocus));
    }
}

void CASTargetTSC6::GobackAndRestore()
{
    RefreshCurrentScreen();
    SetHandleInput(true);
}

void CASTargetTSC6::BackoutAndShutdown(bool saveBeforeQuit)
{
    HideFlashUIScreen();
    if (_gd.m_pCAFTarget)
    {
        m_nFlags.setFlag(kFlagTargetDone, true);
        m_nFlags.setFlag(kFlagSaveCharacter, saveBeforeQuit);
        SetHandleInput(false);
    }
    else if (saveBeforeQuit)
    {
        GotoGame();
    }
    else
    {
        if (GetMediator()->GetCasMode() == CasMediator::kCasModeInGame)
        {
            SaveCASDataToNeighborhood();
        }

        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_FREEPLAY_MANAGER);
    }
}

bool CASTargetTSC6::UnloadLastScreen()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    bool rc = false;
    if (m_currentScreen == UIScreenID_None)
    {
        rc = true;
    }
    else if (!pUISM->IsUIScreenUnloaded(m_currentScreen) && !pUISM->IsUIScreenMarkedForUnloading(m_currentScreen))
    {
        pUISM->UnloadUIScreen(m_currentScreen);
        m_lastUnloadedScreen = m_currentScreen;
        m_currentScreen = UIScreenID_None;
        rc = true;
    }

    return rc;
}

bool CASTargetTSC6::LoadNewScreen(UIScreenID screenId)
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    bool rc = false;
    if (UnloadLastScreen())
    {
        if (m_baseScreen == UIScreenID_None)
        {
            m_baseScreen = screenId;
        }

        pUISM->LoadUIScreen(screenId);
        m_currentScreen = screenId;
        m_optionsStack.push(m_currentScreenOption);
        m_currentScreenOption = 0;
        rc = true;
    }

    return rc;
}

bool CASTargetTSC6::LoadPreviousScreen(UIScreenID screenId)
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    bool rc = false;
    if (UnloadLastScreen())
    {
        pUISM->LoadUIScreen(screenId);
        m_currentScreen = screenId;
        m_currentScreenOption = m_optionsStack.top();
        m_optionsStack.pop();
        rc = true;
    }

    return rc;
}

void CASTargetTSC6::GotoGame()
{
    SaveCASDataToNeighborhood();
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
    SetHandleInput(false);
}

int CASTargetTSC6::GetUIPlayerNumber() { return UIDB::UIDBGetInt("PlayerNumber"); }

void CASTargetTSC6::Shutdown()
{
    if (m_nFlags[kFlagShuttingDown])
    {
        return;
    }

    m_nFlags.setFlag(kFlagShuttingDown);
    m_shutdownStage = 0;

    if (m_filterId)
    {
        popAptButtonFilter(m_filterId);
        m_filterId = 0;
    }

    if (_gd.m_pCharacterTarget)
    {
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_from_cas);
    }

    if (GetMediator()->GetCasMode() == CasMediator::kCasModeInGame)
    {
        _gd.m_SimSwitcherLockout = false;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && GetMediator()->GetCasMode() == CasMediator::kCasModeInGame)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "CASTarget::Shutdown");
        if (_gpAptViewer)
        {
            _gpAptViewer->AnalogOnlyNavigation(false);
        }
    }
#endif
}

void CASTargetTSC6::SpawnYesNoDialog(CASTargetTSC6::eCASDialogNavOptions navOption,
                                     const unsigned short* msg,
                                     const unsigned short* title,
                                     int preselected,
                                     CBFunctor1<int>* pCallback)
{
    SetHandleInput(false);
    m_UIDialog.continueType = 1;
    m_UIDialog.number_of_selections = 2;
    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_UIDialog.preselected = preselected;
    m_UIDialog.body = msg;
    m_UIDialog.title = title;
    m_UIDialog.closeCallbackEnabled = 0;

    if (pCallback != NULL)
    {
        m_UIDialog.m_cbFtor = *pCallback;
    }
    else
    {
        m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &CASTargetTSC6::DialogYesNoSelectionCallback);
    }

    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &CASTargetTSC6::DialogNoSelectionCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);

    m_DialogNavOption = navOption;
    m_UIDialog.SpawnDialog();
}

void CASTargetTSC6::DialogYesNoSelectionCallback(int selection)
{
    SetHandleInput(true);
    if (selection != UIDialog::kSelection0)
    {
        return;
    }

    switch (m_DialogNavOption)
    {
        case CAS_NAV_BACK_EXIT:
        case CAS_NAV_FASHION_BACK_EXIT:
            BackoutAndShutdown(false);
            break;
        case CAS_NAV_EDIT_EXIT:
        case CAS_NAV_EXIT:
            BackoutAndShutdown(true);
            break;
        case CAS_NAV_DELETE_CLOTHING_ITEM:
            DeleteSelectedClothingItem();
            m_nFlags.setFlag(kFlagGridOverlayOpen, false);
            SAFE_DELETE(m_pCASGridTarget);
            RefreshFlashUIScreen(m_currentScreenState);
            break;
    }
}

void CASTargetTSC6::DeleteSelectedClothingItem()
{
    if (!m_pCASGridTarget)
    {
        return;
    }

    signed short nInstanceID = m_pCASGridTarget->GetHighlightedClothingItemInstanceID();
    InventoryItems* pInventory = CasUtils::GetCASInventory();
    if (pInventory && nInstanceID)
    {
        InventoryItem* pItem = pInventory->GetItemByInstanceID(nInstanceID);
        if (!pItem)
        {
            return;
        }

        ClothingItem* pClothingItem = NULL;
        if (pItem->IsClothing())
        {
            pClothingItem = (ClothingItem*)pItem;
        }

        if (!pClothingItem)
        {
            return;
        }
        if (pClothingItem->IsWorn())
        {
            return;
        }

        pInventory->RemoveItemByInstanceID(nInstanceID, 1);
    }

    RefreshFlashUIScreen(m_currentScreenState);
}

void CASTargetTSC6::ChangeToSelectedArchetype()
{
    if (!m_pCASArchetypeTarget)
    {
        return;
    }

    CasSimDescription& storedSimDescription = m_pCASArchetypeTarget->GetStoredSimDescription();
    Sim::eArchetype archetype = m_pCASArchetypeTarget->GetSelectedArchetype();
    EString strCostumeName = CasUtils::GetArchetypeCostumeName(archetype);

    EString strDatasetName;
    strDatasetName.Format("%s_%s", storedSimDescription.GetTypeCode(), strCostumeName.c_str());
    ERDataset* pRes = _datasetman.AddRef(strDatasetName.c_str(), NULL, 0);
    if (pRes)
    {
        _datasetman.DelRef(pRes, EResourceManager::DISABLE_CACHING);
    }

    if (!strCostumeName.IsEmpty())
    {
        CasSimDescription newSimDescription(storedSimDescription);
        newSimDescription.ChangeToCostume(strCostumeName.c_str());
        newSimDescription.Archetype() = archetype;
        GetMediator()->PostEvent(CasEventInitCharacter(newSimDescription, true, 0, false));
    }

    SAFE_DELETE(m_pCASArchetypeTarget);
    OverlayNewFlashScreenHidePrevious(CAS_MAIN_SCREEN, 0);
    RefreshCurrentScreen();
}

void CASTargetTSC6::DialogNoSelectionCallback() {}

void CASTargetTSC6::SpawnOKDialog(const unsigned short* msg, const unsigned short* title)
{
    SetHandleInput(false);
    m_UIDialog.continueType = 1;
    m_UIDialog.number_of_selections = 1;
    m_UIDialog.preselected = UIDialog::kSelection0;
    m_UIDialog.selection0 = _globals.GetNewUIString("ok", NULL);
    m_UIDialog.body = msg;
    m_UIDialog.title = title;
    m_UIDialog.closeCallbackEnabled = 0;

    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &CASTargetTSC6::DialogOKSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &CASTargetTSC6::DialogNoSelectionCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);

    m_UIDialog.SpawnDialog();
}

void CASTargetTSC6::DialogOKSelectionCallback(int)
{
    SetHandleInput(true);
    m_UIDialog.HideDialog();
}

void CASTargetTSC6::AddBonusClothingItem(int nCheatID)
{
    if (CasUtils::UseArchetype())
    {
        return;
    }

    InventoryItems* pInventory = CasUtils::GetCASInventory();
    if (!pInventory)
    {
        return;
    }

    static const int kMaxClothingItems = 5;
    Character::eBodyPart bodyPart[kMaxClothingItems];
    EString strClothingSetName[kMaxClothingItems];
    int nNumAddedClothingItems;
    for (int i = 0; i < kMaxClothingItems; i++)
    {
        bodyPart[i] = Character::kSIM_TORSO_TSC6;
        strClothingSetName[i] = "";
    }

    switch (nCheatID)
    {
        case EGlobal::kPlayerCheatBonusBlouse1:
            bodyPart[0] = Character::kSIM_TORSO_TSC6;
            strClothingSetName[0] = "bonusblouse1";
            nNumAddedClothingItems = 1;
            break;
        case EGlobal::kPlayerCheatBonusBlouse2:
            bodyPart[0] = Character::kSIM_TORSO_TSC6;
            strClothingSetName[0] = "bonusblouse2";
            nNumAddedClothingItems = 1;
            break;
        case EGlobal::kPlayerCheatBonusJumpsuit:
            bodyPart[0] = Character::kSIM_TORSO_TSC6;
            strClothingSetName[0] = "bonusjumpsuit";
            bodyPart[1] = Character::kSIM_LOWERBODY_TSC6;
            strClothingSetName[1] = "bonusjumpsuit";
            nNumAddedClothingItems = 2;
            break;
        case EGlobal::kPlayerCheatTikiHead:
            bodyPart[0] = Character::kSIM_HAT_TSC6;
            strClothingSetName[0] = "tikihead";
            nNumAddedClothingItems = 1;
            break;
        default:
            return;
    }

    bool bCreatedSuccessfully = false;
    for (int i = 0; i < nNumAddedClothingItems; i++)
    {
        signed short nClothingItemID =
            ClothingItem::FindClothingItemID(CasUtils::GetBodyPartName(bodyPart[i]), strClothingSetName[i].c_str());
        if (nClothingItemID > 0)
        {
            pInventory->AddClothingItem(nClothingItemID);
            bCreatedSuccessfully = true;
        }
    }

    if (bCreatedSuccessfully)
    {
        if (m_pCASGridTarget)
        {
            for (int i = 0; i < nNumAddedClothingItems; i++)
            {
                if (m_pCASGridTarget->GetCurrentUIFocusBodyPart() == bodyPart[i])
                {
                    m_pCASGridTarget->Initialize();
                    AptViewer_CallFunction("cgrRefresh", NULL, NULL, 0, NULL);
                    break;
                }
            }
        }

        switch (nCheatID)
        {
            case EGlobal::kPlayerCheatBonusBlouse1:
                SpawnOKDialog(_globals.GetNewUIString("unlock_retailer1", NULL), (const unsigned short*)L"");
                break;
            case EGlobal::kPlayerCheatBonusBlouse2:
                SpawnOKDialog(_globals.GetNewUIString("unlock_retailer2", NULL), (const unsigned short*)L"");
                break;
            case EGlobal::kPlayerCheatBonusJumpsuit:
                SpawnOKDialog(_globals.GetNewUIString("unlock_retailer4", NULL), (const unsigned short*)L"");
                break;
            case EGlobal::kPlayerCheatTikiHead:
                SpawnOKDialog(_globals.GetNewUIString("unlock_retailer3", NULL), (const unsigned short*)L"");
                break;
        }
    }
}

bool CASTargetTSC6::SaveCASDataToNeighborhood()
{
    bool bResult = true;
    int source = UIDB::UIDBGetInt("MEM_source");
    if (source != M2MTarget::kMemSourceSkipFamilySave)
    {
        if (m_pMediator->GetCasMode() == CasMediator::kCasModeFamily ||
            m_pMediator->GetCasMode() == CasMediator::kCasModeUnknown10)
        {
            int nFirstSim = NghResFile::GetNumSimsPerFamily();
            for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
            {
                if (HasCharacterInSlot(i))
                {
                    if (i < nFirstSim)
                    {
                        nFirstSim = i;
                    }

                    SaveSimToFamilySlot(i);
                }
                else
                {
                    _gd.m_pFamilyConstructData->m_simCustomData[i].SetSimInSlot(false);
                }
            }

            if (nFirstSim < (int)NghResFile::GetNumSimsPerFamily())
            {
                StackString2<256>* pFamilyName = _gd.m_pFamilyConstructData->m_pFamilyName;
                if (pFamilyName)
                {
                    if (m_strFamilyName.length() > 0)
                    {
                        pFamilyName->copy(m_strFamilyName);
                    }
                    else
                    {
                        CasSimDescription& simDesc =
                            _gd.m_pFamilyConstructData->m_simCustomData[nFirstSim].GetCustomSimDescription();
                        pFamilyName->copy(simDesc.m_lastName);
                    }
                }

                if (_gd.SaveCreateAFamily(false, 0))
                {
                    GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
                }
            }
            else
            {
                bResult = false;
            }
        }
        else
        {
            SaveSimToFamilySlot(0);
            GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
        }
    }

    return bResult;
}

void CASTargetTSC6::SaveSimToFamilySlot(int nSimNum)
{
    unsigned int nSlotNum = 0;
    if (m_pMediator->GetCasMode() == CasMediator::kCasModeInGame ||
        m_pMediator->GetCasMode() == CasMediator::kCasModeUnknown11)
    {
        int neighborId = UIDB::UIDBGetInt("CAS_neighborID");
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (_gd.m_pFamilyConstructData->m_simCustomData[i].GetNeighborID() == neighborId)
            {
                nSlotNum = i;
                break;
            }
        }
    }

    _gd.m_pFamilyConstructData->m_simCustomData[nSlotNum].SetSimInSlot(true);
    ENeighborhoodCustomChar& simCustomData = _gd.m_pFamilyConstructData->m_simCustomData[nSlotNum];

    if (m_pMediator->GetCasMode() == CasMediator::kCasModeNewGame)
    {
        unsigned short* firstName = UIDB::UIDBGetString("Player1FirstName");
        unsigned short* lastName = UIDB::UIDBGetString("Player1LastName");
        ewcsncpy(simCustomData.GetCustomSimDescription().m_firstName, firstName, CasSimDescription::kMaxNameLength);
        simCustomData.GetCustomSimDescription().m_firstName[CasSimDescription::kMaxNameLength - 1] = 0;
        ewcsncpy(simCustomData.GetCustomSimDescription().m_lastName, lastName, CasSimDescription::kMaxNameLength);
        simCustomData.GetCustomSimDescription().m_lastName[CasSimDescription::kMaxNameLength - 1] = 0;
    }

    if (!m_pCharState[nSimNum])
    {
        return;
    }

    CasSimDescription* pSimDesc = m_pCharState[nSimNum]->GetSimDescription();
    if (pSimDesc)
    {
        simCustomData.GetCustomSimDescription().CopyFrom(*pSimDesc);
        if (m_pMediator->GetCasMode() == CasMediator::kCasModeNewGame ||
            m_pMediator->GetCasMode() == CasMediator::kCasModeFamily)
        {
            simCustomData.SetNeighborData(Neighbor::kNeighborDataAspiration, 0);
            simCustomData.SetNeighborData(
                Neighbor::kNeighborDataOutgoing,
                pSimDesc->GetPersonalityValue(kPersonalityOutgoing) * Neighbor::kPersonalityPointsPerLevel);
            simCustomData.SetNeighborData(Neighbor::kNeighborDataNice, pSimDesc->GetPersonalityValue(kPersonalityNice) *
                                                                           Neighbor::kPersonalityPointsPerLevel);
            simCustomData.SetNeighborData(
                Neighbor::kNeighborDataPlayful,
                pSimDesc->GetPersonalityValue(kPersonalityPlayful) * Neighbor::kPersonalityPointsPerLevel);
            simCustomData.SetNeighborData(Neighbor::kNeighborDataNeat, pSimDesc->GetPersonalityValue(kPersonalityNeat) *
                                                                           Neighbor::kPersonalityPointsPerLevel);
            simCustomData.SetNeighborData(
                Neighbor::kNeighborDataActive,
                pSimDesc->GetPersonalityValue(kPersonalityActive) * Neighbor::kPersonalityPointsPerLevel);
            simCustomData.SetNeighborData(Neighbor::kNeighborDataArchetype, pSimDesc->GetArchetype());
        }
    }

    simCustomData.SetThumbnailTexture(
        m_pCharRenderer[nSimNum]->CreateImage(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT, CasSimRenderer::kThumbnailSize,
                                              CasSimRenderer::kThumbnailSize, CasSimRenderer::kThumbnailDepth, 0));

    switch (m_pMediator->GetCasMode())
    {
        case CasMediator::kCasModeCAFNewSim:
        case CasMediator::kCasModeFamily:
        case CasMediator::kCasModeUnknown10:
            break;
        default:
            if (_globals.InNPCEditorBasedToolMode())
            {
                break;
            }

            int neighborId = _gd.m_pFamilyConstructData->m_simCustomData[nSlotNum].GetNeighborID();
            Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(neighborId);
            if (pNeighbor)
            {
                int familyNum = pNeighbor->GetFamily()->GetNumber();
                _gd.ReplaceSimData(neighborId, nSimNum == 0 && familyNum == 1, nSlotNum, nSimNum);
            }
            break;
    }
}
