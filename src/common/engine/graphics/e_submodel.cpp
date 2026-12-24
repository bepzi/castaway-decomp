#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/graphics/e_quadtree.h"

ESubModel::ESubModel() { m_pParent = NULL; }

ESubModel::~ESubModel()
{
    m_pParent = NULL;
    m_quadTreeMap.DeleteAll();
}

void ESubModel::DelRefSubResources()
{
    for (int c = 0; c < m_subModelShaders.GetSize(); c++)
    {
        m_subModelShaders[c].DelRefSubResources();
    }
}

void ESubModel::AddRefSubResources()
{
    for (int c = 0; c < m_subModelShaders.GetSize(); c++)
    {
        m_subModelShaders[c].AddRefSubResources();
    }
}

bool ESubModel::TryIncrementSubResources()
{
    for (int c = 0; c < m_subModelShaders.GetSize(); c++)
    {
        if (m_subModelShaders[c].TryIncrementSubResources())
        {
            continue;
        }

        for (int undo = c - 1; undo >= 0; undo--)
        {
            m_subModelShaders[undo].DelRefSubResources();
        }
        return false;
    }
    return true;
}

void ESubModel::Read(EFile* s, int modelVersion)
{
    s->Read(&m_nNode, sizeof(m_nNode));
    if (modelVersion > 66)
    {
        unsigned int numTrees;
        s->Read(&numTrees, sizeof(numTrees));
        for (unsigned int i = 0; i < numTrees; i++)
        {
            unsigned int shaderId;
            EVec3 vMin;
            EVec3 vMax;
            s->Read(&shaderId, sizeof(shaderId));
            s->Read(&vMin, sizeof(vMin));
            s->Read(&vMax, sizeof(vMax));
            EQuadTree* pTree = new EQuadTree(vMin, vMax);
            m_quadTreeMap.Insert(shaderId, pTree, false);
        }
    }

    int count;
    s->Read(&count, sizeof(count));
    m_subModelShaders.SetSize(0, 0);
    m_subModelShaders.SetSize(count, 0);

    for (int i = 0; i < count; i++)
    {
        if (m_pParent && m_pParent->GetNumLattices())
        {
            m_subModelShaders[i].m_bMainHeapAlloc = true;
        }
        m_subModelShaders[i].m_pParent = this;
        m_subModelShaders[i].Read(s, modelVersion);
    }
}

void ESubModel::Draw(ERC* prc)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].Draw(prc);
    }
}

void ESubModel::DrawGeometry(ERC* prc)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].DrawGeometry(prc);
    }
}

void ESubModel::DrawAsShadow(ERC* prc)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].DrawAsShadow(prc);
    }
}

void ESubModel::DrawWireFrame(ERC* prc)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].DrawWireFrame(prc);
    }
}

void ESubModel::BuildDisplayList(bool keepStripData, const char* owner, bool wallMode, float minX, float maxX)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].BuildDisplayList(keepStripData, owner, wallMode, minX, maxX);
    }
}

void ESubModel::BuildDisplayList(ESMBuildDisplayListData* pDataExchange)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].BuildDisplayList(pDataExchange);
    }
}

void ESubModel::GetMinMaxX(float* minX, float* maxX)
{
    for (int cSubModelShader = 0; cSubModelShader < m_subModelShaders.GetSize(); cSubModelShader++)
    {
        m_subModelShaders[cSubModelShader].GetMinMaxX(minX, maxX);
    }
}

bool ESubModel::BuildDisplayListStripsMorph()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].BuildDisplayListStripsMorph();
    }
    return true;
}

void ESubModel::ResetStripsMorph()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].ResetStripsMorph();
    }
}

bool ESubModel::ApplyMorphTargetsToStripsMorph(float* currentBrowseMorphTargetWeightList,
                                               float* userSelectedMorphTargetWeightList)
{
    bool status = true;
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        status = status & m_subModelShaders[i].ApplyMorphTargetsToStripsMorph(currentBrowseMorphTargetWeightList,
                                                                              userSelectedMorphTargetWeightList);
    }
    return status;
}

void ESubModel::ApplyLatticesToStripsMorph()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].ApplyLatticesToStripsMorph();
    }
}

void ESubModel::AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].AllocateMorphTargetArray(numCurrentBrowseMorphTargets, numMorphRegions);
    }
}

bool ESubModel::RegisterCurrentBrowseMorphTarget(ESubModel* pMorphTarget, int currentBrowseMorphTargetIndex)
{
    bool status = false;
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        status = m_subModelShaders[i].RegisterCurrentBrowseMorphTarget(&pMorphTarget->m_subModelShaders[i],
                                                                       currentBrowseMorphTargetIndex);
    }
    return status;
}

void ESubModel::UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].UnregisterCurrentBrowseMorphTarget(currentBrowseMorphTargetIndex);
    }
}

void ESubModel::UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].UnregisterUserSelectedMorphTarget(userSelectedMorphTargetIndex);
    }
}

void ESubModel::PromoteCurrentBrowseMorphTarget(int* currentBrowseMorphTargetIndexArray, int morphRegionIndex)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].PromoteCurrentBrowseMorphTarget(currentBrowseMorphTargetIndexArray, morphRegionIndex);
    }
}

bool ESubModel::CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList)
{
    bool status = true;
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        if (!m_subModelShaders[i].CreateLatticeList(volumeList))
        {
            status = false;
        }
    }
    return status;
}

void ESubModel::CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].CreateLatticeParameterVerts(volumeList);
    }
}

void ESubModel::FreeLatticeResource()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].FreeLatticeResource();
    }
}

void ESubModel::FreeStripResource()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].FreeStripResource(false);
    }
}

void ESubModel::FreeMorphStripResource()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].FreeMorphStripResource();
    }
}

bool ESubModel::HasModifiableColor()
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        if (m_subModelShaders[i].CanColorBeModified())
        {
            return true;
        }
    }
    return false;
}

void ESubModel::ModifyColor(unsigned int color)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].ModifyColor(color);
    }
}

bool ESubModel::GetModifiableColor(unsigned int& color)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        if (m_subModelShaders[i].CanColorBeModified())
        {
            color = m_subModelShaders[i].GetModifiableColor();
            return true;
        }
    }
    return false;
}

void ESubModel::TransformModelUV(const EVec2& scale,
                                 const EVec2& translate,
                                 unsigned int altShaderID,
                                 const EVec2& altScale,
                                 const EVec2& altTranslate,
                                 bool bIsWeldable,
                                 bool bTranslateFirstUV)
{
    for (int i = 0; i < m_subModelShaders.GetSize(); i++)
    {
        m_subModelShaders[i].TransformModelUV(scale, translate, altShaderID, altScale, altTranslate, bIsWeldable,
                                              bTranslateFirstUV);
    }
}

bool ESubModel::RaycastIntersection(const EVec3& ray_pos_unModified,
                                    const EVec3& ray_pos,
                                    const EVec3& ray_dir,
                                    EVec3& hit_pos,
                                    float& hit_dist,
                                    bool bFirst,
                                    bool bIgnoreLast,
                                    RaycastLastHit* lastHit)
{
    bool bHit = false;
    if (lastHit && lastHit->iSubModelShader != -1 && !bIgnoreLast &&
        m_subModelShaders[lastHit->iSubModelShader].RaycastIntersection(ray_pos, ray_dir, hit_pos, hit_dist, bFirst,
                                                                        false, lastHit))
    {
        return true;
    }

    for (RBIteratorPtrType* iter = m_quadTreeMap.Head(); iter; iter = m_quadTreeMap.Next(iter))
    {
        EQuadTree* pTree = m_quadTreeMap.GetValue(iter);
        TArray<ESubModelShader*, TArrayDefaultAllocator> smsArray;
        pTree->GetSMSListForRayIntersection(ray_pos_unModified, smsArray);

        int numSMSPotentialHits = smsArray.GetSize();
        for (int i = 0; i < numSMSPotentialHits; i++)
        {
            ESubModelShader* pShader = smsArray[i];
            if (pShader->RaycastIntersection(ray_pos, ray_dir, hit_pos, hit_dist, bFirst, true, lastHit))
            {
                bHit = true;
                if (lastHit)
                {
                    lastHit->iSubModelShader = pShader->m_subModelShaderId;
                }
                if (bFirst)
                {
                    return true;
                }
                break;
            }
        }
    }
    return bHit;
}

void ESubModel::CreateQuadTrees()
{
    unsigned int nSMS = m_subModelShaders.GetSize();
    if (nSMS)
    {
        if (m_subModelShaders[0].m_quadrant < 0)
        {
            return;
        }
        if (!m_quadTreeMap.GetSize())
        {
            return;
        }
    }

    for (unsigned int i = 0; i < nSMS; i++)
    {
        ESubModelShader* pSMS = &m_subModelShaders[i];
        EQuadTree* pTree = NULL;
        m_quadTreeMap.Find(pSMS->m_shaderId, &pTree);
        pTree->SetQuadTreeSMS(pSMS);
        pSMS->m_subModelShaderId = i;
    }

    for (RBIteratorPtrType* iter = m_quadTreeMap.Head(); iter; iter = m_quadTreeMap.Next(iter))
    {
        EQuadTree* pTree = m_quadTreeMap.GetValue(iter);
        pTree->UpdateActualBoundingBox();
    }
}
