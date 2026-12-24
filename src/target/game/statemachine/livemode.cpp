#include "target/game/statemachine/livemode.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/camera.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_rect.h"
#include "common/engine/resource/e_rquickdata.h"

#include "target/game/simulator/core/gzsndsys.h"
#include "target/game/simulator/core/boxx.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/routing.h"
#include "target/game/simulator/core/xrouting.h"
#include "target/game/simulator/core/person.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/simulator/core/world.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/resource/e_resloader.h"
#include "common/engine/effects/frameeffectsmanager.h"
#include "common/engine/effects/frameeffects.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/resource/hddthread.h"
#include "common/engine/core/e_engine.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/aptviewer.h"
#include "target/game/plumbbob.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/statemachine/mustates.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/bg.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/memorymeterwin.h"
#include "target/game/player.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/findgoodlocationparams.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/e_simsdataman.h"
#include "target/game/appmain.h"
#include "target/game/cameramanager.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "target/game/pictureinpicture.h"
#include "common/engine/resource/e_rfont.h"
#include "target/game/ifloor.h"
#include "target/game/esim.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/optionsrecon.h"
#include "common/engine/graphics/e_lights.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/treesim.h"
#include "common/base/core/e_mat4.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_window.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/statemachine/thesims.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/manager/e_quickdataman.h"
#include "target/game/sequencemgr.h"
#include "target/game/espriterenderman.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/graphics/psystem.h"
#include "target/game/interactor/interactorutils.h"
#include "target/game/assets/datasets.h"
#include "target/game/assets/quickdatas.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/cas/casmediator.h"
#include "target/external/apt/include/apt/apt.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"

static const int kNumLevelShaders = 4;
static unsigned int g_levelShaders[kNumLevelShaders] = { kShader_ceiling, kShader_floor_grass_warmgreen,
                                                         kShader_ls_footprint_left, kShader_ls_footprint_right };

static const float kDefaultNeighborhoodIntroDelay = 10.0f;
static const float kEdithCameraTimeout = 10.0f;
static const float kStartHouseTextOffsetX = 0.05f;
static const float kStartHouseTextY = 0.8f;

static void LoadLevelGlobalData()
{
    AptPartialGarbageCollection();
    cGZSndSys::FreeUnusedSounds();
    for (int shd = 0; shd < kNumLevelShaders; shd++)
    {
        _shaderman.AddRef(g_levelShaders[shd], NULL, 0);
    }
    EIFloor::LoadCeilingShader();
    SAnimator2::InitStaticAnimationElements();
}

static void UnloadLevelGlobalData()
{
    for (int shd = 0; shd < kNumLevelShaders; shd++)
    {
        _shaderman.DelRef(g_levelShaders[shd], EResourceManager::ENABLE_CACHING);
    }

    cGZSndSys::FreeUnusedSounds();
    Path::DeallocateAllPathData();
    XRoute::DeallocateAllPathData();
    cXPerson::DeleteCollisionGrid();
    EIFloor::UnloadCeilingShader();
    SAnimator2::DeallocateStaticAnimationElements();
    AptPartialGarbageCollection();

    cFixedWorld* pWorld = GetFixedWorld();
    if (pWorld)
    {
        pWorld->DeleteArrays();
        pWorld->SetSize(8, 8, false);
    }
}

namespace
{
    void RenderPostProcessEffects(int, ERC* rc)
    {
        FrameEffectsManager* feMgr = _globals.m_pCameraDirector->GetFrameEffectsManager();
        if (!feMgr)
        {
            return;
        }

        Bloom* bloomObj = feMgr->BloomObject();
        MotionBlur* blurObj = feMgr->MotionBlurObject();
        if (bloomObj)
        {
            bloomObj->Update(_dt, rc);
        }
        if (blurObj)
        {
            blurObj->Update(_dt, rc);
        }
    }
} // namespace

ELiveMode::ELiveMode()
{
    m_state = EGameStateId(EGameStateId::kLiveMode);
    m_p2PlayerDivShad = NULL;
    m_bInitialized = false;
    m_bDontDraw = true;
    m_introCameraState = INTROCAMERA_NONE;
    m_waitTimer = 0.0f;
    _gd.m_pLiveMode = this;
    m_currIntoCameraLevel = -1;
}

ELiveMode::~ELiveMode() { _gd.m_pLiveMode = NULL; }

void ELiveMode::Init(int)
{
    ProfileLoadStages_Init();
    _gd.m_bUpdateWalls = false;
    GetObjectFolder()->FreeUnusedData();
    m_BackgroundColorSet = false;
    m_bStoryModeIntroScreenUp = false;
    m_bAskingToSave = false;
    SAFE_DEL_REF(m_p2PlayerDivShad);
    m_p2PlayerDivShad = _shaderman.AddRef(kShader_empty, NULL, 0);
    _gd.m_bCenterOnSelected = false;
    _gd.m_iCenterOnSelectedDelayFrames = 0;
}

enum LiveModeInitStage
{
    kLiveModeInitWaitForLoadingScreen = 0,
    kLiveModeInitInteractors = 1,
    kLiveModeInitResetCamera = 2,
    kLiveModeInitClearCaches = 3,
    kLiveModeInitPreloadLot = 4,
    kLiveModeInitEnterLot = 5,
    kLiveModeInitSetCurHouse = 6,
    kLiveModeInitReleaseLotObjects = 7,
    kLiveModeInitRequestMULoad = 8,
    kLiveModeInitWaitForMULoad = 9,
    kLiveModeInitWaitForLoader = 10,
    kLiveModeInitLoadHouse = 11,
    kLiveModeInitWaitForHouse = 12,
    kLiveModeInitWaitForHouseResources = 13,
    kLiveModeInitClearDataset = 14,
    kLiveModeInitSelectSim = 15,
    kLiveModeInitPlaceSim = 16,
    kLiveModeInitStartSimulator = 17,
    kLiveModeInitHouseInit = 18,
    kLiveModeInitWaitForHouseInit = 19,
    kLiveModeInitUnknown20 = 20,
    kLiveModeInitEnableUI = 21,
    kLiveModeInitUnknown22 = 22,
    kLiveModeInitUnknown23 = 23,
    kLiveModeInitClearGotoModes = 24,
    kLiveModeInitFlushResQueue = 25,
    kLiveModeInitWaitForFlush = 26,
    kLiveModeInitUnknown27 = 27,
    kLiveModeInitUpdateHouse = 28,
    kLiveModeInitLoadUITargets = 29,
    kLiveModeInitEnterLiveMode = 30,
    kLiveModeInitResumeSounds = 31,
    kLiveModeInitFinish = 32
};

void LiveModeInitState::Shutdown()
{
    StateMachineState::Shutdown();
    ProfileLoadStages_Log();
}

void LiveModeInitState::Reset()
{
    if (g_pBoxX)
    {
        g_pBoxX->m_soundModeManager.FadeOutMusic(cSoundModeManager::kStateChangeFadeDelta);
        g_pBoxX->m_soundModeManager.FadeOutSFX(cSoundModeManager::kStateChangeFadeDelta);
    }
    GetSoundPlayer()->SetGameMode(snd::kLoad);

    g_hddThread.SetPriorityLow();
    StateMachineState::Reset();
    _globals._pAptViewer->SetUseButtonFilters(true);

    m_asyncDatasetId = 0;
    SetStage(kLiveModeInitWaitForLoadingScreen);
    _gd.StageInitTiming(NULL, kLiveModeInitFinish + 1);
}

void LiveModeInitState::Update(float dt)
{
    StateMachineState::Update(dt);
    if (_gd.m_bMUQuitBackToMainMenu)
    {
        if (!BGCall_IsComplete())
        {
            return;
        }

        if (DatasetPendingAddRefAsync())
        {
            DatasetFinishAddRefAsync();
        }
        OwnerReturnFromState(kReturnNone);
        return;
    }

    bool bDone = false;
    int iOldStage = GetStage();
    _gd.StageStartFrame();
    ProfileLoadStages_Tick(iOldStage);

    switch (iOldStage)
    {
        case kLiveModeInitWaitForLoadingScreen:
            GetWeatherManager()->Suspend();
            _gd.m_pLiveMode->m_bSettingUp = true;
            GetSoundPlayer()->SetGameMode(snd::kLoad);
            if (LoadingScreenStateMachine::LoadInProgress())
            {
                m_asyncDatasetId = kDataset_playerinteractorset;
                _datasetman.AddRefAsync(kDataset_playerinteractorset);
                NextStage(1);
            }
            break;
        case kLiveModeInitInteractors:
            if (_datasetman.GetRef(m_asyncDatasetId))
            {
                InteractorModule::InitializeInteractorModule();
                _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
                m_asyncDatasetId = 0;
                NextStage(1);
            }
            break;
        case kLiveModeInitResetCamera:
            _globals.SetUIUpdateEnable(false);
            if (_globals.m_pCameraDirector)
            {
                _globals.m_pCameraDirector->Reset();
            }
            NextStage(1);
            break;
        case kLiveModeInitClearCaches:
            GetObjectFolder()->ClearAllCaches();
            GetRoomManager()->ResetRoomManager();
            NextStage(1);

        case kLiveModeInitPreloadLot:
            if (!_pResLoader->IsBusy())
            {
                static int preloadStartTime = 0;
                char lotpredataset[64];
                _pResLoader->FreeUnreferencedResources();
                preloadStartTime = timeGetTime();

                Sprintf(lotpredataset, "lot_preobj%02d", _globals.m_StoryModeMoveIntoHouseNum);
                _datasetman.AddRefAsync(lotpredataset);
                _datasetman.AddRefAsync("gameglobal");
                m_asyncDatasetId = LoadHousePreloadDataset(_globals.m_StoryModeMoveIntoHouseNum, "");
                GetSoundPlayer()->QuietAll();
                NextStage(1);
            }
            break;

        case kLiveModeInitEnterLot:
        {
            if (!_datasetman.GetRef(m_asyncDatasetId))
            {
                break;
            }

            char lotpredataset[64];
            GetNeighborhood()->AddRefObjectsInLot(_globals.m_StoryModeMoveIntoHouseNum);
            _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
            _datasetman.DelRef("gameglobal", EResourceManager::ENABLE_CACHING);
            Sprintf(lotpredataset, "lot_preobj%02d", _globals.m_StoryModeMoveIntoHouseNum);
            _datasetman.DelRefAsync(lotpredataset, EResourceManager::ENABLE_CACHING);
            m_asyncDatasetId = 0;

            GetSoundPlayer()->QuietAll();
            GetSoundPlayer()->EnableSound(false);
            LoadLevelGlobalData();
            _globals._pCurHouse = NULL;
            GetNghResFile()->SetCurrentHouse(_globals.m_StoryModeMoveIntoHouseNum);
            LotManager::Instance()->LotEntered(_globals.m_StoryModeMoveIntoHouseNum);
            NextStage(1);
        }

        case kLiveModeInitSetCurHouse:
            if (BGCall_IsComplete())
            {
                BGCall_SetCurHouse();
                NextStage(1);
            }
            break;
        case kLiveModeInitReleaseLotObjects:
            if (BGCall_IsComplete())
            {
                GetNeighborhood()->DelRefObjectsInLot(_globals.m_StoryModeMoveIntoHouseNum);
                NextStage(1);
            }
            break;
        case kLiveModeInitRequestMULoad:
            MUStateMachine::MURequest(MUStateMachine::eMURequest_loadHouse);
            NextStage(1);
            break;
        case kLiveModeInitWaitForMULoad:
        {
            eMUResult muResult = MUStateMachine::MUPollForResult(MUStateMachine::eMURequest_loadHouse);
            if (muResult == eMUResult_Success)
            {
                NextStage(1);
            }
            else if (muResult == eMUResult_Failed || muResult == eMUResult_Quit)
            {
                MUStateMachine::MURequest(MUStateMachine::eMURequest_loadHouse);
            }
            break;
        }
        case kLiveModeInitWaitForLoader:
            if (!_pResLoader->IsBusy())
            {
                NextStage(1);
            }
            break;
        case kLiveModeInitLoadHouse:
            if (BGCall_IsComplete())
            {
                BGCall_LoadHouse();
                NextStage(1);
            }
            break;
        case kLiveModeInitWaitForHouse:
            if (BGCall_IsComplete())
            {
                NextStage(1);
            }
            break;
        case kLiveModeInitWaitForHouseResources:
            if (!_pResLoader->IsBusy())
            {
                m_asyncDatasetId = 0;
                NextStage(1);
            }
            break;
        case kLiveModeInitClearDataset:
            m_asyncDatasetId = 0;
            NextStage(1);

        case kLiveModeInitSelectSim:
            if (_gd.IsAuthorMode())
            {
                int neighborid = 0;
                if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor())
                {
                    neighborid = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
                }
                _gd.SetInitialSimSelection(neighborid);
            }
            else
            {
                _gd.SetInitialSimSelectionFromSimulator();
            }
            NextStage(1);
            break;

        case kLiveModeInitPlaceSim:
            GetObjectModule()->SelectPlayerSims();
            if (_gd.IsAuthorMode())
            {
                FTilePt start;
                start.Set(5, 5);
                FindGoodLocationParams fglp;
                fglp.SetStartLocation(start, 1);
                fglp.SetPreferEmptyTiles(true);
                fglp.SetEditableTilesOnly(true);
                fglp.SetStayInRoom(false);

                bool success = false;
                if (_globals.GetSelectedPerson())
                {
                    success = _globals.GetSelectedPerson()->FindGoodLocation(fglp, &start);
                }
                if (success)
                {
                    _globals.GetSelectedPerson()->Place(start, 0, NULL, 0);
                    _globals.GetSelectedPerson()->ForceLocation();
                }
            }

            NextStage(1);
            break;

        case kLiveModeInitStartSimulator:
            GetSimulator()->SetMode(_gd.IsAuthorMode() ? cSimulator::kAuthorMode : cSimulator::kSimMode);
            GetSimulator()->Resume();
            GetSimulator()->SetGlobal(cSimulator::kSimGlobalUnknown24, 0);
            GetWeatherManager()->Resume(GetSimulator()->GetCurrentGameTime());
            NextStage(1);
        case kLiveModeInitHouseInit:
            if (BGCall_IsComplete())
            {
                BGCall_CurHouseInit();
                NextStage(1);
            }
            break;
        case kLiveModeInitWaitForHouseInit:
            if (!BGCall_IsComplete())
            {
                break;
            }
            NextStage(1);
        case kLiveModeInitUnknown20:
            NextStage(1);
        case kLiveModeInitEnableUI:
            if (BGCall_IsComplete())
            {
                _gd.GetPlayerCamera()->UpdateWin();
                _globals.SetUIUpdateEnable(true);
                _gd.m_pLiveMode->m_bSettingUp = false;
                NextStage(1);
            }
            break;
        case kLiveModeInitUnknown22:
            if (BGCall_IsComplete())
            {
                NextStage(1);
            }
            break;
        case kLiveModeInitUnknown23:
            NextStage(1);
            break;
        case kLiveModeInitClearGotoModes:
            _globals.m_bGotoNeighborhoodMode = false;
            _globals.m_bGotoTransportMode = false;
            NextStage(1);
            break;
        case kLiveModeInitFlushResQueue:
            if (BGCall_IsComplete())
            {
                BGCall_FlushResQueue();
                NextStage(1);
            }
            break;
        case kLiveModeInitWaitForFlush:
            if (!BGCall_IsComplete())
            {
                break;
            }
            NextStage(1);
        case kLiveModeInitUnknown27:
            NextStage(1);
            break;
        case kLiveModeInitUpdateHouse:
            if (_globals._pCurHouse)
            {
                _globals._pCurHouse->Update();
            }
            NextStage(1);
            break;
        case kLiveModeInitLoadUITargets:
            if (_globals._pCurHouse)
            {
                _globals._pCurHouse->Update();
            }
            m_asyncDatasetId = kDataset_uitargets;
            _datasetman.AddRefAsync(kDataset_uitargets);
            NextStage(1);
            break;

        case kLiveModeInitEnterLiveMode:
            if (!_datasetman.GetRef(m_asyncDatasetId))
            {
                break;
            }

            if (_globals.m_bStoryModeStart)
            {
                _globals.m_bStoryModeStart = false;
                _gd.m_pLiveMode->m_bStoryModeIntroScreenUp = true;
                _gd.m_pLiveMode->m_bAskingToSave = false;
                GetSimulator()->Pause();
                _globals.m_pVibrate->StopAllVibration();
            }

            _gd.m_pLiveMode->m_bGoingToNeighborhoodMode = false;
            if (_gd.IsAuthorMode())
            {
                _gd.GetPlayerCamera()->Reset();
                _gd.m_pLiveMode->SetDontDraw(false);
                _globals.SetUIUpdateEnable(true);
                _globals.SetUIDrawEnable(true);
                LoadingScreenStateMachine::LoadFinishing();
                _globals.m_pCameraDirector->LetterBox(false);
            }
            else if (_gd.m_pLiveMode->GetIntroCameraState() == INTROCAMERA_NONE)
            {
                _gd.m_pLiveMode->TriggerIntroCamera(_globals.m_pCameraDirector);
                if (_gd.m_bLoadDefaultNeighborhood)
                {
                    _gd.m_pLiveMode->m_waitTimer = kDefaultNeighborhoodIntroDelay;
                }
            }

            if (GetHouse())
            {
                if (_globals.GetTransitionType() == Globs::kTTViaMap)
                {
                    Neighbor* pNeighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
                    short nNeighborID = pNeighbor->GetID();
                    LotManager::Instance()->PerformLotToLotTransition(nNeighborID, _globals.GetPreviousLot(),
                                                                      GetNeighborhood()->GetHouseNumber(), 0);
                }
                GetHouse()->EnterLiveMode();
                InventoryItems::GiveBasicItems();
            }
            NextStage(1);

        case kLiveModeInitResumeSounds:
            if (_globals._pCurHouse)
            {
                if (BGCall_IsComplete())
                {
                    GetSoundPlayer()->EnableSound(true);
                    BGCall_SetGameModeAndResumeSounds();
                    NextStage(1);
                }
            }
            else
            {
                NextStage(1);
            }
            break;

        case kLiveModeInitFinish:
            if (!BGCall_IsComplete())
            {
                break;
            }

            PlumbBob::StartupAll();
            InteractorModule::InteractorManager::GetSingleton()->Update(_dt);
            if (!_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget = new HUDTarget();
            }

            _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
            m_asyncDatasetId = 0;
            _gd.m_pLiveMode->SetInitialized(true);

            for (unsigned int dmp = 1; dmp <= NghResFile::GetNumHouses(); dmp++)
            {
                if (dmp != GetNghResFile()->GetCurrentHouse() && !_globals.m_bKeepCurrentNGHLoaded)
                {
                    GetNghResFile()->FlushHouseContents(dmp);
                }
            }

            _gd.m_bUpdateWalls = true;
            OwnerReturnFromState(kReturnNone);
            bDone = true;
            if (_globals._pCurHouse)
            {
                _gd.GetMemoryMeterWin()->PollMemoryLevels();
            }
            NextStage(1);
            break;

        default:
            return;
    }

    _gd.StageEndFrame("LiveModeInitState::Update()", iOldStage, GetStage());
    if (!bDone)
    {
        return;
    }

    const char* tableLabel;
    if (_gd.GetGameState() == GameData::kGameState_StoryMode)
    {
        tableLabel = "StoryMode";
    }
    else if (_gd.GetGameState() == GameData::kGameState_Continue)
    {
        tableLabel = "Continue";
    }
    else
    {
        tableLabel = (_gd.GetGameState() == GameData::kGameState_FreePlay) ? "FreePlay" : "Unknown";
    }

    _gd.StageEnd("LiveModeInitState::Update()", tableLabel, false);
    ProfileLoadStages_Done();
}

void LiveModeInitState::Draw(ERC* prc) { StateMachineState::Draw(prc); }

bool LiveModeInitState::DatasetPollAddRefAsync()
{
    if (!_datasetman.GetRef(m_asyncDatasetId))
    {
        return false;
    }

    DatasetFinishAddRefAsync();
    return true;
}

void LiveModeInitState::DatasetFinishAddRefAsync()
{
    _datasetman.DelRefAsync(m_asyncDatasetId, EResourceManager::ENABLE_CACHING);
    m_asyncDatasetId = 0;
}

void ELiveMode::Reset(int)
{
    if (g_pBoxX)
    {
        g_pBoxX->m_soundModeManager.FadeOutMusic(cSoundModeManager::kStateChangeFadeDelta);
        g_pBoxX->m_soundModeManager.FadeOutSFX(cSoundModeManager::kStateChangeFadeDelta);
    }
    if (GetSoundPlayer())
    {
        GetSoundPlayer()->SetGameMode(snd::kLoad);
    }

    UnloadLevelGlobalData();
    _globals.m_pVibrate->StopAllVibration();
    SAFE_DEL_REF(m_p2PlayerDivShad);
    PlumbBob::ShutdownAll();
    InteractorModule::ShutdownInteractorModule();
    _globals._pCurCam = NULL;
    if (GetWeatherManager())
    {
        GetWeatherManager()->Suspend();
    }

    _globals.ClearCurHouse();
    m_bInitialized = false;
    m_bDontDraw = true;
    if (GetObjectModule())
    {
        GetObjectModule()->ClearKillQueue();
    }

    ObjectFolder* pObjectFolder = GetObjectFolder();
    if (pObjectFolder)
    {
        pObjectFolder->FreeUnusedData();
    }
    cXPerson::CleanupMotiveStatics();
    Effects::EffectsManager::GetSingleton()->DeleteAll();
    if (pObjectFolder)
    {
        pObjectFolder->ClearAllCaches();
    }
    if (GetRoomManager())
    {
        GetRoomManager()->ResetRoomManager();
    }
}

class ChangeHouseDemolishHouse : public StateMachineState
{
public:
    ChangeHouseDemolishHouse(int id) : StateMachineState(id, -1) {}
    virtual void Reset();
    virtual void Update(float dt);
};

class ChangeHouseSaveHouse : public StateMachineState
{
public:
    ChangeHouseSaveHouse(int id) : StateMachineState(id, -1) {}
    virtual void Reset();
    virtual void Update(float dt);
};

class ChangeHouseUnloadHouse : public StateMachineState
{
public:
    ChangeHouseUnloadHouse(int id) : StateMachineState(id, -1) {}
    virtual void Reset();
    virtual void Update(float dt);
};

class ChangeHouseLoadHouse : public StateMachineState
{
public:
    ChangeHouseLoadHouse(int id) : StateMachineState(id, -1) { m_asyncDatasetId = 0; }
    virtual void Reset();
    virtual void Update(float dt);
    bool DatasetPendingAddRefAsync() const { return m_asyncDatasetId != 0; }
    bool DatasetPollAddRefAsync();
    void DatasetFinishAddRefAsync();

private:
    unsigned int m_asyncDatasetId;
};

void ChangeHouseDemolishHouse::Reset()
{
    StateMachineState::Reset();
    _gd.m_bUpdateWalls = false;
    LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
}

void ChangeHouseDemolishHouse::Update(float dt)
{
    StateMachineState::Update(dt);
    if (LoadingScreenStateMachine::IsFadedIn())
    {
        _gd.m_pLiveMode->SetDontDraw(true);
        GetSimulator()->SetMode(cSimulator::kNotRunning);
        GetSimulator()->Pause();
        PlumbBob::ShutdownAll();
        GetObjectModule()->KillAllObjects();
        OwnerSetNextState(LiveModeChangeHouseStateMachine::kStateSaveHouse, 0.0f);
    }
}

void ChangeHouseSaveHouse::Reset()
{
    StateMachineState::Reset();
    GetEORGlobals();
    MUStateMachine::MURequest(MUStateMachine::eMURequest_transitionAutoSaveExisting);
}

void ChangeHouseSaveHouse::Update(float dt)
{
    StateMachineState::Update(dt);
    eMUResult muResult = MUStateMachine::MUPollForResult(MUStateMachine::eMURequest_transitionAutoSaveExisting);
    if (muResult == eMUResult_None)
    {
        return;
    }

    if (muResult == eMUResult_Failed || muResult == eMUResult_Quit)
    {
        GetStateMachine()->OwnerReturnFromState(kReturnFailed);
    }
    else if (muResult == eMUResult_Success)
    {
        OwnerSetNextState(LiveModeChangeHouseStateMachine::kStateUnloadHouse, 0.0f);
    }
}

void ChangeHouseUnloadHouse::Reset()
{
    if (g_pBoxX)
    {
        g_pBoxX->m_soundModeManager.FadeOutMusic(cSoundModeManager::kStateChangeFadeDelta);
        g_pBoxX->m_soundModeManager.FadeOutSFX(cSoundModeManager::kStateChangeFadeDelta);
    }
    GetSoundPlayer()->SetGameMode(snd::kLoad);

    StateMachineState::Reset();
    GetHouse()->SetFamilyToNull();
    if (GetWeatherManager())
    {
        GetWeatherManager()->Suspend();
    }

    _globals.ClearCurHouse();
    _globals._pCurCam = NULL;
    _gd.m_bInTransition = true;
    UnloadLevelGlobalData();
    GetRoomManager()->ResetRoomManager();
    GetObjectFolder()->ClearAllCaches();
    InteractorModule::ShutdownInteractorModule();

    PSystemIsEmpty(g_pParticleSystem);
    PSystemIsEmpty(g_pParticleWeatherSystem);
    PSystemIsEmpty(g_pParticleModelSystem);
    PSystemClean(g_pParticleSystem);
    PSystemClean(g_pParticleWeatherSystem);
    PSystemClean(g_pParticleModelSystem);
    Effects::EffectsManager::GetSingleton()->DeleteAll();
}

void ChangeHouseUnloadHouse::Update(float dt)
{
    StateMachineState::Update(dt);
    OwnerSetNextState(LiveModeChangeHouseStateMachine::kStateLoadHouse, 0.0f);
}

enum ChangeHouseLoadStage
{
    kChangeHouseStart = 0,
    kChangeHouseInteractors = 1,
    kChangeHouseResetCamera = 2,
    kChangeHousePreloadLot = 3,
    kChangeHouseEnterLot = 4,
    kChangeHouseSetCurHouse = 5,
    kChangeHouseRequestMULoad = 6,
    kChangeHouseWaitForMULoad = 7,
    kChangeHouseUnknown8 = 8,
    kChangeHouseWaitForLoader = 9,
    kChangeHouseLoadHouse = 10,
    kChangeHouseWaitForHouse = 11,
    kChangeHouseClearDataset = 12,
    kChangeHouseUnknown13 = 13,
    kChangeHouseUnknown14 = 14,
    kChangeHouseUnknown15 = 15,
    kChangeHouseHouseInit = 16,
    kChangeHouseEnableUI = 17,
    kChangeHouseUnknown18 = 18,
    kChangeHouseUpdateHouse = 19,
    kChangeHouseUpdateHouseAgain = 20,
    kChangeHouseEnterLiveMode = 21,
    kChangeHouseResumeSounds = 22,
    kChangeHouseStartSimulator = 23,
    kChangeHouseSelectSim = 24,
    kChangeHouseLotTransition = 25,
    kChangeHouseFinish = 26
};

bool ChangeHouseLoadHouse::DatasetPollAddRefAsync()
{
    if (!_datasetman.GetRef(m_asyncDatasetId))
    {
        return false;
    }

    DatasetFinishAddRefAsync();
    return true;
}

void ChangeHouseLoadHouse::DatasetFinishAddRefAsync()
{
    _datasetman.DelRefAsync(m_asyncDatasetId, EResourceManager::ENABLE_CACHING);
    m_asyncDatasetId = 0;
}

void ChangeHouseLoadHouse::Reset()
{
    StateMachineState::Reset();
    if (g_pBoxX)
    {
        g_pBoxX->m_soundModeManager.FadeOutMusic(cSoundModeManager::kStateChangeFadeDelta);
        g_pBoxX->m_soundModeManager.FadeOutSFX(cSoundModeManager::kStateChangeFadeDelta);
    }
    GetSoundPlayer()->SetGameMode(snd::kLoad);

    m_asyncDatasetId = 0;
    SetStage(kChangeHouseStart);
    _gd.StageInitTiming(NULL, kChangeHouseFinish + 1);
}

void ChangeHouseLoadHouse::Update(float dt)
{
    StateMachineState::Update(dt);
    if (_gd.m_bMUQuitBackToMainMenu)
    {
        if (!BGCall_IsComplete())
        {
            return;
        }

        if (DatasetPendingAddRefAsync())
        {
            DatasetFinishAddRefAsync();
        }
        GetStateMachine()->OwnerReturnFromState(kReturnFailed);
        return;
    }

    bool bDone = false;
    int iOldStage = GetStage();
    _gd.StageStartFrame();
    ProfileLoadStages_Tick(iOldStage);

    switch (iOldStage)
    {
        case kChangeHouseStart:
            GetWeatherManager()->Suspend();
            _gd.m_pLiveMode->m_bSettingUp = true;
            GetSoundPlayer()->SetGameMode(snd::kLoad);
            _globals.SetUIUpdateEnable(false);

            m_asyncDatasetId = kDataset_playerinteractorset;
            _datasetman.AddRefAsync(kDataset_playerinteractorset);

            if (_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget->NotifyLotEndOccured();
            }
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
            _gpAptViewer->NewCallFunction("hideBlackPoly", NULL, NULL, 0);
            NextStage(1);
            break;

        case kChangeHouseInteractors:
            if (_datasetman.GetRef(m_asyncDatasetId))
            {
                InteractorModule::InitializeInteractorModule();
                _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
                m_asyncDatasetId = 0;
                NextStage(1);
            }
            break;
        case kChangeHouseResetCamera:
            if (_globals.m_pCameraDirector)
            {
                _globals.m_pCameraDirector->Reset();
            }
            NextStage(1);
            break;

        case kChangeHousePreloadLot:
            if (!_pResLoader->IsBusy())
            {
                static int preloadStartTime = 0;
                char lotpredataset[64];
                _pResLoader->FreeUnreferencedResources();
                preloadStartTime = timeGetTime();

                Sprintf(lotpredataset, "lot_preobj%02d", _globals.m_StoryModeMoveIntoHouseNum);
                _datasetman.AddRefAsync(lotpredataset);
                _datasetman.AddRefAsync("gameglobal");
                m_asyncDatasetId = LoadHousePreloadDataset(_globals.m_StoryModeMoveIntoHouseNum, "");
                NextStage(1);
            }
            break;

        case kChangeHouseEnterLot:
        {
            if (!_datasetman.GetRef(m_asyncDatasetId))
            {
                break;
            }

            char lotpredataset[64];
            GetNeighborhood()->AddRefObjectsInLot(_globals.m_StoryModeMoveIntoHouseNum);
            _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
            _datasetman.DelRef("gameglobal", EResourceManager::ENABLE_CACHING);
            Sprintf(lotpredataset, "lot_preobj%02d", _globals.m_StoryModeMoveIntoHouseNum);
            _datasetman.DelRefAsync(lotpredataset, EResourceManager::ENABLE_CACHING);
            m_asyncDatasetId = 0;

            _gd.m_bInTransition = false;
            LoadLevelGlobalData();
            _globals._pCurHouse = NULL;
            GetNghResFile()->SetCurrentHouse(_globals.m_StoryModeMoveIntoHouseNum);
            LotManager::Instance()->LotEntered(_globals.m_StoryModeMoveIntoHouseNum);
            NextStage(1);
        }

        case kChangeHouseSetCurHouse:
            if (BGCall_IsComplete())
            {
                BGCall_SetCurHouse();
                NextStage(1);
            }
            break;
        case kChangeHouseRequestMULoad:
            if (BGCall_IsComplete())
            {
                GetNeighborhood()->DelRefObjectsInLot(_globals.m_StoryModeMoveIntoHouseNum);
                MUStateMachine::MURequest(MUStateMachine::eMURequest_loadHouse);
                GetSoundPlayer()->QuietAll();
                NextStage(1);
            }
            break;
        case kChangeHouseWaitForMULoad:
        {
            eMUResult muResult = MUStateMachine::MUPollForResult(MUStateMachine::eMURequest_loadHouse);
            if (muResult == eMUResult_Failed || muResult == eMUResult_Quit)
            {
                MUStateMachine::MURequest(MUStateMachine::eMURequest_loadHouse);
            }
            else if (muResult == eMUResult_Success)
            {
                GetSoundPlayer()->QuietAll();
                GetSoundPlayer()->EnableSound(false);
                GetHouse()->SetFamilyToNull();
                NextStage(1);
            }
            break;
        }
        case kChangeHouseUnknown8:
            NextStage(1);
        case kChangeHouseWaitForLoader:
            if (_simsdataman.GetLoadProgress() >= 0.0f || _pResLoader->IsBusy())
            {
                break;
            }
            NextStage(1);
        case kChangeHouseLoadHouse:
            if (BGCall_IsComplete())
            {
                BGCall_LoadHouse();
                NextStage(1);
            }
            break;
        case kChangeHouseWaitForHouse:
            if (BGCall_IsComplete() && !_pResLoader->IsBusy())
            {
                NextStage(1);
            }
            break;
        case kChangeHouseClearDataset:
            m_asyncDatasetId = 0;
            NextStage(1);
        case kChangeHouseUnknown13:
            NextStage(1);
            break;
        case kChangeHouseUnknown14:
            NextStage(1);
        case kChangeHouseUnknown15:
            NextStage(1);
        case kChangeHouseHouseInit:
            if (BGCall_IsComplete())
            {
                BGCall_CurHouseInit();
                NextStage(1);
            }
            break;
        case kChangeHouseEnableUI:
            if (BGCall_IsComplete())
            {
                _gd.GetPlayerCamera()->UpdateWin();
                _globals.SetUIUpdateEnable(true);
                _gd.m_pLiveMode->m_bSettingUp = false;
                NextStage(1);
            }
            break;
        case kChangeHouseUnknown18:
            if (!BGCall_IsComplete())
            {
                break;
            }
            NextStage(1);
        case kChangeHouseUpdateHouse:
            _globals._pCurHouse->Update();
            NextStage(1);
            break;
        case kChangeHouseUpdateHouseAgain:
            _globals._pCurHouse->Update();
            NextStage(1);
            break;
        case kChangeHouseEnterLiveMode:
            GetHouse()->EnterLiveMode();
            InventoryItems::GiveBasicItems();
            NextStage(1);
        case kChangeHouseResumeSounds:
            GetSoundPlayer()->EnableSound(true);
            if (BGCall_IsComplete())
            {
                BGCall_SetGameModeAndResumeSounds();
                m_asyncDatasetId = kDataset_uitargets;
                _datasetman.AddRefAsync(kDataset_uitargets);
                NextStage(1);
            }
            break;
        case kChangeHouseStartSimulator:
            if (BGCall_IsComplete() && _datasetman.GetRef(m_asyncDatasetId))
            {
                GetSimulator()->SetMode(_gd.IsAuthorMode() ? cSimulator::kAuthorMode : cSimulator::kSimMode);
                GetSimulator()->Resume();
                GetSimulator()->SetGlobal(cSimulator::kSimGlobalUnknown24, 0);
                PlumbBob::StartupAll();
                _globals.m_bGotoNeighborhoodMode = false;
                GetObjectFolder()->FreeUnusedData();
                NextStage(1);
            }
            break;

        case kChangeHouseSelectSim:
            GetWeatherManager()->Resume(GetSimulator()->GetCurrentGameTime());
            _gd.m_pLiveMode->SetGoingToNeighborhoodMode(false);
            _gd.GetPlayerCamera()->Reset();
            _gd.m_pLiveMode->SetDontDraw(false);
            _globals.SetUIUpdateEnable(true);
            _globals.SetUIDrawEnable(true);

            if (_globals.GetTransitioningNeighborID() != 0)
            {
                _gd.SetInitialSimSelection(_globals.GetTransitioningNeighborID());
                GetObjectModule()->SelectPlayerSims();
                _globals.SetTransitioningNeighborID(0);
            }
            else
            {
                int neighborid = 0;
                if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor())
                {
                    neighborid = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
                }
                _gd.SetInitialSimSelection(neighborid);
            }
            NextStage(1);
            break;

        case kChangeHouseLotTransition:
            if (_gd.GetPlayer() && _gd.GetPlayer()->GetPrimaryNeighbor())
            {
                Neighbor* pNeighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
                short nNeighborID = pNeighbor->GetID();
                LotManager::Instance()->PerformLotToLotTransition(
                    nNeighborID, pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataTransitionLot),
                    GetNeighborhood()->GetHouseNumber(), GetEORGlobals()->GetTransitionID());
            }
            NextStage(1);
            break;

        case kChangeHouseFinish:
            _gd.m_bCenterOnSelected = true;
            _gd.m_iCenterOnSelectedDelayFrames = 1;
            if (!_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget = new HUDTarget();
            }
            else
            {
                _gd.m_pHUDTarget->NotifyLotStartOccured();
            }

            _datasetman.DelRef(m_asyncDatasetId, EResourceManager::DISABLE_CACHING);
            m_asyncDatasetId = 0;
            if (_globals._pCurHouse)
            {
                _gd.GetMemoryMeterWin()->PollMemoryLevels();
            }

            GetStateMachine()->OwnerReturnFromState(kReturnSuccess);
            bDone = true;
            break;

        default:
            return;
    }

    _gd.StageEndFrame("ChangeHouseLoadHouse::Update()", iOldStage, GetStage());
    if (bDone)
    {
        _gd.StageEnd("ChangeHouseLoadHouse::Update()", "ChangeHouse", false);
        ProfileLoadStages_Done();
    }
}

void LiveModeChangeHouseStateMachine::Startup()
{
    if (_globals.GetSelectedPerson())
    {
        _globals.SetTransitioningNeighborID(_globals.GetSelectedPerson()->GetNeighborID());
    }

    ProfileLoadStages_Init();
    StateMachine::Startup();
    AddState(new ChangeHouseDemolishHouse(kStateDemolishHouse));
    AddState(new ChangeHouseSaveHouse(kStateSaveHouse));
    AddState(new ChangeHouseUnloadHouse(kStateUnloadHouse));
    AddState(new ChangeHouseLoadHouse(kStateLoadHouse));
}

void LiveModeChangeHouseStateMachine::Shutdown()
{
    StateMachine::Shutdown();
    DeleteAllStates();
    ProfileLoadStages_Log();
}

void LiveModeChangeHouseStateMachine::Reset()
{
    StateMachine::Reset();
    _gd.m_bInGamePlay = false;
    SetNextState(kStateDemolishHouse, 0.0f);
    if (_globals.m_pCameraDirector)
    {
        _globals.m_pCameraDirector->Reset();
    }
}

void LiveModeChangeHouseStateMachine::Update(float fDeltaSeconds) { StateMachine::Update(fDeltaSeconds); }

void LiveModeChangeHouseStateMachine::Draw(ERC* pGraphicsState) { StateMachine::Draw(pGraphicsState); }

void ELiveMode::ChangeHouse() const
{
    StateMachineManager::GetManager()->FindMachineById('SIMS')->CallState(
        TheSimsStateMachine::kStateLiveModeChangeHouse);
}

void ELiveMode::GotoStartMode()
{
    _globals.m_bStoryModeTransferHouses = false;
    m_bGoingToNeighborhoodMode = true;
    LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_main);
    _globals.m_pVibrate->StopAllVibration();
#if defined(EA_PLATFORM_REVOLUTION)
    _globals.SetListenFlag(false);
#endif
}

void ELiveMode::QuitToMainMenu()
{
    _gd.m_bInGamePlay = false;
    _globals._pAptViewer->SetUseButtonFilters(false);
    m_bGoingToNeighborhoodMode = false;

    PlumbBob::ShutdownAll();
    GetObjectModule()->KillAllObjects();
    InteractorModule::ShutdownInteractorModule();
    GetHouse()->SetFamilyToNull();
    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        GetNeighborhood()->GetSimCache().ClearSimCache();
    }

    GetSoundPlayer()->QuietAll();
    _gd.m_bQuitGamePlay = true;
    _app.m_pGameStateMan->KillState();
    GetSimulator()->SetMode(cSimulator::kNotRunning);
    GetSimulator()->Pause();
}

bool ELiveMode::IsReadyForUpdate()
{
    if (_gd.m_bMUQuitBackToMainMenu)
    {
        E_ASSERT(IsInitialized());
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            GotoStartMode();
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            QuitToMainMenu();
            _gd.m_bQuittingToMainMenu = true;
            _gd.m_bMUQuitBackToMainMenu = false;
        }
        return false;
    }

    if (!IsInitialized())
    {
        StateMachineManager::GetManager()->FindMachineById('SIMS')->CallState(TheSimsStateMachine::kStateLiveModeInit);
        return false;
    }

    _gd.m_bInGamePlay = true;
    if (_gd.m_bCenterOnSelected)
    {
        if (--_gd.m_iCenterOnSelectedDelayFrames <= 0)
        {
            _gd.m_bCenterOnSelected = false;
            _gd.GetPlayerCamera()->CenterOnSelectedSim();
        }
        _gd.m_bUpdateWalls = true;
    }

    if (m_bGoingToNeighborhoodMode)
    {
        if (_globals.m_bStoryModeTransferHouses)
        {
            ChangeHouse();
        }
        else
        {
            QuitToMainMenu();
            return false;
        }
    }

    if (m_bStoryModeIntroScreenUp == true)
    {
        m_bStoryModeIntroScreenUp = false;
        GetSimulator()->Resume();
        return false;
    }

    return true;
}

void ELiveMode::UpdateIntroCamera()
{
    E_ASSERT(m_introCameraState != INTROCAMERA_NONE);

    if (!_globals.IsTransitionLoad() || _globals.Cheats.m_configSkipLotIntro ||
        _globals.m_bAutotestTurnOffTheDamnIntroCamBecauseItsFIngBROKEN)
    {
        m_introCameraState = INTROCAMERA_NONE;
        m_waitTimer = 0.0f;
        _globals.m_casIntroCamType = CasMediator::kCasModeNewGame;
        _globals.m_pCameraDirector->Reset();
        _globals.m_pCameraDirector->LetterBox(false);
        _gd.GetPlayerCamera()->Reset();
        SetDontDraw(false);
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        LoadingScreenStateMachine::LoadFinishing();
        return;
    }

    bool exitStage = false;
    switch (m_introCameraState)
    {
        case INTROCAMERA_TRIGGERED:
            if (GetObjectModule()->IsFamilyMemberAwakeAndVisible() && _globals._pCurCameraDirector &&
                _globals._pCurCam && _globals._pSelectedSim && _globals._pSelectedSim->GetESimPerson() &&
                !GetSimulator()->IsStalled())
            {
                m_waitTimer -= _dtlim15;
                if (m_waitTimer < 0.0f)
                {
                    EMat4 simMat(_globals._pSelectedSim->GetESimPerson()->GetOrient());
                    if (simMat[3] != EVec3(0.0f))
                    {
                        exitStage = true;
                    }
                }
            }

            if (!exitStage)
            {
                break;
            }

            m_introCameraState = INTROCAMERA_INTOGAME;
            _globals.m_casIntroCamType = CasMediator::kCasModeNewGame;
            _globals.m_pCameraDirector->Reset();
            _globals.m_pCameraDirector->LetterBox(false);
            _gd.GetPlayerCamera()->Reset();
            SetDontDraw(false);
            _globals.SetUIUpdateEnable(true);
            _globals.SetUIDrawEnable(true);
            if (_globals.GetTransitionType() == Globs::kTTSavedGame)
            {
                LoadingScreenStateMachine::LoadFinishing();
            }
            break;

        case INTROCAMERA_WAITTOSTART:
            if (StartIntroCamera(_globals.m_pCameraDirector, _gd.GetPlayerCamera()))
            {
                m_introCameraState = INTROCAMERA_STARTED;
            }
            else
            {
                m_introCameraState = INTROCAMERA_NONE;
                _globals.m_casIntroCamType = CasMediator::kCasModeNewGame;
                _globals.m_pCameraDirector->Reset();
            }
            SetDontDraw(false);
            break;

        case INTROCAMERA_STARTED:
            if (_globals.m_pCameraDirector &&
                (!_globals.m_pCameraDirector->IsInControl() || _globals.m_pCameraDirector->IsLockedState()))
            {
                m_introCameraState = INTROCAMERA_WAITFOREDITHCAM;
                _globals.m_pCameraDirector->SetHoldState(0.0f);
                _globals.m_pCameraDirector->Enable();
                m_waitTimer = kEdithCameraTimeout;
            }
            break;

        case INTROCAMERA_WAITFOREDITHCAM:
            if (_globals.m_pCameraDirector->IsInControl() && !_globals.m_pCameraDirector->IsHoldState())
            {
                _globals.m_pCameraDirector->SetIsIntroPlaying(true);
                m_introCameraState = INTROCAMERA_INTOGAME;
            }
            else if (!GetSimulator()->IsStalled())
            {
                m_waitTimer -= _dtlim15;
                if (m_waitTimer < 0.0f)
                {
                    m_waitTimer = 0.0f;
                    if (EndIntroCamera(_globals.m_pCameraDirector, _gd.GetPlayerCamera()))
                    {
                        m_introCameraState = INTROCAMERA_INTERPTOGAME;
                    }
                }
            }
            break;

        case INTROCAMERA_INTERPTOGAME:
            if (_globals.m_pCameraDirector && !_globals.m_pCameraDirector->IsInControl())
            {
                m_introCameraState = INTROCAMERA_INTOGAME;
            }
            break;
        case INTROCAMERA_INTOGAME:
            _globals.m_pCameraDirector->Enable();
            m_introCameraState = INTROCAMERA_NONE;
            _globals.m_casIntroCamType = CasMediator::kCasModeNewGame;
            break;
        default:
            m_introCameraState = INTROCAMERA_NONE;
            _globals.m_casIntroCamType = CasMediator::kCasModeNewGame;
            break;
    }
}

void ELiveMode::Update()
{
    if (!IsReadyForUpdate())
    {
        return;
    }

    if (!m_bSettingUp)
    {
        _globals.SetCameraDirector(_globals.m_pCameraDirector);
        _globals.SetCam(_gd.GetPlayerCamera());
    }
    if (_gd.GetPlayerCamera())
    {
        CameraManager::GetSingleton()->SetCamera(_gd.GetPlayerCamera());
    }

    GetSimulator()->Simulate();
    _globals.m_pCameraDirector->Update();
    if (m_introCameraState != INTROCAMERA_NONE)
    {
        UpdateIntroCamera();
    }

    GetRoomManager()->UpdateRooms();
    _globals.m_pSpriteMan->Update();
    if (_gd.m_bMUQuitBackToMainMenu)
    {
        return;
    }

    if (!m_bSettingUp)
    {
        float speedMult;
        bool animpaused = GetSimulator()->IsPausedAtAll();
        if (animpaused)
        {
            speedMult = 0.0f;
        }
        else
        {
            speedMult = GetSimulator()->GetSpeedMultiplier();
        }
        _gamedt = speedMult * _dt;
    }
    else
    {
        _gamedt = 0.0f;
    }

    if (_globals._pCurHouse)
    {
        ESimsCam* pCam = NULL;
        if (!m_bSettingUp)
        {
            pCam = _gd.GetPlayerCamera();
        }
        if (pCam)
        {
            _globals.SetCameraDirector(_globals.m_pCameraDirector);
            _globals.SetCam(pCam);
        }
        _globals._pCurHouse->Update();
    }

    SequenceManager::GetSingleton()->UpdateSequenceManager(_dt);
    if (_globals.m_pPiP)
    {
        _globals.m_pPiP->Update();
    }
    GetSimulator()->RestoreTrueDt();
    _globals.m_pVibrate->UpdateVibration();

    short freeWillOverride = GetSimulator()->GetGlobal(cSimulator::kSimGlobalFreeWillOverride);
    if (freeWillOverride == -1)
    {
        cXObject::SetFreeWill(_globals.m_pOptionsRecon->m_bFreeWill);
        cXObject::SetFreeWillClassic(_globals.m_pOptionsRecon->m_bFreeWillClassic);
    }
    else
    {
        freeWillOverride = ECLAMP(freeWillOverride, 0, 1);
        cXObject::SetFreeWill(freeWillOverride == 1);
        cXObject::SetFreeWillClassic(freeWillOverride == 1);
    }

    if (_globals.m_bGotoNeighborhoodMode || _globals.m_bGotoTransportMode)
    {
        GetNeighborhood()->SaveHouse(GetNghResFile());
        GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
        if (_globals._pCurHouse)
        {
            _globals.m_NeighborhoodHouseNum = _globals._pCurHouse->GetLotNum();
        }

        if (_globals.m_bGotoNeighborhoodMode)
        {
            _globals.m_bGotoNeighborhoodMode = false;
            m_bGoingToNeighborhoodMode = true;
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
            _globals.m_pVibrate->StopAllVibration();
        }
        else if (_globals.m_bGotoTransportMode)
        {
            GetSimulator()->SetMode(cSimulator::kNotRunning);
            GetSimulator()->Pause();
            _globals.m_bGotoNeighborhoodMode = false;
            _globals.m_bGotoTransportMode = false;
        }
    }

    if (_globals.m_bGotoStartMode == true)
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            GotoStartMode();
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            _globals.m_bGotoStartMode = false;
        }
    }

    if (!_globals._pCurHouse)
    {
        return;
    }
    if (m_bSettingUp)
    {
        return;
    }

    float interactorUpdateTime = _dt;
    if (GetSimulator() && GetSimulator()->IsPausedAtAll())
    {
        interactorUpdateTime = 0.0f;
    }
    InteractorModule::InteractorManager::GetSingleton()->Update(interactorUpdateTime);

    CameraManager::GetSingleton()->Update();
    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
    bool moved = false;
    if (pCam && pCam->GetbMoved())
    {
        moved = true;
    }
    if (moved)
    {
        GetSoundPlayer()->NotifyViewChange();
    }
}

void ELiveMode::Draw(ERC* prc)
{
    if (m_bDontDraw)
    {
        return;
    }
    if (!IsInitialized())
    {
        return;
    }

    DrawMain(prc);
    if (m_bStoryModeIntroScreenUp == true)
    {
        if (m_bAskingToSave == true && !_globals.m_bDisableSave)
        {
            _app.m_pFullWindow->Select(prc);
            _globals.m_pWhiteShader->Select(prc, 0);
            prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0, 1), EVec2(1, 0), EVec4(0.0f, 0.0f, 0.0f, 0.5f), 0.0f);
            return;
        }

        static float Accumulator = 0.0f;
        static bool FlipFlop = true;
        Accumulator += _dt;
        if (Accumulator > 1.0f)
        {
            Accumulator = 0.0f;
            FlipFlop = (!FlipFlop);
        }

        if (FlipFlop == true)
        {
            const unsigned short* string = _globals.GetLiveModeMenuUIString("start_storymode_house");
            _globals.m_pFont->SetSize(18.0f, 1.0f, true);
            _globals.m_pFont->SetColor(_WHITE);
            _globals.m_pFont->Select(prc);
            EVec2 Dimensions = _globals.m_pFont->GetStringSize(string, NULL, true);

            EVec2 Pos;
            _globals.m_pFont->SetColor(_BLACK);
            Pos.x = kStartHouseTextOffsetX + (0.5f - 0.5f * Dimensions.x) + 1.0f / _pGfx->GetScreenXSize();
            Pos.y = kStartHouseTextY + 1.0f / _pGfx->GetScreenYSize();
            _globals.m_pFont->Draw(prc, string, Pos, E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL,
                                   true);

            _globals.m_pFont->SetColor(_WHITE);
            Pos.x = kStartHouseTextOffsetX + (0.5f - 0.5f * Dimensions.x);
            Pos.y = kStartHouseTextY;
            _globals.m_pFont->Draw(prc, string, Pos, E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL,
                                   true);
        }
    }
    else if (m_bGoingToNeighborhoodMode)
    {
        _pGfx->Flush();
    }
    else if (_globals._pCurHouse && _globals._pCurHouse->GetRLevel())
    {
        m_BackgroundColorSet = true;
        EVec3 ambient;
        EDirLight directional;
        _globals._pCurHouse->GetRLevel()->GetSunLight(ambient, directional);

        EVec3 bgColor;
        float mixRatio = 0.9f;
        bgColor = ambient * mixRatio + directional.vColor * (1.0f - mixRatio);
        _globals.SetBackgroundColor(bgColor[0], bgColor[1], bgColor[2]);
    }
}

void ELiveMode::PauseAllSounds() {}

void ELiveMode::DrawPlayerDivider(ERC* prc)
{
    static float s_alpha = 0.18f;
    static float s_repeat = 1.28f;
    static float s_width = 0.04f;

    m_p2PlayerDivShad->Select(prc, 0);
    prc->Rect(EVec2(0.5f - 0.5f * s_width, 0.0f), EVec2(0.5f + 0.5f * s_width, 1.0f), EVec2(0.0f, s_repeat),
              EVec2(1.0f, 0.0f), EVec4(1.0f, 1.0f, 1.0f, s_alpha), 0.0f);
}

void ELiveMode::DrawMain(ERC* prc)
{
    ESimsCam* pCam = NULL;
    if (!m_bSettingUp)
    {
        pCam = _gd.GetPlayerCamera();
    }

    if (pCam)
    {
        _globals.SetCameraDirector(_globals.m_pCameraDirector);
        _globals.SetCam(pCam);

        E3DWindow* win = pCam->GetWin();
        win->SetProjection(pCam->GetFov() * _pGfx->GetActualScreenYSize() / _pGfx->GetActualScreenXSize(),
                           _pGfx->GetScreenAspect(), pCam->GetNearPlane(), pCam->GetFarPlane());
        win->SetFrustumType(E_FRUSTUM_FULL);
        win->SetViewport(TRect<float>(0, 0, 1, 1));
        win->Select(prc);

        _globals.m_renderPass = 0;
        prc->ModelMatrixId();
        if (_globals._pCurHouse)
        {
            InteractorModule::InteractorManager::GetVisualizer()->SetupDrawCallback(_globals._pCurHouse, 0);
            _globals.m_pSpriteMan->DrawIntoOrderTable();
            _globals._pCurHouse->Draw(prc);
            if (_globals.m_pPiP)
            {
                _globals.m_pPiP->Draw(prc);
            }
        }

        prc->ModelMatrixId();
        if (!_globals._pCurHouse)
        {
            _globals.m_pSpriteMan->DrawDirectly(prc);
        }

        _globals._pCurCameraDirector->Draw(prc);
        _globals._pCurCam->DrawCameraInfo(prc);
        RenderPostProcessEffects(0, prc);
    }

    if (_globals._pCurCam)
    {
        _globals._pCurCam->GetWin()->Select(prc);
    }
}

void ELiveMode::TriggerIntroCamera(CameraDirector* pCameraDirector)
{
    m_introCameraState = INTROCAMERA_TRIGGERED;
    if (pCameraDirector)
    {
        pCameraDirector->SetLockState();
        pCameraDirector->Disable();
        SetDontDraw(true);
        pCameraDirector->SetIsIntroPlaying(true);
    }
}

bool ELiveMode::StartIntroCamera(CameraDirector* pCameraDirector, ESimsCam* pCamera)
{
    const ERQTable<AnimRef>* pAnimRefTable;
    const char* szQuery;

    if (pCamera)
    {
        pCamera->Reset();
    }

    if (pCameraDirector)
    {
        pCameraDirector->Enable();
        if (pCamera)
        {
            pCameraDirector->RegisterCurrentCamera(pCamera, true);
        }

        ERQuickdata* pObjectData = _quickdataman.AddRef(kQuickData_simsobjects, NULL, 0);
        pObjectData->GetTable<AnimRef>("AnimRef", &pAnimRefTable);
        const AnimRef* pAnimRef = NULL;
        EString strIntroCameraName;

        switch (_globals.m_casIntroCamType)
        {
            case CasMediator::kCasModeNewGame:
                m_currIntoCameraLevel = GetNghResFile()->GetCurrentHouse() - 1;
                strIntroCameraName.Format("cam_intro_lot%02u_story_part01", m_currIntoCameraLevel + 1);
                szQuery = strIntroCameraName.c_str();
                break;
            default:
                szQuery = "cam_transition_cas_exit";
                break;
        }

        if (szQuery)
        {
            pObjectData->GetRow<AnimRef>(pAnimRefTable, szQuery, &pAnimRef);
        }
        if (!pAnimRef)
        {
            return false;
        }

        bool relative = false;
        if (_globals.m_casIntroCamType != CasMediator::kCasModeNewGame && pCameraDirector && pCamera &&
            _globals._pSelectedSim && ((TreeSim*)_globals._pSelectedSim)->GetESimPerson())
        {
            pCameraDirector->AttachDummy(NULL,
                                         (EMat4*)&((TreeSim*)_globals._pSelectedSim)->GetESimPerson()->GetOrient());
            relative = true;
        }

        if (pCameraDirector->StartAnim(pAnimRef, relative, false))
        {
            pCamera->SetActiveNoiseSetting(CAMERA_NOISE_SETTING_PRIMITVE_0);
            pCameraDirector->Update();
            pCameraDirector->Disable();
            return true;
        }
    }

    return false;
}

bool ELiveMode::EndIntroCamera(CameraDirector* pCameraDirector, ESimsCam* pCamera) const
{
    float time;
    bool ret = pCameraDirector && GetObjectModule()->IsFamilyMemberAwakeAndVisible();
    if (ret)
    {
        switch (_globals.m_casIntroCamType)
        {
            case CasMediator::kCasModeNewGame:
            {
                int level = GetNghResFile()->GetCurrentHouse() - 1;
                if (level == kLotDeepJungle - 1 || level == kLotWestRiverPlains - 1 || level == kLotEastRiverPlains - 1)
                {
                    time = 0.0f;
                }
                else
                {
                    time = 1.0f;
                }
                break;
            }
            default:
                break;
        }

        pCameraDirector->Enable();
        pCameraDirector->ReleaseToGameCamera();
        if (pCamera)
        {
            pCamera->SetActiveNoiseSetting(CAMERA_NOISE_OFF);
        }
    }

    return ret;
}

void ProfileLoadStages_Init() {}

void ProfileLoadStages_Tick(int) {}

void ProfileLoadStages_Done() {}

void ProfileLoadStages_Log() {}

void ProfileLoadStages_LoadingScreenStart(unsigned int) {}
