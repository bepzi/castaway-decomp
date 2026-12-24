#include "common/base/core/e_vec4.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_vec3.h"
#include "target/game/level/e_instance.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "target/game/level/branch_instance.h"
#include "target/game/level/e_midlotinstance.h"
#include "common/engine/core/e_ordertabledata.h"
#include "tree_instance.h"
#include "target/game/isiminstance.h"
#include "e_rlevel.h"
#include "common/base/core/e_quat.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/simulator/core/motive_enums.h"

#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/core/motivecurvemap.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2immediaterc.h"
#endif

BranchInstance::BranchInstance(MidLotObject* pObj) : EMidLotInstance(pObj, EMidLotInstance::kGenericObject) {}

void BranchInstance::Init()
{
    EMidLotInstance::Init();
    switch (m_eObjectStyle)
    {
        case EMidLotInstance::kPalmBranch:
            m_eBranchStyle = WindTree::kPalmBranch;
            break;
        case EMidLotInstance::kDateBranch:
            m_eBranchStyle = WindTree::kDateBranch;
            break;
        case EMidLotInstance::kBananaBranch:
            m_eBranchStyle = WindTree::kBananaBranch;
            break;
        case EMidLotInstance::kPapayaBranch:
            m_eBranchStyle = WindTree::kPapayaBranch; // POTENTIAL RETAIL BUG: missing break
        default:
            m_eBranchStyle = WindTree::kPalmBranch;
            break;
    }
}

BranchInstance::~BranchInstance() {}

void BranchInstance::UpdateDrawPosition(EVec3& drawPos)
{
    unsigned int nNodeCount = m_AC.GetNodeCount();
    for (unsigned int i = 0; i < nNodeCount; i++)
    {
        EMat4& mat = m_AC.GetNodeMatrix(i);
        mat[3] += drawPos;
    }
}

void BranchInstance::UpdateDrawRotation(EVec3& drawRot)
{
    EQuat rotQ;
    rotQ.SetEuler(drawRot.x, -drawRot.y, drawRot.z);
    rotQ.ToMat4(m_mOrient);
}

void BranchInstance::SetupCharacter()
{
    if (m_pObjectData->charID != 0)
    {
        m_AC.Init(m_pObjectData->charID, E_AC_OBJECT_WITH_OVERLAY_TYPE, 0);
        m_AC.SetModelScaler(m_instanceData.m_pModel->m_scaler);
        RegisterBranchInstance();
    }
}

void BranchInstance::RegisterBranchInstance()
{
    if (m_pObjectData->charID != 0)
    {
        m_AC.SetProceduralTrack(E_AC_GENERIC_PROCEDURAL_OVERLAY_TRACK, NULL, TreeBranchManager::AnimateBranch,
                                (unsigned int)this);
    }
}

void BranchInstance::SetLevel(ERLevel* pLevel) { m_pLevel = pLevel; }

void BranchInstance::Draw(ERC* prc, TreeInstance* pTree, InstanceData* pInstanceData)
{
    if (pInstanceData == NULL)
    {
        pInstanceData = &m_instanceData;
    }

    if (pInstanceData->m_pModel == NULL)
    {
        return;
    }

    bool bHasAlpha = m_instanceAlpha < 1.0f;
    EOrderTableData otd;
    otd.pvPos = &pInstanceData->m_boundSphere.vCenter;
    otd.pInstance = (EInstance*)this;
    otd.callbackParam3 = (unsigned int)pInstanceData;
    otd.m_flags = E_OTD_DIRECT_CALLBACK;
    otd.pfnCallback = BranchInstance::BranchMidOrderTableCallback;
    otd.callbackParam1 = (unsigned int)pTree;

    if (!bHasAlpha)
    {
        DrawSetup(prc, pInstanceData);
    }
    DrawDigests(prc, otd, bHasAlpha, pInstanceData);
    if (!bHasAlpha)
    {
        DrawFinish(prc);
    }
}

void BranchInstance::DrawDigest(ERC* prc, const DigestGeomShaderPtr* pDigest)
{
#if defined(EA_PLATFORM_PS2)
    pDigest->m_pShader->Select(prc, m_instanceData.m_materialColorOverride);
    ((EPs2ImmediateRC*)prc)->SinglePassDisplayList(pDigest->m_pDL);
#else
    EMidLotInstance::DrawDigest(prc, pDigest);
#endif
}

void BranchInstance::Draw(ERC* prc, ISimInstance* pTree, InstanceData* pInstanceData)
{
    if (pInstanceData == NULL)
    {
        pInstanceData = &m_instanceData;
    }

    if (pInstanceData->m_pModel == NULL)
    {
        return;
    }

    bool bHasAlpha = m_instanceAlpha < 1.0f;
    EOrderTableData otd;
    otd.pvPos = &pInstanceData->m_boundSphere.vCenter;
    otd.pInstance = (EInstance*)this;
    otd.callbackParam3 = (unsigned int)pInstanceData;
    otd.m_flags = E_OTD_DIRECT_CALLBACK;
    otd.pfnCallback = BranchInstance::BranchSimOrderTableCallback;
    otd.callbackParam1 = (unsigned int)pTree;

    if (!bHasAlpha)
    {
        DrawSetup(prc, pInstanceData);
    }
    DrawDigests(prc, otd, bHasAlpha, pInstanceData);
    if (!bHasAlpha)
    {
        DrawFinish(prc);
    }
}

void BranchInstance::BranchMidOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    BranchInstance* pInstance = (BranchInstance*)otd->pInstance;
    InstanceData* pInstanceData = (InstanceData*)otd->callbackParam3;
    TreeInstance* pTree = (TreeInstance*)otd->callbackParam1;
    unsigned int iDigest = otd->callbackParam2;

    float instAlpha = pTree->GetInstAlpha();
    pInstance->SetInstAlpha(instAlpha);

    EVec3 tipPos = pTree->GetTreeTipPos();
    unsigned int orientId = pInstance->GetBranchOrient();
    unsigned int branchStyleId = pTree->GetTreeType();
    EVec3 delta = tipPos - TreeBranchManager::GetManager()->GetLastPosition(branchStyleId, orientId);
    pInstance->UpdateDrawPosition(delta);
    TreeBranchManager::GetManager()->SetLastPosition(tipPos, branchStyleId, orientId);

    const DigestGeomShaderPtr* pDigest = &pInstanceData->m_pDigest[iDigest];
    pInstance->DrawSetup(renderParam.prc, pInstanceData);
    pInstance->DrawDigest(renderParam.prc, pDigest);
    pInstance->DrawFinish(renderParam.prc);
}

void BranchInstance::BranchSimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    BranchInstance* pInstance = (BranchInstance*)otd->pInstance;
    InstanceData* pInstanceData = (InstanceData*)otd->callbackParam3;
    ISimInstance* pTree = (ISimInstance*)otd->callbackParam1;
    unsigned int iDigest = otd->callbackParam2;

    float instAlpha = pTree->GetInstAlpha();
    pInstance->SetInstAlpha(instAlpha);

    EVec3 tipPos = pTree->GetLastNodePos();
    unsigned int orientId = pInstance->GetBranchOrient();
    unsigned int branchStyleId = pTree->GetTreeType();
    EVec3 delta = tipPos - TreeBranchManager::GetManager()->GetLastPosition(branchStyleId, orientId);
    pInstance->UpdateDrawPosition(delta);
    TreeBranchManager::GetManager()->SetLastPosition(tipPos, branchStyleId, orientId);

    const DigestGeomShaderPtr* pDigest = &pInstanceData->m_pDigest[iDigest];
    pInstance->DrawSetup(renderParam.prc, pInstanceData);
    pInstance->DrawDigest(renderParam.prc, pDigest);
    pInstance->DrawFinish(renderParam.prc);
}

unsigned int BranchInstance::VisibilityTest(E3DWindow& win)
{
    EVec3 bboxDiagLen = m_bPos.vMax - m_bPos.vMin;
    float radiusBSphere = bboxDiagLen.Mag();
    EMat4& mat = m_AC.GetNodeMatrix(0);
    EVec3 center = (EVec3&)mat[3];
    EBoundSphere sphere(center, radiusBSphere);

    if (m_visFlags == E_VIS_CULLED)
    {
        return E_VIS_CULLED;
    }

    return win.Test(sphere);
}
