#include "target/game/ui/targets/houseselectmap.h"
#include "common/base/core/e_version.h"
#include "target/game/fader.h"
#include "target/game/camera.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/weather/weather_manager.h"
#include "common/engine/effects/frameeffects.h"
#include "common/engine/core/e_engine.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/iobject.h"
#include "common/engine/graphics/e_window.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include "target/game/level/e_levelman.h"
#include "target/game/level/e_idirlight.h"
#include "target/game/level/e_iamblight.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/effects/effectsmanager.h"
#include "common/engine/effects/frameeffectsmanager.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_string.h"

#include <stdlib.h>
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/levels.h"
#include "target/game/assets/models.h"
#include "common/base/e_standard_macros.h"

enum NextLotLoadState
{
    kNextLotLoadStateWaiting = 0,
    kNextLotLoadStateFadingIn = 1,
    kNextLotLoadStateStartingLoad = 2,
    kNextLotLoadStateLoading = 3,
    kNextLotLoadStateFadingOut = 4
};

static const int kNumRandomLots = 26;

RandomLotInfo CHouseSelectMap::s_lots[kNumRandomLots] = {
    { 1, EVec3(11.0f, 9.0f, 1.25f), EVec3(15.0f, 12.0f, 1.5f) },
    { 3, EVec3(24.39f, 9.76f, 2.44f), EVec3(35.37f, 37.8f, -1.22f) },
    { 4, EVec3(13.5f, 4.5f, 1.65f), EVec3(14.5f, 9.5f, 1.6f) },
    { 5, EVec3(38.7f, 5.3f, 2.0f), EVec3(36.5f, 9.75f, 2.0f) },
    { 6, EVec3(2.8f, 10.0f, 3.8f), EVec3(10.0f, 9.0f, 3.4f) },
    { 7, EVec3(18.29f, 67.07f, 3.66f), EVec3(30.0f, 50.0f, 2.7f) },
    { 8, EVec3(1.22f, 37.8f, 7.32f), EVec3(11.88f, 34.32f, 0.9f) },
    { 9, EVec3(39.02f, 24.39f, 2.9f), EVec3(35.6f, 24.2f, 2.9f) },
    { 10, EVec3(9.76f, 28.05f, 1.75f), EVec3(13.85f, 29.0f, 1.65f) },
    { 11, EVec3(50.2f, 18.0f, 12.4f), EVec3(44.0f, 16.85f, 12.0f) },
    { 12, EVec3(26.35f, 2.0f, 8.2f), EVec3(29.24f, 6.0f, 8.2f) },
    { 13, EVec3(4.5f, 9.0f, 2.0f), EVec3(9.04f, 11.0f, 2.0f) },
    { 14, EVec3(34.0f, 4.0f, 2.5f), EVec3(31.35f, 12.7f, 2.2f) },
    { 15, EVec3(56.75f, 33.84f, 5.0f), EVec3(53.07f, 30.46f, 4.75f) },
    { 16, EVec3(13.41f, 12.2f, 3.5f), EVec3(18.29f, 26.83f, 2.44f) },
    { 17, EVec3(6.1f, 10.98f, 1.22f), EVec3(8.54f, 13.31f, 1.22f) },
    { 18, EVec3(12.4f, 0.0f, 1.25f), EVec3(12.25f, 4.5f, 1.4f) },
    { 19, EVec3(57.32f, 3.66f, 2.25f), EVec3(54.5f, 5.5f, 2.0f) },
    { 20, EVec3(73.26f, 8.29f, 20.84f), EVec3(58.5f, 11.5f, 12.6f) },
    { 21, EVec3(36.5f, 57.25f, 14.3f), EVec3(34.0f, 43.5f, 8.0f) },
    { 22, EVec3(14.63f, 60.98f, 20.73f), EVec3(36.59f, 25.91f, 15.85f) },
    { 23, EVec3(28.13f, 36.7f, 4.5f), EVec3(29.55f, 20.38f, 4.0f) },
    { 24, EVec3(22.63f, 38.26f, 13.6f), EVec3(27.18f, 36.18f, 11.66f) },
    { 25, EVec3(58.28f, 27.09f, 3.53f), EVec3(42.44f, 31.27f, 3.21f) },
    { 26, EVec3(0.55f, 25.33f, 2.17f), EVec3(6.16f, 25.68f, 2.0f) },
    { 27, EVec3(37.8f, 7.32f, 17.07f), EVec3(8.17f, 13.31f, 1.5f) },
};
const float CHouseSelectMap::s_fNextLotBaseWaitTime = 15.0f;
const float CHouseSelectMap::kFadeOutTime = 1.25f;
const float CHouseSelectMap::kFadeInTime = 0.75f;

CHouseSelectMap::CHouseSelectMap()
    : m_pCamera(NULL)
    , m_nNumChooseableLots(0)
    , m_nRandomLotIndex(0)
    , m_pWorldBg(NULL)
    , m_nLevelID(0)
    , m_pWorldSceneryModel(NULL)
    , m_pWorldSceneryAnim(NULL)
    , m_pWorldSceneryChar(NULL)
    , m_pWorldSceneryInstance(NULL)
    , m_pWorldSimObjModel(NULL)
    , m_pAC(NULL)
    , m_timeInHours(6.0f)
    , m_timeScale(1800.0f)
    , m_dt(0.0f)
    , m_nLotDatasetID(0)
    , m_bAnimateEnable(true)
    , m_bWaitingForWorldLoad(false)
    , m_bWaitingForDatasetLoad(false)
    , m_nNextLoadState(kNextLotLoadStateWaiting)
    , m_fNextLotWaitTime(s_fNextLotBaseWaitTime)
    , m_nNextRandomLotIndex(0)
    , m_pNextWorldBg(NULL)
    , m_nNextLevelID(0)
    , m_nNextLotDatasetID(0)
    , m_bWaitingForNextWorldLoad(false)
    , m_bWaitingForNextDatasetLoad(false)
    , m_bNextLotCountdownPaused(false)
{
    WeatherManager* pWeatherManager = GetWeatherManager();
    if (pWeatherManager)
    {
        pWeatherManager->Reset();
    }

    if (_globals.Cheats.m_bUseAlternateMainMenu)
    {
        unsigned int nClockCycleCount = GetClockCycleCount();
        srand(nClockCycleCount);
        m_nNumChooseableLots = kNumRandomLots;
        m_nRandomLotIndex = rand() % m_nNumChooseableLots;

        char* szHouseName = GetHouseNameText(s_lots[m_nRandomLotIndex].nLotNumber);
        m_nLevelID = _globals.GetHouseLevelId(szHouseName);

        m_timeScale = 600.0f;
        m_currentTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
                              GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);

        m_bWaitingForDatasetLoad = true;
        m_nLotDatasetID = LoadHousePreloadDataset(s_lots[m_nRandomLotIndex].nLotNumber, "");
        m_pWorldBg = NULL;
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_main);
        m_bWaitingForWorldLoad = true;
    }
    else
    {
        m_nLevelID = kLevel_worldmap;
        EString strWorldMapDataset;
        strWorldMapDataset.Format("worldmap");
        m_nLotDatasetID = EResourceManager::CalcId(strWorldMapDataset.c_str(), true);
        if (_datasetman.IsValid(m_nLotDatasetID))
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_main);
            m_bWaitingForDatasetLoad = true;
            m_bWaitingForWorldLoad = true;
            _datasetman.AddRefAsync(strWorldMapDataset.c_str());
        }
        else
        {
            m_bWaitingForDatasetLoad = false;
            m_nLotDatasetID = 0;
            m_bWaitingForWorldLoad = true;

            m_pWorldBg = (ERLevel*)_levelman.AddRefAsync(m_nLevelID);
            if (m_pWorldBg)
            {
                LoadingScreenStateMachine::LoadFinishing();
                Reset();
            }
            else
            {
                LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_main);
            }
        }
    }

    if (!_globals.Cheats.m_bUseAlternateMainMenu)
    {
        m_pWorldSceneryModel = (ERModel*)_modelman.AddRefAsync(kModel_neighborhoodmap);
        m_pWorldSceneryAnim = (ERAnim*)_animman.AddRefAsync(kAnimation_o_neighborhoodmap);
        m_pWorldSceneryChar = (ERCharacter*)_characterman.AddRefAsync(kCharacter_neighborhoodmap);
        m_worldSceneryObjAnimDef.SetModelID(kModel_neighborhoodmap);
        m_worldSceneryObjAnimDef.SetAnimationID(kAnimation_o_neighborhoodmap);
    }

    m_pCamera = new ESimsCam;
    if (m_pCamera)
    {
        m_pCamera->ForceFullScreenViewport();
        m_pCamera->GetWin()->SetFrustumType(E_FRUSTUM_FULL);
        m_pCamera->SetFov(45.0f);
        m_pCamera->SetZoom(m_pCamera->m_params->m_maxZoom);
        m_pCamera->UpdateWin();
    }

    if (m_pWorldBg)
    {
        Reset();
    }
}

CHouseSelectMap::~CHouseSelectMap()
{
    DeallocateNextLot();
    DeallocateCurrentLot();

    CameraDirector* pCamDir = _globals.m_pCameraDirector;
    if (pCamDir)
    {
        pCamDir->Disable();
    }

    SAFE_DELETE(m_pCamera);

    if (_globals.Cheats.m_bUseAlternateMainMenu)
    {
        WeatherManager* pWeatherManager = GetWeatherManager();
        pWeatherManager->SetForceRain(false);
        pWeatherManager->SetLightningSpeedMultiplier(1.0f);
        pWeatherManager->SetLightningRateMultiplier(1.0f);
    }
}

void CHouseSelectMap::DeallocateCurrentLot()
{
    if (m_nLotDatasetID)
    {
        _datasetman.DelRefAsync(m_nLotDatasetID, EResourceManager::DISABLE_CACHING);
        m_nLotDatasetID = 0;
        m_bWaitingForDatasetLoad = false;
    }

    if (m_pWorldBg)
    {
        Effects::EffectsManager::GetSingleton()->DeleteAll();
        if (!_globals.Cheats.m_bUseAlternateMainMenu)
        {
            SAFE_DELETE(m_pWorldSceneryInstance);
            m_pWorldSimObjModel = NULL;
        }

        _pEngine->SetCurrentLevel(NULL);
        m_pWorldBg = NULL;
        m_bWaitingForWorldLoad = false;

        FrameEffectsManager* feMgr = _globals._pCurCameraDirector->GetFrameEffectsManager();
        if (feMgr)
        {
            DepthOfField* dofObj = feMgr->DepthOfFieldObject();
            if (dofObj && dofObj->GetEffectState() != FrameEffect::kNotRunning)
            {
                dofObj->Enable(false);
            }
        }
    }

    if (!_globals.Cheats.m_bUseAlternateMainMenu)
    {
        _modelman.DelRefAsync(kModel_neighborhoodmap, EResourceManager::ENABLE_CACHING);
        _animman.DelRefAsync(kAnimation_o_neighborhoodmap, EResourceManager::ENABLE_CACHING);
        _characterman.DelRefAsync(kCharacter_neighborhoodmap, EResourceManager::ENABLE_CACHING);
    }

    if (m_nLevelID)
    {
        _levelman.DelRefAsync(m_nLevelID, EResourceManager::ENABLE_CACHING);
    }
}

void CHouseSelectMap::DeallocateNextLot()
{
    if (m_nNextLotDatasetID)
    {
        _datasetman.DelRefAsync(m_nNextLotDatasetID, EResourceManager::DISABLE_CACHING);
        m_nNextLotDatasetID = 0;
        m_bWaitingForNextDatasetLoad = false;
    }
    if (m_pNextWorldBg)
    {
        m_pNextWorldBg = NULL;
        m_bWaitingForNextWorldLoad = false;
    }
    if (m_nNextLevelID)
    {
        _levelman.DelRefAsync(m_nNextLevelID, EResourceManager::ENABLE_CACHING);
    }
}

void CHouseSelectMap::Reset()
{
    m_bWaitingForWorldLoad = false;
    _pEngine->SetCurrentLevel(m_pWorldBg);

    WeatherManager* pWeatherManager = GetWeatherManager();
    if (_globals.Cheats.m_bUseAlternateMainMenu)
    {
        if (pWeatherManager->IsSuspended())
        {
            pWeatherManager->Resume(m_currentTime);
        }
        else
        {
            pWeatherManager->SetCurrentTime(m_currentTime);
        }

        pWeatherManager->SetLevelData(s_lots[m_nRandomLotIndex].nLotNumber);
        pWeatherManager->SetForceRain(true);
        pWeatherManager->SetLightningSpeedMultiplier(1.0f);
        pWeatherManager->SetLightningRateMultiplier(75.0f / m_timeScale);

        m_pWorldBg->CreateMidLotObjects();
        m_pWorldBg->SetDayNightLightTable(_globals.GetHouseLightingSequence(s_lots[m_nRandomLotIndex].nLotNumber));
    }
    else
    {
        m_pWorldBg->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
    }
    m_pWorldBg->SetSunYawOffset(0.0f);

    if (!_globals.Cheats.m_bUseAlternateMainMenu)
    {
        EIDirLight* pSun = m_pWorldBg->GetSun();
        pSun->SetDir(EVec3(0.5773f, 0.5773f, -0.5773f));
        pSun->SetColor(EVec3(1.0f, 1.0f, 1.0f));
        pSun->SetIntensity(1.5f);

        EIDirLight* pMoon = m_pWorldBg->GetMoon();
        pMoon->SetDir(EVec3(0.5773f, 0.5773f, -0.5773f));
        pMoon->SetColor(EVec3(1.0f, 1.0f, 1.0f));
        pMoon->SetIntensity(0.0f);

        EIAmbLight* pSunAmbient = m_pWorldBg->GetSunAmbient();
        pSunAmbient->SetColor(EVec3(0.9f, 0.9f, 1.0f));
        pSunAmbient->SetIntensity(0.3f);

        m_pWorldBg->m_sunShadowIntensity = 1.0f;
    }

    m_pWorldBg->SetRoomCount(1);
    Level::CreatedLightingEntry lighting;
    m_pWorldBg->OutsideLightsInit(m_timeInHours, lighting.lightingEntry);
    m_pWorldBg->ResetLightLocations();
    m_pWorldBg->InitializeLightingGrid();
    if (!_globals.Cheats.m_bUseAlternateMainMenu)
    {
        m_pWorldBg->Update();
    }

    CameraDirector* pCamDir = _globals.m_pCameraDirector;
    if (pCamDir)
    {
        _globals.SetCameraDirector(pCamDir);
        pCamDir->RegisterCurrentCamera(m_pCamera, true);
        pCamDir->Enable();

        if (!_globals.Cheats.m_bUseAlternateMainMenu)
        {
            pCamDir->StartAnim(kAnimation_cam_intro_worldmap, false, false);
        }
        else
        {
            EVec3 vUp(0.0f, 0.0f, 1.0f);
            m_pCamera->SetAnimationMode(kCameraAnimationOverride, NULL, NULL, true);
            m_pCamera->ForcePosition(s_lots[m_nRandomLotIndex].cameraEye, s_lots[m_nRandomLotIndex].cameraTarget, vUp);
        }
    }

    if (_globals.Cheats.m_bUseAlternateMainMenu)
    {
        if (m_nLotDatasetID)
        {
            _datasetman.DelRef(m_nLotDatasetID, EResourceManager::DISABLE_CACHING);
            m_nLotDatasetID = 0;
        }

        if (m_nNumChooseableLots > 1)
        {
            do
            {
                m_nNextRandomLotIndex = rand() % m_nNumChooseableLots;
            } while (m_nNextRandomLotIndex == m_nRandomLotIndex);
        }

        m_bWaitingForNextDatasetLoad = false;
        m_fNextLotWaitTime = s_fNextLotBaseWaitTime;
        m_bWaitingForNextWorldLoad = false;
    }
}

void CHouseSelectMap::ResetToNextLot()
{
    m_bWaitingForNextWorldLoad = false;
    m_pWorldBg = m_pNextWorldBg;
    m_pNextWorldBg = NULL;
    m_nLevelID = m_nNextLevelID;
    m_nNextLevelID = 0;
    m_nLotDatasetID = m_nNextLotDatasetID;
    m_nNextLotDatasetID = 0;
    m_nRandomLotIndex = m_nNextRandomLotIndex;
    m_nNextRandomLotIndex = 0;
    Reset();
}

void CHouseSelectMap::Update()
{
    if (!UpdateLoad())
    {
        return;
    }

    if (m_pWorldBg)
    {
        if (!_globals.Cheats.m_bUseAlternateMainMenu)
        {
            if (!m_pWorldSceneryModel)
            {
                m_pWorldSceneryModel = (ERModel*)_modelman.GetRef(kModel_neighborhoodmap);
            }
            if (!m_pWorldSceneryAnim)
            {
                m_pWorldSceneryAnim = (ERAnim*)_animman.GetRef(kAnimation_o_neighborhoodmap);
            }
            if (!m_pWorldSceneryChar)
            {
                m_pWorldSceneryChar = (ERCharacter*)_characterman.GetRef(kCharacter_neighborhoodmap);
            }

            if (m_pWorldSceneryModel && m_pWorldSceneryAnim && m_pWorldSceneryChar && !m_pWorldSceneryInstance)
            {
                m_pWorldSceneryInstance = m_pWorldSimObjModel = new ISimsObjectModel;
                m_pWorldBg->InsertInstance(m_pWorldSceneryInstance, NULL);
                m_pWorldSimObjModel->InsertSubModelsInHouse(m_pWorldBg);

                EAnimController* pAc = m_pWorldSimObjModel->GetAnimController();
                m_pWorldSimObjModel->SetModel(kModel_neighborhoodmap, false, NULL, pAc);
                m_pWorldSimObjModel->Create(NULL, NULL);

                pAc->Init(kCharacter_neighborhoodmap, E_AC_OBJECT_TYPE, 0);
                pAc->SetModelScaler(m_pWorldSceneryModel->m_scaler);
                pAc->SetTrackAnim(E_AC_RUNS_ON_MAIN_TRACK, kAnimation_o_neighborhoodmap, E_AC_BLEND_DEFAULT, -1.0f,
                                  NULL);
                pAc->SetGlobalSpeed(1.0f);
                pAc->SetPostComputeCallback(NULL, (unsigned int)this);
                m_pAC = pAc;
            }

            if (m_pWorldSimObjModel)
            {
                _gamedt = _dt;
                EAnimController* ac = m_pWorldSimObjModel->GetAnimController();
                if (ac)
                {
                    ac->SetAllTrackSpeed(m_bAnimateEnable ? 1.0f : 0.0f);
                }
                m_pWorldSimObjModel->UpdateAnim(&m_worldSceneryObjAnimDef);
            }
        }

        if (_globals.m_pCameraDirector)
        {
            EAnimController* ac = _globals.m_pCameraDirector->GetAnimController();
            if (ac)
            {
                ac->SetAllTrackSpeed(m_bAnimateEnable ? 1.0f : 0.0f);
            }
            _globals.m_pCameraDirector->Update();
        }

        WeatherManager* pWeatherManager = GetWeatherManager();
        if (_globals.Cheats.m_bUseAlternateMainMenu)
        {
            m_dt = m_bAnimateEnable ? _dt * m_timeScale : 0.0f;
            float dt = m_dt;
            short nDeltaHours = dt / 3600.0f;
            dt = dt - nDeltaHours * 3600.0f;
            short nDeltaMinutes = dt / 60.0f;
            short nDeltaSeconds = dt - nDeltaMinutes * 60.0f;

            m_timeInHours += nDeltaHours + nDeltaMinutes / 60.0f + nDeltaSeconds / 3600.0f;
            while (m_timeInHours >= 24.0f)
            {
                m_timeInHours -= 24.0f;
            }

            m_currentTime.AddTime(0, 0, 0, nDeltaHours, nDeltaMinutes, nDeltaSeconds);
            pWeatherManager->SetShaderDT(_dt);
            pWeatherManager->Update(m_currentTime);

            Level::CreatedLightingEntry lighting;
            m_pWorldBg->OutsideLightsUpdate(m_timeInHours, lighting.lightingEntry, true);
            m_pWorldBg->Update();
        }
        else
        {
            m_dt = m_bAnimateEnable ? (1.0f / 3600.0f) * _dt * m_timeScale : 0.0f;
            m_timeInHours += m_dt;
            while (m_timeInHours >= 24.0f)
            {
                m_timeInHours -= 24.0f;
            }

            Level::CreatedLightingEntry lighting;
            m_pWorldBg->OutsideLightsUpdate(m_timeInHours, lighting.lightingEntry, false);
            m_pWorldBg->Update();
        }
    }

    UpdateController();
    UpdateNextLotLoad();
}

bool CHouseSelectMap::UpdateLoad()
{
    if (m_bWaitingForDatasetLoad && m_nLotDatasetID)
    {
        if (_datasetman.GetRef(m_nLotDatasetID))
        {
            m_bWaitingForDatasetLoad = false;
            m_pWorldBg = (ERLevel*)_levelman.AddRefAsync(m_nLevelID);
            if (m_pWorldBg)
            {
                LoadingScreenStateMachine::LoadFinishing();
                Reset();
                return true;
            }
            m_bWaitingForWorldLoad = true;
        }
        else
        {
            return false;
        }
    }

    if (m_bWaitingForWorldLoad && !m_pWorldBg)
    {
        m_pWorldBg = (ERLevel*)_levelman.GetRef(m_nLevelID);
        if (m_pWorldBg)
        {
            GetWeatherManager()->SetToDefaultWeather();
            LoadingScreenStateMachine::LoadFinishing();
            Reset();
            return true;
        }
        return false;
    }

    return true;
}

void CHouseSelectMap::UpdateController() {}

void CHouseSelectMap::UpdateNextLotLoad()
{
    if (m_nNumChooseableLots < 2 || m_bNextLotCountdownPaused)
    {
        return;
    }

    switch (m_nNextLoadState)
    {
        case kNextLotLoadStateWaiting:
            if (m_fNextLotWaitTime > 0.0f)
            {
                m_fNextLotWaitTime -= _dt;
                if (m_fNextLotWaitTime <= 0.0f)
                {
                    m_fader.FadeActivate();
                    m_fader.FadeIn(kFadeInTime);
                    m_nNextLoadState = kNextLotLoadStateFadingIn;
                    m_fNextLotWaitTime = 0.0f;
                }
            }
            break;

        case kNextLotLoadStateFadingIn:
            m_fader.FadeUpdate(_dt);
            if (m_fader.IsFadedIn())
            {
                GetWeatherManager()->Suspend();
                DeallocateCurrentLot();
                m_nNextLoadState = kNextLotLoadStateStartingLoad;
            }
            break;

        case kNextLotLoadStateStartingLoad:
            m_fader.FadeUpdate(_dt);
            m_nNextLotDatasetID = LoadHousePreloadDataset(s_lots[m_nNextRandomLotIndex].nLotNumber, "");
            m_bWaitingForNextDatasetLoad = true;
            m_bWaitingForNextWorldLoad = false;
            m_nNextLoadState = kNextLotLoadStateLoading;
            break;

        case kNextLotLoadStateLoading:
            m_fader.FadeUpdate(_dt);
            if (m_bWaitingForNextDatasetLoad)
            {
                if (m_nNextLotDatasetID)
                {
                    if (_datasetman.GetRef(m_nNextLotDatasetID))
                    {
                        m_bWaitingForNextDatasetLoad = false;
                        char* szNextHouseName = GetHouseNameText(s_lots[m_nNextRandomLotIndex].nLotNumber);
                        m_nNextLevelID = _globals.GetHouseLevelId(szNextHouseName);
                        m_pNextWorldBg = (ERLevel*)_levelman.AddRefAsync(m_nNextLevelID);
                        if (m_pNextWorldBg)
                        {
                            ResetToNextLot();
                            m_fader.FadeOut(kFadeOutTime);
                            m_nNextLoadState = kNextLotLoadStateFadingOut;
                        }
                        else
                        {
                            m_bWaitingForNextWorldLoad = true;
                        }
                    }
                    else
                    {
                        return;
                    }
                }
                else
                {
                    m_bWaitingForNextDatasetLoad = false;
                    char* szNextHouseName = GetHouseNameText(s_lots[m_nNextRandomLotIndex].nLotNumber);
                    m_nNextLevelID = _globals.GetHouseLevelId(szNextHouseName);
                    m_pNextWorldBg = (ERLevel*)_levelman.AddRefAsync(m_nNextLevelID);
                    if (m_pNextWorldBg)
                    {
                        ResetToNextLot();
                        m_fader.FadeOut(kFadeOutTime);
                        m_nNextLoadState = kNextLotLoadStateFadingOut;
                    }
                    else
                    {
                        m_bWaitingForNextWorldLoad = true;
                    }
                }
            }

            if (!m_pNextWorldBg && m_bWaitingForNextWorldLoad && m_nNextLevelID)
            {
                m_pNextWorldBg = (ERLevel*)_levelman.GetRef(m_nNextLevelID);
                if (m_pNextWorldBg)
                {
                    ResetToNextLot();
                    m_fader.FadeOut(kFadeOutTime);
                    m_nNextLoadState = kNextLotLoadStateFadingOut;
                }
            }
            break;

        case kNextLotLoadStateFadingOut:
            m_fader.FadeUpdate(_dt);
            if (m_fader.IsFadedOut())
            {
                m_nNextLoadState = kNextLotLoadStateWaiting;
                m_fNextLotWaitTime = s_fNextLotBaseWaitTime;
                m_fader.FadeDeactivate();
            }
            break;
    }
}

void CHouseSelectMap::Draw(ERC* prc)
{
    if (!_globals.Cheats.m_bUseAlternateMainMenu && (!m_pWorldSceneryModel || !m_pAC))
    {
        return;
    }

    if (m_pWorldBg && m_pCamera)
    {
#if defined(EA_PLATFORM_PS2)
        float previousAspect = _pGfx->SetScreenAspect(4.0f / 3.0f);
#endif

        m_pCamera->UpdateWin();
        m_pCamera->GetWin()->Select(prc);
#if defined(EA_PLATFORM_REVOLUTION) && defined(E_VIDEO_PAL)
        m_pCamera->GetWin()->SetRect(TRect<float>(0.09791666f, 0.0f, 0.90208334f, 1.0f));
#endif
#if !defined(EA_PLATFORM_PS2)
        if (_pGfx->GetWiiWideScreen())
        {
            m_pCamera->GetWin()->SetRect(TRect<float>(0.16666663f, 0.0f, 0.8333334f, 1.0f));
        }
#endif

        m_pWorldBg->Draw(prc);
#if defined(EA_PLATFORM_PS2)
        _pGfx->SetScreenAspect(previousAspect);
#endif
    }

    if (m_fader.IsActive())
    {
        _globals.m_pWhiteShader->Select(prc, 0);
        prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), EVec4(0.0f, 0.0f, 0.0f, m_fader.GetFadeOpacity()),
                  0.0f);
    }
}
