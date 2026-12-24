#ifndef TARGET_GAME_SEQUENCEMGR_H
#define TARGET_GAME_SEQUENCEMGR_H

#include "target/game/ui/core/callback.hpp"
#include "target/game/simcacherendermgr.h"
#include "target/game/assets/skeleton_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/ui/targets/endgamecreditsmanager.h"
#include "target/game/fader.h"
#include "target/game/level/e_midlotinstance.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/assets/animations.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simcache.h"
#include "target/game/camera.h"
#include "target/game/cameramanager.h"
#include "target/game/gamedata.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/utility/e_ctrl.h"

class EMat4;
class EMidLotInstance;
class ERAnim;
class ERC;
class ERCharacter;
class ERModel;
class ETypeInfo;
class EVec3;
class SequenceManager;

enum eSequenceCat
{
    eSEQUENCE_CAT_OPENING = 0,
    eSEQUENCE_CAT_PUSHING = 1,
    eSEQUENCE_CAT_BOAT = 2,
    eSEQUENCE_CAT_BOAT2 = 3,
    eSEQUENCE_CAT_BOAT3 = 4,
    eSEQUENCE_CAT_HOME = 5,
    eSEQUENCE_CAT_BILLS = 6,

    eSEQUENCE_CAT_COUNT
};

enum eSequenceRadio
{
    eSEQUENCE_RADIO_OPENING = 0,
    eSEQUENCE_RADIO_INTERIOR = 1,
    eSEQUENCE_RADIO_BOAT = 2,
    eSEQUENCE_RADIO_WAVING = 3,
    eSEQUENCE_RADIO_CREW = 4,
    eSEQUENCE_RADIO_HOME = 5,
    eSEQUENCE_RADIO_BILLS = 6,

    eSEQUENCE_RADIO_COUNT
};

class SequenceManager
{
public:
    static const size_t kNumBackgroundObjects = 2;

    enum eCommonModels
    {
        eCOMMON_TABLE = 0,
        eCOMMON_CHAIR = 1,
        eCOMMON_BILLPROP = 2,
        eCOMMON_BILLS1 = 3,
        eCOMMON_BILLS2 = 4,
        eCOMMON_BILLS3 = 5,
        eCOMMON_BILLS4 = 6,

        eCOMMON_COUNT
    };
    enum eDialogNavOptions
    {
        DIALOG_NAV_NONE = 0,
        DIALOG_NAV_RETURN_TO_ISLAND = 1
    };
    enum eSequenceType
    {
        eSEQUENCE_NONE = 0,
        eSEQUENCE_CAPSIZING = 1,
        eSEQUENCE_CATAMARAN = 2,
        eSEQUENCE_RADIORESCUE = 3,

        eSEQUENCE_COUNT
    };
    enum eAssetIndex
    {
        eASSET_CHARACTER = 0,
        eASSET_MODEL = 1,
        eASSET_ANIMATION = 2,

        eASSET_COUNT
    };

    static const float kFadeOutTime;
    static const float kFadeInTime;
    static const float kCatDuration[eSEQUENCE_CAT_COUNT];
    static const unsigned int kCatBackgroundOpening[eASSET_COUNT];
    static const unsigned int kCatBackgroundPushing[eASSET_COUNT];
    static const unsigned int kCatBackgroundBoat[eASSET_COUNT];
    static const unsigned int kCatBackgroundBoat2[eASSET_COUNT];
    static const unsigned int kCatBackgroundBoat3[eASSET_COUNT];
    static const unsigned int kCatBackgroundHome[eASSET_COUNT];
    static const unsigned int kCatBackgroundBills[eASSET_COUNT];
    static const unsigned int kCatSamples[eSEQUENCE_CAT_COUNT];
    static const unsigned int kCatamaranAltAnimation = kAnimation_o_portalboat_pose;
    static const float kRadioDuration[eSEQUENCE_RADIO_COUNT];
    static const unsigned int kRadioBackgroundOpening[eASSET_COUNT];
    static const unsigned int kRadioBackgroundInterior[eASSET_COUNT];
    static const unsigned int kRadioBackgroundBoat[eASSET_COUNT];
    static const unsigned int kRadioBackgroundWaving[eASSET_COUNT];
    static const unsigned int kRadioBackgroundCrew[eASSET_COUNT];
    static const unsigned int kRadioBackgroundHome[eASSET_COUNT];
    static const unsigned int kRadioBackgroundBills[eASSET_COUNT];
    static const unsigned int kRadioSamples[eSEQUENCE_RADIO_COUNT];
    static const unsigned int kCommonModelTable[eASSET_COUNT];
    static const unsigned int kCommonModelChair[eASSET_COUNT];
    static const unsigned int kCommonModelBillprop[eASSET_COUNT];
    static const unsigned int kCommonModelBills1[eASSET_COUNT];
    static const unsigned int kCommonModelBills2[eASSET_COUNT];
    static const unsigned int kCommonModelBills3[eASSET_COUNT];
    static const unsigned int kCommonModelBills4[eASSET_COUNT];
    static const int kStaticSimRightPropBone = kAdultNode_handprop1_R;
    static const int kStaticSimLeftPropBone = kAdultNode_handprop1_L;
    static const int kStaticCatamaranPropBone = kCatamaranNode_isportalcatamaran;

public:
    SequenceManager();
    static SequenceManager* GetSingleton();
    void StartSequence(SequenceManager::eSequenceType sequenceType);
    bool IsSequenceStarted(SequenceManager::eSequenceType sequenceType);
    bool IsSequenceComplete(SequenceManager::eSequenceType sequenceType);
    void PauseSequence();
    void UnpauseSequence();
    void UpdateSequenceManager(float fDeltaSeconds);
    void UpdateSequence(SequenceManager::eSequenceType sequenceType, float fDeltaSeconds);
    void AdvanceSequence(SequenceManager::eSequenceType sequenceType);
    void AdvanceCatamaranSequence();
    void AdvanceRadioRescueSequence();
    void SetUpCameraForCurrentStage();
    EVec3& GetCurrentOffset();
    float GetCurrentSlideDuration();
    EVec3 GetCurrentSlideCameraPos();
    EVec3 GetCurrentSlideCameraLookAt();
    unsigned int GetCurrentSlideBackground(SequenceManager::eAssetIndex eAsset);
    unsigned int GetNextSlideBackground(SequenceManager::eAssetIndex eAsset);
    void RenderSequence(ERC* prc);
    void PositionsSimsForCurrent();
    void GetSimOrientationForBoneRendering(unsigned int, EMat4& mOrient);
    void PositionsSimsForCatamaranSequence();
    void PositionsSimsForRadioSequence();
    void AnimateSimsForCurrent();
    void AnimateSimsForCatamaranSequence();
    void AnimateSimsForRadioSequence();
    void SpawnYesNoDialog(SequenceManager::eDialogNavOptions navOption,
                          const unsigned short* msg,
                          const unsigned short* title,
                          int preselected,
                          CBFunctor1<int>* pCallback);
    void DialogYesNoSelectionCallback(int sel);
    void EndCredits();
    bool IsBackgroundModelLoaded(unsigned int iModelIndex);
    void LoadBackgroundModel(unsigned int iModelIndex);
    void ReleaseBackgroundModel(unsigned int iModelIndex);
    void ReleaseAllBackgroundModels();
    void SetBackgroundShaderState(unsigned int iModelIndex);
    void UpdateBackgroundObjectForCurrentSlide();
    void PositionBackgroundModel(unsigned int iModelIndex);
    unsigned int GetCatBackgroundResourceID(unsigned int iSlide, SequenceManager::eAssetIndex eAsset);
    unsigned int GetRadioBackgroundResourceID(unsigned int iSlide, SequenceManager::eAssetIndex eAsset);
    void SwapBackgroundCache();
    void CheckStartFade(float fDeltaSeconds);
    bool IsCatamaranModelLoaded();
    void LoadCatamaranModel();
    void ReleaseCatamaranModel();
    void SetCatmaranShaderState();
    void PositionCatamaranForNewSlide();
    bool IsCommonModelLoaded(SequenceManager::eCommonModels eType);
    bool AreCommonModelsLoaded();
    void LoadCommonModel(SequenceManager::eCommonModels eType);
    void LoadAllCommonModels();
    void ReleaseCommonModel(SequenceManager::eCommonModels eType);
    void ReleaseAllCommonModels();
    void SetCommonModelShaderState(SequenceManager::eCommonModels eType);
    void PositionCommonModelsForNewSlide();
    void UpdateCommonModels();
    void RenderCommonModels(ERC* prc);
    unsigned int GetCommonModelResourceID(SequenceManager::eCommonModels eType, SequenceManager::eAssetIndex eAsset);
    void SetupInitialSequenceStage();

private:
    SequenceManager::eSequenceType m_eCurrentSequence;
    float m_fCurrentStageDuration;
    eSequenceCat m_eSequenceCatCurrent;
    eSequenceRadio m_eSequenceRadioCurrent;
    Fader m_Fader;
    CachedSimRenderManager m_CachedSimRenderer;
    UIDialog m_UIDialog;
    SequenceManager::eDialogNavOptions m_DialogNavOption;
    EndGameCreditsManager m_CreditsManager;
    ERModel* m_pBackgroundModel[kNumBackgroundObjects];
    ERCharacter* m_pBackgroundCharacter[kNumBackgroundObjects];
    ERAnim* m_pBackgroundAnimation[kNumBackgroundObjects];
    MidLotObject m_backgroundObjectData[kNumBackgroundObjects];
    EMidLotInstance* m_pBackgroundInstance[kNumBackgroundObjects];
    unsigned int m_iCurrentBackgroundIndex;
    bool m_bBackgroundLoadNeeded;
    bool m_bLoadInProgress[kNumBackgroundObjects];
    ERModel* m_pCatamaranModel;
    ERCharacter* m_pCatamaranCharacter;
    ERAnim* m_pCatamaranAnimation;
    MidLotObject m_catamaranObjectData;
    EMidLotInstance* m_pCatamaranInstance;
    bool m_bIsCatamaranLoadNeeded;
    bool m_bCatamaranLoadInProgress;
    ERModel* m_pCommonModels[eCOMMON_COUNT];
    ERCharacter* m_pCommonCharacters[eCOMMON_COUNT];
    ERAnim* m_pCommonAnimations[eCOMMON_COUNT];
    MidLotObject m_commonObjectData[eCOMMON_COUNT];
    EMidLotInstance* m_pCommonInstances[eCOMMON_COUNT];
    bool m_bCommonObjectLoadNeeded;
    bool m_bCommonObjectLoadInProgress[eCOMMON_COUNT];
    unsigned int m_filterId;
    bool m_bPauseSequence;
    bool m_bCameraResetNeeded;

    static const float kDefaultStageDuration;
    static EVec3 kDefaultStageCameraPos;
    static EVec3 kDefaultStageCameraLookAt;
    static EVec3 kDefaultOffset;
    static EVec3 kCatamaranOffset;
    static EVec3 kDebugOffset;
    static EVec3 kCatSequenceSimLocs[eSEQUENCE_CAT_COUNT][kMaxSimsPerFamily];
    static char* kCatSequenceSimAnimations[eSEQUENCE_CAT_COUNT][kMaxSimsPerFamily];
    static EVec3 kCatCameraPos[eSEQUENCE_CAT_COUNT];
    static EVec3 kCatCameraLookAt[eSEQUENCE_CAT_COUNT];
    static EVec3 kCatamaranLocator;
    static EVec3 kRadioSequenceSimLocs[eSEQUENCE_RADIO_COUNT][kMaxSimsPerFamily];
    static char* kRadioSequenceSimAnimations[eSEQUENCE_RADIO_COUNT][kMaxSimsPerFamily];
    static EVec3 kRadioCameraPos[eSEQUENCE_RADIO_COUNT];
    static EVec3 kRadioCameraLookAt[eSEQUENCE_RADIO_COUNT];
    static SequenceManager* s_pSequenceManager;
};

#endif
