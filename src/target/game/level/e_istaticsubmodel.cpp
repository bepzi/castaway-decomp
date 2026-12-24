#include "target/game/level/e_istaticsubmodel.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_redblacktree.h"
#include "target/game/level/e_levelman.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_rc.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2shader.h"
#endif
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_filecommonoperextract.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_lightgrid.h"
#include "common/engine/graphics/e_quadtree.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE(EIStaticSubModel, 0);
static EVec3 s_vDistantPointToForceSkySortOrder(1000000.0f);
ELevelManager _levelman;

E_IMPLEMENT_TYPE_STREAMING(EIStaticSubModel)

EIStaticSubModel::EIStaticSubModel()
{
    m_instanceData.m_modelId = 0;
    m_subModelId = 0;
    m_instanceData.m_pModel = NULL;
    m_instanceData.m_pDigest = NULL;
    m_instanceData.m_nDigest = 0;
    m_instanceData.m_boundSphere = 0.0f;
    m_instanceData.m_materialColorOverride = 0;
    m_instanceData.m_fadeAsWall = false;
}

EIStaticSubModel::~EIStaticSubModel()
{
    Deallocate();
    m_pLevel = NULL;
}

void EIStaticSubModel::Deallocate() { DeallocateModel(); }

void EIStaticSubModel::Write(EStream& s)
{
    EInstance::Write(s);
    s << m_instanceData.m_modelId << m_subModelId << m_instanceData.m_boundSphere;
}

void EIStaticSubModel::Read(EStream& s)
{
    Deallocate();
    EInstance::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_instanceData.m_modelId >> m_subModelId >> m_instanceData.m_boundSphere;
            break;
        default:
            break;
    }

    SetupModel();
}

void EIStaticSubModel::Load(EFile& s)
{
    Deallocate();
    EInstance::Load(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_instanceData.m_modelId >> m_subModelId >> m_instanceData.m_boundSphere;
            break;
        default:
            break;
    }

    SetupModel();
}

void EIStaticSubModel::GetBoundSphere(EBoundSphere& b) { b = m_instanceData.m_boundSphere; }

void EIStaticSubModel::DeallocateModel()
{
    SAFE_DEL_REF(m_instanceData.m_pModel);
    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        m_instanceData.m_pDigest[i].m_pShader->DelRef();
    }
    m_instanceData.m_nDigest = 0;
    MainHeap()->Free(m_instanceData.m_pDigest);
    m_instanceData.m_pDigest = NULL;
    m_instanceData.m_materialColorOverride = 0;
}

void EIStaticSubModel::SetupModel()
{
    DeallocateModel();
    m_instanceData.m_pModel = _modelman.AddRef(m_instanceData.m_modelId, NULL, 0);
    BuildDigests();
}

void EIStaticSubModel::BuildDigests()
{
    ESubModel* pSubModel = &m_instanceData.m_pModel->m_subModels[m_subModelId];
    m_instanceData.m_nDigest = pSubModel->m_subModelShaders.GetSize();
    m_instanceData.m_pDigest = (DigestGeomShaderPtr*)MainHeap()->MallocWrapper(
        m_instanceData.m_nDigest * sizeof(*m_instanceData.m_pDigest), 0);
    DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    m_instanceData.m_materialColorOverride = 0;

    for (int cShader = 0; cShader < m_instanceData.m_nDigest; cShader++, pDigest++)
    {
        ESubModelShader* pSubModelShader = &pSubModel->m_subModelShaders[cShader];
        pDigest->m_pDL = pSubModelShader->GetDisplayList();
        pDigest->m_nNode = pSubModel->m_nNode;
        pDigest->m_nNodeStateFlags = 0;
        pDigest->m_pShader = _shaderman.AddRef(pSubModelShader->m_shaderId, NULL, 0);
        pDigest->UpdateShaderFlags(m_isLitFromBothSides);
    }

    if (m_instanceData.m_pModel->DontFrontPlaneFade())
    {
        m_shouldFrontPlaneFade = eFrontPlaneFadeNone;
    }
    if (m_instanceData.m_pModel->DontInterestFade())
    {
        m_shouldInterestFade = 0;
    }
    if (m_instanceData.m_pModel->DontCull())
    {
        m_shouldCull = 0;
    }
}

unsigned int EIStaticSubModel::VisibilityTest(E3DWindow& win) { return win.Test(m_bPos); }

void EIStaticSubModel::DrawWithShadow(ELevelDrawData& renderParam,
                                      EMat4& shadowMatrix,
                                      E3DWindow* pShadowWin,
                                      float shadowAlpha)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    renderParam.Lights(m_pLevel->m_lightGrid.GetOuterLotLights());
    renderParam.ModelMatrix(m_instanceData.m_pModel->GetScaleMatrix());
    EShader::SetShadowAlpha(shadowAlpha);
#if defined(EA_PLATFORM_PS2)
    EPs2Shader::SetupShadowPass(renderParam.prc);
#elif !defined(EA_PLATFORM_REVOLUTION)
    renderParam.prc->SetBlendMode(E_BLEND_ZERO, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_DST,
                                  ECLAMP(shadowAlpha, 0.0f, 1.0f), 0);
#endif
    renderParam.prc->Texture(_pGfx->GetShadowMapTexture(), 0);
    renderParam.prc->TextureMatrix(&shadowMatrix, E_TCSRC_POSITION, false, false, 0);

    bool bIsSubModelLevel = IsLevel();
    if (bIsSubModelLevel)
    {
        TArray<unsigned int, TArrayDefaultAllocator> smsIdArr;
        TArray<EVec3, TArrayDefaultAllocator> smsCenters;
        GetSubModelShaderIndexList(smsIdArr, m_levelSmsVisArray, pShadowWin, smsCenters);

        unsigned int numVisibleDigests = smsIdArr.GetSize();
        for (unsigned int i = 0; i < numVisibleDigests; i++)
        {
            const DigestGeomShaderPtr* pDigest = &m_instanceData.m_pDigest[smsIdArr[i]];
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
    }
    else
    {
        const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
        int nDigest = m_instanceData.m_nDigest;
        for (; nDigest != 0; nDigest--, pDigest++)
        {
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
    }
}

void EIStaticSubModel::Draw(ELevelDrawData& renderParam)
{
    bool isAlphaFadeOn = false;
    if (GetInstAlpha() < 1.0f || m_instanceData.m_fadeAsWall)
    {
        isAlphaFadeOn = true;
    }

    EOrderTableData otd;
    otd.SetDefaults();
    otd.pInstance = this;
    otd.pLights = m_pLevel->m_lightGrid.GetOuterLotLights();
    otd.pvPos = &m_instanceData.m_boundSphere.vCenter;
    otd.pmOrient = m_instanceData.m_pModel->GetScaleMatrix();
    otd.pfnCallback = OrderTableCallback;
    renderParam.Lights(otd.pLights);

    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    bool bIsSubModelLevel = IsLevel();
    if (bIsSubModelLevel)
    {
        GetSubModelShaderIndexList(m_levelSmsVisArray, renderParam.pWin);
    }
    unsigned int numVisibleDigests = m_levelSmsVisArray.GetSize();

    if (pDigest->m_nShaderFlags & E_SHADER_SORT_SKYDOME)
    {
        otd.pLights = &m_pLevel->m_skydomeLights;
        renderParam.Lights(otd.pLights);
        otd.pfnCallback = SkyOrderTableCallback;
        otd.pmOrient = (const EMat4*)&renderParam;
        otd.pvPos = &s_vDistantPointToForceSkySortOrder;

        if (bIsSubModelLevel)
        {
            for (unsigned int i = 0; i < numVisibleDigests; i++)
            {
                const DigestGeomShaderPtr* pDigest = &m_instanceData.m_pDigest[m_levelSmsVisArray[i]];
                DrawBeforeLevel(renderParam, otd, pDigest, isAlphaFadeOn);
            }
        }
        else
        {
            for (; nDigest != 0; nDigest--, pDigest++)
            {
                DrawBeforeLevel(renderParam, otd, pDigest, isAlphaFadeOn);
            }
        }
    }
    else if (pDigest->m_nShaderFlags & E_SHADER_SORT_FLOOR)
    {
        renderParam.ModelMatrix(otd.pmOrient);
        if (bIsSubModelLevel)
        {
            for (unsigned int i = 0; i < numVisibleDigests; i++)
            {
                const DigestGeomShaderPtr* pDigest = &m_instanceData.m_pDigest[m_levelSmsVisArray[i]];
                renderParam.ChangeShader(pDigest->m_pShader, GetModifiableColor());
                renderParam.prc->DisplayList(pDigest->m_pDL);
            }
        }
        else
        {
            for (; nDigest != 0; nDigest--, pDigest++)
            {
                renderParam.ChangeShader(pDigest->m_pShader, GetModifiableColor());
                renderParam.prc->DisplayList(pDigest->m_pDL);
            }
        }
    }
    else if (bIsSubModelLevel)
    {
        for (unsigned int i = 0; i < numVisibleDigests; i++)
        {
            const DigestGeomShaderPtr* pDigest = &m_instanceData.m_pDigest[m_levelSmsVisArray[i]];
            DrawNormal(renderParam, otd, pDigest, isAlphaFadeOn);
        }
    }
    else
    {
        for (; nDigest != 0; nDigest--, pDigest++)
        {
            DrawNormal(renderParam, otd, pDigest, isAlphaFadeOn);
        }
    }
}

void EIStaticSubModel::DrawWireFrame(ERC* prc)
{
    prc->ModelMatrixId();
    m_instanceData.m_pModel->m_subModels[m_subModelId].DrawWireFrame(prc);
}

void EIStaticSubModel::DrawImmediate(ERC* prc)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    prc->ModelMatrix(m_instanceData.m_pModel->GetScaleMatrix());

    ESubModel* pSubModel = &m_instanceData.m_pModel->m_subModels[m_subModelId];
    int nSubModelShaders = pSubModel->m_subModelShaders.GetSize();
    for (int cSubModelShader = 0; cSubModelShader < nSubModelShaders; cSubModelShader++)
    {
        pSubModel->m_subModelShaders[cSubModelShader].Draw(prc);
    }
}

void EIStaticSubModel::SkyOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    EIStaticSubModel* pThis = (EIStaticSubModel*)otd->pInstance;
    EDL* pDL = (EDL*)otd->callbackParam1;
    ERShader* pShader = (ERShader*)otd->callbackParam3;
    renderParam.ChangeShader(pShader, pThis->GetModifiableColor());
    renderParam.prc->DisplayList(pDL);
}

void EIStaticSubModel::FaceOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    EIStaticSubModel* pThis = (EIStaticSubModel*)otd->pInstance;
    ERShader* pShader = (ERShader*)otd->callbackParam3;
    ERC* prc = renderParam.prc;

    EMat4 matrix(*pThis->m_instanceData.m_pModel->GetScaleMatrix());
    EVec3 pos(*otd->pvPos);
    matrix.PostTranslate(-pos);

    EMat4 v2wRot;
    v2wRot.Transpose(renderParam.pWin->m_mLookAt);
    float zero = 0.0f;
    v2wRot[2][3] = zero;
    v2wRot[1][3] = zero;
    v2wRot[0][3] = zero;

    matrix = matrix * v2wRot;
    matrix.PostTranslate(pos);
    renderParam.ForceModelMatrix(&matrix);
    renderParam.DirtyModelMatrix();

    EDL* pDL = (EDL*)otd->callbackParam1;
    renderParam.ChangeShader(pShader, pThis->GetModifiableColor());
    prc->DisplayList(pDL);
}

void EIStaticSubModel::OrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    ERC* prc = renderParam.prc;
    EIStaticSubModel* pThis = (EIStaticSubModel*)otd->pInstance;
    EDL* pDL = (EDL*)otd->callbackParam1;
    ERShader* shader = (ERShader*)otd->callbackParam3;
    renderParam.ChangeShader(shader, pThis->GetModifiableColor());
    prc->DisplayList(pDL);
}

bool EIStaticSubModel::HasModifiableColor() { return false; }

void EIStaticSubModel::ModifyColor(unsigned int materialColorOverride)
{ m_instanceData.m_materialColorOverride = materialColorOverride; }

unsigned int EIStaticSubModel::GetModifiableColor() { return m_instanceData.m_materialColorOverride; }

void EIStaticSubModel::RebuildShaders()
{
    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        m_instanceData.m_pDigest[i].m_pShader->DelRef();
    }
    m_instanceData.m_nDigest = 0;
    MainHeap()->Free(m_instanceData.m_pDigest);
    m_instanceData.m_pDigest = NULL;

    // POTENTIAL RETAIL BUG: should be <
    if (m_instanceData.m_pModel && (int)m_subModelId <= m_instanceData.m_pModel->m_subModels.GetSize())
    {
        BuildDigests();
    }
}

void EIStaticSubModel::RealizeShaderTuning() { RebuildShaders(); }

bool EIStaticSubModel::IsLevel()
{
    InstanceData* pInstanceData = GetInstanceData();
    if (!pInstanceData || !pInstanceData->m_pModel)
    {
        return false;
    }

    unsigned int iSubModel = GetSubModelId();
    ESubModel* pSubModel = &pInstanceData->m_pModel->m_subModels[iSubModel];
    return pSubModel->m_quadTreeMap.GetSize() > 0;
}

void EIStaticSubModel::GetSubModelShaderIndexList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArr,
                                                  E3DWindow* pWin)
{
    unsigned int iSubModel = GetSubModelId();
    InstanceData* pInstanceData = GetInstanceData();
    ESubModel* pSubModel = &pInstanceData->m_pModel->m_subModels[iSubModel];
    smsIdArr.RemoveAll();
    for (RBIteratorPtrType* iter = pSubModel->m_quadTreeMap.Head(); iter; iter = ERedBlackTree::Next(iter))
    {
        EQuadTree* pTree = TRedBlackTree<unsigned int, EQuadTree*>::GetValue(iter);
        pTree->GetSMSListForFrustumVisibility(pWin, smsIdArr);
    }
}

void EIStaticSubModel::GetSubModelShaderIndexList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArr,
                                                  TArray<unsigned int, TArrayDefaultAllocator>& smsCheckArr,
                                                  E3DWindow* pWin,
                                                  TArray<EVec3, TArrayDefaultAllocator>& smsCenters)
{
    unsigned int iSubModel = GetSubModelId();
    InstanceData* pInstanceData = GetInstanceData();
    ESubModel* pSubModel = &pInstanceData->m_pModel->m_subModels[iSubModel];
    smsIdArr.RemoveAll();
    for (RBIteratorPtrType* iter = pSubModel->m_quadTreeMap.Head(); iter; iter = ERedBlackTree::Next(iter))
    {
        EQuadTree* pTree = TRedBlackTree<unsigned int, EQuadTree*>::GetValue(iter);
        pTree->GetSMSListForFrustumVisibility(pWin, smsIdArr, smsCheckArr, smsCenters);
    }
}

const char* EIStaticSubModel::GetInstName(EInstance::InstType& type)
{
    ERModel* model = m_instanceData.m_pModel;
    type = kInstTypeStaticSubModel;
    if (model)
    {
        return model->GetResName();
    }
    return "Unnamed Model";
}

void EIStaticSubModel::DrawBeforeLevel(ELevelDrawData& renderParam,
                                       EOrderTableData& otd,
                                       const DigestGeomShaderPtr* pDigest,
                                       bool isAlphaFadeOn)
{
    if (!isAlphaFadeOn && !(otd.sortMode & E_SHADER_SORTALPHA))
    {
        renderParam.ModelMatrix(otd.pmOrient);
        renderParam.ChangeShader(pDigest->m_pShader, 0);
        renderParam.prc->DisplayList(pDigest->m_pDL);
    }
    else
    {
        otd.callbackParam1 = (unsigned int)pDigest->m_pDL;
        otd.callbackParam2 = 0;
        otd.callbackParam3 = (unsigned int)pDigest->m_pShader;
        otd.sortMode = pDigest->m_nShaderFlags;
        otd.sortOffset = pDigest->m_pShader->GetShader()->GetShaderDef()->sortOffset;
        InsertInOrderTable(otd);
    }
}

void EIStaticSubModel::DrawNormal(ELevelDrawData& renderParam,
                                  EOrderTableData& otd,
                                  const DigestGeomShaderPtr* pDigest,
                                  bool isAlphaFadeOn)
{
    otd.callbackParam1 = (unsigned int)pDigest->m_pDL;
    otd.callbackParam2 = 0;

    ERShader* pShader = pDigest->m_pShader;
    if (pShader->GetCurrentShader())
    {
        pShader = pShader->GetCurrentShader();
    }

    otd.callbackParam3 = (unsigned int)pShader;
    otd.sortMode = pDigest->m_nShaderFlags;
    if (pDigest->m_nShaderFlags & (E_SHADER_UNKNOWN2 | E_SHADER_UNKNOWN3))
    {
        otd.pfnCallback = FaceOrderTableCallback;
    }
    else
    {
        otd.pfnCallback = OrderTableCallback;
    }

    bool bSort = false;
    if (isAlphaFadeOn || (pDigest->m_nShaderFlags & E_SHADER_SORTALPHA))
    {
        bSort = bSort || renderParam.IsSortEnabled();
    }

    if (!bSort)
    {
        renderParam.ModelMatrix(otd.pmOrient);
        otd.pfnCallback(renderParam, &otd);
    }
    else
    {
        otd.sortOffset = pDigest->m_pShader->GetShader()->GetShaderDef()->sortOffset;
        InsertInOrderTable(otd);
    }
}
