#include "target/game/animation/ik/ik_data_boar.h"
#include "common/base/e_standard_macros.h"

void IKDataBoar::ComputeIK(EAnimController* pAC, EMat4&)
{
    if (_globals.Cheats.m_enableIK)
    {
        EVec3 targetFromRoot = m_boneOrient[kRootBone][3] - m_lockBone[3];
        if (!(targetFromRoot.Mag() > m_boneLength[0] + m_boneLength[1]))
        {
            EVec3 targetDiff = m_boneOrient[kEndBone][3] - m_lockBone[3];
            if (!(targetDiff.MagSq() < 0.00001f))
            {
                EMat4 rootMatInv;
                rootMatInv.Invert(m_boneOrient[kRootBone]);
                EVec3 targetInRootSpace = m_lockBone[3] * rootMatInv;
                float rootToMidLengthSq = m_boneLength[0] * m_boneLength[0];
                float midToEndLengthSq = m_boneLength[1] * m_boneLength[1];
                float rootToTargetLength = targetInRootSpace.Mag();
                float boneAngle = acosf(((rootToMidLengthSq + midToEndLengthSq) - targetFromRoot.MagSq()) /
                                        (2.0f * m_boneLength[0] * m_boneLength[1]));
                float midBoneRotation = PI - boneAngle;
                midBoneRotation = m_originalBindPoseAngle - midBoneRotation;
                float r2m_r2e = asinf((m_boneLength[1] * sinf(boneAngle)) / rootToTargetLength);
                float signValue = m_bIsArm ? -1.0f : 1.0f;
                r2m_r2e *= signValue;
                midBoneRotation *= signValue;
                float angleX = asinf(targetInRootSpace.y / rootToTargetLength);
                float angleY = atanf(targetInRootSpace.x / -targetInRootSpace.z);
                float originalAngleX = atanf(m_originalMidPosInRoot.y / -m_originalMidPosInRoot.z);
                float deltaRootRotX = (r2m_r2e + angleX) - originalAngleX;
                float originalAngleY = atanf(m_originalMidPosInRoot.x / -m_originalMidPosInRoot.z);
                float deltaRootRotY = angleY - originalAngleY;
                EQuat rootQ(deltaRootRotX, deltaRootRotY, 0.0f);
                EQuat midQ(midBoneRotation, 0.0f, 0.0f);
                ComputeIKBoneOrient(pAC, rootQ, midQ);
            }
        }
    }
}

void IKDataBoar::ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ)
{
    EMat4 parentOrient;
    EMat4 parentOrientInv;
    ComputeParentOrient(pAC, parentOrient, parentOrientInv);
    EMat4 localRoot = m_boneOrient[kRootBone] * parentOrientInv;
    PreRotateMatrixWithQuatNoTrans(localRoot, rootQ);
    EMat4 newRoot = localRoot * parentOrient;
    UpdateBoneInAnimController(pAC, m_boneIdx[kRootBone], newRoot, m_bindPoseInv[kRootBone]);
    EMat4 localMidBone = m_bindPose[kMidBone] * m_bindPoseInv[kRootBone];
    PreRotateMatrixWithQuatNoTrans(localMidBone, midQ);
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
