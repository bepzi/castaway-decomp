#ifndef TARGET_GAME_ANIMATION_IK_IK_DATA_H
#define TARGET_GAME_ANIMATION_IK_IK_DATA_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

class EAnimController;
class EMat4;
class EQuat;
class EVec3;

static const float kTargetReachedDistSq = 0.00001f;

class IKData
{
public:
    enum eIKBoneIndices
    {
        kRootBone = 0,
        kMidBone = 1,
        kEndBone = 2,

        kTotalBones
    };

public:
    virtual void ComputeIK(EAnimController* pAC, EMat4&);
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    bool IsIKEnabled() const { return m_IKEnabled; }
    void SetTargetLockPos(EMat4& m)
    {
        m_lockBone = m;
        m_IKValueStored = true;
    }
    EVec3& GetTargetLockPos() { return m_lockBone[3]; }
    bool IsTargetPosUpdateNeeded() { return m_IKEnabled && !m_IKValueStored; }
    void SetAnimationResID(unsigned int id) { m_AnimationResId = id; }
    unsigned int GetAnimationResID() const { return m_AnimationResId; }
    bool IsLeg() { return !m_bIsArm; }
    bool IsArm() { return m_bIsArm; }
    void SetIsArm(bool bIsArm) { m_bIsArm = bIsArm; }
    bool IsLeft() { return m_bIsLeft; }
    void SetIsLeft(bool bIsLeft) { m_bIsLeft = bIsLeft; }
    virtual void AdjustTargetHeight(EVec3& target, float height) { target.z += height; }
    virtual void SetTargetAngle(float targetAngle) { m_targetAngle = targetAngle; }
    virtual void ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ);
    IKData();
    void Init(unsigned int rootBoneIdx, unsigned int midBoneIdx, unsigned int endBoneIdx);
    unsigned int GetIKBoneIdx(IKData::eIKBoneIndices idx) const;
    void SetEnableIK(bool enable);
    void SetOriginalBonesPosOrient(EAnimController* pAC);
    void ComputeBoneInfo(EAnimController* pAC);
    void ComputeParentOrient(EAnimController* pAC, EMat4& parentOrient, EMat4& parentOrientInv);
    void PreRotateMatrixWithQuatNoTrans(EMat4& mat, EQuat& quat);
    void UpdateBoneInAnimController(EAnimController* pAC, unsigned int boneIdx, EMat4& updMat, EMat4& bindPoseInv);
    void UpdateChildBones(EAnimController* pAC, unsigned int boneIdx, EMat4& newMat, EMat4& boneOrientInv, EMat4&);
    float GetMidBoneAngle();

protected:
    EMat4 m_lockBone;
    EMat4 m_boneOrient[kTotalBones];
    EMat4 m_bindPose[kTotalBones];
    EMat4 m_bindPoseInv[kTotalBones];
    unsigned int m_boneIdx[kTotalBones];
    float m_boneLength[kTotalBones - 1];
    float m_originalBindPoseAngle;
    float m_targetAngle;
    EVec3 m_originalMidPosInRoot;
    bool m_bIsBoneInfoCached;
    unsigned int m_AnimationResId;
    bool m_IKEnabled;
    bool m_IKValueStored;
    bool m_bIsArm;
    bool m_bIsLeft;
};

#endif
