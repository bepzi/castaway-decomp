#ifndef COMMON_ENGINE_GRAPHICS_E_ANIMCONTROLLER_H
#define COMMON_ENGINE_GRAPHICS_E_ANIMCONTROLLER_H

#include "common/base/core/e_nodelist.h"
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_quat.h"

#include "common/base/core/e_redblacktree.h"
#include "common/engine/utility/e_rptr.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_ranim.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_array.h"
#include "common/engine/resource/eanimdef.h"
#include "common/engine/graphics/fvec3.h"
#include "common/engine/core/e_engine.h"

class E3DWindow;
struct EACAttributeStates;
enum EACNodeStateFlags
{
    E_ACNS_ANIMATED = 1 << 0,
    E_ACNS_SCALED = 1 << 1,
    E_ACNS_NON_UNIFORM_SCALE = 1 << 2,
    E_ACNS_HIDDEN = 1 << 3,
    E_ACNS_VISIBILITY_OVERRIDE = 1 << 4,
    E_ACNS_LIGHT_COLOR = 1 << 5,
    E_ACNS_LIGHT_INTENSITY = 1 << 6,
    E_ACNS_LIGHT_ATTENUATION = 1 << 7,
    E_ACNS_CAMERA_FOV = 1 << 8
};

struct EACNodeState
{
    EQuat qRot;
    EVec3 vTrans;
    EVec3 vScale;
    FVec3<unsigned short> lightColor;
    unsigned short pad0;
    float lightIntensity;
    float lightAttenuationStart;
    float cameraFOV;
    unsigned int flags;

    void Reset()
    {
        flags = 0;
        qRot.x = qRot.y = qRot.z = 0.0f;
        qRot.w = 1.0f;
        vTrans = EVec3(0.0f);
        vScale = EVec3(1.0f);
        lightColor.SetAll(1.0f);
        lightIntensity = 1.0f;
        lightAttenuationStart = 10.0f;
        cameraFOV = 0.0f;
    }
#if defined(EA_PLATFORM_PS2)
    EACNodeState& operator=(const EACNodeState& s)
    {
        __asm__ __volatile__(
            "lq $8, 0(%1)\n\t"
            "lq $9, 16(%1)\n\t"
            "lq $10, 32(%1)\n\t"
            "lq $11, 48(%1)\n\t"
            "sq $8, 0(%0)\n\t"
            "sq $9, 16(%0)\n\t"
            "sq $10, 32(%0)\n\t"
            "sq $11, 48(%0)"
            :
            : "r"(this), "r"(&s)
            : "$8", "$9", "$10", "$11", "memory");
        return *this;
    }
#endif
};
class EACTrack;
struct EACEventRange
{
    EACTrack* pTrack;
    float a;
    float b;
};
struct EACTrackMorphWeightChannelStreams;
struct EACTrackNodeStreams;
struct EAnimDef;
class EAnimNodeDataPos;
class EBound3;
class EBoundSphere;
class EMat4;
class ERAnim;
class ERC;
class ERCharacter;
class ERModel;
class EVec3;
class ScalarDecomp;
class TArrayDefaultAllocator;

enum eAnimMirrorAxis
{
    E_AC_X_AXIS = 0,
    E_AC_Y_AXIS = 1,
    E_AC_Z_AXIS = 2
};

enum eAnimatedObjectType
{
    E_AC_SIM_TYPE = 0,
    E_AC_OBJECT_TYPE = 1,
    E_AC_CAMERA_TYPE = 2,
    E_AC_CAS_TYPE = 3,
    E_AC_HOUSE_SELECT_MAP_TYPE = 4,
    E_AC_SINGLE_ANIM_TYPE = 5,
    E_AC_OBJECT_WITH_OVERLAY_TYPE = 6
};

enum
{
    kOutgoingIndexShift = 30
};

enum eTrackFlags
{
    E_AC_NO_TRACK = 0,
    E_AC_IDLE_TRACK = 1 << 0,
    E_AC_WALK_TRACK = 1 << 1,
    E_AC_STANDING_START_SHUFFLE_TRACK = 1 << 2,
    E_AC_MOVING_START_SHUFFLE_TRACK = 1 << 3,
    E_AC_SKILL_TRACK = 1 << 4,
    E_AC_SKILL_IDLE_TRACK = 1 << 5,
    E_AC_SIDESTEP_TRACK = 1 << 6,
    E_AC_FULL_BODY_AWARENESS_TRACK = 1 << 7,
    E_AC_IDLE_OVERLAY_TRACK = 1 << 8,
    E_AC_PASSIVE_INFLUENCE_TRACK = 1 << 9,
    E_AC_AWARENESS_ANIM_TRACK = 1 << 10,
    E_AC_CARRY_TRACK = 1 << 11,
    E_AC_AUTO_CARRY_TRACK = 1 << 12,
    E_AC_HAPPY_SAD_TRACK = 1 << 13,
    E_AC_AWARENESS_PROCEDURAL_TRACK = 1 << 14,
    E_AC_FX_TRACK = 1 << 15,
    E_AC_MOVE_CURVE_TRACK = 1 << 16,
    E_AC_MAIN_TRACK = 1 << 17,
    E_AC_TRACK_NEWLY_STARTED = 1 << 18,
    E_AC_OUTGOING_TRACK = 1 << 19,
    E_AC_MIRROR_IMMEDIATE = 1 << 25,
    E_AC_STATIC_BLEND_TRACK = 1 << 26,
    E_AC_BACKWARDS_TRACK = 1 << 27,
    E_AC_SUSPENDED_TRACK = 1 << 28,
    E_AC_IS_MIRRORED = 1 << 29,
    E_AC_GENERIC_IDLE_TRACK = E_AC_IDLE_TRACK,
    E_AC_GENERIC_OVERLAY_TRACK = E_AC_IDLE_OVERLAY_TRACK,
    E_AC_GENERIC_PROCEDURAL_OVERLAY_TRACK = E_AC_IDLE_OVERLAY_TRACK,
    E_AC_IS_SKILL_TRACK = E_AC_SKILL_TRACK | E_AC_SKILL_IDLE_TRACK,
    E_AC_IS_IDLE_TRACK = E_AC_IDLE_TRACK | E_AC_SKILL_IDLE_TRACK,
    E_AC_NON_SKILL_TRACKS = E_AC_IDLE_TRACK | E_AC_WALK_TRACK | E_AC_STANDING_START_SHUFFLE_TRACK |
        E_AC_MOVING_START_SHUFFLE_TRACK,
    E_AC_RUNS_ON_MAIN_TRACK = E_AC_MAIN_TRACK | E_AC_NON_SKILL_TRACKS | E_AC_IS_SKILL_TRACK | E_AC_SIDESTEP_TRACK |
        E_AC_FULL_BODY_AWARENESS_TRACK,
    E_AC_SHUFFLE_TRACK = E_AC_STANDING_START_SHUFFLE_TRACK | E_AC_MOVING_START_SHUFFLE_TRACK,
    E_AC_OUTGOING_INDEX_MASK = 3 << kOutgoingIndexShift
};

enum EACOverlayTrackIndex
{
    E_AC_IDLE_OVERLAY_INDEX = 0,
    E_AC_PASSIVE_INFLUENCE_INDEX = 1,
    E_AC_AWARENESS_ANIM_INDEX = 2,
    E_AC_CARRY_INDEX = 3,
    E_AC_AUTO_CARRY_INDEX = 4,
    E_AC_HAPPY_SAD_INDEX = 5,
    E_AC_AWARENESS_PROCEDURAL_INDEX = 6,
    E_AC_FX_INDEX = 7,
    E_AC_MOVE_CURVE_INDEX = 8
};

static const int kNumOverlayTracks = E_AC_MOVE_CURVE_INDEX + 1;
static const float kBlendSmoothThreshold = 0.01f;

enum EACBlendType
{
    E_AC_BLEND_DEFAULT = -1,
    E_AC_BLEND_ANIM_DEF = 3,
    E_AC_BLEND_EXTERNAL = 4,
    E_AC_BLEND_STATIC = 5
};

struct EACAttributeStates
{
    static const int kNumMorphWeights = 24;

    EACAttributeStates()
    {
        m_nodeStates = NULL;
        m_usingMorphWeights = false;
        m_morphWeightStates = NULL;
    }

    EACNodeState* m_nodeStates;
    bool m_usingMorphWeights;
    float* m_morphWeightStates;
};

enum eAnimControllerFlags
{
    E_AC_PLAYER_CONTROL = 1 << 0,
    E_AC_ENABLED = 1 << 1,
    E_AC_BONE_TRANSLATION_ENABLED = 1 << 2
};

class EAnimController
{
public:
    static const int kNumPreAllocatedNodes = 2;

public:
    EACTrack* GetFirstOutgoingTrack();
    bool ExecutingTrackIsLooping();
    unsigned int ExecutingFlags();
    EACTrack* GetExecutingTrack();

    void Compute(const EMat4& mOrient);
    int GetNodeCount();
    void SetModelScaler(float scaler) { m_modelScaler = scaler; }
    float GetModelScaler() { return m_modelScaler; }
    unsigned int GetNumOutgoingTracks() { return m_numOutgoingTracks; }
    void SetUpdateMatrixesAtAll(bool b) { m_bDoUpdate = b; }
    EMat4* GetNodeMatrices() { return m_mNodes; }
    EACNodeState* GetNodeStates() { return m_currentFrameAttributeStates.m_nodeStates; }
    bool IsEnabled() const { return (m_flags & E_AC_ENABLED) != 0; }
    bool AnyNodesHidden() const { return (m_nAccumNodeStateFlags & E_ACNS_HIDDEN) != 0; }
    void SetPostComputeCallback(void (*pfn)(unsigned int, const EMat4&, ERCharacter*, EMat4*), unsigned int userParam)
    {
        m_pfnPostComputeCallback = pfn;
        m_postComputeUserParam = userParam;
    }
    bool OutgoingBlendingInProcess();
    unsigned int GetCharacterId() { return m_pRCharacter.Ptr() ? m_pRCharacter->GetResId() : 0; }
    void SetPlayerControl(bool b)
    {
        if (b)
        {
            m_flags |= E_AC_PLAYER_CONTROL;
        }
        else
        {
            m_flags &= ~E_AC_PLAYER_CONTROL;
        }
    }
    // POTENTIAL RETAIL BUG: | for &, so every animation controller reports player control
    bool GetPlayerControl()
    {
        if (m_flags | E_AC_PLAYER_CONTROL)
        {
            return true;
        }
        return false;
    }
    void AddMirrorBonePair(unsigned int a, unsigned int b) { m_mirrorBoneMap.Insert(a, b, false); }
    void SetMirrorAxis(eAnimMirrorAxis axis) { m_mirrorAxis = axis; }
    void SetRootTransBone(int bone) { m_RootTransBone = bone; }
    void SetRootRotBone(int bone) { m_RootRotBone = bone; }
    void RemoveTranslatableBones()
    {
        m_boneConstantDeltaTransMap.RemoveAll();
        m_boneMorphDeltaTransMap.RemoveAll();
    }
    void SetGlobalSpeed(float speed) { m_globalSpeed = speed; }
    float GetGlobalSpeed() const { return m_globalSpeed; }
    void ClearLastComputeFrame() { m_lastComputeFrame = m_lastInverseFrame = -1; }
    void SetDrawOverrideFlag(bool b) { m_drawOverride = b; }
    EAnimController();
    ~EAnimController();
    void Deallocate();
    void DeallocateNodes();
    void Init(unsigned int characterId, eAnimatedObjectType animatedType, unsigned int flags);
    void Shutdown();
    eTrackFlags GetNonMainTrackFlagFromIndex(int index);
    bool IsTrackValid(eTrackFlags flags);
    void SuspendTrack(EACTrack* pTrack);
    void SuspendTrack(eTrackFlags flags);
    void ResumeTrack(eTrackFlags flags);
    static void CalcOrientMatrix(const EVec3& vPosIn, const EVec3& vRotIn, const EVec3& vScaleIn, EMat4& mOrientOut);
    void Update(EVec3* pvPosInOut, EVec3* pvRotInOut, EVec3 vScaleIn);
    void ProcessEvents(TNodeList<EACEventRange*>& eventRanges, bool addToRunList);
    void UpdateTrack(EACTrack* pTrack, EVec3& vAccumPos, EVec3& vAccumRot, TNodeList<EACEventRange*>& eventRanges);
    float GetSlavePos(EACTrack* pTrack, EACTrack* pMasterTrack);
    float GetSlavePos(eTrackFlags trackFlags, eTrackFlags masterTrackFlags);
    void Compute(const EMat4& mOrient, int frame);
    void CalcTightBoundBox(const EMat4& mOrient, EBound3& bOut, bool* includeNodes);
    void CalcTightBoundSphere(const EMat4& mOrient, EBoundSphere& sphereOut);
    void ClearMorphWeights();
    void AnimateSpecial(ERAnim* pAnim,
                        float pos,
                        EACTrackNodeStreams* pNodeStreams,
                        EACNodeState* pNodeState,
                        EAnimNodeDataPos* pNodeDataPos,
                        EACNodeState& newNodeState);
    void BlendTrackAttributes(EACTrack* pTrack,
                              const EACAttributeStates& srcAttributeStates,
                              EACAttributeStates& destAttributeStates);
    void Animate(EACTrack* pTrack, EACAttributeStates& destAttributes);
    void AnimateMorphChannels(EACTrack* pTrack, EACAttributeStates& destAttributes);
    static void Blend(float u, EACNodeState& curState, const EACNodeState& newState);
    static void Layer(float u, EACNodeState& curState, const EACNodeState& newState);
    void ComputeNonUniformScaleMatrices(const EMat4& mOrient);
    bool RunTimeBoneTranslation(EMat4& mLocal, int boneIdx, bool initMatrix);
    void ComputeUniformScaleMatrices(const EMat4& mOrient);
    void ScaleNodeMatrices(float scale);
    void ComputeMatrices(const EMat4& mOrient);
    void RecalcNodeMatrix(int nIndex);
    void CopyNodeMatrices(EMat4* pmNodesOut);
    void AllocNodeMatrices();
    void AllocInvNodeMatrices();
    void CalcBoundBox(const EMat4& mOrient, EBound3& bOut);
    void StopAllTracks();
    void DeactivateTrack(EACTrack* pTrack);
    void RemoveTrackFromOutgoingList(EACTrack* pTrack);
    void AddTrackToOutgoingList(EACTrack* pTrack);
    EACTrack* GetFreeMainTrack();
    void BlendOutMainTrack(EACTrack* pTrack, unsigned int animId, int blendType, float blendDuration);
    void CreateStreams(EACTrack* pTrack);
    void DestroyStreams(EACTrack* pTrack);
    void StopTrack(eTrackFlags trackFlags);
    void StopSlaveTracks(eTrackFlags trackFlags);
    unsigned int GetTrackAnimId(eTrackFlags trackFlags);
    EACTrack* SetStaticBlendTrack(eTrackFlags trackFlags,
                                  unsigned int animId,
                                  int blendType,
                                  float intensity,
                                  float blendDuration,
                                  EACTrack* pMasterTrack);
    void StartTrackBlend(EACTrack* pTrack, float target, unsigned int animId, int blendType, float blendDuration);
    EACTrack* SetTrackAnim(eTrackFlags trackFlags,
                           unsigned int animId,
                           int blendType,
                           float blendDuration,
                           EACTrack** ppOutgoingTrack);
    EACTrack* SetTrackAnim(eTrackFlags trackFlags, const char* name);
    void SetTrackIntensity(eTrackFlags trackFlags, float intensity);
    void SetTrackIntensity(EACTrack* pTrack, float intensity, bool setBlend);
    void SetTrackTargetIntensity(eTrackFlags trackFlags, float intensity);
    float GetTrackIntensity(eTrackFlags trackFlags);
    float GetTrackSpeed(eTrackFlags trackFlags);
    void BlendAllOutgoingTracks(float intensity, float duration, bool includeExternal);
    void SetTrackBlend(EACTrack* pTrack, float blend);
    void SetTrackBlendSmooth(EACTrack* pTrack, float target, float speed, float threshold);
    void SetTrackBlendSmooth(eTrackFlags trackFlags, float target, float speed, float threshold);
    void SetTrackBlendHermite(EACTrack* pTrack, float target);
    void SetTrackBlendHermite(eTrackFlags trackFlags, float target);
    void SetTrackBlendHermite(EACTrack* pTrack, float target, float duration, float m1, float m2);
    void SetTrackBlendHermite(eTrackFlags trackFlags, float target, float duration, float m1, float m2);
    void BlendTrackIntensity(EACTrack* pTrack);
    void SetTrackPhaseLock(EACTrack* pTrackToBeLocked, EACTrack* pMasterTrack, float offset);
    void SetProceduralTrack(
        eTrackFlags trackFlags,
        void (*pfnUpdateCallback)(unsigned int, EACTrack*, ERCharacter*, EVec3&, EVec3&),
        void (*pfnComputeCallback)(unsigned int, EACTrack*, const EMat4&, ERCharacter*, EACNodeState*),
        unsigned int userParam);
    void RestartTrack(eTrackFlags trackFlags);
    void SetTrackTime(eTrackFlags trackFlags, float time);
    void SetTrackFrame(eTrackFlags trackFlags, float frame, bool setFrame);
    void SetTrackBlendFactors(EACTrack* pTrack, float* pFactors);
    void SetTrackBlendFactors(eTrackFlags trackFlags, float* pFactors);
    int GetTrackFrameCount(eTrackFlags trackFlags);
    float GetTrackFrame(eTrackFlags trackFlags);
    float GetTrackPos(eTrackFlags trackFlags);
    float GetTrackPos(EACTrack* pTrack);
    void SetTrackPos(EACTrack* pTrack, float pos, bool setFrame);
    void SetTrackPos(eTrackFlags trackFlags, float pos, bool setFrame);
    bool IsTrackAnimComplete(eTrackFlags trackFlags);
    float GetTrackLength(eTrackFlags trackFlags);
    EAnimDef* GetTrackAnimDef(eTrackFlags trackFlags);
    void SetTrackSpeed(EACTrack* pTrack, float speed);
    void SetTrackSpeed(eTrackFlags trackFlags, float speed);
    void SetAllTrackSpeed(float speed);
    unsigned int VisibilityTest(const EMat4& mOrient, E3DWindow* pWin);
    unsigned int VisibilityTestNoCompute(const EBoundSphere& sphere, E3DWindow* pWin);
    void CalcVisibilitySphere(const EMat4& mOrient, EBoundSphere& sphereOut);
    EVec3 GetAnimRootNodeTrans(EACTrack* pTrack);
    void Draw(ERC* prc, ERModel* pRModel, const EMat4& mOrient);
    void SetVertexMorphWeights(ERC* prc) const;
    EVec3 CalcNodePos(int nIndex);
    EQuat CalcNodeRot(int nIndex);
    EMat4& GetNodeMatrix(int nIndex);
    unsigned int GetNodeChildrenSize(unsigned int nIndex);
    unsigned int GetNodeChildNodeIdx(unsigned int nIndex, unsigned int nChild);
    int GetNodeParentIdx(unsigned int nIndex);
    void CalcNodeBindPoseInv(int nIndex, EMat4& mOrientOut);
    void CalcNodeBindPose(int nIndex, EMat4& mOrientOut);
    void GetUnscaledNodeMatrix(int nIndex, EMat4& mNodeOut);
    void CalcNodeOrient(int nIndex, EMat4& mOrientOut);
    void SetNodeVisibility(int nIndex, bool visible);
    void ClearNodeVisibility(int nIndex);
    void SetTrackActive(EACTrack* pTrack, bool active);
    void Enable(bool enable, const EMat4& mOrient);
    void SetTrackActive(eTrackFlags trackFlags, bool active);
    void GetTrackInfo(EACTrack* pTrack, unsigned int& animId, float& pos);
    void SetTrackScale(eTrackFlags trackFlags, float scale);
    void SetTrackScale(EACTrack* pTrack, float scale);
    float GetTrackScale(EACTrack* pTrack);
    void MirrorBones(EACNodeState* pNodeStates);
    void UnsetAllTrackCleanup(unsigned int flags);
    void SetTrackCleanup(EACTrack* pTrack,
                         void (*pfn)(unsigned int, unsigned int),
                         unsigned int param,
                         unsigned int flags);
    bool IsMirrorNeeded();
    void AddBoneConstantTranslations(unsigned int boneId, EVec3* pTrans);
    void AddBoneMorphTranslations(unsigned int boneId, EVec3* pTrans);
    void UpdateEnableBoneTranslationFlag();
    void AvoidInitialization(int nTrackIdx, EACTrack* pTrack);
    void FindAndBlendStaticallyBlendedTracks(EACTrack* pTrack);
    bool AnimateTrack(EACTrack* pTrack, EACAttributeStates& attributeStates, const EMat4* pOrient);
    void CompactOutgoingTracks();
    void ComputeBlendOutgoingTracks(EACAttributeStates& srcTrackAttributes, EACTrack*& pSrcTrack);
    EACTrack* GetFirstTrack(int& firstTrackId);
    inline int FindFirstTrackIndex();
    void BlendAllOverlayTracks(EACAttributeStates& srcAttributeStates, const EMat4& mOrient);
    bool IsComputeNeeded(int& firstActiveTrack, int frame);
    void UpdateMirrorForTrack(eTrackFlags trackFlags, bool mirror);
    void UpdateTrackPhaseLockOffset(eTrackFlags trackFlags, float offset);
    void IgnoreComputeThisFrame();
    void ForceCompute(const EMat4& mOrient);
    int GetTrackIndex(eTrackFlags flags);
    EACTrack* GetTrack(eTrackFlags flags);

    friend class ISimsObjectModel;
    friend class SAnimator2;
    friend class AwarenessManager;

protected:
    unsigned int m_flags;
    unsigned int m_nAccumNodeStateFlags;
    int m_executingTrack;
    EACAttributeStates m_currentFrameAttributeStates;
    EMat4* m_mNodes;
    EMat4* m_mInvNodes;
    EMat4* m_mDisabledNodes;
    EMat4* m_mPreAllocatedNodes[kNumPreAllocatedNodes];
    TRPtr<ERCharacter> m_pRCharacter;
    int m_lastUpdateFrame;
    int m_lastAllocFrame;
    int m_lastComputeFrame;
    int m_lastInverseFrame;
    int m_numMainTracks;
    int m_numBlendTracks;
    int m_numAllTracks;
    EACTrack* m_pTracks;
    TNodeList<EACEventRange*> m_eventsToRun;
    float m_globalSpeed;
    float m_modelScaler;
    bool m_nonUniformScale;
    bool m_bDoUpdate;
    void (*m_pfnPostComputeCallback)(unsigned int, const EMat4&, ERCharacter*, EMat4*);
    unsigned int m_postComputeUserParam;
    unsigned int m_numOutgoingTracks;
    char* m_outgoingOrder;
    bool m_drawOverride;
    TRedBlackTree<unsigned int, unsigned int> m_mirrorBoneMap;
    eAnimMirrorAxis m_mirrorAxis;
    TRedBlackTree<unsigned int, EVec3*> m_boneConstantDeltaTransMap;
    TRedBlackTree<unsigned int, EVec3*> m_boneMorphDeltaTransMap;
    int m_RootTransBone;
    int m_RootRotBone;
};

class EACTrack
{
public:
    void operator delete(void* p) { MainHeap()->Free(p); }
    EACTrack();
    float GetScale() const { return scale; }

    EAnimDef animDef;
    void (*pfnUpdateCallback)(unsigned int, EACTrack*, ERCharacter*, EVec3&, EVec3&);
    void (*pfnComputeCallback)(unsigned int, EACTrack*, const EMat4&, ERCharacter*, EACNodeState*);
    void (*pfnCleanupCallback)(unsigned int, unsigned int);
    unsigned int userParam;
    unsigned int flags;
    unsigned int cleanupParam;
    unsigned int cleanupFlags;
    int id;
    int lastSetPosFrame;
    float time;
    float pos;
    float lastPos;
    float lastEventPos;
    float speed;
    float intensity;
    float blendSpeed;
    float blendThreshold;
    float blendU;
    float blendStart;
    float blendTarget;
    float blendDuration;
    float blendM1;
    float blendM2;
    int phaseLockMaster;
    float phaseLockOffset;
    TRPtr<ERAnim> pRAnim;
    EVec3 vInitialRootTrans;
    TRedBlackTree<int, EACTrack*> slaveTracks;
    EACTrackNodeStreams* nodeStreams;
    TArray<EACTrackMorphWeightChannelStreams, TArrayDefaultAllocator> morphWeightStreams;
    float* blendFactors;
    unsigned char blendType;
    bool animComplete;
    bool active;
    unsigned int animID;
    float scale;
};

struct EACTrackMorphWeightChannelStreams
{ ScalarDecomp* pMorphWeightDecomp; };

inline bool EAnimController::ExecutingTrackIsLooping()
{ return m_executingTrack != -1 && m_pTracks[m_executingTrack].animDef.endAction == E_ANIMDEF_END_LOOP; }

inline void EAnimController::Compute(const EMat4& mOrient) { Compute(mOrient, _framecount); }

inline unsigned int EAnimController::ExecutingFlags()
{
    if (m_executingTrack != -1)
    {
        return m_pTracks[m_executingTrack].flags;
    }
    return E_AC_NO_TRACK;
}

inline int EAnimController::GetTrackIndex(eTrackFlags flags)
{
    int idx = -1;
    if (flags & E_AC_RUNS_ON_MAIN_TRACK)
    {
        if (ExecutingFlags() & flags)
        {
            idx = m_executingTrack;
        }
    }
    else
    {
        switch (flags)
        {
            case E_AC_IDLE_OVERLAY_TRACK:
                idx = m_numMainTracks + E_AC_IDLE_OVERLAY_INDEX;
                break;
            case E_AC_PASSIVE_INFLUENCE_TRACK:
                idx = m_numMainTracks + E_AC_PASSIVE_INFLUENCE_INDEX;
                break;
            case E_AC_AWARENESS_ANIM_TRACK:
                idx = m_numMainTracks + E_AC_AWARENESS_ANIM_INDEX;
                break;
            case E_AC_CARRY_TRACK:
                idx = m_numMainTracks + E_AC_CARRY_INDEX;
                break;
            case E_AC_AUTO_CARRY_TRACK:
                idx = m_numMainTracks + E_AC_AUTO_CARRY_INDEX;
                break;
            case E_AC_HAPPY_SAD_TRACK:
                idx = m_numMainTracks + E_AC_HAPPY_SAD_INDEX;
                break;
            case E_AC_AWARENESS_PROCEDURAL_TRACK:
                idx = m_numMainTracks + E_AC_AWARENESS_PROCEDURAL_INDEX;
                break;
            case E_AC_FX_TRACK:
                idx = m_numMainTracks + E_AC_FX_INDEX;
                break;
            case E_AC_MOVE_CURVE_TRACK:
                idx = m_numMainTracks + E_AC_MOVE_CURVE_INDEX;
                break;
            default:
                idx = -1;
                break;
        }
    }
    return idx;
}

inline EACTrack* EAnimController::GetTrack(eTrackFlags flags)
{
    int idx;
    if (flags & E_AC_RUNS_ON_MAIN_TRACK)
    {
        if (ExecutingFlags() & flags)
        {
            return &m_pTracks[m_executingTrack];
        }
    }
    else
    {
        switch (flags)
        {
            case E_AC_IDLE_OVERLAY_TRACK:
                idx = m_numMainTracks + E_AC_IDLE_OVERLAY_INDEX;
                break;
            case E_AC_PASSIVE_INFLUENCE_TRACK:
                idx = m_numMainTracks + E_AC_PASSIVE_INFLUENCE_INDEX;
                break;
            case E_AC_AWARENESS_ANIM_TRACK:
                idx = m_numMainTracks + E_AC_AWARENESS_ANIM_INDEX;
                break;
            case E_AC_CARRY_TRACK:
                idx = m_numMainTracks + E_AC_CARRY_INDEX;
                break;
            case E_AC_AUTO_CARRY_TRACK:
                idx = m_numMainTracks + E_AC_AUTO_CARRY_INDEX;
                break;
            case E_AC_HAPPY_SAD_TRACK:
                idx = m_numMainTracks + E_AC_HAPPY_SAD_INDEX;
                break;
            case E_AC_AWARENESS_PROCEDURAL_TRACK:
                idx = m_numMainTracks + E_AC_AWARENESS_PROCEDURAL_INDEX;
                break;
            case E_AC_FX_TRACK:
                idx = m_numMainTracks + E_AC_FX_INDEX;
                break;
            case E_AC_MOVE_CURVE_TRACK:
                idx = m_numMainTracks + E_AC_MOVE_CURVE_INDEX;
                break;
            default:
                idx = -1;
                break;
        }
        if (idx != -1)
        {
            return &m_pTracks[idx];
        }
    }
    return NULL;
}

extern float kEACDefaultBlendTime;

inline EACTrack* EAnimController::GetExecutingTrack()
{ return m_executingTrack >= 0 ? &m_pTracks[m_executingTrack] : NULL; }

inline EACTrack* EAnimController::GetFirstOutgoingTrack()
{ return m_outgoingOrder[0] != -1 ? &m_pTracks[m_outgoingOrder[0]] : NULL; }

inline int EAnimController::GetNodeCount()
{
    if (m_pRCharacter.Ptr())
    {
        return m_pRCharacter->m_nodes.GetSize();
    }
    return 0;
}

inline bool EAnimController::OutgoingBlendingInProcess()
{
    for (int i = 0; i <= m_numMainTracks - 1; i++)
    {
        if (m_pTracks[i].active == true && (m_pTracks[i].flags & E_AC_OUTGOING_TRACK) && m_pTracks[i].intensity > 0.0f)
        {
            return true;
        }
    }
    return false;
}

#endif
