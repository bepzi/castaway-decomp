#include "target/game/simcacherendermgr.h"
#include "common/base/core/fvec3.h"
#include "target/game/e_simsdataman.h"
#include "target/game/memorymeterwin.h"
#include "common/engine/resource/e_ranim.h"
#include "common/base/e_standard_macros.h"

CachedSimRenderManager::CachedSimRenderManager()
{
    m_bUseBoneRendering = false;
    for (int i = 0; i < kNumRenderers; i++)
    {
        m_SimCacheRenderers[i] = NULL;
        m_bSimCacheRenderToggles[i] = false;
    }
}

void CachedSimRenderManager::Shutdown()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        RemoveOneRenderer(i);
    }
}

void CachedSimRenderManager::RemoveOneRenderer(unsigned int i)
{
    if (m_SimCacheRenderers[i] != NULL)
    {
        SAFE_DELETE(m_SimCacheRenderers[i]);
        m_bSimCacheRenderToggles[i] = false;
    }
}

void CachedSimRenderManager::RemoveAllCachedSimsForRendering()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        RemoveOneRenderer(i);
    }
}

void CachedSimRenderManager::AddSimForRendering(unsigned int index)
{
    if (m_SimCacheRenderers[index] != NULL)
    {
        RemoveOneRenderer(index);
    }
    SimModelTSC6* pModel = GetNeighborhood()->GetSimCache().GetModelFromCacheByIndex(index);
    m_SimCacheRenderers[index] = new CachedSimRenderer(pModel);
    m_SimCacheRenderers[index]->SetIndex(index);
}

void CachedSimRenderManager::AddAllCachedSimsForRendering()
{
    unsigned int nCachedSims = GetNeighborhood()->GetSimCache().GetNumCachedSims();
    for (unsigned int i = 0; i < nCachedSims; i++)
    {
        AddSimForRendering(i);
    }
}

void CachedSimRenderManager::TurnOffAllSims()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        m_bSimCacheRenderToggles[i] = false;
    }
}

void CachedSimRenderManager::SetSimRenderToggle(unsigned int index, bool b) { m_bSimCacheRenderToggles[index] = b; }

void CachedSimRenderManager::SetAllSimPositions(EVec3 vPos)
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        SetSimPosition(i, vPos);
    }
}

void CachedSimRenderManager::SetSimPosition(unsigned int index, EVec3 vPos)
{
    if (m_SimCacheRenderers[index] != NULL)
    {
        m_SimCacheRenderers[index]->SetPos(vPos);
    }
}

void CachedSimRenderManager::SetSimAnimation(unsigned int index, const char* szAnim)
{
    if (m_SimCacheRenderers[index] != NULL)
    {
        m_SimCacheRenderers[index]->SetAnim(szAnim);
    }
}

void CachedSimRenderManager::GetSimBoneOrientation(unsigned int index, int bone, EMat4& mOrient)
{
    mOrient.Id();
    if (m_SimCacheRenderers[index] != NULL)
    {
        m_SimCacheRenderers[index]->GetBoneOrientation(bone, mOrient);
    }
}

void CachedSimRenderManager::Update()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        if (m_bSimCacheRenderToggles[i] && m_SimCacheRenderers[i] != NULL)
        {
            m_SimCacheRenderers[i]->Update();
        }
    }
}

void CachedSimRenderManager::Render(ERC* prc)
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        if (m_bSimCacheRenderToggles[i] && m_SimCacheRenderers[i] != NULL)
        {
            m_SimCacheRenderers[i]->Render(prc);
        }
    }
}

void CachedSimRenderManager::TurnOnBoneRendering()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        if (m_SimCacheRenderers[i] != NULL)
        {
            m_SimCacheRenderers[i]->TurnOnBoneRendering();
        }
    }
}

void CachedSimRenderManager::TurnOffBoneRendering()
{
    for (int i = 0; i < kNumRenderers; i++)
    {
        if (m_SimCacheRenderers[i] != NULL)
        {
            m_SimCacheRenderers[i]->TurnOffBoneRendering();
        }
    }
}
