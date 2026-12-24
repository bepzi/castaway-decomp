#ifndef TARGET_GAME_CAMERA_H
#define TARGET_GAME_CAMERA_H
#include <stddef.h>
#include <string.h>

#include "common/base/e_standard_heap.h"

#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/panelstateman.h"
#include "common/engine/utility/quad.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/base/core/e_vec4.h"
#include "target/game/interactor/interactormanager_enums.h"

struct AnimRef;
class E3DWindow;
class EAnimController;
struct EAnimNote;
class EMat4;
class ENCamera;
class ENDummy;
class ERC;
class ESimsCam;
class EVec3;
class FrameEffectsManager;
class NewControlParms;
class SAnimator2;
class SimsCameraParameters;
class cXObject;
class cXPerson;

enum CamDirInterpType
{
    CAMDIR_INTERPTYPE_SPEED = 0,
    CAMDIR_INTERPTYPE_TIME = 1
};

enum CameraAnimationMode
{
    kCameraAnimationNone = 0,
    kCameraAnimationLookAtObject = 1,
    kCameraAnimationLookFromObject = 2,
    kCameraAnimationLookFromObjectToAnother = 3,
    kCameraAnimationOverride = 4
};

enum CameraDirectorMode
{
    CAMDIR_MODE_NONE = 0,
    CAMDIR_MODE_LOCK = 1,
    CAMDIR_MODE_HOLD = 2,
    CAMDIR_MODE_CUT = 3,
    CAMDIR_MODE_INTERP_GAME = 4,
    CAMDIR_MODE_INTERP = 5,
    CAMDIR_MODE_ANIMATE = 6,
    CAMDIR_MODE_INTERP_CANCEL = 7,
    CAMDIR_MODE_SOCIALMODEPLAYERCONTROLLED = 8
};

enum CameraNoiseSetting
{
    CAMERA_NOISE_OFF = -1,
    CAMERA_NOISE_SETTING_PRIMITVE_0 = 0,
    CAMERA_NOISE_SETTING_PRIMITVE_1 = 1,
    CAMERA_NOISE_SETTING_PRIMITVE_2 = 2,
    CAMERA_NOISE_SETTING_PRIMITVE_3 = 3,
    CAMERA_NOISE_SETTING_RUNNING = 4,
    CAMERA_NOISE_SETTING_NOCONTROL = 5,
    CAMERA_NOISE_SETTING_CONTROL = 6,

    CAMERA_MAX_NOISE_SETTINGS
};

enum CameraZoomState
{
    CAMERAZOOM_NORMAL = 0,
    CAMERAZOOM_PET = 1,
    CAMERAZOOM_SOCIAL = 2
};

enum CancelState
{
    CAMDIR_CANCELSTATE_NONACTIVE = 0,
    CAMDIR_CANCELSTATE_ACTIVE = 1,
    CAMDIR_CANCELSTATE_TRIGGERED = 2
};

enum eCameraZoomPositionIndex
{
    ZOOMPOS_NEAR = 0,
    ZOOMPOS_MID1 = 1,
    ZOOMPOS_MID2 = 2,
    ZOOMPOS_FAR = 3,

    ZOOMPOS_NUM_POSITIONS
};

enum eTrackSimCameraState
{
    TRACK_SIM_REGULAR = 0,
    TRACK_SIM_TRANSITION_TO_REGULAR = 1,
    TRACK_SIM_SHALLOW_WATER = 2,
    TRACK_SIM_TRANSITION_TO_SHALLOW_WATER = 3,
    TRACK_SIM_SHALLOW_TO_DEEP_WATER = 4,
    TRACK_SIM_TRANSITION_SHALLOW_TO_DEEP_WATER = 5,
    TRACK_SIM_DEEP_WATER = 6,
    TRACK_SIM_TRANSITION_TO_DEEP_WATER = 7,
    TRACK_SIM_OUTSIDE = 8,
    TRACK_SIM_TRANSITION_TO_OUTSIDE = 9,
    TRACK_SIM_NEAR = 10,
    TRACK_SIM_TRANSITION_TO_NEAR = 11,
    TRACK_SIM_MID = 12,
    TRACK_SIM_TRANSITION_TO_MID = 13,
    TRACK_SIM_FAR = 14,
    TRACK_SIM_TRANSITION_TO_FAR = 15
};

class CameraDirector
{
public:
    enum DirectorFlag
    {
        kDirectorDisabled = 1 << 0,
    };

public:
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    bool IsInControl() const
    { return m_cameraMode != CAMDIR_MODE_NONE && m_cameraMode != CAMDIR_MODE_SOCIALMODEPLAYERCONTROLLED; }
    bool IsInSocialModePlayerControlledCameraMode() const
    { return m_cameraMode == CAMDIR_MODE_SOCIALMODEPLAYERCONTROLLED; }
    bool IsLockedState() const { return m_cameraMode == CAMDIR_MODE_LOCK; }
    void SetLockState() { m_cameraMode = CAMDIR_MODE_LOCK; }
    bool IsHoldState() const { return m_cameraMode == CAMDIR_MODE_HOLD; }
    EAnimController* GetAnimController() { return &m_ac; }
    bool GetLetterBox() const { return m_letterbox; }
    void CancelEnable() { m_cancelState = CAMDIR_CANCELSTATE_ACTIVE; }
    void CancelDisable() { m_cancelState = CAMDIR_CANCELSTATE_NONACTIVE; }
    bool IsCancelTriggered() const { return m_cancelState == CAMDIR_CANCELSTATE_TRIGGERED; }
    bool CanCancel() const { return m_cancelState != CAMDIR_CANCELSTATE_NONACTIVE; }
    void Enable() { m_flags &= ~kDirectorDisabled; }
    void Disable() { m_flags |= kDirectorDisabled; }
    bool IsEnabled() const { return !(m_flags & kDirectorDisabled); }
    EMat4* GetOffsetMatrix() const { return m_dummyOffsetMat; }
    void SetIsIntroPlaying(bool b) { m_bIsIntroPlaying = b; }
    CameraDirector();
    ~CameraDirector();
    void Reset();
    void RegisterCurrentCamera(ESimsCam* cam, bool force);
    void InitSimsCamera();
    void InitCurrentCamera();
    void ReleaseCurrentCamera();
    void DisableControls();
    void EnableControls();
    void AttachDummy(ENDummy* dummy, EMat4* offsetMat);
    void SetCameraCut(ENCamera* camera);
    void SetCameraCutAnim(int animResId);
    void SetCameraInterp(ENCamera* camera, float speed, CamDirInterpType interpType);
    void SetCameraInterpAnim(int, float, CamDirInterpType, float, const bool*);
    void SetUpInterpCamera(float speed, CamDirInterpType interpType);
    bool ReleaseToGameCamera();
    bool InterpToGameCamera(float, CamDirInterpType);
    void SetHoldState(float holdTime);
    bool InterpToCancelCamera(float speed, CamDirInterpType interpType, bool recalCancelCam);
    void CalcSimsCam();
    FrameEffectsManager* GetFrameEffectsManager();
    void CalcCancelCam();
    bool CheckCancelled();
    bool Interp();
    void SetFOV(float fov);
    void InitAnim(int animID);
    bool StartAnim(int resId, bool relative, bool holdAtEnd);
    bool StartAnim(const AnimRef* pAnimRef, bool relative, bool holdAtEnd);
    void Update();
    void UpdateAnimNoteTrack();
    void UpdateCameraPosAndFOV();
    void LetterBox(bool status);
    void Draw(ERC* prc);
    void ProcessPropertyEventTags();
    int ProcessAnimEvents(const AnimRef* pAnimRef, int iStartTime, int interval);
    bool AnimEventHandler(const AnimRef*, const EAnimNote& event, int);
    void ForceDisableHud(bool bDisable);
    bool IsForceDisableHud() const;

private:
    EMat4 m_gameModeCameraMat;
    EMat4 m_interpolationStartMat;
    EMat4 m_interpolationDestinationMat;
    EMat4 m_defaultMat;
    EMat4 m_worldToSimMatrix;
    EMat4 m_simToWorldMatrix;
    EAnimController m_ac;
    EVec3 m_gameModeCameraLookAtPos;
    EVec3 m_gameModeCameraUp;
    FrameEffectsManager* m_pFrameEffectsManager;
    EMat4* m_dummyMat;
    EMat4* m_dummyOffsetMat;
    ESimsCam* m_simsCam;
    const AnimRef* m_pAnimRef;
    float m_holdTImer;
    float m_simsFOV;
    float m_simsMinFOV;
    float m_simsMaxFOV;
    float m_simsMaxNearPlane;
    float m_simsMinNearPlane;
    float m_simsTiltAng;
    float m_targetPointZOffset;
    float m_interpStartTime;
    float m_interpTotalTime;
    float m_interpolationStartFOV;
    float m_interpolationDestinationFOV;
    float m_fAnimInterval;
    float m_fAnimDuration;
    float m_animFrame;
    bool m_resetWhenDone;
    int m_forceDisableHud;
    int m_flags;
    unsigned int m_ctrlFilterId;
    int m_ctrlPlayerId;
    CancelState m_cancelState;
    CameraDirectorMode m_cameraMode;
    CameraDirectorMode m_pendingCameraMode;
    bool m_isCameraMirrored;
    bool m_bIsIntroPlaying;
    bool m_interpOn;
    bool m_relativeAnim;
    bool m_animStartRecal;
    bool m_letterbox;
    bool m_recalCancelCam;
};

class SimsCameraParameters
{
public:
    virtual ~SimsCameraParameters();
    SimsCameraParameters();
    void Validate();
    float GetMinZoom();
    float GetMaxZoom();
    float GetMinTilt();
    float GetMaxTilt();
    float GetLookatHeight();

    float m_deadZoneMinZoom;
    float m_deadZoneMaxZoom;
    float m_transStiffnessMinZoom;
    float m_transStiffnessMaxZoom;
    float m_rotStiffnessMinZoom;
    float m_rotStiffnessMaxZoom;
    float m_zoomStiffnessMinZoom;
    float m_zoomStiffnessMaxZoom;
    float m_minZoom;
    float m_maxZoom;
#if defined(EA_PLATFORM_REVOLUTION)
    float m_fZoomPosIndexRatios[ZOOMPOS_NUM_POSITIONS];
#endif
    float m_socialModeMinZoom;
    float m_socialModeMaxZoom;
    float m_petCamMinZoom;
    float m_petCamMaxZoom;
    float m_minTilt;
    float m_maxTilt;
    float m_petCamMinTilt;
    float m_petCamMaxTilt;
    EVec3 m_socialModeTargetPointOffset;
    float m_minCursorSpeed;
    float m_maxCursorSpeed;
    float m_minFov;
    float m_maxFov;
    float m_farPlane;
    float m_minNearPlane;
    float m_maxNearPlane;
    float m_rotateSpeed0;
    float m_rotateSpeed1;
    float m_rotateSpeed1Threshold;
    float m_translateSpeed1;
    float m_translateSpeed1Threshold;
    float m_zoomSpeed;
    float m_lookAtHeight;
    float m_petLookAtHeight;
    float m_cursorRectLeft;
    float m_cursorRectTop;
    float m_cursorRectRight;
    float m_cursorRectBottom;
    float m_degRotAngDef;
    float m_degTiltAngDef;
    float m_zoomDef;
    EVec3 m_vEyeDef;
    EVec3 m_vTargetDef;
    EVec3 m_vUpDef;
    bool m_noiseOn[CAMERA_MAX_NOISE_SETTINGS];
    EVec4 m_vNoise[CAMERA_MAX_NOISE_SETTINGS];
    float m_noiseTransScale[CAMERA_MAX_NOISE_SETTINGS];
    int m_noisePriority[CAMERA_MAX_NOISE_SETTINGS];
    bool m_useNoiseAnim[CAMERA_MAX_NOISE_SETTINGS];
    bool m_displayCameraInfo;
    CameraZoomState m_cameraZoomState;
};

class NewControlParms
{
public:
    virtual ~NewControlParms() {}
    NewControlParms();

    bool m_bEnableMoveToInsteadOfGravitateTo;
    float m_gravityWellVelDrag;
    float m_gravityWellVelMax;
    float m_gravityWellAcc;
    float m_gravityWellZFactor;
    float m_magneticWellAttractionVelDrag;
    float m_magneticWellMaxVel;
    float m_magneticWellAttractionAcc;
    float m_magneticWellPullAwayVelScale;
    float m_magneticWellPullAwayAccScale;
    bool m_showObjectOverlap;
    bool m_cameraFollowPlumbBob;
    bool m_plumbBobFadePlane;
    float m_plumbBobFadePlaneOffset;
    float m_plumbBobFadePlaneRadius;
    float m_plumbBobFadePlaneAttenuation;
    bool m_autoSelect;
    float m_autoSelectGoHereDelay;
    float m_autoSelectObjectDelay;
    float m_cursorOffSimThreshold;
    bool m_bAutoSnapBackIsEnabled;
    float m_timeToSnapBack;
    bool m_snapBackAfterSelect;
    bool m_cutBackAfterSelect;
    float m_playerSimPauseMultiplier;
    float m_simPauseMultiplier;
    bool m_autoDriftRotation;
    float m_autoDriftDelay;
    float m_autoDriftRotationAcc;
    float m_autoDriftZoomAcc;
    bool m_showCursorLimit;
    float m_cursorAcc;
    float m_cursorLimitTrap[kNumTrapezoidValues];
    float m_cursorLimitTopWidthMinZoom;
    float m_cursorLimitTopWidthMaxZoom;
    float m_cursorLimitDepthMinZoom;
    float m_cursorLimitDepthMaxZoom;
    bool m_playerWindowSlop;
    bool m_showPlayerSlop;
    float m_playerSlopAcc;
    float m_playerSlopTrapScale;
    float m_playerSlopTrap[kNumTrapezoidValues];
};

class ESimsCam
{
public:
    enum CameraMode
    {
        CAM_MODE_ZOOM = 0,
        CAM_MODE_TRACK_SIM = 1,
        CAM_MODE_RAY_INTERACTOR = 2,
        CAM_MODE_BLUEPRINT_MODE = 3,
        CAM_MODE_LASTMODE = 4,
        CAM_MODE_STATIC = 5
    };
    enum eCameraParamIdx
    {
        kRegularCameraMinIdx = 0,
        kRegularCameraMaxIdx = 1,
        kWaterCameraMinIdx = 2,
        kWaterCameraMaxIdx = 3,
        kWaterShallowToDeepCameraMinIdx = 4,
        kWaterShallowToDeepCameraMaxIdx = 5,
        kDeepWaterCameraMinIdx = 6,
        kDeepWaterCameraMaxIdx = 7,
        kOutsideCameraMinIdx = 8,
        kOutsideCameraMaxIdx = 9,
        kNearCameraMinIdx = 10,
        kNearCameraMaxIdx = 11,
        kMidCameraMinIdx = 12,
        kMidCameraMaxIdx = 13,
        kFarCameraMinIdx = 14,
        kFarCameraMaxIdx = 15,

        kTotalCameraIdx
    };

    static const unsigned int kTotalCameraLegalRayCasts = 6;

public:
    struct CameraParameters;
    struct CameraParameters
    {
        EVec3 m_vLookAt;
        float m_zoom;
        float m_degRotAng;
        float m_degTiltAng;
    };

    virtual ~ESimsCam();
    virtual void Update();
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    const EVec3& GetEye() const { return m_vEye; }
    const EVec3& GetTarget() const { return m_TargetParams.m_vLookAt; }
    const EVec3& GetUp() const { return m_vUp; }
    void SetUp(const EVec3& v) { m_vUp = v; }
    E3DWindow* GetWin() { return &m_win; }
    float GetZoom() const { return m_TargetParams.m_zoom; }
    float GetTilt() const { return m_TargetParams.m_degTiltAng; }
    void SetTilt(float t) { m_TargetParams.m_degTiltAng = t; }
    bool GetbMoved() const { return m_bmoved; }
    float GetRotAng() const { return m_TargetParams.m_degRotAng; }
    unsigned int GetMode() const { return m_mode; }
    void SetCenterNew(bool b) { m_centerNew = b; }
    ESimsCam();
    float GetCurZoomRatio() const;
    float GetActualZoomRatio() const;
    float GetNearPlane();
    void SetTarget(const EVec3& v);
    float GetFarPlane() const;
    float GetFov();
    void SetFov(float fov);
    void ForceFullScreenViewport();
    void Init();
    void Reset();
    void SetState(Panelstateman::Panelstate state);
    void SetMode(ESimsCam::CameraMode newmode);
    void FollowPlayerInteractor();
    void ApplyPan(float pan);
    void ApplyZoom(float zoom);
    void SetZoom(float zoom);
    void SetRotAng(float angle);
    void AlignCameraToWorld();
    bool HandlePlayerRotation();
    bool HandleRotation();
    bool HandleZoom();
    void UpdateWin();
    void FindZoomTiltFromHorizontalDistance(float dist, float& outZoom, float& outTilt);
    float CalcRegularTiltFromZoom(float zoom) const;
    float CalcTiltFromZoom(float zoom) const;
    void CalcEyePositionRayInteractorMode(EVec3& vEye, ESimsCam::CameraParameters& camParams);
    void CalcEyePositionBluePrintMode(EVec3& vEye, const ESimsCam::CameraParameters& camParams);
    void CalcEyePosition(EVec3& vEye, const ESimsCam::CameraParameters& camParams) const;
    void CalcAndAdjustEyePosition(EVec3& vEye, ESimsCam::CameraParameters& camParams);
    bool AdjustEyePositionForNoCameraZone(EVec3& vEye, EVec3& vLookAt, bool bFindLegalPos);
    void FindLegalCameraPosition(EVec3& vEye, EVec3& vLookAt);
    void UpdateCameraPositionForTerrainDetection(ESimsCam::CameraParameters& camParams);
    float GetZoomBasedHeightOffset(float zoom);
    void InterpolateSmoothCameraHeight(EVec3& vEye, float oldEyeHeight, ESimsCam::CameraParameters& camParams);
    bool IsCameraOnWater();
    bool IsCameraCloseToGround(EVec3 pos);
    void ResetPos(float rotAng);
    void FollowSimStiff();
    void SetTrackSimCameraState(cXPerson* person);
    bool IsSimOnWater(unsigned short flag);
    bool IsCameraIllegalFlagSet(unsigned short flag);
    eTrackSimCameraState GetStateFromFlag(unsigned short flag, bool bUseCurrent);
    void UpdateTrackSimCameraState(SAnimator2*, cXPerson* person, EVec3);
    void TransitionToCameraParams(ESimsCam::eCameraParamIdx eCamParamMinIdx, ESimsCam::eCameraParamIdx eCamParamMaxIdx);
    bool IsInDeadZone(const EVec3& pos) const;
    float CalcTranslationStiffness() const;
    float CalcRotationStiffness() const;
    float CalcZoomStiffness() const;
    void InterpolateActualCameraParamsToTarget(float deltaTime);
    void SnapActualCameraParamsToTarget();
    void CenterOnSelectedSim();
    void GetPos(EVec3& vEyeOut, EVec3& vTargetOut, EVec3& vUpOut) const;
    void GetActualParams(EVec3& vLookAt, EVec3& vPosition, float& zoom, float& rot, float& tilt) const;
    void SetPosAndReset(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp);
    void SetPos(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp);
    void ForcePosition(const EVec3& vEye, const EVec3& vTarget, const EVec3& vUp);
    void ForceTarget(const EVec3& vTarget);
    int PointOffScreen(const EVec3& pos);
    int PointOutsideScreenRect(const EVec3& pos, float fLeft, float fTop, float fRight, float fBottom);
    void ValidateCursorPosition(EVec3* pos);
    unsigned short CalRoomId(const EVec3& pos) const;
    bool IsManipulatorOnIllegalSpot();
    void SetWinPos(E3DWindow& win);
    static float CalcPitch(const EVec3& vec);
    static float CalcZAxisTheta(const EVec3& vec);
    EVec3 GetCursorPos();
    float GetCursorSpeed() const;
    float GetCursorLimitTopWidth() const;
    float GetCursorLimitDepth() const;
    void GetObjectPosition(EVec3* pos, cXObject* obj) const;
    void GetObjectOrientation(EVec3* dir, cXObject* obj) const;
    void SetAnimationMode(CameraAnimationMode animationMode,
                          cXObject* animationObject1,
                          cXObject* animationObject2,
                          bool);
    void GetAnimationMode(CameraAnimationMode& animationMode,
                          cXObject*& animationObject1,
                          cXObject*& animationObject2) const;
    EVec3 GetCursorDelta();
    bool CursorNotActive();
    void SetActiveNoiseSetting(CameraNoiseSetting noiseSetting);
    EVec3 ApplyNoise(const EVec3& eye, const EVec3&, const EVec3&);
    void UpdateStaticCamera(const EVec3& vEye, const EVec3& vLookAt);
    void DrawCameraInfo(ERC* prc);
    bool SetControllerFilterId(unsigned int controllerFilterId);
    bool ClearControllerFilterId();
    float ReadControllerZoom();
    float ReadControllerRotation();
    float ReadPlayerControllerRotationX();
    float ReadPlayerControllerRotationY();
    static ESimsCam::CameraParameters& GetDefaultCameraParam(ESimsCam::eCameraParamIdx idx);
    float GetCameraTerrainOffset() const { return m_CameraTerrainOffset; }

    void SetInterpolatingToOrFromSocialModeCameraFlag(bool b) { m_interpolatingToOrFromSocialModeCamera = b; }

    void SetInterpolatingFromLotIntroCameraFlag(bool b) { m_interpolatingFromLotIntroCamera = b; }

    bool InterpolatingInLivemode() { return m_interpolatingInLivemode; }

    SimsCameraParameters* m_params;

    static SimsCameraParameters s_params;
    static NewControlParms s_newControlParms;
    static EVec3 m_vEyeDef;
    static EVec3 m_vTargetDef;
    static EVec3 m_vUpDef;
    static float m_degRotAngDef;
    static float m_degTiltAngDef;
    static float m_zoomDef;
    static ESimsCam::CameraMode m_modeDef;

private:
    eTrackSimCameraState m_eTrackSimCameraState;
#if defined(EA_PLATFORM_REVOLUTION)
    eCameraZoomPositionIndex m_CameraZoomPosIdx;
#endif
    RaycastLastHit m_lastElevationHit;
    RaycastLastHit m_lastElevationHitFSS;
    RaycastLastHit m_lastLegalCameraHitActualPos;
    RaycastLastHit m_lastLegalCameraHit[kTotalCameraLegalRayCasts];
    EMat4 m_mFirstPerson;
    E3DWindow m_win;
    EAnimController m_ac;
    Quad m_cursorQuad;
    Quad m_playerQuad;
    EVec3 m_vEye;
    EVec3 m_vUp;
    EVec3 m_lastCursorPosition;
    EVec3 m_noiseVel;
    EVec3 m_noiseNewVel;
    EVec3 m_noisePos;
    float m_camSpeed;
    float m_autoDriftDelay;
    float m_autoDriftRotationVel;
    float m_autoDriftZoomVel;
    float m_noiseStartTime;
    float m_noiseVelScale;
    int m_playerId;
    int m_LockedPad;
    int m_noiseCameraAnim[CAMERA_MAX_NOISE_SETTINGS];
    unsigned int m_ControllerFilterId;
    cXObject* m_animationObject1;
    cXObject* m_animationObject2;
    unsigned short m_roomId;
    ESimsCam::CameraMode m_mode;
    ESimsCam::CameraMode m_lastMode;
    ESimsCam::CameraParameters m_TargetParams;
    float m_TargetTerrainOffset;
    float m_CameraTerrainOffset;
    ESimsCam::CameraParameters m_ActualParams;
    CameraNoiseSetting m_activeNoiseSetting;
    CameraAnimationMode m_animationMode;
    bool m_actualParamsInitialized;
    bool m_alignCameraWithPlayerMotion;
    bool m_centerNew;
    bool m_roomOpaque;
    bool m_bmoved;
    bool m_bForceFullScreen;
    bool m_interpolatingToOrFromSocialModeCamera;
    bool m_interpolatingFromLotIntroCamera;
    bool m_interpolatingInLivemode;
    bool m_bIsCameraOnCollisionGeometry;
    float m_playerPan;
    bool m_lastPositionIllegal;
    EVec3 m_vStaticCamPos;
    EVec3 m_vStaticCamLookAt;
};

bool IsUsingSpecifiedInteractor(InteractorModule::InteractorType iType);

#endif
