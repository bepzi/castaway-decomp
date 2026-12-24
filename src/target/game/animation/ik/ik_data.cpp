#include "target/game/animation/ik/ik_data.h"
#include "common/base/e_standard_macros.h"

IKData::IKData() : m_originalBindPoseAngle(0.0f), m_targetAngle(0.0f), m_originalMidPosInRoot(0.0f)
{
    m_bIsBoneInfoCached = false;
    m_AnimationResId = 0;
    m_IKEnabled = false;
    m_IKValueStored = false;
    m_bIsArm = false;
    m_bIsLeft = false;
    m_lockBone.Id();
    m_boneIdx[kRootBone] = 0;
    m_boneIdx[kMidBone] = 0;
    m_boneIdx[kEndBone] = 0;
}

void IKData::Init(unsigned int rootBoneIdx, unsigned int midBoneIdx, unsigned int endBoneIdx)
{
    m_boneIdx[kRootBone] = rootBoneIdx;
    m_boneIdx[kMidBone] = midBoneIdx;
    m_boneIdx[kEndBone] = endBoneIdx;
}

unsigned int IKData::GetIKBoneIdx(IKData::eIKBoneIndices idx) const
{
    if (idx < kTotalBones)
    {
        return m_boneIdx[idx];
    }
    return 0;
}

void IKData::SetEnableIK(bool enable)
{
    m_IKEnabled = enable;
    if (!enable)
    {
        m_IKValueStored = enable;
    }
}

void IKData::SetOriginalBonesPosOrient(EAnimController* pAC)
{
    for (unsigned int i = 0; i < kTotalBones; i++)
    {
        pAC->CalcNodeOrient(m_boneIdx[i], m_boneOrient[i]);
    }
    ComputeBoneInfo(pAC);
}

void IKData::ComputeBoneInfo(EAnimController* pAC)
{
    if (m_bIsBoneInfoCached)
    {
        return;
    }

    EMat4 rootBindPose;
    EMat4 midBindPose;
    EMat4 endBindPose;
    pAC->CalcNodeBindPose(m_boneIdx[kRootBone], rootBindPose);
    pAC->CalcNodeBindPose(m_boneIdx[kMidBone], midBindPose);
    pAC->CalcNodeBindPose(m_boneIdx[kEndBone], endBindPose);

    EVec3 rootToMid = rootBindPose[3] - midBindPose[3];
    EVec3 midToEnd = midBindPose[3] - endBindPose[3];
    EVec3 rootToEnd = rootBindPose[3] - endBindPose[3];
    m_boneLength[kRootBone] = rootToMid.Mag();
    m_boneLength[kMidBone] = midToEnd.Mag();

    pAC->CalcNodeBindPose(m_boneIdx[kRootBone], m_bindPose[kRootBone]);
    pAC->CalcNodeBindPoseInv(m_boneIdx[kRootBone], m_bindPoseInv[kRootBone]);
    pAC->CalcNodeBindPose(m_boneIdx[kMidBone], m_bindPose[kMidBone]);
    pAC->CalcNodeBindPoseInv(m_boneIdx[kMidBone], m_bindPoseInv[kMidBone]);
    pAC->CalcNodeBindPose(m_boneIdx[kEndBone], m_bindPose[kEndBone]);
    pAC->CalcNodeBindPoseInv(m_boneIdx[kEndBone], m_bindPoseInv[kEndBone]);

    m_originalBindPoseAngle = PI - acosf(((rootToMid.MagSq() + midToEnd.MagSq()) - rootToEnd.MagSq()) /
                                         (2.0f * m_boneLength[kRootBone] * m_boneLength[kMidBone]));
    m_originalMidPosInRoot = midBindPose[3] * m_bindPoseInv[kRootBone];
    m_bIsBoneInfoCached = true;
}

void IKData::ComputeParentOrient(EAnimController* pAC, EMat4& parentOrient, EMat4& parentOrientInv)
{
    int parentIdx = pAC->GetNodeParentIdx(m_boneIdx[kRootBone]);
    pAC->CalcNodeOrient(parentIdx, parentOrient);
    parentOrientInv.Invert(parentOrient);
}

void IKData::PreRotateMatrixWithQuatNoTrans(EMat4& mat, EQuat& quat)
{
    EVec4 tmpTrans(mat[3]);
    mat[3] = EVec4(0.0f, 0.0f, 0.0f, 1.0f);

    EMat4 rotM;
    quat.ToMat4(rotM);
    mat = rotM * mat;
    mat[3] = tmpTrans;
}

void IKData::UpdateBoneInAnimController(EAnimController* pAC, unsigned int boneIdx, EMat4& updMat, EMat4& bindPoseInv)
{
    EMat4& nodeMatrix = pAC->GetNodeMatrix(boneIdx);
    nodeMatrix = bindPoseInv * updMat;

    float modelScaler = pAC->GetModelScaler();
    if (modelScaler != 1.0f)
    {
        nodeMatrix.PreScale(modelScaler);
    }
}

void IKData::ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ)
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
    EMat4 localEnd = m_boneOrient[kEndBone] * midOrientInv;
    EMat4 newEnd = localEnd * newMid;
    UpdateBoneInAnimController(pAC, m_boneIdx[kEndBone], newEnd, m_bindPoseInv[kEndBone]);

    EMat4 endOrientInv;
    endOrientInv.Invert(m_boneOrient[kEndBone]);
    UpdateChildBones(pAC, m_boneIdx[kEndBone], newEnd, endOrientInv, m_bindPoseInv[kEndBone]);
}

void IKData::UpdateChildBones(EAnimController* pAC, unsigned int boneIdx, EMat4& newMat, EMat4& boneOrientInv, EMat4&)
{
    unsigned int numChild = pAC->GetNodeChildrenSize(boneIdx);
    for (unsigned int i = 0; i < numChild; i++)
    {
        int childBoneId = pAC->GetNodeChildNodeIdx(boneIdx, i);
        EMat4 childOrient;
        pAC->CalcNodeOrient(childBoneId, childOrient);

        EMat4 localMat = childOrient * boneOrientInv;
        EMat4 newChild = localMat * newMat;
        EMat4 childBindPoseInv;
        pAC->CalcNodeBindPoseInv(childBoneId, childBindPoseInv);
        UpdateBoneInAnimController(pAC, childBoneId, newChild, childBindPoseInv);

        EMat4 childOrientInv;
        childOrientInv.Invert(childOrient);
        UpdateChildBones(pAC, childBoneId, newChild, childOrientInv, childBindPoseInv);
    }
}

void IKData::ComputeIK(EAnimController* pAC, EMat4&)
{
    if (!_globals.Cheats.m_enableIK)
    {
        return;
    }

    EVec3 targetFromRoot = m_boneOrient[kRootBone][3] - m_lockBone[3];
    if (targetFromRoot.Mag() > m_boneLength[kRootBone] + m_boneLength[kMidBone])
    {
        return;
    }

    EVec3 targetDiff = m_boneOrient[kEndBone][3] - m_lockBone[3];
    if (targetDiff.MagSq() < kTargetReachedDistSq)
    {
        return;
    }

    EMat4 rootMatInv;
    rootMatInv.Invert(m_boneOrient[kRootBone]);
    EVec3 targetInRootSpace = m_lockBone[3] * rootMatInv;
    EVec3 midInRootSpace = m_boneOrient[kMidBone][3] * rootMatInv;

    float rootToMidLengthSq = m_boneLength[kRootBone] * m_boneLength[kRootBone];
    float midToEndLengthSq = m_boneLength[kMidBone] * m_boneLength[kMidBone];
    float rootToTargetLength = targetInRootSpace.Mag();

    float cosBoneAngle = ((rootToMidLengthSq + midToEndLengthSq) - targetFromRoot.MagSq()) /
                         (2.0f * m_boneLength[kRootBone] * m_boneLength[kMidBone]);
    cosBoneAngle = ECLAMP(cosBoneAngle, -1.0f, 1.0f);
    float boneAngle = acosf(cosBoneAngle);
    float midBoneRotation = PI - boneAngle;
    midBoneRotation = m_originalBindPoseAngle - midBoneRotation;

    float sinBoneAngle = (m_boneLength[kMidBone] * sinf(boneAngle)) / rootToTargetLength;
    sinBoneAngle = ECLAMP(sinBoneAngle, -1.0f, 1.0f);
    float alpha = asinf(sinBoneAngle);

    EVec3 axisOfSwivel(targetInRootSpace);
    axisOfSwivel.Normalize();
    EVec3 center = (cosf(alpha) * m_boneLength[kRootBone]) * axisOfSwivel;

    EVec3 arbitAxis(midInRootSpace);
    arbitAxis.Normalize();
    float arbitSwivelAxisDotProd = arbitAxis * axisOfSwivel;
    EVec3 axisNormalToSwivel = arbitAxis - arbitSwivelAxisDotProd * axisOfSwivel;
    axisNormalToSwivel.Normalize();
    EVec3 midPosInRootSpace = center + (sinf(alpha) * m_boneLength[kRootBone]) * axisNormalToSwivel;

    EVec3 rootToMid(midPosInRootSpace);
    rootToMid.Normalize();
    float angleFromGoalToOrigElbow = acosf(rootToMid * arbitAxis);

    EVec3 normalToPlane = axisOfSwivel / axisNormalToSwivel;
    normalToPlane.Normalize();
    EMat4 localMidBoneInv = m_bindPose[kMidBone] * m_bindPoseInv[kRootBone];
    localMidBoneInv.Invert();
    EVec3 normalToPlaneMid = localMidBoneInv.VectorRotate(normalToPlane);

    EQuat rootQ(normalToPlane, angleFromGoalToOrigElbow);
    EQuat midQ(normalToPlaneMid, midBoneRotation);
    ComputeIKBoneOrient(pAC, rootQ, midQ);
}

float IKData::GetMidBoneAngle()
{
    EVec3 rootToMid = m_boneOrient[kRootBone][3] - m_boneOrient[kMidBone][3];
    EVec3 midToEnd = m_boneOrient[kMidBone][3] - m_boneOrient[kEndBone][3];
    EVec3 rootToEnd = m_boneOrient[kRootBone][3] - m_boneOrient[kEndBone][3];

    float cosBoneAngle = ((rootToMid.MagSq() + midToEnd.MagSq()) - rootToEnd.MagSq()) /
                         (2.0f * m_boneLength[kRootBone] * m_boneLength[kMidBone]);
    cosBoneAngle = ECLAMP(cosBoneAngle, -1.0f, 1.0f);
    return PI - acosf(cosBoneAngle);
}
