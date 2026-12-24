#include "target/game/interactor/interactor.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/aptviewer.h"
#include "common/engine/utility/qtimer.h"
#include "target/game/global.h"
#include "target/game/bg.h"
#include "common/engine/manager/e_flashman.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/ui/targets/caftarget.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/gamedata.h"
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/boxx.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/ui/core/uidb.h"
#include "common/engine/manager/e_datasetman.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/nghresfile.h"
#include "common/engine/resource/hddthread.h"
#include "target/game/animation/adult_male_sim_animator.h"
#include "target/game/assets/flashes.h"
#include "common/base/e_standard_macros.h"
#include "target/game/cas/casmediator.h"

void CreateASimBaseState::Startup()
{
    _globals.TraceStallTimer("CreateASimBaseState::Startup 1");
    g_hddThread.SetPriorityHigh();
    AdultMaleSimAnimator::CreateBoneTranslationTable();
    _globals.TraceStallTimer("CreateASimBaseState::Startup 2");
    StateMachineState::Startup();
}

void CreateASimBaseState::Shutdown()
{
    StateMachineState::Shutdown();
    ERShader::SetDefaultShaderState(0);
}

enum CreateASimStage
{
    kCreateASimRequestDataset = 0,
    kCreateASimWaitForDataset = 1,
    kCreateASimInitTarget = 2,
    kCreateASimLoadInitialScreen = 3,
    kCreateASimFlushHouses = 4,
    kCreateASimUnknown5 = 5,
    kCreateASimUnknown6 = 6,
    kCreateASimUnknown7 = 7,
    kCreateASimDone = 8
};

void CreateASimBaseState::Reset()
{
    _globals.TraceStallTimer("CreateASimBaseState::Reset 1");
    GetWeatherManager()->Suspend();
    _globals.TraceStallTimer("CreateASimBaseState::Reset 2");
    StateMachineState::Reset();

    m_bAccepted = false;
    m_bCanceled = false;
    OwnerResetReturnVal();
    m_bWaitingForExit = false;
    m_bWaitingForBG = true;

    SetStage(kCreateASimRequestDataset);
    _gd.StageInitTiming(NULL, kCreateASimDone);
}

void CreateASimBaseState::GetDatasetName(char* buffer) const
{
    int nCasMode = UIDB::UIDBGetInt("CAS_mode");
    switch (nCasMode)
    {
        case CasMediator::kCasModeCreateAFamily:
            strcpy(buffer, "createacrew");
            break;
        case CasMediator::kCasModeNewGame:
        case CasMediator::kCasModeInGame:
        case CasMediator::kCasModeFamily:
            strcpy(buffer, "createasim");
            break;
        default:
            strcpy(buffer, "createasim");
            break;
    }
}

void CreateASimBaseState::Update(float f)
{
    StateMachineState::Update(f);
    int iRetVal = OwnerGetReturnVal();
    if (iRetVal != kReturnNone)
    {
        OwnerResetReturnVal();
        if (iRetVal == kReturnSuccess)
            m_bAccepted = true;
        return;
    }

    if (m_bWaitingForBG)
    {
        bool bDone = false;
        QTimer lqtimer;
        int iOldStage = GetStage();
        _gd.StageStartFrame();

        switch (iOldStage)
        {
            case kCreateASimRequestDataset:
            {
                char szDatasetName[32];
                ERShader::SetDefaultShaderState(1);
                GetDatasetName(szDatasetName);
                _datasetman.AddRefAsyncIfNotLoaded(szDatasetName);
                NextStage(1);
                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 0");
                break;
            }

            case kCreateASimWaitForDataset:
            {
                char szDatasetName[32];
                GetDatasetName(szDatasetName);
                if (!_datasetman.GetRef(szDatasetName))
                    break;

                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 1a");
                _datasetman.DelRef(szDatasetName, EResourceManager::ENABLE_CACHING);
                NextStage(1);
                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 1b");
            }

            case kCreateASimInitTarget:
                if (BGCall_IsComplete())
                {
                    BGCall_CASTargetInit(false);
                    NextStage(1);
                    _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 2");
                }
                break;

            case kCreateASimLoadInitialScreen:
                if (!BGCall_IsComplete())
                    break;

                if (_gd.m_pCAFTarget)
                    _gd.m_pCAFTarget->LoadInitialScreen();
                else if (_gd.m_pCharacterTarget)
                    _gd.m_pCharacterTarget->GotoInitialScreen();
                NextStage(1);
                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 2a");

            case kCreateASimFlushHouses:
                GetNghResFile()->FlushAllHouseContents();
                NextStage(1);
                _globals.TraceStallTimer("CreateASimBaseState::Update - m_bWaitingForBG stage 3");
                break;

            case kCreateASimUnknown5:
                NextStage(1);
                break;
            case kCreateASimUnknown6:
                NextStage(1);
                break;
            case kCreateASimUnknown7:
                NextStage(1);
                break;
            default:
                bDone = true;
                m_bWaitingForBG = false;
                break;
        }

        _gd.StageEndFrame("CreateASimBaseState::Update()", iOldStage, GetStage());
        if (bDone)
        {
            _globals.TraceStallTimer("CreateASimBaseState::Update - bDone 0");
            _gd.StageEnd("CreateASimBaseState::Update()", "CASNew", false);
            _globals.SetUIUpdateEnable(true);
            _globals.SetUIDrawEnable(true);
            LoadingScreenStateMachine::LoadFinishing();
            _globals.TraceStallTimer("CreateASimBaseState::Update - bDone 1");
        }
        return;
    }

    if (m_bWaitingForExit)
    {
        if (!LoadingScreenStateMachine::IsFadedIn())
        {
            return;
        }

        m_bWaitingForExit = false;
        if (_gd.m_bMUQuitBackToMainMenu)
        {
            _gd.m_bMUQuitBackToMainMenu = false;
            _gd.m_bQuittingToMainMenu = true;
        }
        return;
    }

    if (_gd.m_bMUQuitBackToMainMenu)
    {
        m_bWaitingForExit = true;
        _globals._pAptViewer->SetUseButtonFilters(false);
        _globals.m_bDisableSave = false;
        m_bCanceled = true;
    }

    if (!StateMachineFlow::IsFlowRequestPending())
        return;

    if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_CAF_ANIMATION)
    {
        int savegame_result = UIDB::UIDBGetInt("MEM_result");
        switch (savegame_result)
        {
            case M2MTarget::kMemResultProceed:
                _gd.m_pCAFTarget->PlayClosingSequence();
                if (_gd.m_pCAFTarget->IsClosingSequenceComplete())
                {
                    StateMachineFlow::AcceptFlowRequest();
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                break;

            case M2MTarget::kMemResultCancelled:
                if (_gd.m_pCharacterTarget)
                    _gd.m_pCharacterTarget->GobackAndRestore();
                else if (_gd.m_pCAFTarget)
                    _gd.m_pCAFTarget->ResetToCAFMainMode();
                SAFE_DELETE(_gd.m_pM2MTarget);
                break;
        }
    }

    if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_HUD)
    {
        int savegame_result = UIDB::UIDBGetInt("MEM_result");
        switch (savegame_result)
        {
            case M2MTarget::kMemResultProceed:
                if (_gd.m_pCAFTarget)
                {
                    _gd.m_pCAFTarget->Shutdown();
                    if (!_gd.m_pCAFTarget->IsShutdown())
                        return;

                    StateMachineFlow::AcceptFlowRequest();
                    SAFE_DELETE(_gd.m_pCAFTarget);
                    SAFE_DELETE(_gd.m_pM2MTarget);
                    _globals.m_pOptionsRecon->m_bFreeplayUnlocked = false;
                    m_bAccepted = true;
                }
                else
                {
                    _gd.m_pCharacterTarget->Shutdown();
                    if (!_gd.m_pCharacterTarget->IsShutdown())
                        return;

                    StateMachineFlow::AcceptFlowRequest();
                    SAFE_DELETE(_gd.m_pCharacterTarget);
                    SAFE_DELETE(_gd.m_pM2MTarget);
                    _globals.m_pOptionsRecon->m_bFreeplayUnlocked = false;
                    m_bAccepted = true;
                }
                return;

            case M2MTarget::kMemResultCancelled:
                if (_gd.m_pCharacterTarget)
                    _gd.m_pCharacterTarget->GobackAndRestore();
                else if (_gd.m_pCAFTarget)
                    _gd.m_pCAFTarget->ResetToCAFMainMode();
                StateMachineFlow::AcceptFlowRequest();
                SAFE_DELETE(_gd.m_pM2MTarget);
                return;
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_CREATEASIM)
    {
        StateMachineFlow::AcceptFlowRequest();
        int nCASMode = UIDB::UIDBGetInt("CAS_mode");
        _gd.PrepCreateAFamilyData(_globals.m_playerFamilyNumber);
        switch (nCASMode)
        {
            case CasMediator::kCasModeCreateAFamily:
                _gd.m_pCAFTarget = new CAFTarget(false);
                break;
            case CasMediator::kCasModeNewGame:
            case CasMediator::kCasModeInGame:
            case CasMediator::kCasModeFamily:
                _gd.m_pCharacterTarget = new CASTargetTSC6(false);
                break;
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_CREATEASIM_PLAYER1_BACKOUT)
    {
        OnBackOut();
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_CREATEASIM_PLAYER2_BACKOUT)
    {
        OnBackOut();
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_FREEPLAY_MANAGER)
    {
        if (_gd.m_pCAFTarget)
        {
            _gd.m_pCAFTarget->Shutdown();
            if (!_gd.m_pCAFTarget->IsShutdown())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pCAFTarget);
            SAFE_DELETE(_gd.m_pM2MTarget);
            m_bCanceled = true;
        }
        else
        {
            _gd.m_pCharacterTarget->Shutdown();
            if (!_gd.m_pCharacterTarget->IsShutdown())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pCharacterTarget);
            SAFE_DELETE(_gd.m_pM2MTarget);
            m_bCanceled = true;
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET)
    {
        StateMachineFlow::AcceptFlowRequest();
        if (!_gd.m_pM2MTarget)
        {
            UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourceCreateASim);
            _gd.m_pM2MTarget = new M2MTarget();
        }
    }
}

void CreateASimBaseState::OnBackOut()
{
    if (!_gd.m_pCharacterTarget)
    {
        return;
    }

    if (!_gd.m_pCharacterTarget->IsShuttingdown())
        _gd.m_pCharacterTarget->Shutdown();
    if (!_gd.m_pCharacterTarget->IsShutdown())
    {
        return;
    }

    StateMachineFlow::AcceptFlowRequest();
    SAFE_DELETE(_gd.m_pCharacterTarget);
    SAFE_DELETE(_gd.m_pM2MTarget);
    _flashman.AddRef(kFlash_s2c_main_menu, NULL, 0);
    _flashman.DelRef(kFlash_s2c_main_menu, EResourceManager::ENABLE_CACHING);
    m_bCanceled = true;

    if (g_pBoxX)
    {
        g_pBoxX->m_soundModeManager.FadeOutMusic(cSoundModeManager::kStateChangeFadeDelta);
        g_pBoxX->m_soundModeManager.FadeOutSFX(cSoundModeManager::kStateChangeFadeDelta);
    }
    GetSoundPlayer()->SetGameMode(snd::kFrontEnd);
}

void CreateASimBaseState::Draw(ERC* p0) { StateMachineState::Draw(p0); }
