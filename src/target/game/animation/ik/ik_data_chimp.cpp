#include "target/game/animation/chimp_animator.h"
#include "target/game/animation/boar_animator.h"
#include "target/game/animation/ik/ik_data_boar.h"

#include "target/game/animation/ik/ik_data_chimp.h"

void IKDataChimp::ComputeIK(EAnimController* pAC, EMat4& p1) { IKData::ComputeIK(pAC, p1); }

void IKDataChimp::ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ)
{
    EMat4 parentOrient;
    EMat4 parentOrientInv;
    ComputeParentOrient(pAC, parentOrient, parentOrientInv);

    EMat4 localRoot = m_boneOrient[kRootBone] * parentOrientInv;
    PreRotateMatrixWithQuatNoTrans(localRoot, rootQ);
    EMat4 newRoot = localRoot * parentOrient;
    UpdateBoneInAnimController(pAC, m_boneIdx[kRootBone], newRoot, m_bindPoseInv[kRootBone]);

    EMat4 localMidBone = m_bindPose[kMidBone] * m_bindPoseInv[kRootBone];
    EMat4 rootMatInv;
    rootMatInv.Invert(m_boneOrient[kRootBone]);
    EMat4 localCurMidBone = m_boneOrient[kMidBone] * rootMatInv;

    EVec3 midEuler = localCurMidBone.ToEulerXYZ();
    midEuler *= 1.0f;
    EVec3 bindPoseEuler = localMidBone.ToEulerXYZ();

    PreRotateMatrixWithQuatNoTrans(localMidBone, midQ);
    bindPoseEuler = localMidBone.ToEulerXYZ();
    EMat4 newMid = localMidBone * newRoot;
    UpdateBoneInAnimController(pAC, m_boneIdx[kMidBone], newMid, m_bindPoseInv[kMidBone]);

    EMat4 midOrientInv;
    midOrientInv.Invert(m_boneOrient[kMidBone]);
    EMat4 newEnd(m_lockBone);
    UpdateBoneInAnimController(pAC, m_boneIdx[kEndBone], newEnd, m_bindPoseInv[kEndBone]);

    EMat4 endOrientInv;
    endOrientInv.Invert(m_boneOrient[kEndBone]);
    UpdateChildBones(pAC, m_boneIdx[kEndBone], newEnd, endOrientInv, m_bindPoseInv[kEndBone]);
}
