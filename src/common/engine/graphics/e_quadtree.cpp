#include "common/base/core/e_bound3.h"
#include "common/base/core/e_debug.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/graphics/e_morphweightchannelnodedatapos.h"
#include "common/engine/graphics/e_animnodedatapos.h"

#include "common/engine/graphics/e_quadtree.h"
#include "common/engine/graphics/e_submodelshader.h"
#include <float.h>

unsigned int EQuadTree::kTriangleThreshold = 100;
float EQuadTree::kActualBBZHeight = 50.0f;

EQuadTree::EQuadTree(EQuadTree* pParent, EQuadTree::eQuadrants quadrant) : m_pSMS(NULL), m_parent(pParent)
{
    for (int i = 0; i < EAArrayCount(m_childQuadArr); i++)
        m_childQuadArr[i] = NULL;
    m_depth = pParent->m_depth + 1;
    m_quadrantId = quadrant;
    SetupBoundingBoxFromParent(quadrant);
    m_ActualAABBox.vMin = EVec3(FLT_MAX);
    m_ActualAABBox.vMax = EVec3(-FLT_MAX);
}

EQuadTree::EQuadTree(const EVec3& vMin, const EVec3& vMax)
{
    m_pSMS = NULL;
    m_parent = NULL;
    m_depth = 0;
    m_quadrantId = 0;

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        m_childQuadArr[i] = NULL;
    }

    m_AABBox.vMin = vMin;
    m_AABBox.vMax = vMax;
    m_ActualAABBox.vMin = EVec3(FLT_MAX);
    m_ActualAABBox.vMax = EVec3(-FLT_MAX);
}

#pragma auto_inline reset
EQuadTree::~EQuadTree()
{
    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            delete m_childQuadArr[i];
        }
        m_childQuadArr[i] = NULL;
    }
    m_parent = NULL;
}

EQuadTree* EQuadTree::GetRoot()
{
    if (m_parent)
    {
        return m_parent->GetRoot();
    }
    return this;
}

void EQuadTree::SetChild(EQuadTree::eQuadrants quadrant, EQuadTree* pChild)
{
    m_childQuadArr[quadrant] = pChild;
    if (pChild)
    {
        pChild->m_parent = this;
        pChild->m_quadrantId = quadrant;
        pChild->m_depth = m_depth + 1;
    }
}

void EQuadTree::RemoveChild(EQuadTree* pChild)
{
    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i] == pChild)
        {
            m_childQuadArr[i] = NULL;
        }
    }
}

EBound3 EQuadTree::GetChildBoundingBox(EQuadTree::eQuadrants quadrant)
{
    EVec3 vMin;
    EVec3 vMax;
    vMin = m_AABBox.vMin;
    vMax = m_AABBox.vMax;

    switch (quadrant)
    {
        case kQuadrantMinXMaxY:
            vMin[1] = 0.5f * (vMin[1] + vMax[1]);
            vMax[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMaxXMaxY:
            vMin[1] = 0.5f * (vMin[1] + vMax[1]);
            vMin[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMaxXMinY:
            vMax[1] = 0.5f * (vMin[1] + vMax[1]);
            vMin[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMinXMinY:
            vMax[1] = 0.5f * (vMin[1] + vMax[1]);
            vMax[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
    }

    EBound3 box(vMin, vMax);
    return box;
}

void EQuadTree::SetupBoundingBoxFromParent(EQuadTree::eQuadrants quadrant)
{
    EVec3 vMin;
    EVec3 vMax;
    vMin = m_parent->m_AABBox.vMin;
    vMax = m_parent->m_AABBox.vMax;

    switch (quadrant)
    {
        case kQuadrantMinXMaxY:
            vMin[1] = 0.5f * (vMin[1] + vMax[1]);
            vMax[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMaxXMaxY:
            vMin[1] = 0.5f * (vMin[1] + vMax[1]);
            vMin[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMaxXMinY:
            vMax[1] = 0.5f * (vMin[1] + vMax[1]);
            vMin[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
        case kQuadrantMinXMinY:
            vMax[1] = 0.5f * (vMin[1] + vMax[1]);
            vMax[0] = 0.5f * (vMin[0] + vMax[0]);
            break;
    }

    m_AABBox.vMin = vMin;
    m_AABBox.vMax = vMax;
}

void EQuadTree::SetQuadTreeSMS(ESubModelShader* pSMS)
{
    E_ASSERT(pSMS);

    unsigned int desiredDepth = pSMS->m_depth;
    EVec3 vMin = pSMS->m_treeAABB.vMin;
    EVec3 vMax = pSMS->m_treeAABB.vMax;
    EBound3 smsBB(vMin, vMax);

    if (desiredDepth == 0)
    {
        m_pSMS = pSMS;
        SetActualBoundingBoxFromSMS();
    }
    else
    {
        EQuadTree* pSMSParentQuadTree = ComputeParentForSMS(smsBB, desiredDepth - 1);
        E_ASSERT(pSMSParentQuadTree);
        pSMSParentQuadTree->m_childQuadArr[pSMS->m_quadrant] =
            new EQuadTree(pSMSParentQuadTree, (EQuadTree::eQuadrants)pSMS->m_quadrant);
        pSMSParentQuadTree->m_childQuadArr[pSMS->m_quadrant]->m_pSMS = pSMS;
        pSMSParentQuadTree->m_childQuadArr[pSMS->m_quadrant]->SetActualBoundingBoxFromSMS();
    }
}

void EQuadTree::SetActualBoundingBoxFromSMS()
{
    EVec3 centerOrig = m_AABBox.Center();
    m_ActualAABBox.vMin = centerOrig;
    m_ActualAABBox.vMax = centerOrig;

    float xWidth = (m_AABBox.vMax.x - m_AABBox.vMin.x) * m_pSMS->m_xscale;
    float yWidth = (m_AABBox.vMax.y - m_AABBox.vMin.y) * m_pSMS->m_yscale;

    m_ActualAABBox.vMin.x += m_pSMS->m_offset.x;
    m_ActualAABBox.vMax.x += m_pSMS->m_offset.x;
    m_ActualAABBox.vMin.y += m_pSMS->m_offset.y;
    m_ActualAABBox.vMax.y += m_pSMS->m_offset.y;

    m_ActualAABBox.vMin.x -= 0.5f * xWidth;
    m_ActualAABBox.vMin.y -= 0.5f * yWidth;
    m_ActualAABBox.vMax.x += 0.5f * xWidth;
    m_ActualAABBox.vMax.y += 0.5f * yWidth;

    m_ActualAABBox.vMin.z = -kActualBBZHeight;
    m_ActualAABBox.vMax.z = kActualBBZHeight;
}

EQuadTree* EQuadTree::ComputeParentForSMS(EBound3& smsBB, unsigned int depth)
{
    if (m_depth == depth)
    {
        if (m_AABBox.Overlap2D(smsBB.Center()))
        {
            return this;
        }
        return NULL;
    }

    if (m_depth < depth)
    {
        for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
        {
            if (m_AABBox.Overlap2D(smsBB.Center()))
            {
                if (m_childQuadArr[i] == NULL)
                {
                    EBound3 childQuadBB = GetChildBoundingBox((EQuadTree::eQuadrants)i);
                    if (childQuadBB.Overlap2D(smsBB.Center()))
                    {
                        m_childQuadArr[i] = new EQuadTree(this, (EQuadTree::eQuadrants)i);
                    }
                    else
                    {
                        continue;
                    }
                }

                EQuadTree* pTree = m_childQuadArr[i]->ComputeParentForSMS(smsBB, depth);
                if (pTree)
                {
                    return pTree;
                }
            }
        }
    }
    return NULL;
}

ESubModelShader* EQuadTree::GetSMSForPoint(const EVec3& vPos)
{
    if (!m_ActualAABBox.Overlap2D(vPos))
    {
        return NULL;
    }
    if (m_pSMS)
    {
        return m_pSMS;
    }

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            ESubModelShader* pSMS = m_childQuadArr[i]->GetSMSForPoint(vPos);
            if (pSMS)
            {
                return pSMS;
            }
        }
    }
    return NULL;
}

void EQuadTree::UpdateActualBoundingBox()
{
    if (m_pSMS != NULL)
    {
        return;
    }

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            m_childQuadArr[i]->UpdateActualBoundingBox();
            m_ActualAABBox.Add(&m_childQuadArr[i]->m_ActualAABBox.vMin, 1);
            m_ActualAABBox.Add(&m_childQuadArr[i]->m_ActualAABBox.vMax, 1);
        }
    }
}

void EQuadTree::GetSMSListForRayIntersection(EVec3 ray, TArray<ESubModelShader*, TArrayDefaultAllocator>& smsArray)
{
    if (m_pSMS)
    {
        if (m_ActualAABBox.Overlap2D(ray))
        {
            smsArray.Add(m_pSMS);
        }
        return;
    }

    if (!m_ActualAABBox.Overlap2D(ray))
    {
        return;
    }

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            m_childQuadArr[i]->GetSMSListForRayIntersection(ray, smsArray);
        }
    }
}

void EQuadTree::GetSMSListForFrustumVisibility(E3DWindow* pWin,
                                               TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray)
{
    if (m_pSMS)
    {
        if (pWin->Test(m_ActualAABBox) != E_VIS_CULLED)
        {
            smsIdArray.Add(m_pSMS->m_subModelShaderId);
        }
        return;
    }

    if (pWin->Test(m_ActualAABBox) == E_VIS_CULLED)
    {
        return;
    }

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            m_childQuadArr[i]->GetSMSListForFrustumVisibility(pWin, smsIdArray);
        }
    }
}

void EQuadTree::GetSMSListForFrustumVisibility(E3DWindow* pWin,
                                               TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray,
                                               TArray<unsigned int, TArrayDefaultAllocator>& smsCheckArray,
                                               TArray<EVec3, TArrayDefaultAllocator>& smsCenters)
{
    if (m_pSMS)
    {
        if (pWin->Test(m_ActualAABBox) != E_VIS_CULLED && smsCheckArray.Search(m_pSMS->m_subModelShaderId) != -1)
        {
            smsIdArray.Add(m_pSMS->m_subModelShaderId);
            smsCenters.Add(m_ActualAABBox.Center());
        }
    }
    else if (pWin->Test(m_ActualAABBox) != E_VIS_CULLED)
    {
        for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
        {
            if (m_childQuadArr[i])
            {
                m_childQuadArr[i]->GetSMSListForFrustumVisibility(pWin, smsIdArray, smsCheckArray, smsCenters);
            }
        }
    }
}

void EQuadTree::GetSMSList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray)
{
    if (m_pSMS)
    {
        smsIdArray.Add(m_pSMS->m_subModelShaderId);
        return;
    }

    for (unsigned int i = 0; i < EAArrayCount(m_childQuadArr); i++)
    {
        if (m_childQuadArr[i])
        {
            m_childQuadArr[i]->GetSMSList(smsIdArray);
        }
    }
}
