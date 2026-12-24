#include "target/game/cas/scenes/casscenedefault.h"
#include "target/game/fader.h"
#include "common/engine/effects/effectsmath.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_levelman.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_mirrorportal.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/ui/targets/caftarget.h"
#include "common/base/core/e_vec3.h"
#include "target/game/ui/targets/celtarget.h"
#include "common/engine/core/e_engine.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/models.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "common/base/core/e_debug.h"

const unsigned int CasSceneDefault::CAS_DEFAULT_ROOM_ID = kModel_casroom_01;
const unsigned int CasSceneDefault::kMirrorModelID = kModel_cas_default_clothing_mirror;
const unsigned int CasSceneDefault::kMirrorPortalShaderID = kShader_mirror;
const float CasSceneDefault::kMirrorCornerOffset = 0.006f;
const eSlideShowPositions CasSceneDefault::kCASToCAFPositionMap[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS] = {
    { CAS_POSITION4, CAS_POSITION0, CAS_POSITION1, CAS_POSITION5, CAS_POSITION2, CAS_POSITION3 },
    { CAS_POSITION4, CAS_POSITION0, CAS_POSITION1, CAS_POSITION5, CAS_POSITION2, CAS_POSITION3 },
    { CAS_POSITION4, CAS_POSITION0, CAS_POSITION1, CAS_POSITION5, CAS_POSITION2, CAS_POSITION3 },
    { CAS_POSITION4, CAS_POSITION0, CAS_POSITION1, CAS_POSITION5, CAS_POSITION2, CAS_POSITION3 },
    { CAS_POSITION5, CAS_POSITION0, CAS_POSITION1, CAS_POSITION3, CAS_POSITION2, CAS_POSITION4 },
    { CAS_POSITION5, CAS_POSITION0, CAS_POSITION1, CAS_POSITION3, CAS_POSITION2, CAS_POSITION4 },
};
const int CasSceneDefault::kSimBoatLocatorBones[CAS_TOTAL_POSITIONS] = {
    kSailboatNode_sim_a_locator, kSailboatNode_sim_b_locator, kSailboatNode_sim_c_locator,
    kSailboatNode_sim_d_locator, kSailboatNode_sim_e_locator, kSailboatNode_sim_f_locator
};
const float CasSceneDefault::kSnapShotIntervalDuration[CAS_SCENE_TOTAL_SLIDES] = { 5.0f, 5.0f, 5.0f, 5.0f, 7.0f };
const unsigned int CasSceneDefault::kSnapShotBoatAnimations[CAS_SCENE_TOTAL_SLIDES] = {
    kAnimation_o_sailboat_cac_idle, kAnimation_o_sailboat_cac_pic1, kAnimation_o_sailboat_cac_pic2,
    kAnimation_o_sailboat_cac_pic3, kAnimation_o_sailboat_cac_pic4, kAnimation_o_sailboat_cac_pic4
};
const unsigned int CasSceneDefault::kSnapShotCameraSound = kSample_snapshot_camera;
const unsigned int CasSceneDefault::kSnapShotSamples[CAS_SCENE_TOTAL_SLIDES] = {
    kSample_snapshot_front_scene1, kSample_snapshot_front_scene2, kSample_snapshot_front_scene4,
    kSample_snapshot_front_scene3, kSample_snapshot_front_scene5
};
char* CasSceneDefault::kSnapShotPhoneStates[CAS_SCENE_TOTAL_SLIDES] = { "celGotoFullPower",   "celGotoMidPower",
                                                                        "celGotoYellowPower", "celGotoRedPower",
                                                                        "celGotoNoPower",     "celGotoNoPower" };
const eSlideShowProps CasSceneDefault::kCASSnapShotProps[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS] = {
    { CAS_PROP_GLASSES_SIM0, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_GLASSES_SIM3, CAS_PROP_NONE,
      CAS_PROP_GLASSES_SIM5 },
    { CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_MICROPHONE, CAS_PROP_NONE },
    { CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_POLES_SIM2, CAS_PROP_NONE, CAS_PROP_POLES_SIM4, CAS_PROP_POLES_SIM5 },
    { CAS_PROP_GLASSES_SIM0, CAS_PROP_GLASSES_SIM1, CAS_PROP_GLASSES_SIM2, CAS_PROP_GLASSES_SIM3, CAS_PROP_GLASSES_SIM5,
      CAS_PROP_GLASSES_SIM5 },
    { CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE },
    { CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE, CAS_PROP_NONE },
};
unsigned int CasSceneDefault::kSnapshotSimAnimations[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS] = {
    { kAnimation_a_sim0_cac_idle, kAnimation_a_sim1_cac_idle, kAnimation_a_sim2_cac_idle, kAnimation_a_sim3_cac_idle,
      kAnimation_a_sim4_cac_idle, kAnimation_a_sim5_cac_idle },
    { kAnimation_a_sim0_cac_pic1, kAnimation_a_sim1_cac_pic1, kAnimation_a_sim2_cac_pic1, kAnimation_a_sim3_cac_pic1,
      kAnimation_a_sim4_cac_pic1, kAnimation_a_sim5_cac_pic1 },
    { kAnimation_a_sim0_cac_pic2, kAnimation_a_sim1_cac_pic2, kAnimation_a_sim2_cac_pic2, kAnimation_a_sim3_cac_pic2,
      kAnimation_a_sim4_cac_pic2, kAnimation_a_sim5_cac_pic2 },
    { kAnimation_a_sim0_cac_pic3, kAnimation_a_sim1_cac_pic3, kAnimation_a_sim2_cac_pic3, kAnimation_a_sim3_cac_pic3,
      kAnimation_a_sim4_cac_pic3, kAnimation_a_sim5_cac_pic3 },
    { kAnimation_a_sim0_cac_pic4, kAnimation_a_sim1_cac_pic4, kAnimation_a_sim2_cac_pic4, kAnimation_a_sim3_cac_pic4,
      kAnimation_a_sim4_cac_pic4, kAnimation_a_sim5_cac_pic4 },
    { kAnimation_a_sim0_cac_pic4, kAnimation_a_sim1_cac_pic4, kAnimation_a_sim2_cac_pic4, kAnimation_a_sim3_cac_pic4,
      kAnimation_a_sim4_cac_pic4, kAnimation_a_sim5_cac_pic4 },
};
EVec3 CasSceneDefault::kMirrorClothingCorners[EMirrorPortal::kMaxCorners] = {
    EVec3(-0.989f, 0.119f, 0.235f),
    EVec3(-0.563f, 0.532f, 0.235f),
    EVec3(-0.646f, 0.618f, 1.946f),
    EVec3(-1.072f, 0.205f, 1.946f),
};
const unsigned int CasSceneDefault::kLeftPropBone = kAdultNode_handprop1_L;
const unsigned int CasSceneDefault::kLeftAltPropBone = kAdultNode_handprop2_L;
const unsigned int CasSceneDefault::kRightPropBone = kAdultNode_handprop1_R;
const unsigned int CasSceneDefault::kRightAltPropBone = kAdultNode_handprop2_R;
const float CasSceneDefault::kFadeOutTime = 0.0f;
const float CasSceneDefault::kFadeInTime = 0.75f;
const float CasSceneDefault::kLightingTimeOfDayBeginHours = 9.0f;
const float CasSceneDefault::kSceneFOV = 45.0f;
#if defined(EA_PLATFORM_PS2)
const float CasSceneDefault::kSceneNearPlaneDistance = 0.1f;
const float CasSceneDefault::kSceneFarPlaneDistance = 50.0f;
const float CasSceneDefault::kMirrorFOV = 45.0f;
const float CasSceneDefault::kMirrorNearPlaneDistance = 0.0f;
#else
const float CasSceneDefault::kSceneNearPlaneDistance = 0.7f;
const float CasSceneDefault::kSceneFarPlaneDistance = 10000.0f;
const float CasSceneDefault::kMirrorFOV = 35.0f;
const float CasSceneDefault::kMirrorNearPlaneDistance = 0.001f;
#endif
const float CasSceneDefault::kMirrorFarPlaneDistance = 5.0f;

CasSceneDefault::CasSceneDefault()
    : m_pMirrorModel(NULL)
    , m_pMirrorPortal(NULL)
    , m_pBoatObject(NULL)
    , m_pDockObject(NULL)
    , m_pMicrophoneObject(NULL)
    , m_pSim0Cup(NULL)
    , m_pSim3Cup(NULL)
    , m_pSim5Cup(NULL)
    , m_bLeftCupsLoaded(false)
    , m_pSim2Pole(NULL)
    , m_pSim4Pole(NULL)
    , m_pSim5Pole(NULL)
    , m_bClosingSequenceStarted(false)
    , m_eCurrentSlide(CAS_SCENE_SLIDE_OPENING)
    , m_fCurrentSlideDuration(0.0f)
    , m_pCelPhoneScreen(NULL)
    , m_bLoadingCelPhone(false)
    , m_bPauseSequence(false)
{
    if (_globals.Cheats.m_disableSlideShow)
    {
        m_eCurrentSlide = CAS_SCENE_SLIDE_COMPLETED;
    }

    memset(m_pSimRestCups, 0, sizeof(m_pSimRestCups));
}

CasSceneDefault::~CasSceneDefault()
{
    SAFE_DEL_REF(m_pMirrorModel);
    SAFE_DELETE(m_pMirrorPortal);
    SAFE_DELETE(m_pCelPhoneScreen);
}

void CasSceneDefault::Reload()
{
    SetProjectionParams(kSceneFOV, kSceneNearPlaneDistance, kSceneFarPlaneDistance);
    m_bAdvanceWeatherTime = false;
    m_nCurrentGameTime.SetTime(GameTime::GameStartYear, GameTime::GameStartMonth, GameTime::GameStartDay,
                               GameTime::GameStartHour, GameTime::GameStartMinute, GameTime::GameStartSecond);

    SAFE_DEL_REF(m_pRoomClothing);
    SAFE_DEL_REF(m_pMirrorModel);
    SAFE_DELETE(m_pMirrorPortal);

    ERDataset* pSceneDataset = NULL;
    if (_datasetman.IsValid(GetRoomModelId()))
    {
        pSceneDataset = _datasetman.AddRef(GetRoomModelId(), NULL, 0);
    }

    m_pRoomClothing = _levelman.AddRef(GetRoomModelId(), NULL, 0);
    if (m_pRoomClothing)
    {
        _pEngine->SetCurrentLevel(m_pRoomClothing);
        m_pRoomClothing->SetDayNightLightTable(_globals.GetDefaultLightingSequence());
        m_pRoomClothing->SetSunYawOffset(0.0f);
        m_pRoomClothing->SetRoomCount(1);

        Level::CreatedLightingEntry lighting;
        m_pRoomClothing->OutsideLightsInit(kLightingTimeOfDayBeginHours, lighting.lightingEntry);
        m_pRoomClothing->ResetLightLocations();
        m_pRoomClothing->InitializeLightingGrid();

        if (!m_pRoomClothing->MidLotInitDone())
        {
            m_pRoomClothing->CreateMidLotObjects();
        }

        if (!m_pBoatObject)
        {
            m_pBoatObject = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kBoatType);
        }

        if (!m_pDockObject)
        {
            m_pDockObject = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kDockType);
        }

        if (!m_pMicrophoneObject)
        {
            m_pMicrophoneObject = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSimMicrophone);
            if (m_pMicrophoneObject)
            {
                m_pMicrophoneObject->SetVisible(false);
            }
        }

        if (!m_pSim2Pole)
        {
            m_pSim2Pole = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim2Pole);
            if (m_pSim2Pole)
            {
                m_pSim2Pole->SetVisible(false);
            }
        }

        if (!m_pSim4Pole)
        {
            m_pSim4Pole = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim4Pole);
            if (m_pSim4Pole)
            {
                m_pSim4Pole->SetVisible(false);
            }
        }

        if (!m_pSim5Pole)
        {
            m_pSim5Pole = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim5Pole);
            if (m_pSim5Pole)
            {
                m_pSim5Pole->SetVisible(false);
            }
        }

        if (!m_pSim0Cup)
        {
            m_pSim0Cup = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim0Cup);
            if (m_pSim0Cup)
            {
                m_pSim0Cup->SetVisible(false);
            }
        }

        if (!m_pSim3Cup)
        {
            m_pSim3Cup = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim3Cup);
            if (m_pSim3Cup)
            {
                m_pSim3Cup->SetVisible(false);
            }
        }

        if (!m_pSim5Cup)
        {
            m_pSim5Cup = m_pRoomClothing->FindMidLotInstance(EMidLotInstance::kPropSim5Cup);
            if (m_pSim5Cup)
            {
                m_pSim5Cup->SetVisible(false);
            }
        }

        if (!m_bLeftCupsLoaded)
        {
            eastl::vector<EMidLotInstance*, eastl::allocator> glassList;
            m_pRoomClothing->GetAllMidLotInstances(EMidLotInstance::kPropSimLeftCup, glassList);

            unsigned int index = 0;
            for (EMidLotInstance** iter = glassList.begin(); iter != glassList.end(); ++iter)
            {
                if (index >= kNumSimRestCups)
                {
                    continue;
                }

                m_pSimRestCups[index] = *iter;
                if (m_pSimRestCups[index])
                {
                    m_pSimRestCups[index]->SetVisible(false);
                }

                index++;
            }

            m_bLeftCupsLoaded = true;
        }
    }

    m_pMirrorModel = _modelman.AddRef(kMirrorModelID, NULL, 0);
    EVec3 vCorners[EMirrorPortal::kMaxCorners];
    EVec3 vOffsetMirrorCorners[EMirrorPortal::kMaxCorners];
    if (GetMirrorCorners(vCorners))
    {
        m_pMirrorPortal = new EMirrorPortal();
        m_pMirrorPortal->SetNumCorners(EMirrorPortal::kMaxCorners);
        m_pMirrorPortal->SetMirrorShader(kMirrorPortalShaderID);
        SetMirrorProjectionParams(kMirrorFOV, kMirrorNearPlaneDistance, kMirrorFarPlaneDistance);

        EVec3 vSideA = vCorners[1] - vCorners[0];
        EVec3 vSideB = vCorners[2] - vCorners[0];
        EVec3 vNormal;
        Effects::Vec3CrossProduct(vSideA, vSideB, vNormal);
        vNormal.Normalize();

        for (int i = 0; i < EMirrorPortal::kMaxCorners; i++)
        {
            vOffsetMirrorCorners[i] = vCorners[i] + vNormal * kMirrorCornerOffset;
            m_pMirrorPortal->SetCorner(i, vOffsetMirrorCorners[i]);
        }
    }

    if (pSceneDataset)
    {
        _datasetman.DelRef(pSceneDataset, EResourceManager::DISABLE_CACHING);
    }
}

void CasSceneDefault::PauseSequence() { m_bPauseSequence = true; }

void CasSceneDefault::UnpauseSequence() { m_bPauseSequence = false; }

void CasSceneDefault::Update(float fDeltaSeconds)
{
    CasScene::Update(fDeltaSeconds);
    if (m_bClosingSequenceStarted && !m_bPauseSequence)
    {
        UpdateClosingSnapshot(fDeltaSeconds);
    }
}

void CasSceneDefault::DoFirstUpdate()
{
    WeatherManager* pWeatherManager = GetWeatherManager();
    pWeatherManager->Resume(m_nCurrentGameTime);
    pWeatherManager->SetForceRain(true);
    pWeatherManager->SetToDefaultWeather();
}

void CasSceneDefault::DrawRoom(ERC* prc, const EMat4& transform)
{
    bool bIsViewingMirror = false;
    if (GetMediator())
    {
        CASTargetTSC6* pTarget = GetMediator()->GetNavTarget();
        if (pTarget)
        {
            bIsViewingMirror = pTarget->IsViewingMirror() && m_pMirrorPortal;
        }
    }

    if (bIsViewingMirror)
    {
        m_pMirrorPortal->StartRendering(*Get3DWindow(), prc);
        EMat4 mirrorTransform;
        mirrorTransform.Id();
        prc->ModelMatrix(&mirrorTransform);

        if (m_pRoomClothing)
        {
            m_pRoomClothing->Draw(prc);
        }

        GetMediator()->DrawSim(prc);
        m_pMirrorPortal->StopRendering(*Get3DWindow(), prc);
    }

    if (m_pRoomClothing)
    {
        EMat4 finalTransform;
        finalTransform.Id();
        prc->ModelMatrix(&finalTransform);
        m_pRoomClothing->Draw(prc);
    }

    if (m_pMirrorModel && bIsViewingMirror)
    {
        EMat4 finalTransformMirror(*m_pMirrorModel->GetScaleMatrix());
        finalTransformMirror *= transform;
        prc->ModelMatrix(&finalTransformMirror);

        EVec3 pos(finalTransformMirror.d[3][0], finalTransformMirror.d[3][1], finalTransformMirror.d[3][2]);
        ApplyLighting(prc, pos, false);
        m_pMirrorModel->Draw(prc);
    }
}

bool CasSceneDefault::GetMirrorCorners(EVec3* pCorners) const
{
    if (!pCorners)
    {
        return false;
    }

    memcpy(pCorners, kMirrorClothingCorners, sizeof(kMirrorClothingCorners));
    return true;
}

void CasSceneDefault::SetMirrorProjectionParams(float fov, float nearPlane, float farPlane)
{
    if (m_pMirrorPortal)
    {
        m_pMirrorPortal->SetProjectionParams(fov, nearPlane, farPlane);
    }
}

eSlideShowPositions CasSceneDefault::MapSimIndexToCrewPosition(unsigned int index)
{
    unsigned int slide = m_eCurrentSlide;
    if (!IsClosingSequenceStarted())
    {
        slide = CAS_SCENE_SLIDE_OPENING;
    }
    return kCASToCAFPositionMap[slide][index];
}

void CasSceneDefault::GetSimOrient(unsigned int index, EMat4& orient)
{
    orient.Id();
    if (index >= CAS_TOTAL_POSITIONS)
    {
        return;
    }

    int bone = kSimBoatLocatorBones[index];
    if (bone < m_pBoatObject->GetAnimController().GetNodeCount())
    {
        m_pBoatObject->GetAnimController().CalcNodeOrient(kSimBoatLocatorBones[index], orient);
    }
}

void CasSceneDefault::OffsetSimOrient(EMat4& orient, const EVec3& offset)
{ orient.PostTranslate(offset.x, offset.y, offset.z); }

void CasSceneDefault::PlayClosingSequence()
{
    if (m_bClosingSequenceStarted)
    {
        return;
    }

    _datasetman.AddRef("openingsequence", NULL, 0);
    _datasetman.DelRef("openingsequence", EResourceManager::ENABLE_CACHING);

    m_fCurrentSlideDuration = 0.0f;
    m_fader.FadeActivate();

    if (!m_pCelPhoneScreen)
    {
        m_pCelPhoneScreen = new CELTarget();
        m_bLoadingCelPhone = true;
    }

    m_bClosingSequenceStarted = true;
    UIAUDIO::Instance()->PlaySound(kSnapShotSamples[CAS_SCENE_SLIDE_OPENING]);

    CAFTarget* pTarget = GetMediator()->GetCAFTarget();
    if (pTarget)
    {
        pTarget->FreezeSimAnimations();
    }

    if (m_pBoatObject)
    {
        m_pBoatObject->FreezeAnimation();
    }
}

bool CasSceneDefault::IsClosingSequenceComplete()
{
    if (m_eCurrentSlide == CAS_SCENE_SLIDE_COMPLETED)
    {
        return true;
    }
    if (m_eCurrentSlide == CAS_SCENE_SLIDE_CAPSIZING && m_fader.IsFadingIn())
    {
        return true;
    }
    return false;
}

float CasSceneDefault::GetSceneFade()
{
    if (m_eCurrentSlide == CAS_SCENE_SLIDE_COMPLETED)
    {
        return 1.0f;
    }
    return m_fader.GetFadeOpacity();
}

bool CasSceneDefault::SwitchCellPhone(const char* pString)
{
    if (m_pCelPhoneScreen && m_pCelPhoneScreen->IsLoaded())
    {
        _globals._pAptViewer->NewCallFunction(pString, NULL, NULL, 0);
        UIAUDIO::Instance()->PlaySound(kSnapShotCameraSound);
        return true;
    }

    return false;
}

EMidLotInstance* CasSceneDefault::GetPropForSim(unsigned int index)
{
    E_ASSERT(m_eCurrentSlide < CAS_SCENE_TOTAL_SLIDES);

    unsigned int iSimIndex = MapSimIndexToCrewPosition(index);
    switch (kCASSnapShotProps[m_eCurrentSlide][iSimIndex])
    {
        case CAS_PROP_GLASSES_SIM0:
            return m_pSim0Cup;
        case CAS_PROP_GLASSES_SIM1:
            return m_pSimRestCups[0];
        case CAS_PROP_GLASSES_SIM2:
            return m_pSimRestCups[1];
        case CAS_PROP_GLASSES_SIM3:
            return m_pSim3Cup;
        case CAS_PROP_GLASSES_SIM4:
            return m_pSimRestCups[2];
        case CAS_PROP_GLASSES_SIM5:
            return m_pSim5Cup;
        case CAS_PROP_POLES_SIM2:
            return m_pSim2Pole;
        case CAS_PROP_POLES_SIM4:
            return m_pSim4Pole;
        case CAS_PROP_POLES_SIM5:
            return m_pSim5Pole;
        case CAS_PROP_MICROPHONE:
            return m_pMicrophoneObject;
        case CAS_PROP_NONE:
        default:
            return NULL;
    }
}

unsigned int CasSceneDefault::GetPropBoneForSim(unsigned int index)
{
    unsigned int iSimIndex = MapSimIndexToCrewPosition(index);
    switch (kCASSnapShotProps[m_eCurrentSlide][iSimIndex])
    {
        case CAS_PROP_GLASSES_SIM0:
        case CAS_PROP_GLASSES_SIM3:
        case CAS_PROP_GLASSES_SIM5:
        case CAS_PROP_MICROPHONE:
            return kRightPropBone;
        case CAS_PROP_POLES_SIM2:
        case CAS_PROP_POLES_SIM4:
        case CAS_PROP_POLES_SIM5:
            return kLeftPropBone;
        case CAS_PROP_GLASSES_SIM1:
        case CAS_PROP_GLASSES_SIM2:
        case CAS_PROP_GLASSES_SIM4:
            return kLeftPropBone;
        case CAS_PROP_NONE:
        default:
            return 0;
    }
}

void CasSceneDefault::UpdateClosingSnapshot(float fDeltaSeconds)
{
    m_fCurrentSlideDuration += fDeltaSeconds;
    if (m_bLoadingCelPhone && SwitchCellPhone(kSnapShotPhoneStates[CAS_SCENE_SLIDE_CAPSIZING]))
    {
        m_bLoadingCelPhone = false;
    }

    if (m_fCurrentSlideDuration >= kSnapShotIntervalDuration[m_eCurrentSlide])
    {
        AdvanceClosingSnapshot();
    }

    if (!m_fader.IsFadingIn())
    {
        CheckStartFade();
    }

    m_fader.FadeUpdate(fDeltaSeconds);
    if (m_fader.IsFadedIn() && m_eCurrentSlide != CAS_SCENE_SLIDE_COMPLETED)
    {
        m_fader.FadeOut(kFadeOutTime);
    }

    CAFTarget* pTarget = GetMediator()->GetCAFTarget();
    if (pTarget)
    {
        pTarget->UpdateSimAnimations();
    }
}

void CasSceneDefault::CheckStartFade()
{
    float fadeInMod = kFadeInTime;
    if (m_fCurrentSlideDuration >= kSnapShotIntervalDuration[m_eCurrentSlide] - fadeInMod)
    {
        m_fader.FadeIn(fadeInMod);
    }
}

void CasSceneDefault::AdvanceClosingSnapshot()
{
    bool bAdvanced = false;

    switch (m_eCurrentSlide)
    {
        case CAS_SCENE_SLIDE_OPENING:
            m_eCurrentSlide = CAS_SCENE_SLIDE_FISHING;
            SwitchCellPhone(kSnapShotPhoneStates[CAS_SCENE_SLIDE_FISHING]);
            UIAUDIO::Instance()->PlaySound(kSnapShotSamples[CAS_SCENE_SLIDE_FISHING]);
            bAdvanced = true;
            break;

        case CAS_SCENE_SLIDE_FISHING:
            m_eCurrentSlide = CAS_SCENE_SLIDE_SINGING;
            SwitchCellPhone(kSnapShotPhoneStates[CAS_SCENE_SLIDE_SINGING]);
            GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[WEATHER_STATE_STORMY], 1, true);
            UIAUDIO::Instance()->PlaySound(kSnapShotSamples[CAS_SCENE_SLIDE_SINGING]);
            bAdvanced = true;
            break;

        case CAS_SCENE_SLIDE_DRINKING:
            m_eCurrentSlide = CAS_SCENE_SLIDE_CAPSIZING;
            SwitchCellPhone(kSnapShotPhoneStates[CAS_SCENE_SLIDE_CAPSIZING]);
            GetWeatherManager()->SetForceRain(true);
            GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[WEATHER_STATE_RAINY], 1, true);
            UIAUDIO::Instance()->PlaySound(kSnapShotSamples[CAS_SCENE_SLIDE_CAPSIZING]);
            bAdvanced = true;
            break;

        case CAS_SCENE_SLIDE_SINGING:
            m_eCurrentSlide = CAS_SCENE_SLIDE_DRINKING;
            SwitchCellPhone(kSnapShotPhoneStates[CAS_SCENE_SLIDE_DRINKING]);
            GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[WEATHER_STATE_HURRICANE], 2,
                                                 true);
            UIAUDIO::Instance()->PlaySound(kSnapShotSamples[CAS_SCENE_SLIDE_DRINKING]);
            bAdvanced = true;
            break;

        case CAS_SCENE_SLIDE_CAPSIZING:
            m_eCurrentSlide = CAS_SCENE_SLIDE_COMPLETED;
            GetWeatherManager()->SetWeatherState(WeatherManager::ms_szWeatherStateNames[WEATHER_STATE_CLEAR], 0, true);
            GetWeatherManager()->ClearWeatherEvents();
            GetWeatherManager()->SetForceRain(false);
            bAdvanced = true;
            break;
    }

    if (!bAdvanced)
    {
        return;
    }

    m_fCurrentSlideDuration = 0.0f;
    if (m_pBoatObject)
    {
        m_pBoatObject->GetAnimController().SetTrackAnim(E_AC_IDLE_TRACK, kSnapShotBoatAnimations[m_eCurrentSlide],
                                                        E_ANIMDEF_BLEND_NONE, -1.0f, NULL);
        m_pBoatObject->GetAnimController().Update(NULL, NULL, EVec3(1.0f));
    }

    CAFTarget* pTarget = GetMediator()->GetCAFTarget();
    if (pTarget)
    {
        pTarget->UpdateSimAnimationTracksForNewSlide(m_eCurrentSlide);
    }

    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        CAFTarget* pCAFTarget = GetMediator()->GetCAFTarget();
        if (!pCAFTarget || !pCAFTarget->HasCharacterInSlot(i))
        {
            continue;
        }

        CasSimRenderer* pRenderer = pCAFTarget->GetSimRenderer(i);
        if (pRenderer)
        {
            pRenderer->SetProp(GetPropForSim(i), GetPropBoneForSim(i));
        }
    }
}
