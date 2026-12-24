#ifndef TARGET_GAME_CAS_CASSIMRENDERER_H
#define TARGET_GAME_CAS_CASSIMRENDERER_H

#include "common/base/core/bitflags.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodelpart_enums.h"
#include "target/game/cas/caseventchangefocus.h"
#include "target/game/cas/caslistener.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_vec3.h"

class CasEventChangeCharacter;
class CasEventChangeFocus;
class CasEventInitCharacter;
class CasEventMorphCharacter;
class CasEventResetCharacterDraw;
class CasEventSetMorphRegion;
class EAnimController;
class EMat4;
class EMidLotInstance;
class ERC;
class ERModel;
class ETexture;
class EVec3;
class SimModelTSC6;

class CasSimRenderer : public CasListener
{
public:
    enum Flag
    {
        kFlagInCAFMode = 0,
        kFlagUsePositionNum = 1,
        kFlagUseFidgetAnimations = 2,
        kFlagRenderCharacter = 3,
        kFlagCharacterModelCached = 4,
        kFlagRotationDisabled = 5,
        kFlagAllowRandomIdle = 6,
        kFlagTorsoChanged = 7,
        kFlagLowerBodyChanged = 8,
        kFlagShoesChanged = 9,
        kFlagPersonalityAnimPending = 10,
        kFlagClothingChangePending = 11,
        kFlagResetAll = 12,
        kFlagChangingClothes = 13,
        kFlagQueuedOperation = 14,
        kFlagBlockOnLoad = 15
    };

    enum eSkinChangeState
    {
        kSKINCHANGE_STATE_NONE = -1,
        kSKINCHANGE_STATE_BEGIN = 0,
        kSKINCHANGE_STATE_WAIT = 1,

        kSKINCHANGE_STATE_END
    };

    enum PersonalityAnim
    {
        kPersonalityAnimSloppy = 0,
        kPersonalityAnimNeat = 1,
        kPersonalityAnimShy = 2,
        kPersonalityAnimOutgoing = 3,
        kPersonalityAnimLazy = 4,
        kPersonalityAnimActive = 5,
        kPersonalityAnimSerious = 6,
        kPersonalityAnimPlayful = 7,
        kPersonalityAnimGrouchy = 8,
        kPersonalityAnimNice = 9
    };

    static const int kThumbnailSize = 32;
    static const int kThumbnailDepth = 8;
    static const int CAS_IDLE_FIDGET_MAX = 100;
    static const int CAS_IDLE_FIDGET_MAX_A = 15;
    static const int CAS_IDLE_FIDGET_MAX_B = 30;
    static const unsigned int s_nCasFemaleSimAnimations[];
    static const unsigned int s_nCasMaleSimAnimations[];

public:
    virtual ~CasSimRenderer();
    virtual void HandleEventChangeFocus(const CasEventChangeFocus& event);
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter& event);
    virtual void HandleEventInitCharacter(const CasEventInitCharacter& event);
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter& event);
    virtual void HandleEventResetCharacterDraw(const CasEventResetCharacterDraw& event);
    virtual void HandleEventSetMorphRegion(const CasEventSetMorphRegion& event);
    CasSimRenderer(int charId, bool bInCAFMode);
    void CharacterModelCached();
    bool AllMorphDataDeallocated();
    void Update(float fDeltaSeconds);
    void Draw(ERC* prc);
    void DrawDebugInfo(void (*pPrint)(float, const char*, ...));
    void processEvents(int animId, int iStartTime, int interval);
    void DoSoundEvents(float fDeltaSeconds);
    ETexture* CreateImage(Sim::eImageModelSetType imageModelSetType,
                          unsigned int nWidth,
                          unsigned int nHeight,
                          unsigned int nDepth,
                          unsigned int nBackgroundTextureID);
    void SetBaseOrient(const EMat4& m);
    void SetProp(EMidLotInstance* pInstance, unsigned int bone);
    void SetFaceImage(ETexture* pFaceImage);
    void DrawFaceImage(ERC* prc);
    void GetBonePos(unsigned int nBoneNumber, EVec3& vPos);
    void SetPositionNum(unsigned int positionNum);
    unsigned int SetNextAnimation(unsigned int animID);
    bool CheckPending();
    void PlayPersonalityAnim(short personalityVal);
    void PlaySitIdleFidget();
    void SetBoneTranslationOffsets(bool b);
    void SetupSimCommon(bool bResetAll);
    void SetupSim();
    bool IsRegularIdleAnim(unsigned int id) const;
    bool IsShirtIdleAnim(unsigned int id) const;
    bool IsShoeIdleAnim(unsigned int id) const;
    bool IsPantIdleAnim(unsigned int id) const;
    bool IsSittingIdleAnim(unsigned int id) const;
    unsigned int SetNextRandomRegularIdle();
    unsigned int SetNextRandomShirtIdle();
    unsigned int SetNextRandomSittingIdle();
    void SelectNextStandingAnimation();
    void UpdateClothingChange();
    bool HasQueuedOperation() const;
    void UpdateQueuedOperation();
    bool StartClothingChange();
    void ProcessDataManagerCommand(unsigned int cmd);
    void ChangeClothingOnOtherThread();
    void FreezeSimAnimations();
    static unsigned int GetNumAnimationsPerGender();
    bool IsChangingClothes() const
    { return m_nFlags[kFlagQueuedOperation] || m_nFlags[kFlagChangingClothes] || m_nFlags[kFlagClothingChangePending]; }
    unsigned int GetPositionNum() const { return m_nPositionNum; }
    void SetCharacterRotation(float rot) { m_fCharRotation = rot; }
    SimModelTSC6* GetSimModel() { return m_pSimModel; }
    void SetUseFidgetAnimations(bool b) { m_nFlags.setFlag(kFlagUseFidgetAnimations, b); }
    bool GetRenderCharacter() const { return m_nFlags[kFlagRenderCharacter]; }
    void SetRenderCharacter(bool b) { m_nFlags.setFlag(kFlagRenderCharacter, b); }

    EAnimController& GetAnimController() { return m_ac; }

    static float CAMERA_DPAD_ROTATION_DELTA;
    static volatile CasSimRenderer* s_changingSim;

private:
    friend class ESimsDataManager;

    EMat4* m_pBaseOrient;
    EAnimController m_ac;
    float m_fAnimInterval;
    int m_iAnimDuration;
    SimModelTSC6* m_pSimModel;
    ERModel* m_pLowResShadowModel;
    EMidLotInstance* m_pCurrentProp;
    unsigned int m_iCurrentPropBone;
    EVec3 m_vPos;
    EVec3 m_vScale;
    unsigned int m_pendingAnimation;
    float m_fBaseRotation;
    float m_fCharRotation;
    ETexture* m_pFaceImage;
    unsigned int m_nPositionNum;
    Sim::eMorphTargetRegion m_morphTargetRegion;
    int m_CharId;
    const unsigned int* m_casSimAnimations;
    unsigned int m_nextIdleId;
    unsigned int m_personalityAnimId;
    CasEventChangeFocus::FocusArea m_currentFocus;
    BitFlags<unsigned int> m_nFlags;
    int m_iQueueCount;
    CasSimRenderer::eSkinChangeState m_SkinChangeStage;
    bool m_bFreezeAnimations;
};

#endif
