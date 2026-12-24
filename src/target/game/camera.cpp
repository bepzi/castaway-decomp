#include "target/game/camera_tweak_tool.h"
#include "target/game/camera.h"
#include "common/engine/effects/frameeffectsmanager.h"
#include "common/engine/utility/quad.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/interactor/raymanipulator.h"
#include "target/game/interactor/rayinteractor.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_quat.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/interactor/interactormanager_enums.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/global.h"
#include "target/game/cheats.h"
#include "target/game/plumbbob.h"
#include "target/game/simhead.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include <math.h>
#include "target/game/eroom.h"
#include "target/game/optionsrecon.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/esim.h"
#include "common/base/e_standard_macros.h"
#include "target/game/interactor/interactorutils.h"
#include "target/game/simulator/qdata/animref.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"

ESimsCam::CameraMode ESimsCam::m_modeDef = ESimsCam::CAM_MODE_TRACK_SIM;
NewControlParms ESimsCam::s_newControlParms;
SimsCameraParameters ESimsCam::s_params;
static bool old_camera_mode = false;

static const float CAMERA_DPAD_ROTATION_DELTA = 90.0f;
static const float kUseDefaultRotAng = 3.4e38f;
static const float kMaxValidLookAtHeight = 5000.0f;
static const float kCameraMaxTimeStep = 0.25f;
#if defined(EA_PLATFORM_PS2)
static const float kInterpolateTolerance = 0.01f;
#else
static const float kInterpolateTolerance = 0.0001f;
#endif
static const float kZoomInterpolateTolerance = 0.0001f;
static const float kLiveModeInterpToleranceSq = 0.01f;
static const float kMinLookAtSlope = 0.001f;
static const float kMinPitchDistance = 1.0e-05f;
static const float kMinEyeStiffness = 0.25f;
static const float kMaxEyeStiffness = 7.5f;
static const float kCloseUpNearPlane = 0.15f;
#if defined(EA_PLATFORM_REVOLUTION)
static const float kFarPlane = 2000.0f;
static const float kFarPlaneOverride = 50000.0f;
#else
static const float kFarPlane = 1000.0f;
#endif

static const float kMinPanAngle = 0.5f;
static const float kPanFollowScale = 0.01f;
static const float kMaxCursorFollowAngle = 1.5f;
static const float kBlueprintRotateThreshold = 0.9f;
static const float kBlueprintZoomThreshold = 0.5f;
static const float kStraightDownTilt = 89.98f;
static const float kStationaryCameraSpeed = 0.1f;

static const unsigned int kMaxZoomTiltSteps = 6;
static const float kMinLegalZoom = 1.0f;
static const float kMinRayInteractorZoom = 4.0f;
static const float kMinRayInteractorHeightRatio = 0.85f;

static const float kBelowTerrainHeightScale = 1.5f;
static const float kBelowTerrainStiffnessScale = 5.0f;
static const float kSimOnWaterHeightOffset = 1.75f;
static const float kWaterHeightBlendRate = 0.05f;
static const float kGroundHeightBlendRate = 0.5f;
static const float kMinTrackLookAtHeight = 0.4f;

static const float kSocialModeTargetPointZOffset = 0.5f;
static const float kSocialModeMaxNearPlane = 0.6f;
static const float kSocialModeMinNearPlane = 0.5f;
static const float kGameCameraInterpZoom = 5.0f;
static const float kCancelInterpSpeed = 5.0f;
static const float kCancelStickThreshold = 0.2f;
static const float kAnimHoldTime = 5.0f;
static const float kLetterBoxBarHeight = 0.2f;
static const float kDirectorMinAnimFov = 15.0f;
static const float kDirectorMaxAnimFov = 80.0f;
static const float kDirectorDefaultFov = 45.0f;
static const float kDirectorNoCameraFov = 50.0f;

bool IsUsingSpecifiedInteractor(InteractorModule::InteractorType iType)
{
    InteractorModule::Interactor* pActiveInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (!pActiveInteractor)
    {
        return false;
    }

    InteractorModule::Interactor* pRequestedInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, iType);
    return pActiveInteractor == pRequestedInteractor;
}

namespace
{
    template <class T>
    T InterpolateLinear(const T& a, const T& b, float lo, float hi, float x)
    {
        if (x > hi)
        {
            return b;
        }
        if (x < lo)
        {
            return a;
        }
        return a + (b - a) * (x - lo) / (hi - lo);
    }

    template <class T>
    bool InterpolateSmooth(T* currVal, const T& targetVal, float stiffness, float dt)
    {
        T dirVec = targetVal - *currVal;
        float dirVecMag = dirVec.Mag();
        if (dirVecMag > kInterpolateTolerance)
        {
            float vel = dirVecMag * stiffness;
            float disp = vel * dt;
            if (disp > dirVecMag)
            {
                disp = dirVecMag;
            }
            *currVal += (disp * dirVec) / dirVecMag;
            return false;
        }

        *currVal = targetVal;
        return true;
    }

    template <>
    bool InterpolateSmooth<float>(float* currVal, const float& targetVal, float stiffness, float dt)
    {
        float diff = targetVal - *currVal;
        if (fabsf(diff) > kInterpolateTolerance)
        {
            float vel = diff * stiffness;
            float disp = vel * dt;
            if (fabsf(disp) > fabsf(diff))
            {
                disp = diff;
            }
            *currVal += disp;
            return false;
        }

        *currVal = targetVal;
        return true;
    }

    inline void WrapAngle(float& angle)
    {
        if (angle > 360.0f)
        {
            angle -= 360.0f;
        }
        else if (angle < 0.0f)
        {
            angle += 360.0f;
        }
    }

    inline void FlipXCoord(EVec4& vec, const EMat4& toLocal, const EMat4& fromLocal)
    {
        vec *= toLocal;
        vec[0] = -vec[0];
        vec *= fromLocal;
    }

    void TurnOffSocialModeEffects(FrameEffectsManager* fem)
    {
        if (!fem)
        {
            return;
        }
        DepthOfField* dofObj = fem->DepthOfFieldObject();
        if (dofObj && dofObj->GetEffectState() != FrameEffect::kNotRunning)
        {
            dofObj->Enable(false);
        }
    }

    void TurnOnMotionBlur(FrameEffectsManager* fem)
    {
        if (!fem)
        {
            return;
        }

        MotionBlur* mbObj = fem->MotionBlurObject();
        if (!mbObj)
        {
            return;
        }

        mbObj->SetFadeInTime(0.0f);
        MotionBlurSettings settings;
        settings.m_previousFrameBlendAmount = 0.5f;
        mbObj->SetTargetSettings(settings);
        mbObj->Enable(true);
    }

    void TurnOffMotionBlur(FrameEffectsManager* fem)
    {
        if (!fem)
        {
            return;
        }

        MotionBlur* mbObj = fem->MotionBlurObject();
        if (!mbObj)
        {
            return;
        }

        mbObj->SetFadeOutTime(0.3f);
        mbObj->Enable(false);
    }

    inline bool IsUsingDirectControlInteractor()
    { return IsUsingSpecifiedInteractor(InteractorModule::DIRECT_INTERACTOR); }

    inline bool IsUsingSocialModeInteractor()
    { return IsUsingSpecifiedInteractor(InteractorModule::SOCIALMODE_INTERACTOR); }

    void HandleEffectNote(const ESimsCam* cam, const EAnimNote& event, anim::PropKind kind)
    {
        if (cam && _globals._pSelectedSim)
        {
            if (kind == anim::kFrameEffectsBloom)
            {
                HandleBloomEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
            }
            else if (kind == anim::kFrameEffectsMotionBlur)
            {
                HandleMotionBlurEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
            }
            else if (kind == anim::kFrameEffectsDepthOfField)
            {
                HandleDepthOfFieldEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
            }
        }
    }

    bool IsNaN(const EVec2& vec) { return vec[0] != vec[0] || vec[1] != vec[1]; }
} // namespace

SimsCameraParameters::SimsCameraParameters()
    : m_deadZoneMinZoom(0.2f)
    , m_deadZoneMaxZoom(1.0f)
    , m_transStiffnessMinZoom(5.0f)
    , m_transStiffnessMaxZoom(3.0f)
    , m_rotStiffnessMinZoom(10.0f)
    , m_rotStiffnessMaxZoom(5.0f)
    , m_zoomStiffnessMinZoom(3.0f)
    , m_zoomStiffnessMaxZoom(3.0f)
    , m_minZoom(TerrainCameraTweakTool::kHomeLotSimCamMinZoom)
    , m_maxZoom(TerrainCameraTweakTool::kHomeLotSimCamMaxZoom)
    , m_socialModeMinZoom(2.25f)
    , m_socialModeMaxZoom(4.0f)
    , m_petCamMinZoom(TerrainCameraTweakTool::kPetPlazaLotPetCamMinZoom)
    , m_petCamMaxZoom(TerrainCameraTweakTool::kPetPlazaLotPetCamMaxZoom)
    , m_minTilt(TerrainCameraTweakTool::kMinimumTilt)
    , m_maxTilt(TerrainCameraTweakTool::kMaximumTilt)
    , m_petCamMinTilt(24.5f)
    , m_petCamMaxTilt(40.0f)
    , m_socialModeTargetPointOffset(0.0f, 0.2f, 1.4f)
    , m_minCursorSpeed(4.0f)
    , m_maxCursorSpeed(10.0f)
    , m_minFov(55.0f)
    , m_maxFov(65.0f)
    , m_farPlane(kFarPlane)
    , m_minNearPlane(1.0f)
    , m_maxNearPlane(1.5f)
    , m_rotateSpeed0(70.0f)
    , m_rotateSpeed1(100.0f)
    , m_rotateSpeed1Threshold(0.8f)
    , m_translateSpeed1(1.5f)
    , m_translateSpeed1Threshold(0.8f)
    , m_zoomSpeed(1.0f)
    , m_lookAtHeight(1.25f)
    , m_petLookAtHeight(0.3f)
    , m_cursorRectLeft(0.15f)
    , m_cursorRectTop(0.6f)
    , m_cursorRectRight(0.85f)
    , m_cursorRectBottom(0.8f)
    , m_degRotAngDef(90.0f)
    , m_vEyeDef(EVec3(0.0f, 0.0f, 0.0f))
    , m_vTargetDef(EVec3(1.0f, 0.0f, 0.0f))
    , m_vUpDef(EVec3(0.0f, 0.0f, 1.0f))
{
    m_displayCameraInfo = false;
    m_cameraZoomState = CAMERAZOOM_NORMAL;
    m_degTiltAngDef = m_minTilt;
    m_zoomDef = m_minZoom;
#if defined(EA_PLATFORM_REVOLUTION)
    m_fZoomPosIndexRatios[ZOOMPOS_NEAR] = 0.0f;
    m_fZoomPosIndexRatios[ZOOMPOS_MID1] = 0.2f;
    m_fZoomPosIndexRatios[ZOOMPOS_MID2] = 0.5f;
    m_fZoomPosIndexRatios[ZOOMPOS_FAR] = 1.0f;
#endif

    m_noiseOn[CAMERA_NOISE_SETTING_RUNNING] = false;
    m_vNoise[CAMERA_NOISE_SETTING_RUNNING] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_RUNNING] = 3.0f;
    m_noisePriority[CAMERA_NOISE_SETTING_RUNNING] = 2;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_RUNNING] = false;

    m_noiseOn[CAMERA_NOISE_SETTING_NOCONTROL] = false;
    m_vNoise[CAMERA_NOISE_SETTING_NOCONTROL] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_NOCONTROL] = 0.05f;
    m_noisePriority[CAMERA_NOISE_SETTING_NOCONTROL] = 2;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_NOCONTROL] = false;

    m_noiseOn[CAMERA_NOISE_SETTING_CONTROL] = false;
    m_vNoise[CAMERA_NOISE_SETTING_CONTROL] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_CONTROL] = 0.05f;
    m_noisePriority[CAMERA_NOISE_SETTING_CONTROL] = 2;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_CONTROL] = false;

    m_noiseOn[CAMERA_NOISE_SETTING_PRIMITVE_0] = false;
    m_vNoise[CAMERA_NOISE_SETTING_PRIMITVE_0] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_PRIMITVE_0] = 10.0f;
    m_noisePriority[CAMERA_NOISE_SETTING_PRIMITVE_0] = 3;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_PRIMITVE_0] = false;

    m_noiseOn[CAMERA_NOISE_SETTING_PRIMITVE_1] = false;
    m_vNoise[CAMERA_NOISE_SETTING_PRIMITVE_1] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_PRIMITVE_1] = 0.05f;
    m_noisePriority[CAMERA_NOISE_SETTING_PRIMITVE_1] = 3;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_PRIMITVE_1] = false;

    // POTENTIAL RETAIL BUG: should be PRIMITVE_3
    m_noiseOn[CAMERA_NOISE_SETTING_PRIMITVE_1] = false;
    m_vNoise[CAMERA_NOISE_SETTING_PRIMITVE_1] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_PRIMITVE_1] = 0.05f;
    m_noisePriority[CAMERA_NOISE_SETTING_PRIMITVE_1] = 3;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_PRIMITVE_1] = false;

    m_noiseOn[CAMERA_NOISE_SETTING_PRIMITVE_2] = false;
    m_vNoise[CAMERA_NOISE_SETTING_PRIMITVE_2] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
    m_noiseTransScale[CAMERA_NOISE_SETTING_PRIMITVE_2] = 0.05f;
    m_noisePriority[CAMERA_NOISE_SETTING_PRIMITVE_2] = 3;
    m_useNoiseAnim[CAMERA_NOISE_SETTING_PRIMITVE_2] = false;
}

SimsCameraParameters::~SimsCameraParameters() {}

void SimsCameraParameters::Validate()
{
    if (m_maxZoom < 1.0f + m_minZoom)
    {
        m_maxZoom = TerrainCameraTweakTool::kHomeLotSimCamMaxZoom;
    }
    if (m_petCamMaxZoom < 1.0f + m_petCamMinZoom)
    {
        m_petCamMaxZoom = TerrainCameraTweakTool::kHomeLotPetCamMaxZoom;
    }

    m_degTiltAngDef = GetMinTilt();
    m_zoomDef = GetMinZoom();
}

float SimsCameraParameters::GetMinZoom()
{
    switch (m_cameraZoomState)
    {
        case CAMERAZOOM_NORMAL:
        case CAMERAZOOM_SOCIAL:
        default:
            return m_minZoom;
        case CAMERAZOOM_PET:
            return m_petCamMinZoom;
    }
}

float SimsCameraParameters::GetMaxZoom()
{
    switch (m_cameraZoomState)
    {
        case CAMERAZOOM_NORMAL:
        case CAMERAZOOM_SOCIAL:
        default:
            return m_maxZoom;
        case CAMERAZOOM_PET:
            return m_petCamMaxZoom;
    }
}

float SimsCameraParameters::GetMinTilt()
{
    switch (m_cameraZoomState)
    {
        case CAMERAZOOM_NORMAL:
        case CAMERAZOOM_SOCIAL:
        default:
            return m_minTilt;
        case CAMERAZOOM_PET:
            return m_petCamMinTilt;
    }
}

float SimsCameraParameters::GetMaxTilt()
{
    switch (m_cameraZoomState)
    {
        case CAMERAZOOM_NORMAL:
        case CAMERAZOOM_SOCIAL:
        default:
            return m_maxTilt;
        case CAMERAZOOM_PET:
            return m_petCamMaxTilt;
    }
}

float SimsCameraParameters::GetLookatHeight()
{
    switch (m_cameraZoomState)
    {
        case CAMERAZOOM_NORMAL:
        case CAMERAZOOM_SOCIAL:
        default:
            return m_lookAtHeight;
        case CAMERAZOOM_PET:
            return m_petLookAtHeight;
    }
}

ESimsCam::ESimsCam() : m_ControllerFilterId(0)
{
    m_params = &s_params;
#if defined(EA_PLATFORM_REVOLUTION)
    m_CameraZoomPosIdx = ZOOMPOS_MID1;
#endif

    m_noiseVel = EVec3(0.0f);
    m_noiseNewVel = EVec3(0.0f);
    m_noisePos = EVec3(0.0f);
    m_noiseStartTime = 0.0f;
    m_noiseVelScale = 0.0f;
    m_activeNoiseSetting = CAMERA_NOISE_OFF;
    m_centerNew = true;
    m_roomId = 0;
    m_roomOpaque = false;

    m_noiseCameraAnim[CAMERA_NOISE_SETTING_PRIMITVE_0] = kAnimation_cam_noise_prim0;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_PRIMITVE_1] = kAnimation_cam_noise_prim1;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_PRIMITVE_2] = kAnimation_cam_noise_prim2;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_PRIMITVE_3] = kAnimation_cam_noise_prim3;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_RUNNING] = kAnimation_cam_noise_running;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_NOCONTROL] = kAnimation_cam_noise_nocontrol;
    m_noiseCameraAnim[CAMERA_NOISE_SETTING_CONTROL] = kAnimation_cam_noise_control;

    m_ac.Init(kCharacter_cam_base, E_AC_CAMERA_TYPE, 0);
    m_TargetTerrainOffset = 0.0f;
    m_CameraTerrainOffset = 0.0f;
    m_camSpeed = 0.0f;
    m_actualParamsInitialized = false;
    m_alignCameraWithPlayerMotion = true;
    m_interpolatingToOrFromSocialModeCamera = false;
    m_interpolatingFromLotIntroCamera = false;
    m_bIsCameraOnCollisionGeometry = true;
    m_playerPan = 0.0f;
    m_lastPositionIllegal = false;
}

ESimsCam::~ESimsCam()
{
    m_ac.Shutdown();
    m_params = NULL;
}

float ESimsCam::GetCurZoomRatio() const
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float mu = (m_TargetParams.m_zoom - m_params->GetMinZoom()) / dz;
    mu = ECLAMP(mu, 0.0f, 1.0f);
    return mu;
}

float ESimsCam::GetActualZoomRatio() const
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float mu = (m_ActualParams.m_zoom - m_params->GetMinZoom()) / dz;
    mu = ECLAMP(mu, 0.0f, 1.0f);
    return mu;
}

float ESimsCam::GetNearPlane()
{
    float minZoomNearPlane = m_params->m_minNearPlane;
    if (m_params->m_cameraZoomState == CAMERAZOOM_NORMAL || m_params->m_cameraZoomState == CAMERAZOOM_SOCIAL)
    {
        if (m_interpolatingFromLotIntroCamera || m_interpolatingToOrFromSocialModeCamera)
        {
            minZoomNearPlane = kCloseUpNearPlane;
        }
        else if (_globals._pSelectedSim && _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataCensorship) &&
                 IsUsingDirectControlInteractor())
        {
            SAnimator2* sAnimator = _globals._pSelectedSim->GetSAnimator();
            if (sAnimator)
            {
                static const int kNumBones = 2;
                SAnimator::BoneIdx boneIndexArray[kNumBones] = { SAnimator::kPelvisBoneID, SAnimator::kHeadBoneID };
                for (int boneIdx = 0; boneIdx < kNumBones; ++boneIdx)
                {
                    EVec3 bonePos;
                    sAnimator->GetBonePos(boneIndexArray[boneIdx], bonePos);
                    bonePos *= m_win.m_mLookAt;
                    if (bonePos[2] < 0.0f && -bonePos[2] < 2.0f * m_params->m_minNearPlane)
                    {
                        minZoomNearPlane = kCloseUpNearPlane;
                        break;
                    }
                }
            }
        }
    }
    else if (m_params->m_cameraZoomState == CAMERAZOOM_PET)
    {
        minZoomNearPlane = TerrainCameraTweakTool::kPetCamNearPlaneAtMinZoom;
    }

    float zoom = GetCurZoomRatio();
    float nearPlane = m_params->m_maxNearPlane * zoom + minZoomNearPlane * (1.0f - zoom);
    return nearPlane;
}

void ESimsCam::SetTarget(const EVec3& v) { m_TargetParams.m_vLookAt = v; }

float ESimsCam::GetFarPlane() const
{
#if defined(EA_PLATFORM_REVOLUTION)
    return kFarPlaneOverride;
#else
    return m_params->m_farPlane;
#endif
}

float ESimsCam::GetFov()
{
    float zoom = GetCurZoomRatio();
    float fov = m_params->m_maxFov * zoom + m_params->m_minFov * (1.0f - zoom);
    return fov;
}

void ESimsCam::SetFov(float fov)
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float df = m_params->m_maxFov - m_params->m_minFov;
    m_TargetParams.m_zoom = ((fov - m_params->m_minFov) * dz + m_params->GetMinZoom() * df) / df;
}

void ESimsCam::ForceFullScreenViewport()
{
    SetWinPos(m_win);
    m_win.SetViewport(TRect<float>(0.0f, 0.0f, 1.0f, 1.0f));
}

void ESimsCam::Init()
{
    m_LockedPad = 0;
    m_animationMode = kCameraAnimationNone;
    m_animationObject1 = NULL;
    m_animationObject2 = NULL;
    m_lastMode = m_mode = m_modeDef;
}

void ESimsCam::Reset()
{
    SimsCameraParameters default_params;
    m_params->m_maxFov = default_params.m_maxFov;
    m_params->m_minFov = default_params.m_minFov;
    m_params->m_maxNearPlane = default_params.m_maxNearPlane;
    m_params->m_minNearPlane = default_params.m_minNearPlane;
#if defined(EA_PLATFORM_REVOLUTION)
    m_params->m_fZoomPosIndexRatios[ZOOMPOS_NEAR] = 0.0f;
    m_params->m_fZoomPosIndexRatios[ZOOMPOS_MID1] = 0.2f;
    m_params->m_fZoomPosIndexRatios[ZOOMPOS_MID2] = 0.5f;
    m_params->m_fZoomPosIndexRatios[ZOOMPOS_FAR] = 1.0f;
#endif

    m_lastElevationHit.Invalidate();
    for (unsigned int i = 0; i < kTotalCameraLegalRayCasts; ++i)
    {
        m_lastLegalCameraHit[i].Invalidate();
    }
    m_lastLegalCameraHitActualPos.Invalidate();

    m_params->m_minZoom = TerrainCameraTweakTool::kHomeLotSimCamMinZoom;
    m_params->m_maxZoom = TerrainCameraTweakTool::kHomeLotSimCamMaxZoom;
    m_params->m_petCamMinZoom = TerrainCameraTweakTool::kHomeLotPetCamMinZoom;
    m_params->m_petCamMaxZoom = TerrainCameraTweakTool::kHomeLotPetCamMaxZoom;

    ResetPos(kUseDefaultRotAng);
}

void ESimsCam::SetState(Panelstateman::Panelstate state)
{
    switch (state)
    {
        case Panelstateman::LIVE_DEFAULT_STATE:
        case Panelstateman::LIVE_INFOUP_1_STATE:
        case Panelstateman::LIVE_INFOUP_2_STATE:
            if (IsUsingSpecifiedInteractor(InteractorModule::RAY_INTERACTOR))
            {
                SetMode(CAM_MODE_RAY_INTERACTOR);
            }
            else if (IsUsingSpecifiedInteractor(InteractorModule::DIRECT_INTERACTOR))
            {
                SetMode(CAM_MODE_TRACK_SIM);
            }
            else
            {
                SetMode(CAM_MODE_ZOOM);
            }
            break;
        default:
            break;
    }
}

void ESimsCam::SetMode(ESimsCam::CameraMode newmode)
{
    if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl())
    {
        return;
    }

    if (newmode == CAM_MODE_LASTMODE)
    {
        newmode = m_lastMode;
    }
    m_lastMode = m_mode;
    m_mode = newmode;
}

void ESimsCam::FollowPlayerInteractor()
{
    if (m_mode == CAM_MODE_RAY_INTERACTOR)
    {
        float elevation;
        if (ERLevel::FindOuterLotIntersectionDown(m_TargetParams.m_vLookAt, kOuterLotRayStartHeight, elevation,
                                                  &m_lastElevationHitFSS))
        {
            m_TargetTerrainOffset = elevation;
            m_TargetParams.m_vLookAt.z = elevation;
        }
        return;
    }

    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (!pInteractor)
    {
        return;
    }

    EVec3 vPos(pInteractor->GetPos());
    vPos.z = 0.0f;

    if (m_mode == CAM_MODE_BLUEPRINT_MODE)
    {
        int curXTile = floorf(vPos.x);
        int curYTile = floorf(vPos.y);
        int maxYTile = GetFixedWorld()->GetXSize() - 1;
        int maxXTile = GetFixedWorld()->GetYSize() - 1;
        int curZoom = floorf(GetZoom());
        int tileThreshold = 0;
        if (curZoom >= 5 && curZoom <= 9)
        {
            tileThreshold = 1;
        }
        else if (curZoom >= 10 && curZoom <= 14)
        {
            tileThreshold = 3;
        }
        else if (curZoom >= 15 && curZoom <= 19)
        {
            tileThreshold = 4;
        }
        else if (curZoom >= 20)
        {
            tileThreshold = 5;
        }

        if (curXTile < tileThreshold || curXTile > maxXTile - tileThreshold)
        {
            vPos.x = m_TargetParams.m_vLookAt.x;
        }
        if (curYTile < tileThreshold || curYTile > maxYTile - tileThreshold)
        {
            vPos.y = m_TargetParams.m_vLookAt.y;
        }

        float elevation = 0.0f;
        int lotId = _globals._pCurHouse->GetLotNum();
        float k_z = 2.0f + InteractorModule::InteractorVisualizer::s_gridDrawOffset[lotId - 1];
        if (ERLevel::FindOuterLotIntersectionDown(vPos, kOuterLotRayStartHeight, elevation, NULL))
        {
            vPos.z = elevation;
        }

        if (vPos.z < k_z)
        {
            vPos.z = k_z;
        }

        m_TargetParams.m_vLookAt = vPos;
    }
    else if (!m_cursorQuad.IsInQuad(&vPos))
    {
        EVec3 temp(vPos);
        m_cursorQuad.PinToQuad(&temp);
        EVec3 delta = vPos - temp;
        float dist = delta.Mag();
        if (dist > 0.0f)
        {
            delta *= s_newControlParms.m_cursorAcc;
            m_TargetParams.m_vLookAt += delta;
            m_ActualParams.m_vLookAt = m_TargetParams.m_vLookAt;
        }
    }

    m_lastCursorPosition = vPos;
}

void ESimsCam::Update()
{
    m_params->Validate();
    if (EABS(m_ActualParams.m_vLookAt.z) > kMaxValidLookAtHeight)
    {
        m_ActualParams.m_vLookAt.z = 0.0f;
    }

    if (CursorNotActive())
    {
        SetActiveNoiseSetting(CAMERA_NOISE_SETTING_NOCONTROL);
    }
    else
    {
        SetActiveNoiseSetting(CAMERA_NOISE_SETTING_CONTROL);
    }

    if (_globals._pSelectedSim)
    {
        SAnimator2* animator = _globals._pSelectedSim->GetSAnimator();
        if (_globals._pSelectedSim->GetData(cXObject::kObjDataWalkRunStyle) && animator && animator->IsRouting())
        {
            SetActiveNoiseSetting(CAMERA_NOISE_SETTING_RUNNING);
        }
        else if (m_activeNoiseSetting == CAMERA_NOISE_SETTING_RUNNING)
        {
            SetActiveNoiseSetting(CAMERA_NOISE_OFF);
        }
    }

    if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl())
    {
        UpdateWin();
        return;
    }

    if (!_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
    {
        m_params->m_cameraZoomState = CAMERAZOOM_NORMAL;
        switch (m_mode)
        {
            case CAM_MODE_STATIC:
            {
                EVec3 vUp(0.0f, 0.0f, 1.0f);
                m_win.SetLookAt(m_vStaticCamPos, m_vStaticCamLookAt, vUp);
                return;
            }
            case CAM_MODE_ZOOM:
                FollowPlayerInteractor();
                break;
            case CAM_MODE_BLUEPRINT_MODE:
                FollowPlayerInteractor();
                break;
            case CAM_MODE_RAY_INTERACTOR:
                FollowPlayerInteractor();
                break;
            case CAM_MODE_TRACK_SIM:
                FollowSimStiff();
                break;
            default:
                break;
        }
    }

    if (m_interpolatingToOrFromSocialModeCamera || m_interpolatingFromLotIntroCamera)
    {
        m_bmoved = false;
    }
    else
    {
        bool bplRot = HandlePlayerRotation();
        bool brot = HandleRotation();
        bool bzoom = HandleZoom();
        m_bmoved = brot || bzoom || bplRot;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    float zoomRatio = GetCurZoomRatio();
    if (zoomRatio < m_params->m_fZoomPosIndexRatios[ZOOMPOS_MID1])
    {
        m_CameraZoomPosIdx = ZOOMPOS_NEAR;
    }
    else if (zoomRatio < m_params->m_fZoomPosIndexRatios[ZOOMPOS_MID2])
    {
        m_CameraZoomPosIdx = ZOOMPOS_MID1;
    }
    else if (zoomRatio < m_params->m_fZoomPosIndexRatios[ZOOMPOS_FAR])
    {
        m_CameraZoomPosIdx = ZOOMPOS_MID2;
    }
    else
    {
        m_CameraZoomPosIdx = ZOOMPOS_FAR;
    }
#endif

    UpdateWin();
}

void ESimsCam::ApplyPan(float pan)
{
    m_TargetParams.m_degRotAng += pan;
    WrapAngle(m_TargetParams.m_degRotAng);
}

void ESimsCam::ApplyZoom(float zoom)
{
    float maxZFact = m_params->GetMaxZoom();
    m_TargetParams.m_zoom -= zoom;
    m_TargetParams.m_zoom = ECLAMP(m_TargetParams.m_zoom, m_params->GetMinZoom(), maxZFact);
    if (m_mode != CAM_MODE_BLUEPRINT_MODE)
    {
        m_TargetParams.m_degTiltAng = CalcTiltFromZoom(m_TargetParams.m_zoom);
    }
}

void ESimsCam::SetZoom(float zoom)
{
    m_TargetParams.m_zoom = zoom;
    ApplyZoom(0.0f);
}

void ESimsCam::SetRotAng(float angle)
{
    m_TargetParams.m_degRotAng = angle;
    WrapAngle(m_TargetParams.m_degRotAng);
}

void ESimsCam::AlignCameraToWorld()
{
    float curAngle = GetRotAng();
    float newAngle;
    if (curAngle >= 0.0f && curAngle <= 89.0f)
    {
        newAngle = 0.0f;
    }
    else if (curAngle >= 90.0f && curAngle <= 179.0f)
    {
        newAngle = 90.0f;
    }
    else if (curAngle >= 180.0f && curAngle <= 269.0f)
    {
        newAngle = 180.0f;
    }
    else if (curAngle >= 270.0f && curAngle <= 360.0f)
    {
        newAngle = 270.0f;
    }
    else
    {
        newAngle = 0.0f;
    }

    SetRotAng(newAngle);
}

bool ESimsCam::HandlePlayerRotation()
{
    if (old_camera_mode)
    {
        return false;
    }
    if (!IsUsingDirectControlInteractor())
    {
        return false;
    }

    float playerMovementX = ReadPlayerControllerRotationX();
    playerMovementX = EABS(playerMovementX);
    if (playerMovementX == 0.0f)
    {
        return false;
    }

    EVec3 vTargetToEye = m_vEye - m_TargetParams.m_vLookAt;
    vTargetToEye.z = 0.0f;
    vTargetToEye.Normalize();
    float angle = ANGLE_RTOD(atan2f(-vTargetToEye.y, -vTargetToEye.x));
    while (angle < 0.0f)
    {
        angle += 360.0f;
    }

    float angleDelta = angle - m_TargetParams.m_degRotAng;
    if (EABS(angleDelta) > 0.001)
    {
        m_playerPan = angleDelta;
        return true;
    }

    return false;
}

bool ESimsCam::HandleRotation()
{
    static bool blueprintCamReset = true;
    float cMag = ReadControllerRotation();
    float mag = cMag;
    mag *= EFABS(mag);

    float speed = m_params->m_rotateSpeed0;
    if (fabsf(mag) > m_params->m_rotateSpeed1Threshold * m_params->m_rotateSpeed1Threshold)
    {
        speed = m_params->m_rotateSpeed1;
    }

    float mulPlayerRotationFactor = 1.0f;
    if (IsUsingDirectControlInteractor() || IsUsingSocialModeInteractor())
    {
        if (_globals.m_pOptionsRecon->m_blCameraInvertRotationDC)
        {
            speed = -speed;
        }
        if (!old_camera_mode)
        {
            float playerMovementX = ReadPlayerControllerRotationX();
            playerMovementX = EABS(playerMovementX);
            if (playerMovementX > 0.0f && EABS(mag) > 0.0f && fabsf(cMag))
            {
                m_playerPan = 0.0f;
            }
        }
    }
    else if (_globals.m_pOptionsRecon->m_blCameraInvertRotation)
    {
        speed = -speed;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    float pan = 0.0f;
    if (_dt > 0.0f)
    {
        pan = cMag + m_playerPan;
    }
#else
    float pan = mag * _dt * speed + m_playerPan;
#endif

    if (EABS(mag) > 0.0f)
    {
        pan *= mulPlayerRotationFactor;
    }
    m_playerPan = 0.0f;

    float absolutepan = fabsf(pan);
    if (absolutepan > kMinPanAngle)
    {
        if (m_mode == CAM_MODE_BLUEPRINT_MODE)
        {
            if (!blueprintCamReset)
            {
                return false;
            }

            if (fabsf(mag) >= kBlueprintRotateThreshold)
            {
                pan = (pan < 0.0f) ? -CAMERA_DPAD_ROTATION_DELTA : CAMERA_DPAD_ROTATION_DELTA;
                blueprintCamReset = false;
            }
            else
            {
                return false;
            }
        }

        m_alignCameraWithPlayerMotion = false;
        ApplyPan(pan);

        if (PointOffScreen(GetCursorPos()) && !_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
        {
            EVec3 CursorToEye = m_TargetParams.m_vLookAt - GetCursorPos();
            float dist = CursorToEye.Mag();
            float angle = dist / m_vEye.z;
            if (angle < kMaxCursorFollowAngle)
            {
                m_TargetParams.m_vLookAt -= (EFABS(pan) * kPanFollowScale) * CursorToEye;
            }
        }

        return true;
    }

    if (m_mode == CAM_MODE_BLUEPRINT_MODE)
    {
        blueprintCamReset = true;
    }
    m_alignCameraWithPlayerMotion = true;
    return false;
}

bool ESimsCam::HandleZoom()
{
    static float delta = 0.1f;
    float zoom = ReadControllerZoom();
#if !defined(EA_PLATFORM_REVOLUTION)
    if (m_mode == CAM_MODE_BLUEPRINT_MODE && fabsf(zoom) < kBlueprintZoomThreshold)
    {
        return false;
    }
#endif

    zoom *= m_params->m_zoomSpeed;
    ApplyZoom(zoom);

    if (PointOffScreen(GetCursorPos()) && !_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode() &&
        m_mode != CAM_MODE_RAY_INTERACTOR)
    {
        if (zoom > 0.0f)
        {
            EVec3 CursorToEye = m_TargetParams.m_vLookAt - GetCursorPos();
            float dist = CursorToEye.Mag();
            float angle = dist / m_vEye.z;
            if (angle < kMaxCursorFollowAngle)
            {
                m_TargetParams.m_vLookAt -= (EFABS(zoom) * delta) * CursorToEye;
            }
        }
    }

    return true;
}

void ESimsCam::UpdateWin()
{
    m_win.SetViewport(TRect<float>(0.0f, 0.0f, 1.0f, 1.0f));
    m_win.SetProjection(GetFov() * _pGfx->GetScreenYSize() / _pGfx->GetScreenXSize(), _pGfx->GetScreenAspect(),
                        GetNearPlane(), GetFarPlane());
    SetWinPos(m_win);

    m_roomId = CalRoomId(m_vEye);
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(m_roomId))
    {
        Room* room = roomManager->GetRoom(m_roomId);
        if (room)
        {
            m_roomId = room->GetLightingGroup();
        }
    }

    if (_globals._pCurHouse)
    {
        m_roomOpaque = _globals._pCurHouse->m_pWallMan->IsRoomWallsOpaque(m_roomId, 0) &&
                       _globals._pCurHouse->m_pWallMan->IsRoomRoofOpaque(m_roomId, 0);
    }
    else
    {
        m_roomOpaque = false;
    }

    if (m_mode == CAM_MODE_RAY_INTERACTOR || (m_mode == CAM_MODE_ZOOM && m_lastMode == CAM_MODE_RAY_INTERACTOR))
    {
        return;
    }

    if (_globals.m_pCameraDirector == NULL ||
        (_globals.m_pCameraDirector != NULL && !_globals.m_pCameraDirector->IsInControl()))
    {
        EVec3 pos(m_TargetParams.m_vLookAt);
        pos.z = 0.0f;
        EVec3 camDir = m_vEye - pos;
        camDir.z = 0.0f;
        camDir.Normalize();

        float scale = s_newControlParms.m_playerSlopTrapScale;
        EVec3 temp;
        temp = pos + camDir * s_newControlParms.m_playerSlopTrap[E_TRAP_TOP] * scale;
        m_playerQuad.SetCorner(E_QUAD_UPPER_LEFT, temp);
        m_playerQuad.SetCorner(E_QUAD_UPPER_RIGHT, m_playerQuad.GetCorner(E_QUAD_UPPER_LEFT));
        temp = pos + camDir * s_newControlParms.m_playerSlopTrap[E_TRAP_BOTTOM] * scale;
        m_playerQuad.SetCorner(E_QUAD_LOWER_LEFT, temp);
        m_playerQuad.SetCorner(E_QUAD_LOWER_RIGHT, m_playerQuad.GetCorner(E_QUAD_LOWER_LEFT));

        float swapTemp = camDir.x;
        camDir.x = camDir.y;
        camDir.y = -swapTemp;
        scale *= 0.5f;

        EVec3 offset = camDir * s_newControlParms.m_playerSlopTrap[E_TRAP_TOP_WIDTH] * scale;
        temp = m_playerQuad.GetCorner(E_QUAD_UPPER_LEFT) - offset;
        m_playerQuad.SetCorner(E_QUAD_UPPER_LEFT, temp);
        temp = m_playerQuad.GetCorner(E_QUAD_UPPER_RIGHT) + offset;
        m_playerQuad.SetCorner(E_QUAD_UPPER_RIGHT, temp);

        offset = camDir * s_newControlParms.m_playerSlopTrap[E_TRAP_BOTTOM_WIDTH] * scale;
        temp = m_playerQuad.GetCorner(E_QUAD_LOWER_LEFT) - offset;
        m_playerQuad.SetCorner(E_QUAD_LOWER_LEFT, temp);
        temp = m_playerQuad.GetCorner(E_QUAD_LOWER_RIGHT) + offset;
        m_playerQuad.SetCorner(E_QUAD_LOWER_RIGHT, temp);
    }
}

void ESimsCam::FindZoomTiltFromHorizontalDistance(float dist, float& outZoom, float& outTilt)
{
    if (dist <= m_params->GetMinZoom())
    {
        outZoom = dist;
        outTilt = 0.0f;
        return;
    }

    outZoom = dist;
    outTilt = ANGLE_DTOR(CalcTiltFromZoom(outZoom));
    float actualDist = outZoom * cosf(outTilt);
    float delta = dist - actualDist;

    unsigned int iter = 0;
    while (fabsf(delta) > 0.001f && iter < kMaxZoomTiltSteps)
    {
        outZoom += delta;
        outTilt = ANGLE_DTOR(CalcTiltFromZoom(outZoom));
        delta = dist - outZoom * cosf(outTilt);
        ++iter;
    }

    outTilt = ANGLE_RTOD(outTilt);
}

float ESimsCam::CalcRegularTiltFromZoom(float zoom) const
{
    float tilt = (zoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoom) /
                 (TerrainCameraTweakTool::kHomeLotSimCamMaxZoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoom);
    tilt *= (TerrainCameraTweakTool::kMaximumTilt - TerrainCameraTweakTool::kMinimumTilt);
    tilt += TerrainCameraTweakTool::kMinimumTilt;
    return tilt;
}

float ESimsCam::CalcTiltFromZoom(float zoom) const
{
    float tilt = (zoom - m_params->GetMinZoom()) / (m_params->GetMaxZoom() - m_params->GetMinZoom());
    tilt *= (m_params->GetMaxTilt() - m_params->GetMinTilt());
    tilt += m_params->GetMinTilt();
    return tilt;
}

void ESimsCam::CalcEyePositionRayInteractorMode(EVec3& vEye, ESimsCam::CameraParameters& camParams)
{
    EMat4 mRot;
    mRot.Id();
    float oldEyeHeight = vEye.z;

    EVec3 vEyeToTarg = m_params->m_vTargetDef - m_params->m_vEyeDef;
    EVec3 vEyeNew = -vEyeToTarg;
    vEyeNew[2] = 0.0f;
    EVec3 vAx = EVec3(vEyeNew.y, -vEyeNew.x, 0.0f).Normalize();
    mRot.Rotate(vAx, ANGLE_DTOR(camParams.m_degTiltAng));
    mRot.PostRotateZ(ANGLE_DTOR(camParams.m_degRotAng));
    vEyeNew = mRot * vEyeNew;

    EVec3 vEyeTmp(vEyeNew);
    EVec3 vTargToEye(vEyeTmp);
    vTargToEye.Normalize();
    vEyeTmp = camParams.m_vLookAt + vTargToEye * camParams.m_zoom;

    bool eyeAdjusted = false;
    bool shouldFindLegalPos = true;
    if (IsManipulatorOnIllegalSpot())
    {
        shouldFindLegalPos = false;
    }

    if (m_ActualParams.m_zoom >= m_params->GetMinZoom())
    {
        eyeAdjusted = AdjustEyePositionForNoCameraZone(vEyeTmp, camParams.m_vLookAt, shouldFindLegalPos);
    }
    else
    {
        vEye = vEyeTmp;
    }

    if (!eyeAdjusted)
    {
        if (shouldFindLegalPos)
        {
            InterpolateSmoothCameraHeight(vEyeTmp, oldEyeHeight, camParams);
            vEye.z = vEyeTmp.z;
        }
        else
        {
            InterpolateSmoothCameraHeight(vEye, oldEyeHeight, camParams);
        }
    }

    if (eyeAdjusted)
    {
        UpdateCameraPositionForTerrainDetection(camParams);
    }
}

void ESimsCam::CalcEyePositionBluePrintMode(EVec3& vEye, const ESimsCam::CameraParameters& camParams)
{
    EMat4 mRot;
    mRot.Id();

    EVec3 vEyeToTarg = m_params->m_vTargetDef - m_params->m_vEyeDef;
    EVec3 vEyeNew = -vEyeToTarg;
    vEyeNew[2] = 0.0f;
    EVec3 vAx = EVec3(vEyeNew.y, -vEyeNew.x, 0.0f).Normalize();
    mRot.Rotate(vAx, ANGLE_DTOR(camParams.m_degTiltAng));
    mRot.PostRotateZ(ANGLE_DTOR(camParams.m_degRotAng));
    vEyeNew = mRot * vEyeNew;
    vEye = vEyeNew;

    if (camParams.m_degTiltAng >= kStraightDownTilt)
    {
        EMat4 mRotZ;
        mRotZ.Id();
        mRotZ.RotateZ(ANGLE_DTOR(camParams.m_degRotAng));
        EVec3 xAxis(1.0f, 0.0f, 0.0f);
        m_vUp = mRotZ * xAxis;
    }

    EVec3 vTargToEye(vEye);
    vTargToEye.Normalize();
    vEye = camParams.m_vLookAt + vTargToEye * camParams.m_zoom;
}

void ESimsCam::CalcEyePosition(EVec3& vEye, const ESimsCam::CameraParameters& camParams) const
{
    EMat4 mRot;
    mRot.Id();

    EVec3 vEyeToTarg = m_params->m_vTargetDef - m_params->m_vEyeDef;
    EVec3 vEyeNew = -vEyeToTarg;
    vEyeNew[2] = 0.0f;
    EVec3 vAx = EVec3(vEyeNew.y, -vEyeNew.x, 0.0f).Normalize();
    mRot.Rotate(vAx, ANGLE_DTOR(camParams.m_degTiltAng));
    mRot.PostRotateZ(ANGLE_DTOR(camParams.m_degRotAng));
    vEyeNew = mRot * vEyeNew;
    vEyeNew += m_params->m_vEyeDef + vEyeToTarg;

    vEye = vEyeNew;
    EVec3 vTargToEye = (vEye - m_params->m_vTargetDef).Normalize();
    vEye = camParams.m_vLookAt + vTargToEye * camParams.m_zoom;
}

void ESimsCam::CalcAndAdjustEyePosition(EVec3& vEye, ESimsCam::CameraParameters& camParams)
{
    EMat4 mRot;
    mRot.Id();
    float oldEyeHeight = vEye.z;

    EVec3 vEyeToTarg = m_params->m_vTargetDef - m_params->m_vEyeDef;
    EVec3 vEyeNew = -vEyeToTarg;
    vEyeNew[2] = 0.0f;
    EVec3 vAx = EVec3(vEyeNew.y, -vEyeNew.x, 0.0f).Normalize();
    mRot.Rotate(vAx, ANGLE_DTOR(camParams.m_degTiltAng));
    mRot.PostRotateZ(ANGLE_DTOR(camParams.m_degRotAng));
    vEyeNew = mRot * vEyeNew;

    EVec3 vEyeTmp(vEyeNew);
    EVec3 vTargToEye(vEyeTmp);
    vTargToEye.Normalize();
    vEyeTmp = camParams.m_vLookAt + vTargToEye * camParams.m_zoom;

    bool eyeAdjusted = false;
    if (m_ActualParams.m_zoom >= m_params->GetMinZoom())
    {
        eyeAdjusted = AdjustEyePositionForNoCameraZone(vEyeTmp, camParams.m_vLookAt, true);
    }
    else
    {
        vEye = vEyeTmp;
    }

    if (!eyeAdjusted)
    {
        InterpolateSmoothCameraHeight(vEyeTmp, oldEyeHeight, camParams);
        vEye.z = vEyeTmp.z;
    }

    UpdateCameraPositionForTerrainDetection(camParams);
}

bool ESimsCam::AdjustEyePositionForNoCameraZone(EVec3& vEye, EVec3& vLookAt, bool bFindLegalPos)
{
    float elevation;
    if (ERLevel::FindOuterLotIntersectionDown(vEye, kOuterLotRayStartHeight, elevation, &m_lastLegalCameraHitActualPos))
    {
        if (IsCameraIllegalFlagSet(m_lastLegalCameraHitActualPos.polyFlags))
        {
            if (!bFindLegalPos)
            {
                return false;
            }

            FindLegalCameraPosition(vEye, vLookAt);
            m_lastPositionIllegal = true;
        }
        else
        {
            float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
            float oldHeight = m_vEye.z;
            InterpolateSmooth(&m_vEye, vEye, kMaxEyeStiffness, dt);
            m_vEye.z = oldHeight;
            m_lastPositionIllegal = false;
            return false;
        }
    }
    else
    {
        if (!bFindLegalPos)
        {
            return false;
        }

        FindLegalCameraPosition(vEye, vLookAt);
        m_lastPositionIllegal = true;
    }

    return true;
}

void ESimsCam::FindLegalCameraPosition(EVec3& vEye, EVec3& vLookAt)
{
    if (vLookAt.MagSq() == 0.0f && vEye.MagSq() == 0.0f)
    {
        return;
    }

    EVec3 vEyeToLookAt = vLookAt - vEye;
    vEyeToLookAt.z = 0.0f;
    float hzDistance = vEyeToLookAt.Mag();
    vEyeToLookAt.Normalize();

    EVec3 eyePos(vEye);
    eyePos.z = 0.0f;

    float minT = 0.0f;
    float maxT = 1.0f;
    float curT = 0.0f;
    float curRes = 0.0f;
    bool legalPosFound = false;
    float hitT = 0.0f;
    for (unsigned int i = 0; i < kTotalCameraLegalRayCasts; i++)
    {
        curRes = minT + maxT;
        curT = 0.5f * curRes;
        EVec3 tstPos = eyePos + (curT * hzDistance) * vEyeToLookAt;

        float elevation;
        if (ERLevel::FindOuterLotIntersectionDown(tstPos, kOuterLotRayStartHeight, elevation, &m_lastLegalCameraHit[i]))
        {
            bool isLegalPositionFound = !IsCameraIllegalFlagSet(m_lastLegalCameraHit[i].polyFlags);
            if (!isLegalPositionFound)
            {
                minT = curT;
            }
            else
            {
                maxT = curT;
                legalPosFound = true;
                hitT = curT;
            }
        }
        else
        {
            minT = curT;
        }
    }

    if (hitT == 0.0f || !legalPosFound)
    {
        hitT = 1.0f - 1.0f / hzDistance;
    }

    float zoom;
    float tilt;
    float heightOfCam = 0.0f;
    FindZoomTiltFromHorizontalDistance((1.0f - hitT) * hzDistance, zoom, tilt);
    if (zoom < kMinLegalZoom)
    {
        zoom = kMinLegalZoom;
    }

    if (m_mode == CAM_MODE_RAY_INTERACTOR)
    {
        if (zoom < kMinRayInteractorZoom)
        {
            zoom = kMinRayInteractorZoom;
            heightOfCam = kMinRayInteractorHeightRatio * zoom;
        }
        else
        {
            heightOfCam = zoom * sinf(ANGLE_DTOR(tilt));
        }
    }
    else
    {
        heightOfCam = zoom * sinf(ANGLE_DTOR(tilt));
    }

    float magXY = sqrtf(zoom * zoom - heightOfCam * heightOfCam);
    vEyeToLookAt *= magXY;
    EVec3 vLookAtToEye = -1.0f * vEyeToLookAt;
    vLookAtToEye.z = heightOfCam;

    float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
    EVec3 newEye = vLookAt + vLookAtToEye;
    float isCameraCloseToGround = 0.0f;

    if (IsCameraCloseToGround(newEye))
    {
        if (m_CameraTerrainOffset > newEye.z && m_CameraTerrainOffset > 0.0f)
        {
            newEye.z = m_CameraTerrainOffset + kBelowTerrainHeightScale * TerrainCameraTweakTool::kMinimumCameraHeight;
        }
        else if (m_CameraTerrainOffset > 0.0f)
        {
            newEye.z = m_CameraTerrainOffset + TerrainCameraTweakTool::kMinimumCameraHeight;
        }
        else
        {
            newEye.z = TerrainCameraTweakTool::kMinimumCameraHeight;
        }
        isCameraCloseToGround = 1.0f;
    }
    else if (newEye.z < TerrainCameraTweakTool::kMinimumCameraHeight)
    {
        newEye.z = TerrainCameraTweakTool::kMinimumCameraHeight;
    }

    newEye.z += GetZoomBasedHeightOffset(zoom);

    float distance = (m_vEye - newEye).Mag();
    float stiffnessXY = ECLAMP(distance, kMinEyeStiffness, kMaxEyeStiffness);
    InterpolateSmooth(&m_vEye, newEye, stiffnessXY, dt);

    if (isCameraCloseToGround)
    {
        float updatedHeight = m_vEye.z;
        InterpolateSmooth(&updatedHeight, newEye.z, kMaxEyeStiffness, dt);
        m_vEye.z = updatedHeight;
    }

    if (m_TargetTerrainOffset > 0.0f)
    {
        m_TargetParams.m_vLookAt.z =
            m_TargetTerrainOffset + m_params->GetLookatHeight() + GetZoomBasedHeightOffset(zoom);
    }
}

void ESimsCam::UpdateCameraPositionForTerrainDetection(ESimsCam::CameraParameters& camParams)
{
    EMat4 mRot;
    mRot.Id();

    EVec3 vEyeToTarg = m_params->m_vTargetDef - m_params->m_vEyeDef;
    EVec3 vEyeNew = -vEyeToTarg;
    vEyeNew[2] = 0.0f;
    EVec3 vAx = EVec3(vEyeNew.y, -vEyeNew.x, 0.0f).Normalize();
    mRot.Rotate(vAx, ANGLE_DTOR(CalcRegularTiltFromZoom(camParams.m_zoom)));
    mRot.PostRotateZ(ANGLE_DTOR(camParams.m_degRotAng));
    vEyeNew = mRot * vEyeNew;
    vEyeNew += m_params->m_vEyeDef + vEyeToTarg;

    EVec3 vEye(vEyeNew);
    EVec3 vTargToEye = (vEye - m_params->m_vTargetDef).Normalize();
    vEye = camParams.m_vLookAt + vTargToEye * camParams.m_zoom;

    float elevation;
    if (ERLevel::FindOuterLotIntersectionDown(vEye, kOuterLotRayStartHeight, elevation, &m_lastElevationHit))
    {
        m_bIsCameraOnCollisionGeometry = true;
    }
    else
    {
        m_bIsCameraOnCollisionGeometry = false;
    }
}

float ESimsCam::GetZoomBasedHeightOffset(float zoom)
{
    if (zoom == 0.0f)
    {
        zoom = m_ActualParams.m_zoom;
    }

    if (zoom >= TerrainCameraTweakTool::kHomeLotSimCamMinZoom)
    {
        return 0.0f;
    }
    if (zoom < TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset)
    {
        return TerrainCameraTweakTool::kZoomBasedHeightOffset;
    }

    float offsetRatio =
        (zoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset) /
        (TerrainCameraTweakTool::kHomeLotSimCamMinZoom - TerrainCameraTweakTool::kHomeLotSimCamMinZoomForHeightOffset);
    return (1.0f - offsetRatio) * TerrainCameraTweakTool::kZoomBasedHeightOffset;
}

void ESimsCam::InterpolateSmoothCameraHeight(EVec3& vEye, float oldEyeHeight, ESimsCam::CameraParameters& camParams)
{
    float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
    if (IsCameraCloseToGround(vEye))
    {
        float updatedHeight = oldEyeHeight;
        float stiffness = TerrainCameraTweakTool::kMinimumInterpStiffness;
        if (m_CameraTerrainOffset > vEye.z)
        {
            vEye.z = m_CameraTerrainOffset + kBelowTerrainHeightScale * TerrainCameraTweakTool::kMinimumCameraHeight;
            stiffness *= kBelowTerrainStiffnessScale;
        }
        else if (m_CameraTerrainOffset > 0.0f)
        {
            vEye.z = m_CameraTerrainOffset + TerrainCameraTweakTool::kMinimumCameraHeight;
        }
        else if (IsSimOnWater(0))
        {
            float mulFac = kWaterHeightBlendRate * dt;
            vEye.z = mulFac * (kSimOnWaterHeightOffset + TerrainCameraTweakTool::kMinimumCameraHeight) +
                     (1.0f - mulFac) * oldEyeHeight;
        }
        else
        {
            float mulFac = kGroundHeightBlendRate * dt;
            vEye.z = mulFac * TerrainCameraTweakTool::kMinimumCameraHeight + (1.0f - mulFac) * oldEyeHeight;
        }

        InterpolateSmooth(&updatedHeight, vEye.z, stiffness, dt);
        vEye.z = updatedHeight;
    }
    else
    {
        float updatedHeight = oldEyeHeight;
        float kStiffnessMulFac = 0.5f;
        float stiffness = 0.0f;
        if (IsCameraOnWater() && IsSimOnWater(0))
        {
            float mulFac = camParams.m_degTiltAng + TerrainCameraTweakTool::kMinimumInterpStiffness -
                           WaterCameraTweakTool::s_minShallowWaterTilt;
            stiffness = mulFac;
            stiffness = EMAX(stiffness, TerrainCameraTweakTool::kMinimumInterpStiffness);
            vEye.z = dt * (kSimOnWaterHeightOffset + TerrainCameraTweakTool::kMinimumCameraHeight) +
                     (1.0f - dt) * oldEyeHeight;
        }
        else if (camParams.m_degTiltAng < TerrainCameraTweakTool::kTiltForLandStiffness)
        {
            stiffness = TerrainCameraTweakTool::kMinimumInterpStiffness;
        }
        else
        {
            stiffness = camParams.m_degTiltAng + TerrainCameraTweakTool::kMinimumInterpStiffness -
                        TerrainCameraTweakTool::kTiltForLandStiffness;
        }

        InterpolateSmooth(&updatedHeight, vEye.z, kStiffnessMulFac * stiffness, dt);
        vEye.z = updatedHeight;
    }
}

bool ESimsCam::IsCameraOnWater() { return m_CameraTerrainOffset < 0.0f; }

bool ESimsCam::IsCameraCloseToGround(EVec3 pos)
{
    float elevation = 0.0f;
    EVec3 eyeLoc(pos);
    eyeLoc[2] = 0.0f;
    if (ERLevel::FindOuterLotIntersectionDown(eyeLoc, kOuterLotRayStartHeight, elevation, &m_lastElevationHit))
    {
        m_CameraTerrainOffset = elevation;
        if (m_CameraTerrainOffset > pos.z)
        {
            return true;
        }

        if (m_CameraTerrainOffset > 0.0f)
        {
            if (EABS(pos.z - m_CameraTerrainOffset) < TerrainCameraTweakTool::kMinimumCameraHeight)
            {
                return true;
            }
        }
        else if (pos.z < TerrainCameraTweakTool::kMinimumCameraHeight + WaterCameraTweakTool::s_heightWaterOffset)
        {
            return true;
        }
        return false;
    }
    return false;
}

void ESimsCam::ResetPos(float rotAng)
{
    m_playerPan = 0.0f;
    if (rotAng == kUseDefaultRotAng)
    {
        m_TargetParams.m_vLookAt = m_params->m_vTargetDef;
        m_vUp = m_params->m_vUpDef;
        m_TargetParams.m_degTiltAng = m_params->m_degTiltAngDef;

        float degreesRot = 0.0f;
        if (_globals._pSelectedSim)
        {
            degreesRot = _globals._pSelectedSim->GetSAnimator()->getPersonDirection();
        }
        if (degreesRot < 0.0f)
        {
            degreesRot += TWO_PI;
        }
        degreesRot = ANGLE_RTOD(degreesRot);

        m_TargetParams.m_degRotAng = m_params->m_degRotAngDef + degreesRot;
        if (m_TargetParams.m_degRotAng > 360.0f)
        {
            m_TargetParams.m_degRotAng -= 360.0f;
        }
    }
    else
    {
        m_TargetParams.m_degTiltAng = m_params->m_degTiltAngDef;
        m_TargetParams.m_degRotAng = rotAng;
    }

    SetZoom(m_params->m_zoomDef);

    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        EVec3 pos;
        InteractorModule::GetPersonPosition(&pos, _globals._pSelectedSim, true, false);
        pInteractor->SnapToPos(pos);
    }

    UpdateWin();
    CenterOnSelectedSim();
}

void ESimsCam::FollowSimStiff()
{
    if (!_globals._pSelectedSim)
    {
        return;
    }

    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (!pInteractor)
    {
        return;
    }
    if (_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
    {
        return;
    }

    EVec2 newSimPos(pInteractor->GetPos());
    cXPerson* pPerson = _globals._pSelectedSim;
    if (pPerson)
    {
        SAnimator2* sAnimator = pPerson->GetSAnimator();
        if (sAnimator)
        {
            EVec3 pos;
            sAnimator->GetBonePos(SAnimator::kHeadBoneID, pos);
            newSimPos = pos;
            if (!_globals._pSelectedSim->IsInWorld() && newSimPos[0] < 2.0f)
            {
                static EVec2 defaultPosition(5, 5);
                newSimPos = defaultPosition;
            }

            if (pPerson->IsPet())
            {
                m_params->m_cameraZoomState = CAMERAZOOM_PET;
            }
            else
            {
                m_params->m_cameraZoomState = CAMERAZOOM_NORMAL;
                UpdateTrackSimCameraState(sAnimator, pPerson, pos);
            }
        }
    }

    if (IsNaN(newSimPos))
    {
        return;
    }
    if (m_camSpeed < kStationaryCameraSpeed && IsInDeadZone(EVec3(newSimPos)))
    {
        return;
    }

    m_TargetParams.m_vLookAt[0] = newSimPos[0];
    m_TargetParams.m_vLookAt[1] = newSimPos[1];

    if (_globals.Cheats.m_enableUnevenTerrain)
    {
        float elevation;
        if (ERLevel::FindOuterLotIntersectionDown(m_TargetParams.m_vLookAt, kOuterLotRayStartHeight, elevation,
                                                  &m_lastElevationHitFSS))
        {
            m_TargetTerrainOffset = elevation;
        }
    }
}

void ESimsCam::SetTrackSimCameraState(cXPerson* person)
{
    if (!_globals.Cheats.m_enableUnevenTerrain)
    {
        return;
    }

    unsigned short flag = person->GetESimPerson()->m_lastElevationHit.polyFlags;
    bool bSimOnWater = IsSimOnWater(flag);
    if (IsCameraOnWater() && bSimOnWater)
    {
        if (m_eTrackSimCameraState != TRACK_SIM_DEEP_WATER)
        {
            m_eTrackSimCameraState = TRACK_SIM_TRANSITION_TO_DEEP_WATER;
        }
    }
    else if (bSimOnWater)
    {
        if (m_eTrackSimCameraState != TRACK_SIM_SHALLOW_WATER)
        {
            m_eTrackSimCameraState = TRACK_SIM_TRANSITION_TO_SHALLOW_WATER;
        }
    }
    else
    {
        m_eTrackSimCameraState = GetStateFromFlag(m_lastElevationHit.polyFlags, false);
    }
}

bool ESimsCam::IsSimOnWater(unsigned short flag)
{
    unsigned short terrainFlag = flag & RaycastLastHit::kPolyTerrainMask;
    if (terrainFlag >= RaycastLastHit::kPolyTerrainShallowWater &&
        terrainFlag <= RaycastLastHit::kPolyTerrainShallowToDeepWater)
    {
        return true;
    }
    if (m_TargetTerrainOffset < -WaterCameraTweakTool::s_heightWaterOffset)
    {
        return true;
    }
    return false;
}

bool ESimsCam::IsCameraIllegalFlagSet(unsigned short flag)
{ return (flag & RaycastLastHit::kPolyCameraZoneMask) == RaycastLastHit::kPolyCameraZoneNear; }

eTrackSimCameraState ESimsCam::GetStateFromFlag(unsigned short flag, bool bUseCurrent)
{
    if (!bUseCurrent && !m_bIsCameraOnCollisionGeometry)
    {
        if (m_eTrackSimCameraState == TRACK_SIM_OUTSIDE)
        {
            return m_eTrackSimCameraState;
        }
        return TRACK_SIM_TRANSITION_TO_OUTSIDE;
    }

    unsigned short cameraFlag = flag & RaycastLastHit::kPolyCameraZoneMask;
    unsigned short terrainFlag = flag & RaycastLastHit::kPolyTerrainMask;
    if (cameraFlag)
    {
        switch (cameraFlag)
        {
            case RaycastLastHit::kPolyCameraZoneNear:
                if (m_eTrackSimCameraState == TRACK_SIM_NEAR)
                {
                    return m_eTrackSimCameraState;
                }
                return TRACK_SIM_TRANSITION_TO_NEAR;
            case RaycastLastHit::kPolyCameraZoneMid:
                if (m_eTrackSimCameraState == TRACK_SIM_MID)
                {
                    return m_eTrackSimCameraState;
                }
                return TRACK_SIM_TRANSITION_TO_MID;
            case RaycastLastHit::kPolyCameraZoneFar:
                if (m_eTrackSimCameraState == TRACK_SIM_FAR)
                {
                    return m_eTrackSimCameraState;
                }
                return TRACK_SIM_TRANSITION_TO_FAR;
        }
    }
    else if (terrainFlag == RaycastLastHit::kPolyTerrainShallowWater)
    {
        if (m_eTrackSimCameraState == TRACK_SIM_SHALLOW_WATER)
        {
            return m_eTrackSimCameraState;
        }
        return TRACK_SIM_TRANSITION_TO_SHALLOW_WATER;
    }
    else if (terrainFlag == RaycastLastHit::kPolyTerrainDeepWater)
    {
        if (m_eTrackSimCameraState == TRACK_SIM_DEEP_WATER)
        {
            return m_eTrackSimCameraState;
        }
        return TRACK_SIM_TRANSITION_TO_DEEP_WATER;
    }
    else if (terrainFlag == RaycastLastHit::kPolyTerrainShallowToDeepWater)
    {
        if (m_eTrackSimCameraState == TRACK_SIM_SHALLOW_TO_DEEP_WATER)
        {
            return m_eTrackSimCameraState;
        }
        return TRACK_SIM_TRANSITION_SHALLOW_TO_DEEP_WATER;
    }

    if (m_eTrackSimCameraState == TRACK_SIM_REGULAR)
    {
        return m_eTrackSimCameraState;
    }
    return TRACK_SIM_TRANSITION_TO_REGULAR;
}

void ESimsCam::UpdateTrackSimCameraState(SAnimator2*, cXPerson* person, EVec3)
{
    SetTrackSimCameraState(person);
    switch (m_eTrackSimCameraState)
    {
        case TRACK_SIM_TRANSITION_TO_REGULAR:
            TransitionToCameraParams(kRegularCameraMinIdx, kRegularCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_SHALLOW_WATER:
            TransitionToCameraParams(kWaterCameraMinIdx, kWaterCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_SHALLOW_TO_DEEP_WATER:
            TransitionToCameraParams(kWaterShallowToDeepCameraMinIdx, kWaterShallowToDeepCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_DEEP_WATER:
            TransitionToCameraParams(kDeepWaterCameraMinIdx, kDeepWaterCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_OUTSIDE:
            TransitionToCameraParams(kOutsideCameraMinIdx, kOutsideCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_NEAR:
            TransitionToCameraParams(kNearCameraMinIdx, kNearCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_MID:
            TransitionToCameraParams(kMidCameraMinIdx, kMidCameraMaxIdx);
            break;
        case TRACK_SIM_TRANSITION_TO_FAR:
            TransitionToCameraParams(kFarCameraMinIdx, kFarCameraMaxIdx);
            break;
        case TRACK_SIM_REGULAR:
        case TRACK_SIM_SHALLOW_WATER:
        case TRACK_SIM_SHALLOW_TO_DEEP_WATER:
        case TRACK_SIM_DEEP_WATER:
        case TRACK_SIM_OUTSIDE:
        case TRACK_SIM_NEAR:
        case TRACK_SIM_MID:
        case TRACK_SIM_FAR:
            break;
    }
}

void ESimsCam::TransitionToCameraParams(ESimsCam::eCameraParamIdx eCamParamMinIdx,
                                        ESimsCam::eCameraParamIdx eCamParamMaxIdx)
{
    float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
    bool bMinTilt = InterpolateSmooth(&m_params->m_minTilt, GetDefaultCameraParam(eCamParamMinIdx).m_degTiltAng,
                                      TerrainCameraTweakTool::kMinimumInterpStiffness, dt);
    bool bMaxTilt = InterpolateSmooth(&m_params->m_maxTilt, GetDefaultCameraParam(eCamParamMaxIdx).m_degTiltAng,
                                      TerrainCameraTweakTool::kMinimumInterpStiffness, dt);
    bool bMinZoom = InterpolateSmooth(&m_params->m_minZoom, GetDefaultCameraParam(eCamParamMinIdx).m_zoom,
                                      TerrainCameraTweakTool::kMinimumInterpStiffness, dt);
    bool bMaxZoom = InterpolateSmooth(&m_params->m_maxZoom, GetDefaultCameraParam(eCamParamMaxIdx).m_zoom,
                                      TerrainCameraTweakTool::kMinimumInterpStiffness, dt);

    if (bMinTilt && bMaxTilt && bMinZoom && bMaxZoom)
    {
        m_eTrackSimCameraState = (eTrackSimCameraState)(m_eTrackSimCameraState - 1);
    }
}

bool ESimsCam::IsInDeadZone(const EVec3& pos) const
{
    float deadZoneRadiusSquare =
        InterpolateLinear(m_params->m_deadZoneMinZoom, m_params->m_deadZoneMaxZoom, m_params->GetMinZoom(),
                          m_params->GetMaxZoom(), m_TargetParams.m_zoom);
    EVec3 dispVec = pos - m_TargetParams.m_vLookAt;
    dispVec[2] = 0.0f;
    return dispVec.MagSq() < deadZoneRadiusSquare;
}

float ESimsCam::CalcTranslationStiffness() const
{
    return InterpolateLinear(m_params->m_transStiffnessMinZoom, m_params->m_transStiffnessMaxZoom,
                             m_params->GetMinZoom(), m_params->GetMaxZoom(), m_TargetParams.m_zoom);
}

float ESimsCam::CalcRotationStiffness() const
{
    return InterpolateLinear(m_params->m_rotStiffnessMinZoom, m_params->m_rotStiffnessMaxZoom, m_params->GetMinZoom(),
                             m_params->GetMaxZoom(), m_TargetParams.m_zoom);
}

float ESimsCam::CalcZoomStiffness() const
{
    return InterpolateLinear(m_params->m_zoomStiffnessMinZoom, m_params->m_zoomStiffnessMaxZoom, m_params->GetMinZoom(),
                             m_params->GetMaxZoom(), m_TargetParams.m_zoom);
}

void ESimsCam::InterpolateActualCameraParamsToTarget(float deltaTime)
{
    if (!m_actualParamsInitialized)
    {
        SnapActualCameraParamsToTarget();
        m_actualParamsInitialized = true;
        m_camSpeed = 0.0f;
        return;
    }

    EVec2 oldLookAt(m_ActualParams.m_vLookAt);
    InterpolateSmooth(&m_ActualParams.m_vLookAt, m_TargetParams.m_vLookAt, CalcTranslationStiffness(), deltaTime);
    InterpolateSmooth(&m_ActualParams.m_zoom, m_TargetParams.m_zoom, CalcZoomStiffness(), deltaTime);

    if (m_ActualParams.m_degRotAng - m_TargetParams.m_degRotAng > 180.0f)
    {
        m_ActualParams.m_degRotAng -= 360.0f;
    }
    else if (m_TargetParams.m_degRotAng - m_ActualParams.m_degRotAng > 180.0f)
    {
        m_ActualParams.m_degRotAng += 360.0f;
    }
    InterpolateSmooth(&m_ActualParams.m_degRotAng, m_TargetParams.m_degRotAng, CalcRotationStiffness(), deltaTime);
    WrapAngle(m_ActualParams.m_degRotAng);

    if (m_ActualParams.m_degTiltAng - m_TargetParams.m_degTiltAng > 180.0f)
    {
        m_ActualParams.m_degTiltAng -= 360.0f;
    }
    else if (m_TargetParams.m_degTiltAng - m_ActualParams.m_degTiltAng > 180.0f)
    {
        m_ActualParams.m_degTiltAng += 360.0f;
    }
    InterpolateSmooth(&m_ActualParams.m_degTiltAng, m_TargetParams.m_degTiltAng, CalcRotationStiffness(), deltaTime);
    WrapAngle(m_ActualParams.m_degTiltAng);

    if (m_interpolatingToOrFromSocialModeCamera || m_interpolatingFromLotIntroCamera)
    {
        if (fabsf(m_ActualParams.m_zoom - m_TargetParams.m_zoom) < kZoomInterpolateTolerance)
        {
            m_interpolatingToOrFromSocialModeCamera = false;
            m_interpolatingFromLotIntroCamera = false;
            TurnOffMotionBlur(_globals.m_pCameraDirector->GetFrameEffectsManager());
        }
    }
    else if (fabsf((m_ActualParams.m_vLookAt - m_TargetParams.m_vLookAt).MagSq()) < kLiveModeInterpToleranceSq)
    {
        m_interpolatingInLivemode = false;
    }
    else
    {
        m_interpolatingInLivemode = true;
    }

    EVec2 newLookAt(m_ActualParams.m_vLookAt[0], m_ActualParams.m_vLookAt[1]);
    m_camSpeed = (newLookAt - oldLookAt).Mag() / deltaTime;
}

void ESimsCam::SnapActualCameraParamsToTarget() { m_ActualParams = m_TargetParams; }

void ESimsCam::CenterOnSelectedSim()
{
    if (!_globals._pSelectedSim)
    {
        return;
    }

    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (!pInteractor)
    {
        return;
    }

    EVec3 vPos;
    _globals._pSelectedSim->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, vPos);
    vPos.z = 0.0f;
    if (vPos.MagSq() < 0.5f)
    {
        vPos = _globals._pSelectedSim->GetCTilePt().GetEVec3M();
        vPos.z = 0.0f;
    }

    if (m_centerNew)
    {
        if ((_globals.m_pCameraDirector == NULL || !_globals.m_pCameraDirector->IsInControl()) && _gd.m_bInGamePlay)
        {
            bool okToLockOnPlayer = true;
            InteractorModule::Interactor* pInteractor =
                InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                    0, InteractorModule::INVALID_TYPE);
            if (pInteractor && s_newControlParms.m_cameraFollowPlumbBob)
            {
                vPos = pInteractor->GetPos();
                vPos.z = 0.0f;
                if (!m_cursorQuad.IsInQuad(&vPos))
                {
                    EVec3 temp(vPos);
                    bool status = m_cursorQuad.PinToQuad(&temp);
                    if (status)
                    {
                        EVec3 delta = vPos - temp;
                        delta *= s_newControlParms.m_playerSlopAcc;
                        m_TargetParams.m_vLookAt += delta;

                        float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
                        float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
                        m_TargetParams.m_vLookAt[0] = ECLAMP(m_TargetParams.m_vLookAt[0], 1.0f, xSize);
                        m_TargetParams.m_vLookAt[1] = ECLAMP(m_TargetParams.m_vLookAt[1], 1.0f, ySize);
                    }
                }

                m_lastCursorPosition = vPos;
                okToLockOnPlayer = false;
            }

            if (okToLockOnPlayer && s_newControlParms.m_playerWindowSlop)
            {
                if (!m_playerQuad.IsInQuad(&vPos))
                {
                    EVec3 temp(vPos);
                    m_playerQuad.PinToQuad(&temp);
                    EVec3 delta = vPos - temp;
                    float dist = delta.Mag();
                    if (dist > 0.0f)
                    {
                        delta *= s_newControlParms.m_playerSlopAcc;
                        m_TargetParams.m_vLookAt += delta;
                    }
                }

                m_lastCursorPosition = vPos;
            }
        }
        else
        {
            m_TargetParams.m_vLookAt = vPos;
        }
    }
    else
    {
        float xSize = Globs::pFixedWorld->GetYSize() - 1;
        float ySize = Globs::pFixedWorld->GetXSize() - 1;
        if (vPos[0] >= 1.0f && vPos[0] <= xSize && vPos[1] >= 1.0f && vPos[1] <= ySize)
        {
            m_TargetParams.m_vLookAt = vPos;
            m_TargetParams.m_vLookAt.z = m_TargetTerrainOffset + m_params->GetLookatHeight();
        }
        else
        {
            if (m_mode == CAM_MODE_TRACK_SIM)
            {
                m_mode = m_lastMode;
            }

            return;
        }
    }

    UpdateWin();
}

void ESimsCam::GetPos(EVec3& vEyeOut, EVec3& vTargetOut, EVec3& vUpOut) const
{
    vEyeOut = m_vEye;
    vTargetOut = m_TargetParams.m_vLookAt;
    vUpOut = m_vUp;
}

void ESimsCam::GetActualParams(EVec3& vLookAt, EVec3& vPosition, float& zoom, float& rot, float& tilt) const
{
    vLookAt = m_ActualParams.m_vLookAt;
    zoom = m_ActualParams.m_zoom;
    rot = m_ActualParams.m_degRotAng;
    tilt = m_ActualParams.m_degTiltAng;
    vPosition = m_vEye;
}

void ESimsCam::SetPosAndReset(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp)
{
    m_vEye = vEye;
    EVec3 vEyeToTarg = vTarget - vEye;
    float rot = CalcZAxisTheta(vEyeToTarg);
    EVec3 vEyeToTargDef = m_params->m_vTargetDef - m_params->m_vEyeDef;
    float rotDef = CalcZAxisTheta(vEyeToTargDef);
    rot -= rotDef;
    if (rot < 0.0f)
    {
        rot += TWO_PI;
    }

    m_TargetParams.m_degTiltAng = m_params->GetMinTilt();
    m_TargetParams.m_degRotAng = 180.0f * rot / PI;
    m_TargetParams.m_zoom = m_params->m_zoomDef;
    m_TargetParams.m_vLookAt = vTarget;
    m_vUp = vUp;
    m_playerPan = 0.0f;

    SnapActualCameraParamsToTarget();
    SetWinPos(m_win);
}

void ESimsCam::SetPos(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp)
{
    m_vEye = vEye;
    EVec3 vEyeToTarg = vTarget - vEye;
    float pitch = CalcPitch(vEyeToTarg);
    float rot = CalcZAxisTheta(vEyeToTarg);
    EVec3 vEyeToTargDef = m_params->m_vTargetDef - m_params->m_vEyeDef;
    float rotDef = CalcZAxisTheta(vEyeToTargDef);
    rot -= rotDef;
    if (rot < 0.0f)
    {
        rot += TWO_PI;
    }

    m_TargetParams.m_degTiltAng = 180.0f * pitch / PI;
    m_TargetParams.m_degRotAng = 180.0f * rot / PI;
    m_TargetParams.m_zoom = vEyeToTarg.Mag();
    m_TargetParams.m_vLookAt = vTarget;
    m_vUp = vUp;

    SnapActualCameraParamsToTarget();
    SetWinPos(m_win);
}

void ESimsCam::ForcePosition(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp)
{
    m_vEye = vEye;
    EVec3 vEyeToTarg = vTarget - vEye;
    float pitch = CalcPitch(vEyeToTarg);
    float rot = CalcZAxisTheta(vEyeToTarg);
    EVec3 vEyeToTargDef = m_params->m_vTargetDef - m_params->m_vEyeDef;
    float rotDef = CalcZAxisTheta(vEyeToTargDef);
    rot -= rotDef;
    if (rot < 0.0f)
    {
        rot += TWO_PI;
    }

    m_TargetParams.m_degTiltAng = 180.0f * pitch / PI;
    m_TargetParams.m_degRotAng = 180.0f * rot / PI;
    m_TargetParams.m_zoom = vEyeToTarg.Mag();
    m_TargetParams.m_vLookAt = vTarget;
    m_vUp = vUp;

    SnapActualCameraParamsToTarget();
    SetWinPos(m_win);
}

void ESimsCam::ForceTarget(const EVec3& vTarget)
{
    SetTarget(vTarget);
    EVec3 vEye;
    CalcEyePosition(vEye, m_TargetParams);
    ForcePosition(vEye, vTarget, m_vUp);
}

int ESimsCam::PointOffScreen(const EVec3& pos)
{
    return PointOutsideScreenRect(pos, m_params->m_cursorRectLeft, m_params->m_cursorRectTop,
                                  m_params->m_cursorRectRight, m_params->m_cursorRectBottom);
}

enum OffScreenFlag
{
    kOffScreenLeft = 1 << 0,
    kOffScreenRight = 1 << 1,
    kOffScreenTop = 1 << 2,
    kOffScreenBottom = 1 << 3
};

int ESimsCam::PointOutsideScreenRect(const EVec3& pos, float fLeft, float fTop, float fRight, float fBottom)
{
    EVec2 vCurScreen;
    GetWin()->TransformToScreen(pos, vCurScreen);

    int retval = 0;
    if (vCurScreen[0] < fLeft)
    {
        retval |= kOffScreenLeft;
    }
    if (vCurScreen[0] > fRight)
    {
        retval |= kOffScreenRight;
    }
    if (vCurScreen[1] < fTop)
    {
        retval |= kOffScreenTop;
    }
    if (vCurScreen[1] > fBottom)
    {
        retval |= kOffScreenBottom;
    }

    return retval;
}

void ESimsCam::ValidateCursorPosition(EVec3* pos)
{
    if (m_mode == CAM_MODE_RAY_INTERACTOR)
    {
        return;
    }

    s_newControlParms.m_cursorLimitTrap[E_TRAP_TOP_WIDTH] = GetCursorLimitTopWidth();
    m_win.Get3DQuadFromScreenTrapAtZ(0.0f, s_newControlParms.m_cursorLimitTrap, &m_cursorQuad);
    if (m_cursorQuad.GetCorner(E_QUAD_UPPER_RIGHT).z < 0.0f && m_cursorQuad.GetCorner(E_QUAD_UPPER_LEFT).z < 0.0f)
    {
        EVec3 temp;
        temp = m_cursorQuad.GetCorner(E_QUAD_UPPER_RIGHT);
        temp.z = 0.0f;
        m_cursorQuad.SetCorner(E_QUAD_UPPER_RIGHT, temp);
        temp = m_cursorQuad.GetCorner(E_QUAD_UPPER_LEFT);
        temp.z = 0.0f;
        m_cursorQuad.SetCorner(E_QUAD_UPPER_LEFT, temp);

        temp = m_cursorQuad.GetCorner(E_QUAD_LOWER_RIGHT) +
               GetCursorLimitDepth() * m_cursorQuad.GetCorner(E_QUAD_UPPER_RIGHT);
        m_cursorQuad.SetCorner(E_QUAD_UPPER_RIGHT, temp);
        temp = m_cursorQuad.GetCorner(E_QUAD_LOWER_LEFT) +
               GetCursorLimitDepth() * m_cursorQuad.GetCorner(E_QUAD_UPPER_LEFT);
        m_cursorQuad.SetCorner(E_QUAD_UPPER_LEFT, temp);
    }

    if (!s_newControlParms.m_cameraFollowPlumbBob)
    {
        m_cursorQuad.PinToQuad(pos);
    }
}

unsigned short ESimsCam::CalRoomId(const EVec3& pos) const
{
    if (!_globals._pCurHouse)
    {
        return Room::kOutsideRoomID;
    }

    float fx = pos[1] - _globals._pCurHouse->GetHouseOff()[1];
    float fy = pos[0] - _globals._pCurHouse->GetHouseOff()[0];
    int x = fx;
    int y = fy;
    if (fx - (int)fx >= 0.5f)
    {
        x++;
    }
    if (fy - (int)fy >= 0.5f)
    {
        y++;
    }

    if (x < 1 || y < 1)
    {
        return Room::kInvalidRoomID;
    }

    cFixedWorld* world = GetFixedWorld();
    CTilePt pt(x, y, 1);
    unsigned short room = world->GetRoom(pt);
    return room;
}

bool ESimsCam::IsManipulatorOnIllegalSpot()
{
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (!pInteractor)
    {
        return false;
    }

    EVec3 pos(pInteractor->GetPos());
    CTilePt currentTile(pos.y, pos.x, 0);
    cFixedWorld* world = GetFixedWorld();
    if (world->OutOfBounds(currentTile))
    {
        return true;
    }

    unsigned char tileFlags = world->GetFlags(currentTile);
    if (tileFlags & kTileFlagNotRoutable)
    {
        return true;
    }
    return false;
}

void ESimsCam::SetWinPos(E3DWindow& win)
{
    if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl())
    {
        SnapActualCameraParamsToTarget();
        EVec3 noiseEye = ApplyNoise(m_vEye, m_ActualParams.m_vLookAt, m_vUp);
        win.SetLookAt(noiseEye, m_ActualParams.m_vLookAt, m_vUp);
        return;
    }

    EVec3 direction;
    switch (m_animationMode)
    {
        case kCameraAnimationNone:
        default:
            if (!_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode() && m_mode == CAM_MODE_TRACK_SIM)
            {
                if (m_TargetTerrainOffset > 0.0f)
                {
                    if (!m_lastPositionIllegal)
                    {
                        m_TargetParams.m_vLookAt.z =
                            m_TargetTerrainOffset + m_params->GetLookatHeight() + GetZoomBasedHeightOffset(0.0f);
                    }
                }
                else
                {
                    cXPerson* pPerson = _globals._pSelectedSim;
                    if (pPerson)
                    {
                        SAnimator2* sAnimator = pPerson->GetSAnimator();
                        if (sAnimator)
                        {
                            EVec3 pos;
                            sAnimator->GetBonePos(SAnimator::kHeadBoneID, pos);
                            float ratio = 1.0f - (m_params->GetLookatHeight() - pos.z) / m_params->GetLookatHeight();
                            m_TargetParams.m_vLookAt.z = kMinTrackLookAtHeight > m_params->GetLookatHeight() * ratio ?
                                                             kMinTrackLookAtHeight :
                                                             m_params->GetLookatHeight() * ratio;
                        }
                    }
                    else
                    {
                        m_TargetParams.m_vLookAt.z = m_TargetTerrainOffset + m_params->GetLookatHeight();
                    }
                }

                float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
                InterpolateActualCameraParamsToTarget(dt);
                CalcAndAdjustEyePosition(m_vEye, m_ActualParams);
            }
            else if (m_mode == CAM_MODE_BLUEPRINT_MODE)
            {
                InterpolateActualCameraParamsToTarget(_dt);
                CalcEyePositionBluePrintMode(m_vEye, m_ActualParams);
            }
            else if (m_mode == CAM_MODE_RAY_INTERACTOR)
            {
                float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
                InterpolateActualCameraParamsToTarget(dt);
                CalcEyePositionRayInteractorMode(m_vEye, m_ActualParams);
            }
            else
            {
                float dt = ECLAMP(_dt, 0.0f, kCameraMaxTimeStep);
                InterpolateActualCameraParamsToTarget(dt);
                CalcEyePosition(m_vEye, m_ActualParams);
            }
            break;

        case kCameraAnimationLookAtObject:
            GetObjectPosition(&m_TargetParams.m_vLookAt, m_animationObject1);
            SnapActualCameraParamsToTarget();
            CalcEyePosition(m_vEye, m_ActualParams);
            break;
        case kCameraAnimationLookFromObject:
            GetObjectPosition(&m_vEye, m_animationObject1);
            GetObjectOrientation(&direction, m_animationObject1);
            m_TargetParams.m_vLookAt = m_vEye + direction;
            SnapActualCameraParamsToTarget();
            break;
        case kCameraAnimationLookFromObjectToAnother:
            GetObjectPosition(&m_vEye, m_animationObject1);
            GetObjectPosition(&m_TargetParams.m_vLookAt, m_animationObject2);
            SnapActualCameraParamsToTarget();
            break;
        case kCameraAnimationOverride:
            break;
    }

    EVec3 lookAtVector = (m_ActualParams.m_vLookAt - m_vEye).Normalize();
    EVec3 noiseEye = ApplyNoise(m_vEye, m_vEye + lookAtVector, m_vUp);
    win.SetLookAt(noiseEye, m_vEye + lookAtVector, m_vUp);
}

float ESimsCam::CalcPitch(const EVec3& vec)
{
    float hyp = vec.Mag();
    if (hyp < kMinPitchDistance)
    {
        return 0.0f;
    }

    EVec3 hdg(vec);
    hdg.z = 0.0f;
    float opp = hdg.Mag();
    float x = opp / hyp;
    if (x > 1.0f)
    {
        x = 1.0f;
    }

    float theta = acosf(opp / hyp); // POTENTIAL RETAIL BUG: clamped x not used
    if (vec.z > 0.0f)
    {
        theta = TWO_PI - theta;
    }
    return theta;
}

float ESimsCam::CalcZAxisTheta(const EVec3& vec)
{
    EVec3 tvec(vec);
    tvec.z = 0.0f;
    tvec.Normalize();

    float x = tvec.x;
    if (x > 1.0f)
    {
        x = 1.0f;
    }
    if (x < -1.0f)
    {
        x = -1.0f;
    }

    float theta = acosf(x);
    if (tvec.y < 0.0f)
    {
        theta = TWO_PI - theta;
    }
    return theta;
}

EVec3 ESimsCam::GetCursorPos()
{
    EVec3 pos(0.0f);
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        InteractorModule::InteractorManager* pIM = InteractorModule::InteractorManager::GetSingleton();
        InteractorModule::InteractorType t = pIM->GetPlayerInteractorType(0);
        switch (t)
        {
            case InteractorModule::RAY_INTERACTOR:
            {
                InteractorModule::RayInteractor* ray_interactor =
                    (InteractorModule::RayInteractor*)pIM->GetPlayerInteractor(0, InteractorModule::RAY_INTERACTOR);
                if (ray_interactor)
                {
                    pos = ray_interactor->GetCameraRotationPoint();
                }
                break;
            }

            case InteractorModule::GRAB_MANIPULATOR:
            case InteractorModule::WALL_MANIPULATOR:
            case InteractorModule::WALL_PAINTER:
            case InteractorModule::FLOOR_PAINTER:
            case InteractorModule::PLACE_MANIPULATOR:
            {
                InteractorModule::RayManipulator* pRM =
                    (InteractorModule::RayManipulator*)pIM->GetPlayerInteractor(0, t);
                if (pRM)
                {
                    pos = pRM->GetCameraRotationPoint();
                }
                break;
            }

            default:
                pos = pInteractor->GetPos();
                break;
        }
    }

    pos.z = m_params->GetLookatHeight();
    return pos;
}

float ESimsCam::GetCursorSpeed() const
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float mu = (m_TargetParams.m_zoom - m_params->GetMinZoom()) / dz;
    return BlendFloat(mu, m_params->m_minCursorSpeed, m_params->m_maxCursorSpeed);
}

float ESimsCam::GetCursorLimitTopWidth() const
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float mu = (m_TargetParams.m_zoom - m_params->GetMinZoom()) / dz;
    return BlendFloat(mu, s_newControlParms.m_cursorLimitTopWidthMinZoom,
                      s_newControlParms.m_cursorLimitTopWidthMaxZoom);
}

float ESimsCam::GetCursorLimitDepth() const
{
    float dz = m_params->GetMaxZoom() - m_params->GetMinZoom();
    float mu = (m_TargetParams.m_zoom - m_params->GetMinZoom()) / dz;
    return BlendFloat(mu, s_newControlParms.m_cursorLimitDepthMinZoom, s_newControlParms.m_cursorLimitDepthMaxZoom);
}

void ESimsCam::GetObjectPosition(EVec3* pos, cXObject* obj) const
{
    *pos = EVec3(0.0f, 0.0f, 0.0f);
    if (!obj)
    {
        return;
    }

    ISimInstance* inst = obj->GetISimInstance();
    if (!inst)
    {
        return;
    }

    EMat4 orient;
    inst->GetOrient(orient);
    *pos = orient[3];
}

void ESimsCam::GetObjectOrientation(EVec3* dir, cXObject* obj) const
{
    *dir = EVec3(0.0f, 0.0f, 1.0f);
    if (!obj)
    {
        return;
    }

    ISimInstance* inst = obj->GetISimInstance();
    if (!inst)
    {
        return;
    }

    EMat4 orient;
    inst->GetOrient(orient);
    *dir = orient[2];
}

void ESimsCam::SetAnimationMode(CameraAnimationMode animationMode,
                                cXObject* animationObject1,
                                cXObject* animationObject2,
                                bool)
{
    m_animationMode = animationMode;
    m_animationObject1 = animationObject1;
    m_animationObject2 = animationObject2;
}

void ESimsCam::GetAnimationMode(CameraAnimationMode& animationMode,
                                cXObject*& animationObject1,
                                cXObject*& animationObject2) const
{
    animationMode = m_animationMode;
    animationObject1 = m_animationObject1;
    animationObject2 = m_animationObject2;
}

EVec3 ESimsCam::GetCursorDelta() { return GetCursorPos() - m_lastCursorPosition; }

bool ESimsCam::CursorNotActive()
{
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor && pInteractor->EitherStickCentered())
    {
        return true;
    }
    return false;
}

void ESimsCam::SetActiveNoiseSetting(CameraNoiseSetting noiseSetting)
{
    if (noiseSetting == m_activeNoiseSetting)
    {
        return;
    }

    if (noiseSetting == CAMERA_NOISE_OFF || _gd.IsAuthorMode())
    {
        m_activeNoiseSetting = CAMERA_NOISE_OFF;
        return;
    }

    if (m_activeNoiseSetting != CAMERA_NOISE_OFF &&
        m_params->m_noisePriority[noiseSetting] < m_params->m_noisePriority[m_activeNoiseSetting])
    {
        return;
    }

    m_activeNoiseSetting = noiseSetting;
    if (!m_params->m_useNoiseAnim[noiseSetting])
    {
        return;
    }

    if (m_noiseCameraAnim[noiseSetting] &&
        m_ac.GetTrackAnimId(E_AC_IDLE_TRACK) != m_noiseCameraAnim[m_activeNoiseSetting])
    {
        m_ac.StopAllTracks();
        m_ac.SetTrackAnim(E_AC_IDLE_TRACK, m_noiseCameraAnim[m_activeNoiseSetting], E_AC_BLEND_DEFAULT, -1.0f, NULL);
    }
}

EVec3 ESimsCam::ApplyNoise(const EVec3& eye, const EVec3&, const EVec3&)
{
    for (int i = 0; i < CAMERA_MAX_NOISE_SETTINGS; i++)
    {
        if (m_params->m_noiseOn[i])
        {
            m_activeNoiseSetting = (CameraNoiseSetting)i;
            if (m_params->m_useNoiseAnim[i] && m_noiseCameraAnim[i] &&
                m_ac.GetTrackAnimId(E_AC_IDLE_TRACK) != m_noiseCameraAnim[m_activeNoiseSetting])
            {
                m_ac.StopAllTracks();
                m_ac.SetTrackAnim(E_AC_IDLE_TRACK, m_noiseCameraAnim[m_activeNoiseSetting], E_AC_BLEND_DEFAULT, -1.0f,
                                  NULL);
            }
            break;
        }
    }

    if (m_activeNoiseSetting == CAMERA_NOISE_OFF || GetSimulator()->IsPaused())
    {
        m_noiseVel = EVec3(0.0f);
        m_noiseNewVel = EVec3(0.0f);
        m_noisePos = EVec3(0.0f);
        m_noiseStartTime = 0.0f;
        m_noiseVelScale = 0.0f;
        return eye;
    }

    EVec3 newPos(0.0f);
    if (!m_params->m_useNoiseAnim[m_activeNoiseSetting])
    {
        if (m_params->m_vNoise[m_activeNoiseSetting] == EVec3(0.0f))
        {
            m_noiseVel = EVec3(0.0f);
            m_noiseNewVel = EVec3(0.0f);
            m_noisePos = EVec3(0.0f);
            m_noiseStartTime = 0.0f;
            m_noiseVelScale = 0.0f;
            return eye;
        }

        if (m_noiseStartTime >= m_params->m_vNoise[m_activeNoiseSetting].w)
        {
            m_noisePos += m_noiseVel * m_noiseVelScale;
            EVec3 targetPos;
            targetPos.x = SignedRndf() * m_params->m_vNoise[m_activeNoiseSetting].x;
            targetPos.y = SignedRndf() * m_params->m_vNoise[m_activeNoiseSetting].y;
            targetPos.z = SignedRndf() * m_params->m_vNoise[m_activeNoiseSetting].z;
            m_noiseNewVel = targetPos - m_noisePos;
            m_noiseVelScale = m_noiseNewVel.Mag();
            m_noiseNewVel.Normalize();
            m_noiseStartTime = 0.0f;
        }

        m_noiseVel += m_noiseNewVel * m_params->m_noiseTransScale[m_activeNoiseSetting];
        m_noiseVel.Normalize();
        EVec3 vel = m_noiseVel * m_noiseVelScale;

        m_noiseStartTime += _dt;
        float delta = m_noiseStartTime / m_params->m_vNoise[m_activeNoiseSetting].w;
        if (delta > 1.0f)
        {
            delta = 1.0f;
        }
        newPos = m_noisePos + vel * delta;
    }
    else if (m_ac.GetTrackAnimId(E_AC_IDLE_TRACK))
    {
        EMat4 mat;
        mat.Id();
        m_ac.Update(NULL, NULL, EVec3(1.0f));
        m_ac.Compute(mat);
        EMat4* animMat = m_ac.GetNodeMatrices();
        if (animMat)
        {
            newPos = (*animMat)[3];
        }
    }

    return eye + newPos;
}

void ESimsCam::UpdateStaticCamera(const EVec3& vEye, const EVec3& vLookAt)
{
    m_vStaticCamPos = vEye;
    m_vStaticCamLookAt = vLookAt;
}

void ESimsCam::DrawCameraInfo(ERC* prc)
{
    if (!m_params->m_displayCameraInfo)
    {
        return;
    }

    char displayString[128];
    _globals.m_pFont->Select(prc);
    _globals.m_pFont->SetSize(15.0f, 1.0f, true);
    _globals.m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));

    Sprintf(displayString, "Camera Pos: %.2f %.2f %.2f", m_vEye.x, m_vEye.y, m_vEye.z);
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.1f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);

    Sprintf(displayString, "Target Pos: %.2f %.2f %.2f", m_ActualParams.m_vLookAt.x, m_ActualParams.m_vLookAt.y,
            m_ActualParams.m_vLookAt.z);
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.15f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);

    Sprintf(displayString, "FOV: %.2f", GetFov());
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.2f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);

    Sprintf(displayString, "MIN FOV: %.2f", m_params->m_minFov);
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.3f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);

    Sprintf(displayString, "MAX FOV: %.2f", m_params->m_maxFov);
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.35f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);

    Sprintf(displayString, "CAM DIR: %d", _globals.m_pCameraDirector->IsInControl());
    _globals.m_pFont->Draw(prc, displayString, EVec2(0.2f, 0.4f), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                           E_MATTYPE_APPLYCHAR, NULL, true);
}

bool ESimsCam::SetControllerFilterId(unsigned int controllerFilterId)
{
    m_ControllerFilterId = controllerFilterId;
    return true;
}

bool ESimsCam::ClearControllerFilterId()
{
    m_ControllerFilterId = 0;
    return true;
}

float ESimsCam::ReadControllerZoom()
{
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
#if defined(EA_PLATFORM_REVOLUTION)
    float fRet = 0.0f;
    if (pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, m_ControllerFilterId) &&
        m_CameraZoomPosIdx != ZOOMPOS_FAR)
    {
        float ratioDelta = m_params->m_fZoomPosIndexRatios[m_CameraZoomPosIdx + 1] -
                           m_params->m_fZoomPosIndexRatios[m_CameraZoomPosIdx];
        fRet = ratioDelta * -(m_params->GetMaxZoom() - m_params->GetMinZoom());
        m_CameraZoomPosIdx = (eCameraZoomPositionIndex)(m_CameraZoomPosIdx + 1);
    }
    else if (pCtrl->GetCmdPressed(ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, m_ControllerFilterId) &&
             m_CameraZoomPosIdx != ZOOMPOS_NEAR)
    {
        float ratioDelta = m_params->m_fZoomPosIndexRatios[m_CameraZoomPosIdx] -
                           m_params->m_fZoomPosIndexRatios[m_CameraZoomPosIdx - 1];
        fRet = ratioDelta * (m_params->GetMaxZoom() - m_params->GetMinZoom());
        m_CameraZoomPosIdx = (eCameraZoomPositionIndex)(m_CameraZoomPosIdx - 1);
    }

    return fRet;
#else
    return pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_Y, m_ControllerFilterId);
#endif
}

float ESimsCam::ReadControllerRotation()
{
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
#if defined(EA_PLATFORM_REVOLUTION)
    float fRet = 0.0f;
    if (pCtrl->GetCmdPressed(ECTRL_CMD_CAMERA_ROTATE_LEFT, m_ControllerFilterId))
    {
        fRet = -CAMERA_DPAD_ROTATION_DELTA;
    }
    else if (pCtrl->GetCmdPressed(ECTRL_CMD_CAMERA_ROTATE_RIGHT, m_ControllerFilterId))
    {
        fRet = CAMERA_DPAD_ROTATION_DELTA;
    }

    if (_globals.m_pOptionsRecon->m_blCameraInvertRotationDC)
    {
        fRet = -fRet;
    }
    return fRet;
#else
    return pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_X, m_ControllerFilterId);
#endif
}

float ESimsCam::ReadPlayerControllerRotationX()
{
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
#if defined(EA_PLATFORM_REVOLUTION)
    float fRet = 0.0f;
    bool bL = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_LEFT, m_ControllerFilterId);
    bool bR = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_RIGHT, m_ControllerFilterId);
    if (bL)
    {
        fRet = -1.0f;
    }
    else if (bR)
    {
        fRet = 1.0f;
    }

    return fRet;
#else
    return pCtrl->GetStick(E_STICK_LEFT, E_STICK_AXIS_X, m_ControllerFilterId);
#endif
}

float ESimsCam::ReadPlayerControllerRotationY()
{
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
#if defined(EA_PLATFORM_REVOLUTION)
    float fRet = 0.0f;
    bool bU = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_UP, m_ControllerFilterId);
    bool bD = pCtrl->GetCmdDown(ECTRL_CMD_ANALOG_ONLY_NAVIGATE_DOWN, m_ControllerFilterId);
    if (bU)
    {
        fRet = -1.0f;
    }
    else if (bD)
    {
        fRet = 1.0f;
    }

    return fRet;
#else
    return pCtrl->GetStick(E_STICK_LEFT, E_STICK_AXIS_Y, m_ControllerFilterId);
#endif
}

ESimsCam::CameraParameters& ESimsCam::GetDefaultCameraParam(ESimsCam::eCameraParamIdx idx)
{ return TerrainCameraTweakTool::s_defaultCameraParams[idx]; }

CameraDirector::CameraDirector()
{
    m_defaultMat.Id();
    m_simsCam = NULL;
    m_ctrlFilterId = 0;
    m_resetWhenDone = false;
    InitAnim(kCharacter_cam_base);
    m_pFrameEffectsManager = new FrameEffectsManager;
    m_pFrameEffectsManager->Init();
    Reset();
}

CameraDirector::~CameraDirector()
{
    m_simsCam = NULL;
    m_ac.Shutdown();
    m_pFrameEffectsManager->Shutdown();
    SAFE_DELETE(m_pFrameEffectsManager);
    Reset();
}

void CameraDirector::Reset()
{
    Enable();
    EnableControls();

    m_cameraMode = CAMDIR_MODE_NONE;
    m_pendingCameraMode = CAMDIR_MODE_NONE;
    m_isCameraMirrored = false;
    m_simToWorldMatrix.Id();
    m_worldToSimMatrix.Id();
    m_simsCam = NULL;

    m_interpTotalTime = 0.0f;
    m_interpStartTime = 0.0f;
    m_interpOn = false;
    m_interpolationDestinationMat.Id();
    m_interpolationDestinationFOV = 0.0f;
    m_dummyMat = NULL;
    m_dummyOffsetMat = NULL;

    m_relativeAnim = false;
    m_pAnimRef = NULL;
    m_fAnimInterval = 0.0f;
    m_fAnimDuration = 0.0f;
    m_animStartRecal = true;
    m_letterbox = false;
    m_animFrame = 0.0f;

    m_cancelState = CAMDIR_CANCELSTATE_NONACTIVE;
    m_recalCancelCam = false;
    m_flags = 0;

    m_ac.StopAllTracks();
    ForceDisableHud(false);
}

void CameraDirector::RegisterCurrentCamera(ESimsCam* cam, bool force)
{
    if ((cam && m_simsCam != cam) || force)
    {
        m_simsCam = cam;
        InitCurrentCamera();
    }
}

void CameraDirector::InitSimsCamera()
{
    EVec3 simsEye;
    EVec3 simsLookAt;
    EVec3 simsUp;
    m_simsCam->GetPos(simsEye, simsLookAt, simsUp);
    m_gameModeCameraMat.LookAtPos(simsEye, simsLookAt, simsUp);
    m_gameModeCameraLookAtPos = simsLookAt;
    m_gameModeCameraUp = simsUp;

    m_simsCam->SetInterpolatingToOrFromSocialModeCameraFlag(false);
    m_simsCam->SetInterpolatingFromLotIntroCameraFlag(false);

    m_simsFOV = ANGLE_DTOR(m_simsCam->GetFov());
    m_simsMaxFOV = m_simsCam->m_params->m_maxFov;
    m_simsMinFOV = m_simsCam->m_params->m_minFov;
    m_simsMaxNearPlane = m_simsCam->m_params->m_maxNearPlane;
    m_simsMinNearPlane = m_simsCam->m_params->m_minNearPlane;
    m_simsTiltAng = m_simsCam->GetTilt();

    m_targetPointZOffset = kSocialModeTargetPointZOffset;
    m_simsCam->m_params->m_maxNearPlane = kSocialModeMaxNearPlane;
    m_simsCam->m_params->m_minNearPlane = kSocialModeMinNearPlane;
}

void CameraDirector::InitCurrentCamera()
{
    InitSimsCamera();

    m_interpolationDestinationMat.Id();
    m_interpolationDestinationFOV = 0.0f;
    m_dummyMat = NULL;
    m_dummyOffsetMat = NULL;
    m_animFrame = 0.0f;
    m_animStartRecal = true;
    m_pAnimRef = NULL;
    m_fAnimInterval = 0.0f;
    m_fAnimDuration = 0.0f;
}

void CameraDirector::ReleaseCurrentCamera()
{
    Enable();
    EnableControls();

    if (m_simsCam)
    {
        m_simsCam->m_params->m_maxFov = m_simsMaxFOV;
        m_simsCam->m_params->m_minFov = m_simsMinFOV;
        m_simsCam->m_params->m_maxNearPlane = m_simsMaxNearPlane;
        m_simsCam->m_params->m_minNearPlane = m_simsMinNearPlane;
        m_simsCam->SetUp(EVec3(0.0f, 0.0f, 1.0f));
        m_simsCam->SetActiveNoiseSetting(CAMERA_NOISE_OFF);
        m_simsCam->SetZoom(m_simsCam->m_params->GetMinZoom());
    }

    m_cameraMode = CAMDIR_MODE_NONE;
    m_pendingCameraMode = CAMDIR_MODE_NONE;
    m_isCameraMirrored = false;
    m_simsCam = NULL;
    m_interpTotalTime = 0.0f;
    m_interpStartTime = 0.0f;
    m_interpOn = false;

    m_animFrame = 0.0f;
    m_animStartRecal = true;
    m_pAnimRef = NULL;
    m_fAnimInterval = 0.0f;
    m_fAnimDuration = 0.0f;

    m_interpolationDestinationMat.Id();
    m_interpolationDestinationFOV = 0.0f;
    m_dummyMat = NULL;
    m_dummyOffsetMat = NULL;

    ForceDisableHud(false);
}

void CameraDirector::DisableControls()
{
    if (!m_ctrlFilterId && m_simsCam && _pCtrlMan->GetPlayerMapped())
    {
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (pCtrl)
        {
            m_ctrlFilterId = pCtrl->AddFilter(E_BTN_LSTICK_MASK, "CameraDirector: mask LEFT stick control",
                                              EController::kDefaultFilterPriority);
        }
    }
}

void CameraDirector::EnableControls()
{
    if (m_ctrlFilterId && m_simsCam && _pCtrlMan->GetPlayerMapped())
    {
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (pCtrl)
        {
            pCtrl->RemoveFilter(m_ctrlFilterId);
            m_ctrlFilterId = 0;
        }
    }
}

void CameraDirector::AttachDummy(ENDummy* dummy, EMat4* offsetMat)
{
    if (m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return;
    }

    if (!dummy && !offsetMat)
    {
        m_dummyMat = NULL;
        m_dummyOffsetMat = NULL;
        return;
    }

    if (dummy)
    {
        m_dummyMat = &dummy->m_dummyPointsArray[0].m_orientation;
    }
    else
    {
        m_dummyMat = &m_defaultMat;
    }

    if (offsetMat)
    {
        m_dummyOffsetMat = offsetMat;
    }
    else
    {
        m_dummyOffsetMat = &m_defaultMat;
    }

    m_animStartRecal = true;
    m_animFrame = 0.0f;
    m_pAnimRef = NULL;
    DisableControls();
}

void CameraDirector::SetCameraCut(ENCamera* camera)
{
    if (m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return;
    }

    m_animFrame = 0.0f;
    m_animStartRecal = false;

    if (!camera)
    {
        m_interpolationDestinationMat.Id();
        m_interpolationDestinationFOV = ANGLE_DTOR(kDirectorNoCameraFov);
        return;
    }

    m_interpolationDestinationMat = camera->m_cameraPointsArray[0].m_orientation;
    m_interpolationDestinationFOV = camera->m_cameraPointsArray[0].m_fFOV;
    if (m_interpolationDestinationFOV == 0.0f)
    {
        m_interpolationDestinationFOV = ANGLE_DTOR(kDirectorDefaultFov);
    }

    if (m_dummyMat)
    {
        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyMat;
    }
    if (m_dummyOffsetMat)
    {
        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
    }

    m_cameraMode = CAMDIR_MODE_CUT;
    m_pAnimRef = NULL;
    DisableControls();
}

void CameraDirector::SetCameraCutAnim(int animResId)
{
    if (!m_simsCam || m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return;
    }
    if (!m_ac.GetNodeCount())
    {
        return;
    }

    m_ac.StopAllTracks();
    m_pAnimRef = NULL;
    if (!m_ac.SetTrackAnim(E_AC_IDLE_TRACK, animResId, E_AC_BLEND_DEFAULT, -1.0f, NULL))
    {
        return;
    }

    m_interpolationDestinationMat.Id();
    if (m_dummyMat)
    {
        m_interpolationDestinationMat = *m_dummyMat;
    }
    if (m_dummyOffsetMat)
    {
        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
    }

    m_simToWorldMatrix = m_interpolationDestinationMat;
    m_worldToSimMatrix.Invert(m_simToWorldMatrix);

    m_ac.Update(NULL, NULL, EVec3(1.0f));
    m_ac.Compute(m_interpolationDestinationMat);
    EMat4* animMat = m_ac.GetNodeMatrices();
    if (animMat)
    {
        m_interpolationDestinationMat = *animMat;
    }
    else
    {
        return;
    }

    EVec3 simsEye;
    EVec3 simsLookAt;
    EVec3 simsUp;
    m_simsCam->GetPos(simsEye, simsLookAt, simsUp);

    EACNodeState* animNode = m_ac.GetNodeStates();
    if (animNode)
    {
        m_interpolationDestinationFOV = animNode->cameraFOV;
        if (m_interpolationDestinationFOV < ANGLE_DTOR(kDirectorMinAnimFov) ||
            m_interpolationDestinationFOV > ANGLE_DTOR(kDirectorMaxAnimFov))
        {
            m_interpolationDestinationFOV = ANGLE_DTOR(kDirectorDefaultFov);
        }
    }

    m_animFrame = m_ac.GetTrackFrame(E_AC_MAIN_TRACK);
    m_cameraMode = CAMDIR_MODE_CUT;
    m_animStartRecal = true;
    DisableControls();
}

void CameraDirector::SetCameraInterp(ENCamera* camera, float speed, CamDirInterpType interpType)
{
    if (m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return;
    }

    m_animFrame = 0.0f;
    m_animStartRecal = false;

    if (!camera)
    {
        m_interpolationDestinationMat.Id();
        m_interpolationDestinationFOV = ANGLE_DTOR(kDirectorNoCameraFov);
        return;
    }

    m_interpolationDestinationMat = camera->m_cameraPointsArray[0].m_orientation;
    m_interpolationDestinationFOV = camera->m_cameraPointsArray[0].m_fFOV;
    if (m_interpolationDestinationFOV == 0.0f)
    {
        m_interpolationDestinationFOV = ANGLE_DTOR(kDirectorDefaultFov);
    }

    if (m_dummyMat)
    {
        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyMat;
    }
    if (m_dummyOffsetMat)
    {
        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
    }

    SetUpInterpCamera(speed, interpType);
    m_cameraMode = CAMDIR_MODE_INTERP;
    m_pAnimRef = NULL;
    DisableControls();
}

void CameraDirector::SetCameraInterpAnim(int, float, CamDirInterpType, float, const bool*)
{
    if (!m_simsCam || m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return;
    }
    if (!m_ac.GetNodeCount())
    {
        return;
    }

    m_simsCam->m_params->m_cameraZoomState = CAMERAZOOM_SOCIAL;
    m_resetWhenDone = true;
    float currZoom = m_simsCam->GetZoom();
    m_simsCam->SetZoom(currZoom);

    EMat4 simToWorldMat;
    simToWorldMat.Id();
    if (m_dummyMat)
    {
        simToWorldMat = *m_dummyMat;
    }
    if (m_dummyOffsetMat)
    {
        simToWorldMat = simToWorldMat * *m_dummyOffsetMat;
    }

    EVec3 targetPoint(m_simsCam->m_params->m_socialModeTargetPointOffset);
    targetPoint *= simToWorldMat;
    m_simsCam->SetTarget(targetPoint);

    TurnOnMotionBlur(GetFrameEffectsManager());
    m_simsCam->SetInterpolatingToOrFromSocialModeCameraFlag(true);
    m_cameraMode = CAMDIR_MODE_SOCIALMODEPLAYERCONTROLLED;
}

void CameraDirector::SetUpInterpCamera(float speed, CamDirInterpType interpType)
{
    EVec3 simsEye;
    EVec3 simsLookAt;
    EVec3 simsUp;
    m_simsCam->GetPos(simsEye, simsLookAt, simsUp);
    m_interpolationStartMat.LookAtPos(simsEye, simsLookAt, simsUp);
    m_interpolationStartMat.Normalize();
    m_interpolationStartFOV = ANGLE_DTOR(m_simsCam->GetFov());

    float targetFOV = m_interpolationDestinationFOV;
    if (interpType == CAMDIR_INTERPTYPE_SPEED)
    {
        EMat4 targetMat(m_interpolationDestinationMat);
        EQuat quatSource;
        EQuat quatTarget;
        quatSource.FromMat4(m_interpolationStartMat);
        quatTarget.FromMat4(targetMat);
        float qdist = (quatSource - quatTarget).Mag();

        EVec3 distSource;
        EVec3 distTarget;
        distSource = (EVec3&)m_interpolationStartMat[3];
        distTarget = (EVec3&)targetMat[3];
        float tdist = (distSource - distTarget).Mag();

        m_interpTotalTime = ((qdist >= tdist) ? qdist : tdist) * (1.0f / speed);
        float interptime = fabsf(m_interpolationStartFOV - targetFOV) * (1.0f / speed);
        m_interpTotalTime = (interptime >= m_interpTotalTime) ? interptime : m_interpTotalTime;
    }
    else
    {
        m_interpTotalTime = speed;
    }

    m_interpStartTime = _sysclock.GetSec();
    m_interpOn = true;
}

bool CameraDirector::ReleaseToGameCamera()
{
    if (m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return false;
    }

    TurnOffSocialModeEffects(GetFrameEffectsManager());
    if (m_simsCam && m_resetWhenDone)
    {
        m_simsCam->m_params->m_cameraZoomState = CAMERAZOOM_NORMAL;
        m_resetWhenDone = false;
    }

    LetterBox(false);
    if (m_bIsIntroPlaying && m_simsCam)
    {
        EVec3 eye;
        EVec3 target;
        EVec3 up;
        m_simsCam->GetPos(eye, target, up);
        up = EVec3(0.0f, 0.0f, 1.0f);
        CalcSimsCam();
        m_simsCam->SetPos(eye, target, up);
        m_simsCam->SetZoom(m_simsCam->m_params->GetMinZoom());
        m_simsCam->SetInterpolatingFromLotIntroCameraFlag(true);
        m_bIsIntroPlaying = false;
    }

    ReleaseCurrentCamera();
    return true;
}

bool CameraDirector::InterpToGameCamera(float, CamDirInterpType)
{
    if (!m_simsCam || m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return false;
    }

    TurnOffSocialModeEffects(GetFrameEffectsManager());
    if (m_simsCam && m_resetWhenDone)
    {
        m_simsCam->m_params->m_cameraZoomState = CAMERAZOOM_NORMAL;
        m_resetWhenDone = false;
    }

    LetterBox(false);
    if (m_bIsIntroPlaying && m_simsCam)
    {
        EVec3 eye;
        EVec3 target;
        EVec3 up;
        m_simsCam->GetPos(eye, target, up);
        up = EVec3(0.0f, 0.0f, 1.0f);
        CalcSimsCam();
        m_simsCam->SetPos(eye, target, up);
        m_simsCam->SetZoom(m_simsCam->m_params->GetMinZoom());
        m_simsCam->SetInterpolatingFromLotIntroCameraFlag(true);
        m_bIsIntroPlaying = false;
    }

    float currZoom = m_simsCam->GetZoom();
#if defined(EA_PLATFORM_REVOLUTION)
    currZoom = kGameCameraInterpZoom;
#endif
    m_simsCam->SetZoom(currZoom);

    TurnOnMotionBlur(GetFrameEffectsManager());
    m_simsCam->SetInterpolatingToOrFromSocialModeCameraFlag(true);
    ReleaseCurrentCamera();
    m_cameraMode = CAMDIR_MODE_NONE;
    return true;
}

void CameraDirector::SetHoldState(float holdTime)
{
    m_holdTImer = holdTime;
    m_cameraMode = CAMDIR_MODE_HOLD;
}

bool CameraDirector::InterpToCancelCamera(float speed, CamDirInterpType interpType, bool recalCancelCam)
{
    if (!m_simsCam || !IsEnabled())
    {
        return false;
    }

    CalcCancelCam();
    m_recalCancelCam = recalCancelCam;
    SetUpInterpCamera(speed, interpType);
    m_animFrame = 0.0f;
    DisableControls();
    return true;
}

void CameraDirector::CalcSimsCam()
{
    CameraDirectorMode oldMode = m_cameraMode;
    m_cameraMode = CAMDIR_MODE_NONE;
    m_simsCam->Reset();

    EVec3 currSimsEye;
    EVec3 currSimsLookAt;
    EVec3 currSimsUp;
    m_simsCam->GetPos(currSimsEye, currSimsLookAt, currSimsUp);
    float currFOV = ANGLE_DTOR(m_simsCam->GetFov());

    EVec3 simsEye;
    EVec3 simsLookAt;
    EVec3 simsUp;
    m_gameModeCameraMat.GetLookAtPos(simsEye, simsLookAt, simsUp);
    m_simsCam->SetPos(simsEye, m_gameModeCameraLookAtPos, m_gameModeCameraUp);

    m_simsCam->m_params->m_maxFov = m_simsMaxFOV;
    m_simsCam->m_params->m_minFov = m_simsMinFOV;
    m_simsCam->m_params->m_maxNearPlane = m_simsMaxNearPlane;
    m_simsCam->m_params->m_minNearPlane = m_simsMinNearPlane;

    m_simsCam->SetCenterNew(false);
    m_simsCam->ResetPos(kUseDefaultRotAng);
    m_simsCam->SetCenterNew(true);

    EVec3 newPos;
    EVec3 newLookAt;
    EVec3 newUp;
    m_simsCam->GetPos(newPos, newLookAt, newUp);
    m_simsCam->SetPosAndReset(currSimsEye, newLookAt, newUp);
    m_simsCam->Update();

    InitSimsCamera();
    m_simsCam->SetPos(currSimsEye, currSimsLookAt, currSimsUp);
    SetFOV(currFOV);
    m_simsCam->Update();

    m_interpolationDestinationMat = m_gameModeCameraMat;
    m_interpolationDestinationFOV = m_simsFOV;
    m_cameraMode = oldMode;
}

FrameEffectsManager* CameraDirector::GetFrameEffectsManager() { return m_pFrameEffectsManager; }

void CameraDirector::CalcCancelCam()
{
    EVec3 currSimsEye;
    EVec3 currSimsLookAt;
    EVec3 currSimsUp;
    m_simsCam->GetPos(currSimsEye, currSimsLookAt, currSimsUp);
    float currFOV = ANGLE_DTOR(m_simsCam->GetFov());

    m_cameraMode = CAMDIR_MODE_NONE;
    m_isCameraMirrored = false;

    EVec3 simsEye;
    EVec3 simsLookAt;
    EVec3 simsUp;
    m_gameModeCameraMat.GetLookAtPos(simsEye, simsLookAt, simsUp);
    m_simsCam->SetPos(simsEye, m_gameModeCameraLookAtPos, m_gameModeCameraUp);

    m_simsCam->m_params->m_maxFov = m_simsMaxFOV;
    m_simsCam->m_params->m_minFov = m_simsMinFOV;
    m_simsCam->m_params->m_maxNearPlane = m_simsMaxNearPlane;
    m_simsCam->m_params->m_minNearPlane = m_simsMinNearPlane;

    m_simsCam->SetCenterNew(false);
    m_simsCam->ResetPos(kUseDefaultRotAng);
    m_simsCam->SetCenterNew(true);

    EVec3 newPos;
    EVec3 newLookAt;
    EVec3 newUp;
    m_simsCam->GetPos(newPos, newLookAt, newUp);
    m_simsCam->SetPosAndReset(currSimsEye, newLookAt, newUp);
    m_simsCam->Update();

    InitCurrentCamera();
    m_cameraMode = CAMDIR_MODE_INTERP_CANCEL;
    m_simsCam->SetPos(currSimsEye, currSimsLookAt, currSimsUp);
    SetFOV(currFOV);
    m_simsCam->Update();

    m_interpolationDestinationMat = m_gameModeCameraMat;
    m_interpolationDestinationFOV = m_simsFOV;
}

bool CameraDirector::CheckCancelled()
{
    if (m_cancelState != CAMDIR_CANCELSTATE_ACTIVE || !IsEnabled())
    {
        return false;
    }

    EController* pCtrl = NULL;
    if (_pCtrlMan->GetPlayerMapped())
    {
        pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    }
    if (pCtrl && (pCtrl->StickMoved(E_STICK_LEFT, kCancelStickThreshold, m_ctrlFilterId) ||
                  pCtrl->StickMoved(E_STICK_RIGHT, kCancelStickThreshold, m_ctrlFilterId)))
    {
        return true;
    }
    return false;
}

bool CameraDirector::Interp()
{
    float delta = (_sysclock.GetSec() - m_interpStartTime) / m_interpTotalTime;
    float interpFOV;
    bool status = false;
    if (!m_simsCam)
    {
        return false;
    }

    EMat4 targetMat;
    targetMat[0] = m_interpolationDestinationMat[0];
    targetMat[1] = m_interpolationDestinationMat[1];
    targetMat[2] = m_interpolationDestinationMat[2];
    targetMat[3] = m_interpolationDestinationMat[3];
    targetMat.Normalize();

    EMat4 interpMat;
    // POTENTIAL RETAIL BUG: compares addresses, always true
    if (delta < 1.0f && (float*)m_interpolationStartMat != (float*)targetMat)
    {
        EVec3 srcEyePt((EVec3&)m_interpolationStartMat[3]);
        EVec3 srcLookAtDir((EVec3&)(-m_interpolationStartMat[2]));
        float srcT;
        if (fabsf(srcLookAtDir[2]) > kMinLookAtSlope)
        {
            srcT = (m_targetPointZOffset - srcEyePt[2]) / srcLookAtDir[2];
        }
        else
        {
            srcT = 1.0f;
        }
        EVec3 srcTargetPt = srcEyePt + srcT * srcLookAtDir;

        EVec3 dstEyePt((EVec3&)targetMat[3]);
        EVec3 dstLookAtDir((EVec3&)(-targetMat[2]));
        float dstT;
        if (fabsf(dstLookAtDir[2]) > kMinLookAtSlope)
        {
            dstT = (m_targetPointZOffset - dstEyePt[2]) / dstLookAtDir[2];
        }
        else
        {
            dstT = 1.0f;
        }
        EVec3 dstTargetPt = dstEyePt + dstT * dstLookAtDir;

        EVec3 interpTargetPt = srcTargetPt + (dstTargetPt - srcTargetPt) * delta;
        interpMat.BlendQuat(delta, m_interpolationStartMat, targetMat);
        EVec3 interpLookAtDir((EVec3&)(-interpMat[2]));
        float interpT = srcT + (dstT - srcT) * delta;
        EVec3 interpEyePt = interpTargetPt - interpT * interpLookAtDir;
        interpMat[3] = interpEyePt;
        status = true;
    }
    else
    {
        interpMat = targetMat;
    }

    if (delta < 1.0f && m_interpolationStartFOV != m_interpolationDestinationFOV)
    {
        status = true;
        interpFOV = m_interpolationStartFOV + (m_interpolationDestinationFOV - m_interpolationStartFOV) * delta;
    }
    else
    {
        interpFOV = m_interpolationDestinationFOV;
    }

    EVec3 vEye;
    EVec3 vTarget;
    EVec3 vUp;
    interpMat.GetLookAtPos(vEye, vTarget, vUp);
    m_simsCam->SetPos(vEye, vTarget, vUp);
    SetFOV(interpFOV);
    return status;
}

void CameraDirector::SetFOV(float fov)
{
    float fovDeg = ANGLE_RTOD(fov);
    if (fovDeg > m_simsCam->m_params->m_maxFov)
    {
        m_simsCam->m_params->m_maxFov = fovDeg;
    }
    if (fovDeg < m_simsCam->m_params->m_minFov)
    {
        m_simsCam->m_params->m_minFov = fovDeg;
    }

    m_simsCam->SetFov(fovDeg);
}

void CameraDirector::InitAnim(int animID) { m_ac.Init(animID, E_AC_CAMERA_TYPE, 0); }

bool CameraDirector::StartAnim(int resId, bool relative, bool holdAtEnd)
{
    if (!m_simsCam || m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED || !IsEnabled())
    {
        return false;
    }
    if (!m_ac.GetNodeCount())
    {
        return false;
    }

    m_ac.StopAllTracks();
    m_pAnimRef = NULL;
    if (!m_ac.SetTrackAnim(E_AC_IDLE_TRACK, resId, E_AC_BLEND_DEFAULT, -1.0f, NULL))
    {
        return false;
    }

    m_ac.SetTrackFrame(E_AC_MAIN_TRACK, m_animFrame, true);

    EVec3 vEye;
    EVec3 vTarget;
    EVec3 vUp;
    m_simsCam->GetPos(vEye, vTarget, vUp);
    m_interpolationDestinationMat.LookAtPos(vEye, vTarget, vUp);

    if (m_animStartRecal)
    {
        m_interpolationDestinationMat.Id();
        if (m_dummyMat)
        {
            m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyMat;
        }
        if (m_dummyOffsetMat)
        {
            m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
        }
    }

    m_relativeAnim = relative;
    m_cameraMode = CAMDIR_MODE_ANIMATE;
    m_pendingCameraMode = holdAtEnd ? CAMDIR_MODE_HOLD : CAMDIR_MODE_LOCK;
    m_holdTImer = kAnimHoldTime;
    m_fAnimInterval = 0.0f;
    m_fAnimDuration = 0.0f;
    DisableControls();
    return true;
}

bool CameraDirector::StartAnim(const AnimRef* pAnimRef, bool relative, bool holdAtEnd)
{
    if (!StartAnim(pAnimRef->id, relative, holdAtEnd))
    {
        return false;
    }

    m_pAnimRef = pAnimRef;
    return true;
}

void CameraDirector::Update()
{
    if (IsInControl() && CheckCancelled() && m_cameraMode != CAMDIR_MODE_INTERP_CANCEL)
    {
        m_cancelState = CAMDIR_CANCELSTATE_TRIGGERED;
        InterpToCancelCamera(kCancelInterpSpeed, CAMDIR_INTERPTYPE_SPEED, false);
    }

    switch (m_cameraMode)
    {
        case CAMDIR_MODE_CUT:
            if (m_simsCam)
            {
                EMat4 finalMat(m_interpolationDestinationMat);
                EVec3 vEye;
                EVec3 vTarget;
                EVec3 vUp;
                finalMat.GetLookAtPos(vEye, vTarget, vUp);
                m_simsCam->SetPos(vEye, vTarget, vUp);
                SetFOV(m_interpolationDestinationFOV);

                m_cameraMode = CAMDIR_MODE_LOCK;
                if (m_animStartRecal)
                {
                    m_interpolationDestinationMat.Id();
                    if (m_dummyMat)
                    {
                        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyMat;
                    }
                    if (m_dummyOffsetMat)
                    {
                        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
                    }
                }
            }
            break;

        case CAMDIR_MODE_INTERP_CANCEL:
            if (m_simsCam)
            {
                m_simsCam->SetActiveNoiseSetting(CAMERA_NOISE_SETTING_PRIMITVE_0);
            }
            if (m_recalCancelCam)
            {
                CalcCancelCam();
            }
        case CAMDIR_MODE_INTERP_GAME:
            if (!m_interpOn)
            {
                ReleaseCurrentCamera();
                break;
            }
        case CAMDIR_MODE_INTERP:
            if (!m_interpOn)
            {
                m_cameraMode = CAMDIR_MODE_LOCK;
                if (m_animStartRecal)
                {
                    m_interpolationDestinationMat.Id();
                    if (m_dummyMat)
                    {
                        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyMat;
                    }
                    if (m_dummyOffsetMat)
                    {
                        m_interpolationDestinationMat = m_interpolationDestinationMat * *m_dummyOffsetMat;
                    }
                }
            }
            else
            {
                m_interpOn = Interp();
            }
            break;

        case CAMDIR_MODE_ANIMATE:
            UpdateCameraPosAndFOV();
            if (m_ac.IsTrackAnimComplete(E_AC_MAIN_TRACK))
            {
                m_cameraMode = CAMDIR_MODE_LOCK;
                if (!m_ac.ExecutingTrackIsLooping())
                {
                    m_ac.StopAllTracks();
                }
                m_animFrame = 0.0f;
                m_pAnimRef = NULL;
            }
            break;

        case CAMDIR_MODE_LOCK:
            if (m_ac.IsTrackValid(E_AC_MAIN_TRACK))
            {
                UpdateCameraPosAndFOV();
            }
            if (m_pendingCameraMode != CAMDIR_MODE_NONE)
            {
                m_cameraMode = m_pendingCameraMode;
                m_pendingCameraMode = CAMDIR_MODE_NONE;
            }
            break;

        case CAMDIR_MODE_HOLD:
            if (m_holdTImer > 0.0f && (!GetSimulator() || !GetSimulator()->IsStalled()))
            {
                m_holdTImer -= _dtlim15;
                if (m_holdTImer < 0.0f)
                {
                    ReleaseCurrentCamera();
                    m_cameraMode = CAMDIR_MODE_NONE;
                }
            }
            break;

        default:
            break;
    }

    if (m_cameraMode != CAMDIR_MODE_NONE)
    {
        UpdateAnimNoteTrack();
    }
}

void CameraDirector::UpdateAnimNoteTrack() { ProcessPropertyEventTags(); }

void CameraDirector::UpdateCameraPosAndFOV()
{
    if (m_simsCam)
    {
        if (_gd.m_bInGamePlay)
        {
            m_ac.SetGlobalSpeed(GetSimulator()->GetSpeedMultiplier());
        }
        else
        {
            m_ac.SetGlobalSpeed(1.0f);
        }

        EMat4 cameraMat(m_interpolationDestinationMat);
        m_ac.Update(NULL, NULL, EVec3(1.0f));
        m_ac.Compute(cameraMat);
        EMat4* animMat = m_ac.GetNodeMatrices();
        if (animMat)
        {
            EVec3 vEye;
            EVec3 vTarget;
            EVec3 vUp;
            animMat->GetLookAtPos(vEye, vTarget, vUp);
            if (m_isCameraMirrored)
            {
                EVec4 mirroredEye(vEye);
                EVec4 mirroredTarget(vTarget);
                EVec4 mirroredUp(vUp);
                mirroredUp[3] = 0.0f;
                FlipXCoord(mirroredEye, m_worldToSimMatrix, m_simToWorldMatrix);
                FlipXCoord(mirroredTarget, m_worldToSimMatrix, m_simToWorldMatrix);
                FlipXCoord(mirroredUp, m_worldToSimMatrix, m_simToWorldMatrix);
                vEye = (EVec3&)mirroredEye;
                vTarget = (EVec3&)mirroredTarget;
                vUp = (EVec3&)mirroredUp;
            }

            m_simsCam->SetPos(vEye, vTarget, vUp);
        }

        EACNodeState* animNode = m_ac.GetNodeStates();
        if (animNode)
        {
            float newFov = animNode->cameraFOV;
            if (newFov < ANGLE_DTOR(kDirectorMinAnimFov) || newFov > ANGLE_DTOR(kDirectorMaxAnimFov))
            {
                newFov = ANGLE_DTOR(kDirectorDefaultFov);
            }
            SetFOV(newFov);
        }
    }
    else if (m_ac.IsTrackValid(E_AC_MAIN_TRACK))
    {
        m_ac.StopAllTracks();
    }
}

void CameraDirector::LetterBox(bool status)
{
    if (IsEnabled())
    {
        m_letterbox = status;
    }
}

void CameraDirector::Draw(ERC* prc)
{
    if (IsInControl() && m_letterbox)
    {
        prc->Texture(NULL, 0);
#if defined(EA_PLATFORM_REVOLUTION)
        prc->Texture(NULL, 1);
#endif
        prc->DisableGeometryModes(E_GEOMETRY_SECONDPASS);
        prc->SetAlpha(1.0f);
        prc->SetRasterModes(0, 0);
        prc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, kLetterBoxBarHeight), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
        prc->Rect(EVec2(0.0f, 1.0f - kLetterBoxBarHeight), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    }
}

void CameraDirector::ProcessPropertyEventTags()
{
    if (!m_pAnimRef)
    {
        return;
    }

    float timeMultiplier = GetSimulator()->GetSpeedMultiplier();
    m_fAnimInterval += 1000.0f * _dt * timeMultiplier;
    int interval = m_fAnimInterval;
    m_fAnimInterval -= interval;
    if (interval)
    {
        ProcessAnimEvents(m_pAnimRef, m_fAnimDuration, interval);
        m_fAnimDuration += interval;
    }
}

int CameraDirector::ProcessAnimEvents(const AnimRef* pAnimRef, int iStartTime, int interval)
{
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(pAnimRef->id);
    int size = 0;
    TArray<EAnimNote, TArrayERAnimAllocator> notes;
    if (pAnim)
    {
        size = pAnim->m_notes.GetSize();
        notes = pAnim->m_notes;
    }

    int iEvtTime = iStartTime + interval;
    for (int i = 0; i < size; i++)
    {
        if (notes[i].m_time >= iStartTime && (interval < 0 || notes[i].m_time < iStartTime + interval))
        {
            if (AnimEventHandler(pAnimRef, notes[i], i) && iEvtTime > notes[i].m_time)
            {
                iEvtTime = notes[i].m_time;
            }
        }
    }

    return iEvtTime;
}

bool CameraDirector::AnimEventHandler(const AnimRef*, const EAnimNote& event, int)
{
    int number;
    switch (event.m_kind)
    {
        case anim::kFrameEffectsBloom:
            HandleEffectNote(m_simsCam, event, anim::kFrameEffectsBloom);
            break;
        case anim::kFrameEffectsMotionBlur:
            HandleEffectNote(m_simsCam, event, anim::kFrameEffectsMotionBlur);
            break;
        case anim::kFrameEffectsDepthOfField:
            HandleEffectNote(m_simsCam, event, anim::kFrameEffectsDepthOfField);
            break;
        case anim::kSound:
            GetSoundPlayer()->PlayBySource(event.m_value.c_str(), 0, -cSoundPlayer::kPreLoadTimeMS, false);
            break;
        case anim::kXEvt:
            number = AtoI(event.m_value);
            switch (number)
            {
                case 101:
                case 102:
                case 103:
                    _globals.m_StoryModeMoveIntoHouseNum = -1;
                    break;
                case 104:
                case 105:
                    LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_cas);
                    break;
            }
            break;

        case anim::kRumble:
            number = 7;
            break;
        case anim::kShadowEvt:
            number = 8;
            break;
        default:
            break;
    }

    return false;
}

void CameraDirector::ForceDisableHud(bool bDisable)
{
    if (bDisable == true)
    {
        m_forceDisableHud = 1;
    }
    else
    {
        m_forceDisableHud = 0;
    }
}

bool CameraDirector::IsForceDisableHud() const { return m_forceDisableHud == 1; }

NewControlParms::NewControlParms()
{
    m_bEnableMoveToInsteadOfGravitateTo = true;
    m_gravityWellVelDrag = 0.25f;
    m_gravityWellVelMax = 8.0f;
    m_gravityWellAcc = 15.0f;
    m_gravityWellZFactor = 0.3f;
    m_magneticWellAttractionVelDrag = 0.1f;
    m_magneticWellMaxVel = 40.0f;
    m_magneticWellAttractionAcc = 100.0f;
    m_magneticWellPullAwayVelScale = 0.11f;
    m_magneticWellPullAwayAccScale = 0.11f;
    m_showObjectOverlap = false;
    m_cameraFollowPlumbBob = true;
    m_plumbBobFadePlane = false;
    m_plumbBobFadePlaneOffset = -7.0f;
    m_plumbBobFadePlaneRadius = 5.0f;
    m_plumbBobFadePlaneAttenuation = 1.5f;
    m_autoSelect = false;
    m_autoSelectGoHereDelay = 0.75f;
    m_autoSelectObjectDelay = 0.75f;
    m_cursorOffSimThreshold = 0.1f;
    m_bAutoSnapBackIsEnabled = true;
    m_timeToSnapBack = 3.0f;
    m_snapBackAfterSelect = false;
    m_cutBackAfterSelect = false;
    m_playerSimPauseMultiplier = 1.0f;
    m_simPauseMultiplier = 0.5f;
    m_autoDriftRotation = false;
    m_autoDriftDelay = 2.0f;
    m_autoDriftRotationAcc = 1.0f;
    m_autoDriftZoomAcc = 0.05f;
    m_showCursorLimit = false;
    m_cursorAcc = 0.6f;
    m_cursorLimitTopWidthMinZoom = 0.5f;
    m_cursorLimitTopWidthMaxZoom = 0.45f;
    m_cursorLimitDepthMinZoom = 3.0f;
    m_cursorLimitDepthMaxZoom = 5.0f;
    m_playerWindowSlop = true;
    m_showPlayerSlop = false;
    m_playerSlopAcc = 0.3f;
    m_playerSlopTrapScale = 1.0f;

    m_cursorLimitTrap[E_TRAP_TOP] = 0.05f;
    m_cursorLimitTrap[E_TRAP_TOP_WIDTH] = 0.5f;
    m_cursorLimitTrap[E_TRAP_BOTTOM] = 0.9f;
    m_cursorLimitTrap[E_TRAP_BOTTOM_WIDTH] = 0.5f;

    m_playerSlopTrap[E_TRAP_TOP] = 0.5f;
    m_playerSlopTrap[E_TRAP_TOP_WIDTH] = 1.25f;
    m_playerSlopTrap[E_TRAP_BOTTOM] = -0.5f;
    m_playerSlopTrap[E_TRAP_BOTTOM_WIDTH] = 1.25f;
}
