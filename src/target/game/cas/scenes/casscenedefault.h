#ifndef TARGET_GAME_CAS_SCENES_CASSCENEDEFAULT_H
#define TARGET_GAME_CAS_SCENES_CASSCENEDEFAULT_H

#include "target/game/cas/scenes/casscenedefault_enums.h"
#include "target/game/cas/scenes/cassceneingame_enums.h"
#include "target/game/cas/casscene.h"
#include "common/engine/graphics/e_mirrorportal.h"
#include "target/game/fader.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"
#include "target/game/assets/skeleton_enums.h"

class CELTarget;
class EMat4;
class EMidLotInstance;
class EMirrorPortal;
class ERC;
class ERModel;
class EVec3;

class CasSceneDefault : public CasScene
{
public:
    enum eSlideShowSequence
    {
        CAS_SCENE_SLIDE_OPENING = 0,
        CAS_SCENE_SLIDE_FISHING = 1,
        CAS_SCENE_SLIDE_DRINKING = 2,
        CAS_SCENE_SLIDE_SINGING = 3,
        CAS_SCENE_SLIDE_CAPSIZING = 4,
        CAS_SCENE_SLIDE_COMPLETED = 5,

        CAS_SCENE_TOTAL_SLIDES
    };

    static const int kNumSimRestCups = 3;
    static const unsigned int CAS_DEFAULT_ROOM_ID;
    static const unsigned int kMirrorModelID = kModel_cas_default_clothing_mirror;
    static const unsigned int kMirrorPortalShaderID = kShader_mirror;
    static const float kMirrorCornerOffset;
    static const eSlideShowProps kCASSnapShotProps[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS];
    static const float kSceneFOV;
    static const float kSceneNearPlaneDistance;
    static const float kSceneFarPlaneDistance;
    static const float kMirrorFOV;
    static const float kMirrorNearPlaneDistance;
    static const float kMirrorFarPlaneDistance;
    static const eSlideShowPositions kCASToCAFPositionMap[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS];
    static const int kSimBoatLocatorBones[CAS_TOTAL_POSITIONS];
    static const float kSnapShotIntervalDuration[CAS_SCENE_TOTAL_SLIDES];
    static const unsigned int kSnapShotBoatAnimations[CAS_SCENE_TOTAL_SLIDES];
    static const unsigned int kSnapShotCameraSound = kSample_snapshot_camera;
    static const unsigned int kSnapShotSamples[CAS_SCENE_TOTAL_SLIDES];
    static const float kFadeOutTime;
    static const float kFadeInTime;
    static const float kLightingTimeOfDayBeginHours;
    static const unsigned int kLeftPropBone = kAdultNode_handprop1_L;
    static const unsigned int kLeftAltPropBone = kAdultNode_handprop1_L;
    static const unsigned int kRightPropBone = kAdultNode_handprop1_R;
    static const unsigned int kRightAltPropBone = kAdultNode_handprop1_R;

public:
    virtual ~CasSceneDefault();
    virtual void Update(float fDeltaSeconds);
    virtual void Reload();
    virtual eSlideShowPositions MapSimIndexToCrewPosition(unsigned int index);
    virtual void GetSimOrient(unsigned int index, EMat4& orient);
    void OffsetSimOrient(EMat4& orient, const EVec3& offset);
    virtual void PlayClosingSequence();
    virtual bool IsClosingSequenceComplete();
    virtual bool IsClosingSequenceStarted() { return m_bClosingSequenceStarted; }
    virtual void PauseSequence();
    virtual void UnpauseSequence();
    virtual float GetSceneFade();
    virtual EMidLotInstance* GetPropForSim(unsigned int index);
    virtual unsigned int GetPropBoneForSim(unsigned int index);
    virtual void DrawRoom(ERC* prc, const EMat4& transform);
    virtual const char* const GetSceneName() const { return "default"; }
    virtual unsigned int GetRoomModelId() const { return CasSceneDefault::CAS_DEFAULT_ROOM_ID; }
    virtual RoomId GetRoomID() const { return ROOM_PREGAME; }
    virtual char* const GetAmbientScoreName() const { return "scoreCAS"; }
    virtual bool GetMirrorCorners(EVec3* pCorners) const;
    virtual void DoFirstUpdate();
    CasSceneDefault();
    void SetMirrorProjectionParams(float fov, float nearPlane, float farPlane);
    bool SwitchCellPhone(const char* pString);
    void UpdateClosingSnapshot(float fDeltaSeconds);
    void CheckStartFade();
    void AdvanceClosingSnapshot();

private:
    static EVec3 kMirrorClothingCorners[EMirrorPortal::kMaxCorners];

private:
    ERModel* m_pMirrorModel;
    EMirrorPortal* m_pMirrorPortal;
    EMidLotInstance* m_pBoatObject;
    EMidLotInstance* m_pDockObject;
    EMidLotInstance* m_pMicrophoneObject;
    EMidLotInstance* m_pSim0Cup;
    EMidLotInstance* m_pSim3Cup;
    EMidLotInstance* m_pSim5Cup;
    EMidLotInstance* m_pSimRestCups[kNumSimRestCups];
    bool m_bLeftCupsLoaded;
    EMidLotInstance* m_pSim2Pole;
    EMidLotInstance* m_pSim4Pole;
    EMidLotInstance* m_pSim5Pole;
    bool m_bClosingSequenceStarted;
    CasSceneDefault::eSlideShowSequence m_eCurrentSlide;
    float m_fCurrentSlideDuration;
    Fader m_fader;
    CELTarget* m_pCelPhoneScreen;
    bool m_bLoadingCelPhone;
    bool m_bPauseSequence;

public:
    static unsigned int kSnapshotSimAnimations[CAS_SCENE_TOTAL_SLIDES][CAS_TOTAL_POSITIONS];

private:
    static char* kSnapShotPhoneStates[CAS_SCENE_TOTAL_SLIDES];
};

#endif
