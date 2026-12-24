#include "target/game/level/e_istaticmodel.h"
#include "common/base/core/e_debug.h"
#include "target/game/level/e_igameinstance.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_resource.h"
#include "target/game/level/e_rlevel.h"
#include "common/engine/core/e_ordertabledata.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/base/core/e_checksum.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/eroom.h"
#include "target/game/level/e_rleveltuning.h"
#include "target/game/simulator/core/rooms.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/e_standard_macros.h"

E_IMPLEMENT_TYPE(EIStaticModel, 0);

namespace
{
    void ExpandBoundingBox(EBound3& bound)
    {
        EVec3 extraPts[2];
        extraPts[0] = EVec3(bound.vMin.x - 0.5f, bound.vMin.y - 0.5f, bound.vMin.z);
        extraPts[1] = EVec3(0.5f + bound.vMax.x, 0.5f + bound.vMax.y, bound.vMax.z);
        bound.Add(extraPts, 2);
    }
} // namespace

E_IMPLEMENT_TYPE_STREAMING(EIStaticModel)

EIStaticModel::EIStaticModel()
{
    m_instanceData.m_modelId = 0;
    m_instanceData.m_boundSphere = 0.0f;
    m_instanceData.m_pModel = NULL;
    m_instanceData.m_pDigest = NULL;
    m_instanceData.m_nDigest = 0;
    m_instanceData.m_materialColorOverride = 0;
    m_instanceData.m_fadeAsWall = false;
    m_mOrient.Id();
    m_mNonScaledOrient.Id();
    m_instanceFlags |= E_INSTANCE_UNKNOWN9;
}

EIStaticModel::~EIStaticModel() { DeallocateModel(); }

void EIStaticModel::Write(EStream& s)
{
    EInstance::Write(s);
    s << m_instanceData.m_modelId << m_mOrient;
}

void EIStaticModel::Read(EStream& s)
{
    EInstance::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_instanceData.m_modelId >> m_mOrient;
            break;
    }
    Setup(NULL, NULL);
}

void EIStaticModel::GetBoundSphere(EBoundSphere& bs) { bs = m_instanceData.m_boundSphere; }

void EIStaticModel::Setup(EInstance* shadowOwner, EAnimController* pAC)
{
    m_mNonScaledOrient = m_mOrient;
    m_mNonScaledOrient[0].Normalize3();
    m_mNonScaledOrient[0].w = 0.0f;
    m_mNonScaledOrient[1].Normalize3();
    m_mNonScaledOrient[1].w = 0.0f;
    m_mNonScaledOrient[2].Normalize3();
    m_mNonScaledOrient[2].w = 0.0f;

    SetupModel(shadowOwner, pAC);
    SetupBounds();
}

void EIStaticModel::DeallocateModel()
{
    if (m_instanceData.m_pModel)
    {
        m_instanceData.m_pModel->DelRef();
        m_instanceData.m_pModel = NULL;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        m_instanceData.m_pDigest[i].m_pShader->DelRef();
    }
    m_instanceData.m_nDigest = 0;
    MainHeap()->Free(m_instanceData.m_pDigest);
    m_instanceData.m_pDigest = NULL;
    m_instanceData.m_materialColorOverride = 0;
}

void EIStaticModel::SetModel(unsigned int modelId, bool fadeAsWall, EInstance* shadowOwner, EAnimController* pAC)
{
    m_instanceData.m_modelId = modelId;
    m_instanceData.m_fadeAsWall = fadeAsWall;
    SetPortalType(ePortalNone);
    Setup(shadowOwner, pAC);
}

void EIStaticModel::SetOrient(const EMat4& mOrient)
{
    m_mNonScaledOrient = mOrient;
    m_mOrient = mOrient;
    float scaler = m_instanceData.m_pModel ? m_instanceData.m_pModel->m_scaler : 1.0f;
    if (scaler != 1.0f)
    {
        m_mOrient.PreScale(scaler);
    }
    SetupBounds();
}

void EIStaticModel::SlamOrient(const EMat4& mOrient, const EMat4& mOrient2)
{
    m_mOrient = mOrient;
    m_mNonScaledOrient = mOrient2;
}

void EIStaticModel::RegisterFloor()
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    int cSubModel = m_instanceData.m_pModel->m_subModels.GetSize();
    ESubModel* pSubModel = cSubModel ? &m_instanceData.m_pModel->m_subModels[0] : NULL;

    EOrderTableData otd;
    otd.SetDefaults();
    otd.pInstance = this;
    otd.pfnCallback = AnimOrderTableCallback;
    otd.pLights = &m_instanceData.m_lights;

    if (m_AC && m_AC->GetNodeCount())
    {
        int matsInDL = m_instanceData.m_pModel->AreMatsInDLs() ? 1 : 0;
        otd.callbackParam2 = (unsigned int)m_AC | matsInDL;
        otd.pmOrient = (const EMat4*)otd.callbackParam2;
    }
    else
    {
        otd.pmOrient = GetDrawMatrix();
        otd.callbackParam2 = 0;
    }

    for (; cSubModel != 0; cSubModel--, pSubModel++)
    {
        int cShader;
        int nTotalShaders = pSubModel->m_subModelShaders.GetSize();
        ESubModelShader* pSubModelShader = nTotalShaders ? &pSubModel->m_subModelShaders[0] : NULL;
        for (cShader = 0; cShader < nTotalShaders; cShader++, pSubModelShader++)
        {
            if (!pSubModelShader->m_pRShader)
            {
                pSubModelShader->m_pRShader = _shaderman.AddRef(pSubModelShader->m_shaderId, NULL, 0);
            }

            const EShaderDef* sd = pSubModelShader->m_pRShader->GetShader()->GetShaderDef();
            if (!(sd->shaderFlags & E_SHADER_SORT_FLOOR))
            {
                continue;
            }

            otd.callbackParam1 = (unsigned int)pSubModelShader->GetDisplayList();
            otd.callbackParam3 = (unsigned int)pSubModelShader->m_pRShader;
            otd.sortMode = sd->shaderFlags;
            m_pLevel->RegisterFloor(otd);
        }
    }
}

void EIStaticModel::SetupModel(EInstance* shadowOwner, EAnimController* pAC)
{
    if (m_instanceData.m_pModel && m_instanceData.m_pModel->GetResId() == m_instanceData.m_modelId)
    {
        return;
    }

    float prevScaler = m_instanceData.m_pModel ? m_instanceData.m_pModel->m_scaler : 1.0f;
    E_ASSERT(!m_instanceData.m_pModel || prevScaler != 0.0f);

    m_shadowOwner = shadowOwner;
    m_AC = pAC;
    DeallocateModel();

    if (m_instanceData.m_modelId)
    {
        m_instanceData.m_pModel = _modelman.AddRef(m_instanceData.m_modelId, NULL, 0);
        if (!m_instanceData.m_pModel)
        {
            return;
        }

        if (m_instanceData.m_pModel->GetNumLattices())
        {
            m_instanceData.m_pModel->Detach();
        }
        BuildDigests();
    }

    float newScaler = m_instanceData.m_pModel ? m_instanceData.m_pModel->m_scaler : 1.0f;
    if (newScaler != prevScaler)
    {
        m_mOrient.PreScale(newScaler / prevScaler);
    }

    // POTENTIAL RETAIL BUG: m_pModel may be NULL
    if (m_instanceData.m_pModel->HasModifiableColor())
    {
        m_instanceData.m_materialColorOverride = 0;
    }
}

void EIStaticModel::BuildDigests()
{
    m_instanceData.m_nDigest = m_instanceData.m_pModel->GetShaderCount();
    m_instanceFlags &= ~E_INSTANCE_HASFLOOR;

    if (m_instanceData.m_nDigest != 0)
    {
        m_instanceData.m_pDigest =
            (DigestGeomShaderPtr*)MainHeap()->MallocWrapper(m_instanceData.m_nDigest * sizeof(DigestGeomShaderPtr), 0);
        m_bMatsInDL = m_instanceData.m_pModel->AreMatsInDLs() ? 1 : 0;
        DigestGeomShaderPtr* digest = m_instanceData.m_pDigest;

        for (int cSubModel = 0; cSubModel < m_instanceData.m_pModel->m_subModels.GetSize(); cSubModel++)
        {
            ESubModel& sm = m_instanceData.m_pModel->m_subModels[cSubModel];
            for (int cSubModelShader = 0; cSubModelShader < sm.m_subModelShaders.GetSize(); cSubModelShader++)
            {
                ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
                sm.m_subModelShaders[cSubModelShader].m_pParent = &sm;
                digest->m_pShader = _shaderman.AddRef(sms.m_shaderId, NULL, 0);
                digest->UpdateShaderFlags(m_isLitFromBothSides);

                if (digest->m_nShaderFlags & E_SHADER_SORT_FLOOR)
                {
                    _shaderman.DelRef(sms.m_shaderId, EResourceManager::ENABLE_CACHING);
                    m_instanceData.m_nDigest--;
                    m_instanceFlags |= E_INSTANCE_HASFLOOR;
                }
                else
                {
                    digest->m_nNode = sm.m_nNode;
                    digest->m_nNodeStateFlags = 0;
                    digest->m_pDL = sms.GetDisplayList();
                    digest++;
                }
            }
        }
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

void EIStaticModel::SetupBounds()
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    m_instanceData.m_pModel->CalcOrientedBoundSphere(m_mOrient, m_instanceData.m_boundSphere);
    EBound3 b;
    m_instanceData.m_pModel->CalcOrientedBoundBox(m_mOrient, b);

    if (m_shadowOwner)
    {
        EVec3 vCenter = b.Center();
        EVec3 vDimension;
        vCenter.z = 0.0f;

        float dimension = b.Width();
        dimension = (dimension > b.Height()) ? dimension : b.Height();
        dimension = (dimension > b.Depth()) ? dimension : b.Depth();

        vDimension.x = dimension;
        vDimension.y = dimension;
        vDimension *= 5.0f;
        vDimension.z = 1.0f;

        b.vMin = vCenter - vDimension;
        b.vMax = vCenter + vDimension;
    }

    if (!IsWall())
    {
        ExpandBoundingBox(b);
    }
    SetBounds(b);
}

unsigned int EIStaticModel::VisibilityTest(E3DWindow& win) { return win.Test(GetBounds()); }

void EIStaticModel::Draw(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (m_instanceData.m_fadeAsWall && m_pLevel->WallFadeState() == WallDown)
    {
        return;
    }

    bool isAlphaFadeOn = GetInstAlpha() < 1.0f;
    ELights* pLights = NULL;
    EMat4* pmOrient = GetDrawMatrix();
    renderParam.ModelMatrix(pmOrient);

    if (!m_shadowOwner)
    {
        pLights = &m_instanceData.m_lights;
        CalcLights(m_instanceData.m_boundSphere.vCenter, *pLights, false, false);
        renderParam.Lights(pLights);
    }

    EOrderTableData otd;
    otd.SetDefaults();
    otd.pmOrient = pmOrient;
    bool bSentMatrices = false;
    otd.pLights = pLights;
    otd.pfnCallback = AnimOrderTableCallback;
    otd.pvPos = &m_instanceData.m_boundSphere.vCenter;
    otd.pInstance = this;

    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    for (; nDigest != 0; nDigest--, pDigest++)
    {
        if (!isAlphaFadeOn && !(pDigest->m_nShaderFlags & E_SHADER_SORTALPHA))
        {
            if (!bSentMatrices)
            {
                bSentMatrices = true;
                renderParam.Lights(otd.pLights);
                if (m_AC)
                {
                    renderParam.AnimController(m_AC, m_bMatsInDL);
                }
                else
                {
                    renderParam.ModelMatrix(pmOrient);
                }
            }

            renderParam.ChangeShader(pDigest->m_pShader, 0);
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
        else
        {
            otd.callbackParam1 = (unsigned int)pDigest->m_pDL;
            otd.callbackParam2 = (unsigned int)m_AC | m_bMatsInDL;
            otd.callbackParam3 = (unsigned int)pDigest->m_pShader;
            otd.sortOffset = pDigest->m_pShader->GetShader()->GetShaderDef()->sortOffset;
            otd.sortMode = pDigest->m_nShaderFlags & E_SHADER_SORT_MASK;
            InsertInOrderTable(otd);
        }
    }
}

void EIStaticModel::DrawAsShadow(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_pModel || IsHidden())
    {
        return;
    }

    if (m_AC && m_AC->GetNodeMatrices() && m_AC->IsEnabled())
    {
        renderParam.AnimController(m_AC, m_bMatsInDL);
    }
    else
    {
        renderParam.ModelMatrix(GetDrawMatrix());
    }

    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    int nDigest = m_instanceData.m_nDigest;
    for (; nDigest != 0; nDigest--, pDigest++)
    {
        if (!(pDigest->m_nShaderFlags & (E_SHADER_NOSHADOW | E_SHADER_SORT_FLOOR)) &&
            !(pDigest->m_nNodeStateFlags & E_ACNS_HIDDEN))
        {
            renderParam.ChangeShaderShadow(pDigest->m_pShader);
            renderParam.prc->DisplayList(pDigest->m_pDL);
        }
    }
}

void EIStaticModel::DrawShadow(ELevelDrawData& renderParam)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (m_AC && m_AC->GetNodeMatrices() && m_AC->IsEnabled())
    {
        renderParam.AnimController(m_AC, m_bMatsInDL);
    }
    else
    {
        renderParam.ModelMatrix(GetDrawMatrix());
    }

    short location;
    short lightLoc;
    GetLocationId(location, lightLoc);
    if (lightLoc < 0)
    {
        return;
    }

    if (lightLoc != Room::kOutsideRoomID)
    {
        EVec3 light;
        CalcShadowLight(light, lightLoc);

        EMat4 mShadowView;
        mShadowView.Scale(1.0f, 1.0f, 0.0f);
        mShadowView.d[2][0] = -light.x / light.z;
        mShadowView.d[2][1] = -light.y / light.z;

        const EMat4& mPrevLookAt = EWindow::GetCurrent3DWindow()->m_mLookAt;
        mShadowView *= mPrevLookAt;
        renderParam.prc->ViewMatrix(&mShadowView, 0, 0.0f);
        renderParam.DirtyViewMatrix();
    }
    else
    {
        renderParam.ViewMatrix(&renderParam.m_mShadowView);
    }

    DrawAsShadow(renderParam);
}

void EIStaticModel::AnimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd)
{
    ERShader* shader = (ERShader*)otd->callbackParam3;
    renderParam.ChangeShader(shader, ((EIStaticModel*)otd->pInstance)->GetModifiableColor());
    renderParam.prc->DisplayList((EDL*)otd->callbackParam1);
}

void EIStaticModel::ChangeShader(unsigned int oldId, unsigned int newId)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    DigestGeomShaderPtr* digest = m_instanceData.m_pDigest;
    for (int cSubModel = 0; cSubModel < m_instanceData.m_pModel->m_subModels.GetSize(); cSubModel++)
    {
        ESubModel& sm = m_instanceData.m_pModel->m_subModels[cSubModel];
        // POTENTIAL RETAIL BUG: floor shaders have no digest
        for (int cSubModelShader = 0; cSubModelShader < sm.m_subModelShaders.GetSize(); digest++, cSubModelShader++)
        {
            ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
            if (sms.m_shaderId == oldId)
            {
                digest->m_pShader->DelRef();
                digest->m_pShader = _shaderman.AddRef(newId, NULL, 0);
            }
        }
    }
}

void EIStaticModel::ChangeShader(ERShader* pOldShader, unsigned int newId)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        if (m_instanceData.m_pDigest[i].m_pShader == pOldShader)
        {
            m_instanceData.m_pDigest[i].m_pShader->DelRef();
            m_instanceData.m_pDigest[i].m_pShader = _shaderman.AddRef(newId, NULL, 0);
        }
    }
}

void EIStaticModel::ChangeShader(ERShader* pOldShader, ERShader* pNewShader)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        if (m_instanceData.m_pDigest[i].m_pShader == pOldShader)
        {
            m_instanceData.m_pDigest[i].m_pShader->DelRef();
            m_instanceData.m_pDigest[i].m_pShader = pNewShader;
            m_instanceData.m_pDigest[i].m_pShader->AddRef();
        }
    }
}

void EIStaticModel::RebuildShaders()
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        m_instanceData.m_pDigest[i].m_pShader->DelRef();
    }
    m_instanceData.m_nDigest = 0;
    MainHeap()->Free(m_instanceData.m_pDigest);
    m_instanceData.m_pDigest = NULL;
    BuildDigests();
}

void EIStaticModel::RealizeShaderTuning()
{
    RebuildShaders();
    if (m_pLevel)
    {
        m_pLevel->RefreshRoomAssignment(this);
    }
}

bool EIStaticModel::HasMultiShader()
{
    const DigestGeomShaderPtr* pDigest = m_instanceData.m_pDigest;
    for (int nDigest = m_instanceData.m_nDigest; nDigest != 0; nDigest--, pDigest++)
    {
        if (pDigest->m_pShader->IsMultiShader())
        {
            return true;
        }
    }
    return false;
}

void EIStaticModel::ReplaceTexture(ERTexture* pOldTexture, ERTexture* pNewTexture)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    for (int i = 0; i < m_instanceData.m_nDigest; i++)
    {
        ERShader* pShader = m_instanceData.m_pDigest[i].m_pShader;
        for (int iRenderPass = 0; iRenderPass < pShader->GetShader()->GetNumRenderPasses(); iRenderPass++)
        {
            if (pShader->GetRTextureForRenderPass(iRenderPass) == pOldTexture)
            {
                pShader->ReplaceTexture(pNewTexture, iRenderPass);
            }
        }
    }
}

static const int kCloneNameSize = 12;
static const unsigned int kMaxCloneNum = 100;

void EIStaticModel::ReplaceBaseTexture(ERTexture* pTexture,
                                       unsigned int altShaderID,
                                       ERTexture* pAltTexture,
                                       EIStaticModel::ERenderPassReplaceTexture eReplaceRenderPassTexture)
{
    DigestGeomShaderPtr* pDigest;
    ERShader* pOverrideShader;
    int nNumSubModels;
    int nNumSubModelShaders;
    int cSubModel;
    int cSubModelShader;
    unsigned int newResID;

    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (!pTexture)
    {
        return;
    }

    pDigest = m_instanceData.m_pDigest;
    if (!pDigest)
    {
        return;
    }

    nNumSubModels = m_instanceData.m_pModel->m_subModels.GetSize();
    for (cSubModel = 0; cSubModel < nNumSubModels; cSubModel++)
    {
        ESubModel& sm = m_instanceData.m_pModel->m_subModels[cSubModel];
        nNumSubModelShaders = sm.m_subModelShaders.GetSize();
        for (cSubModelShader = 0; cSubModelShader < nNumSubModelShaders; cSubModelShader++)
        {
            ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
            pOverrideShader = pDigest->m_pShader;
            bool bUseAltTexture = false;
            unsigned int i;
            if (!pOverrideShader || pOverrideShader->IsMultiShader() || pOverrideShader->IsMultiTextureShader())
            {
                continue; // POTENTIAL RETAIL BUG: pDigest not advanced
            }

            ERTexture* pCurrentBaseTexture = pOverrideShader->GetRTextureForRenderPass(0);
            if (sms.m_shaderId == altShaderID)
            {
                bUseAltTexture = true;
                if (pCurrentBaseTexture && pCurrentBaseTexture->GetResId() == pAltTexture->GetResId())
                {
                    continue;
                }
            }
            else if (pCurrentBaseTexture && pCurrentBaseTexture->GetResId() == pTexture->GetResId())
            {
                continue;
            }

            unsigned int nFreeUnreferencedResourcesCount = 0;
            char szCloneNum[kCloneNameSize];
            i = 1;
            Snprintf(szCloneNum, kCloneNameSize, "clone%i", i++);
            szCloneNum[kCloneNameSize - 1] = 0;
            newResID = EChecksum::ComputeSymbol(szCloneNum, pOverrideShader->GetResId());

            while (_shaderman.IsLoaded(newResID))
            {
                if (i >= kMaxCloneNum)
                {
                    if (nFreeUnreferencedResourcesCount >= 1)
                    {
                        nFreeUnreferencedResourcesCount++;
                        break;
                    }

                    _shaderman.FreeUnreferencedResources();
                    nFreeUnreferencedResourcesCount++;
                    i = 1;
                }

                Snprintf(szCloneNum, kCloneNameSize, "clone%i", i++);
                newResID = EChecksum::ComputeSymbol(szCloneNum, pOverrideShader->GetResId());
            }

            if (nFreeUnreferencedResourcesCount > 1)
            {
                return;
            }

            ERShader* pNewShader = pOverrideShader->Clone(newResID);
            if (!pNewShader)
            {
                continue;
            }

            _shaderman.AddResource(pNewShader, newResID);
            pNewShader->AddRef();

            if (sms.m_pRShader)
            {
                sms.m_pRShader->DelRef();
            }
            sms.m_pRShader = pNewShader;
            pDigest->m_pShader->DelRef();
            pDigest->m_pShader = pNewShader;

            if (bUseAltTexture)
            {
                if (eReplaceRenderPassTexture == kReplaceSecondPassTexture)
                {
                    pNewShader->ReplaceTexture(pAltTexture, 1);
                }
                else if (eReplaceRenderPassTexture == kBothPassesTexture)
                {
                    pNewShader->ReplaceTexture(pAltTexture, 0);
                    pNewShader->ReplaceTexture(pAltTexture, 1);
                }
                else
                {
                    pNewShader->ReplaceTexture(pAltTexture, 0);
                }
            }
            else if (eReplaceRenderPassTexture == kReplaceSecondPassTexture)
            {
                pNewShader->ReplaceTexture(pTexture, 1);
            }
            else if (eReplaceRenderPassTexture == kBothPassesTexture)
            {
                pNewShader->ReplaceTexture(pTexture, 0);
                pNewShader->ReplaceTexture(pTexture, 1);
            }
            else
            {
                pNewShader->ReplaceTexture(pTexture, 0);
            }

            pDigest++;
        }
    }
}

bool EIStaticModel::HasModifiableColor()
{
    if (m_instanceData.m_pModel)
    {
        return m_instanceData.m_pModel->HasModifiableColor();
    }
    return false;
}

void EIStaticModel::ModifyColor(unsigned int materialColorOverride)
{ m_instanceData.m_materialColorOverride = materialColorOverride; }

unsigned int EIStaticModel::GetModifiableColor() { return m_instanceData.m_materialColorOverride; }

void EIStaticModel::DrawImmediate(ERC* prc, EAnimController* pAC)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (IsHidden())
    {
        return;
    }

    int nSubModels = m_instanceData.m_pModel->m_subModels.GetSize();
    ESubModel* pSubModel = NULL;
    if (nSubModels)
    {
        pSubModel = &m_instanceData.m_pModel->m_subModels[0];
    }

    const EACNodeState* pNodeStates = NULL;
    if (pAC)
    {
        pNodeStates = pAC->GetNodeStates();
    }

    for (int cSubModel = 0; cSubModel < nSubModels; cSubModel++, pSubModel++)
    {
        if (pSubModel->m_nNode != -1 && pNodeStates && (pNodeStates[pSubModel->m_nNode].flags & E_ACNS_HIDDEN))
        {
            continue;
        }

        int nSubModelShaders = pSubModel->m_subModelShaders.GetSize();
        for (int cSubModelShader = 0; cSubModelShader < nSubModelShaders; cSubModelShader++)
        {
            ESubModelShader* pSubModelShader = &pSubModel->m_subModelShaders[cSubModelShader];
            if (pSubModelShader->GetDisplayList())
            {
                pSubModelShader->m_pRShader->Select(prc, GetModifiableColor());
                pSubModelShader->DrawGeometry(prc);
            }
        }
    }
}

void EIStaticModel::DrawImmediateNoShader(ERC* prc, EAnimController* pAC)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (IsHidden())
    {
        return;
    }

    int nSubModels = m_instanceData.m_pModel->m_subModels.GetSize();
    ESubModel* pSubModel = NULL;
    if (nSubModels)
    {
        pSubModel = &m_instanceData.m_pModel->m_subModels[0];
    }

    const EACNodeState* pNodeStates = NULL;
    if (pAC)
    {
        pNodeStates = pAC->GetNodeStates();
    }

    for (int cSubModel = 0; cSubModel < nSubModels; cSubModel++, pSubModel++)
    {
        if (pSubModel->m_nNode != -1 && pNodeStates && (pNodeStates[pSubModel->m_nNode].flags & E_ACNS_HIDDEN))
        {
            continue;
        }

        int nSubModelShaders = pSubModel->m_subModelShaders.GetSize();
        ESubModelShader* pSubModelShader = &pSubModel->m_subModelShaders[0];
        for (int cSubModelShader = 0; cSubModelShader < nSubModelShaders; cSubModelShader++, pSubModelShader++)
        {
            pSubModelShader->DrawGeometry(prc);
        }
    }
}

void EIStaticModel::DrawImmediate(ERC* prc, EAnimController* pAC, unsigned int shaderId)
{
    if (!m_instanceData.m_pModel)
    {
        return;
    }

    if (IsHidden())
    {
        return;
    }

    int nSubModels = m_instanceData.m_pModel->m_subModels.GetSize();
    ESubModel* pSubModel = NULL;
    if (nSubModels)
    {
        pSubModel = &m_instanceData.m_pModel->m_subModels[0];
    }

    const EACNodeState* pNodeStates = NULL;
    if (pAC)
    {
        pNodeStates = pAC->GetNodeStates();
    }

    for (int cSubModel = 0; cSubModel < nSubModels; cSubModel++, pSubModel++)
    {
        if (pSubModel->m_nNode != -1 && pNodeStates && (pNodeStates[pSubModel->m_nNode].flags & E_ACNS_HIDDEN))
        {
            continue;
        }

        int nSubModelShaders = pSubModel->m_subModelShaders.GetSize();
        for (int cSubModelShader = 0; cSubModelShader < nSubModelShaders; cSubModelShader++)
        {
            ESubModelShader* pSubModelShader = &pSubModel->m_subModelShaders[cSubModelShader];
            if (pSubModelShader->m_shaderId == shaderId && pSubModelShader->GetDisplayList())
            {
                pSubModelShader->m_pRShader->Select(prc, GetModifiableColor());
                pSubModelShader->DrawGeometry(prc);
            }
        }
    }
}

const char* EIStaticModel::GetInstName(EInstance::InstType& type)
{
    type = kInstTypeStaticModel;
    ERModel* model = GetModel();
    if (model)
    {
        return model->GetResName();
    }
    return "Unnamed Model";
}
