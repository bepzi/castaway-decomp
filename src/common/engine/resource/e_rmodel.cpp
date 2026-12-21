#include "common/engine/resource/eattachmentvert.h"
#include "common/base/core/e_debug.h"
#include "common/engine/graphics/esmbuilddisplaylistdata.h"
#include "common/base/core/lightinfo.h"
#include "common/engine/resource/bsplinevolume.h"
#include "common/base/core/e_ndummy.h"
#include "common/base/core/e_ncamera.h"
#include "common/base/core/e_dataheader.h"
#include <string.h>
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/base/e_standard_macros.h"
#include <EASTL/hash_map.h>
#include <EASTL/internal/hashtable.h>
#include "common/base/core/e_floattree.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_allocgroup.h"
#include "target/game/assets/models.h"

static eastl::hash_map<unsigned int, bool>* weWantFourBones;
static float _collideAnimMaxRot = ANGLE_DTOR(90.0f);
E_IMPLEMENT_TYPE(ERModel, 4);

void ERModel::InitializeWhatShouldBeMetaData()
{
    weWantFourBones = new eastl::hash_map<unsigned int, bool>;
    (*weWantFourBones)[kModel_ispalmtreeleaf] = true;
}

ERModel::ERModel()
    : m_boundSphere(0.0f)
    , m_scaler(1.0f)
    , m_matsInDLs(false)
    , m_currentBrowseMorphTargetArray(NULL)
    , m_currentBrowseMorphTargetWeightArray(NULL)
    , m_currentBrowseMorphTargetArraySize(0)
    , m_userSelectedMorphTargetArray(NULL)
    , m_userSelectedMorphTargetWeightArray(NULL)
    , m_userSelectedMorphTargetArraySize(0)
    , m_hasAlphaShaders(false)
{
    m_attachColor = 0;
    m_attachID = -1;
    m_numAttachVerts = 0;
    m_attachmentVerts = NULL;
    m_numLightPos = 0;
    m_pmScale = NULL;
    m_flags = 0;
    m_modelUVTransformed = false;
    m_morphDirty = true;
    m_shouldFullyAnimate = false;
    m_boundBox.vMin = m_boundBox.vMax = EVec3(0.0f);
    m_localBoundBox.vMin = m_localBoundBox.vMax = EVec3(0.0f);
    memset(m_lightPosition, 0, sizeof(m_lightPosition));
}

inline void ERModel::operator delete(void* p) { _modelman.Free(p); }

ERModel::~ERModel()
{
    DeallocateScaleMatrix();
    if (m_attachmentVerts)
    {
        _modelman.Free(m_attachmentVerts);
        m_attachmentVerts = NULL;
    }
    m_attachColor = 0;
    m_attachID = -1;
    m_numAttachVerts = 0;
    MainHeap()->Free(m_userSelectedMorphTargetArray);
    m_userSelectedMorphTargetArray = NULL;
    MainHeap()->Free(m_userSelectedMorphTargetWeightArray);
    m_userSelectedMorphTargetWeightArray = NULL;
    m_userSelectedMorphTargetArraySize = 0;
    MainHeap()->Free(m_currentBrowseMorphTargetArray);
    m_currentBrowseMorphTargetArray = NULL;
    MainHeap()->Free(m_currentBrowseMorphTargetWeightArray);
    m_currentBrowseMorphTargetWeightArray = NULL;
    m_currentBrowseMorphTargetArraySize = 0;
}

void ERModel::Refresh(EFile* pFile)
{
    if (pFile)
    {
        LoadModel(pFile);
    }
}

void ERModel::DelRefSubResources()
{
    for (int c = 0; c < m_subModels.GetSize(); c++)
    {
        m_subModels[c].DelRefSubResources();
    }
}

void ERModel::AddRefSubResources()
{
    for (int c = 0; c < m_subModels.GetSize(); c++)
    {
        m_subModels[c].AddRefSubResources();
    }
}

bool ERModel::TryIncrementSubResources()
{
    for (int c = 0; c < m_subModels.GetSize(); c++)
    {
        if (!m_subModels[c].TryIncrementSubResources())
        {
            for (int undo = c - 1; undo >= 0; undo--)
            {
                m_subModels[undo].DelRefSubResources();
            }
            return false;
        }
    }
    return true;
}

static inline bool ReadFlag(EFile* s)
{
    unsigned char b;
    s->Read(&b, 1);
    return b != 0;
}

template <class T, class A>
void CopyTArray(TArray<T, A>& array, EFile* s)
{
    int count;
    s->Read(&count, sizeof(count));
    array.SetSize(0, 0);
    array.SetSize(count, 0);
    for (int i = 0; i < count; i++)
    {
        array[i].Read(s);
    }
}

void ERModel::LoadFromFile(EFile* s)
{
    if (!s)
    {
        return;
    }
    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*s, 'MODL', 57, 69))
    {
        return;
    }
    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    DeallocateScaleMatrix();
    m_flags = 0;
    s->Read(&m_numLightPos, sizeof(m_numLightPos));
    s->Read(m_lightPosition, sizeof(m_lightPosition));
    s->Read(&m_attachColor, 1);
    s->Read(&m_numAttachVerts, sizeof(m_numAttachVerts));
    if (m_attachmentVerts)
    {
        _modelman.Free(m_attachmentVerts);
        m_attachmentVerts = NULL;
    }
    if (m_numAttachVerts)
    {
        m_attachmentVerts = (EAttachmentVert*)_modelman.Alloc(m_numAttachVerts << 6, 16);
        s->Read(m_attachmentVerts, m_numAttachVerts << 6);
    }
    CopyTArray(m_latticeList, s);
    CopyTArray(m_dummies, s);
    CopyTArray(m_cameras, s);
    CopyTArray(m_lightInfos, s);
    m_mdfData.drawSorted = ReadFlag(s);
    s->Read(&m_scaler, sizeof(m_scaler));
    unsigned int size;
    s->Read(&size, sizeof(size));
    m_subModels.SetSize(0, 0);
    m_subModels.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        m_subModels[i].m_pParent = this;
        m_subModels[i].Read(s, resourceHeader.m_nVersion);
    }
    s->Read(&m_boundSphere, sizeof(m_boundSphere));
    s->Read(&m_boundBox, sizeof(m_boundBox));
    s->Read(&m_localBoundBox, sizeof(m_localBoundBox));
    s->Read(&m_flags, 1);
    m_matsInDLs = ReadFlag(s);
    m_mdfData.intVerts = ReadFlag(s);
    m_mdfData.drawSorted = ReadFlag(s);
    if (resourceHeader.m_nVersion >= 69)
    {
        m_mdfData.castsShadows = ReadFlag(s);
        m_mdfData.receivesShadows = ReadFlag(s);
        m_mdfData.dynamicSubdivision = ReadFlag(s);
    }
    FinishLoad(m_flags);
}

void ERModel::LoadModel(EFile* s)
{
    if (s)
    {
        LoadFromFile(s);
    }
}

void ERModel::FinishLoad(char flags)
{
    unsigned int id = GetResId();
    if (weWantFourBones->find(id) != weWantFourBones->end())
    {
        m_shouldFullyAnimate = true;
    }
    else
    {
        m_shouldFullyAnimate = false;
    }
    m_mdfData.hierarchical = flags & 1;
    m_mdfData.weldable = (flags >> 1) & 1;
    m_mdfData.dontFrontPlaneFade = (flags >> 2) & 1;
    m_mdfData.isWall = false;
    m_mdfData.morphTarget = (flags >> 4) & 1;
    m_mdfData.useLattice = (flags >> 5) & 1;
    m_mdfData.dontInterestFade = (flags >> 6) & 1;
    m_mdfData.dontCull = (flags >> 7) & 1;
    float minX = 1.0e8f;
    float maxX = -1.0e8f;
    if (m_mdfData.isWall)
    {
        for (int c = 0; c < m_subModels.GetSize(); c++)
        {
            m_subModels[c].GetMinMaxX(&minX, &maxX);
        }
    }
    for (int c = 0; c < m_subModels.GetSize(); c++)
    {
        m_subModels[c].CreateQuadTrees();
    }
    if (m_mdfData.useLattice)
    {
        CreateLatticeParameterVerts();
    }
    if (!m_mdfData.morphTarget)
    {
        ESMBuildDisplayListData data(GetResName(), &m_mdfData, minX, maxX);
        for (int c = 0; c < m_subModels.GetSize(); c++)
        {
            m_subModels[c].BuildDisplayList(&data);
        }
        m_hasAlphaShaders = data.blHasAlphaShader_out;
    }
}

int ERModel::GetShaderCount()
{
    int nShaders = 0;
    for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
    {
        nShaders += m_subModels[cSubModel].m_subModelShaders.GetSize();
    }
    return nShaders;
}

EMat4* ERModel::GetScaleMatrix()
{
    if (!m_pmScale)
    {
        m_pmScale = (EMat4*)_modelman.Alloc(sizeof(EMat4), 16);
        if (0.0f != ((const ERModel*)this)->m_scaler)
        {
            m_pmScale->Scale(m_scaler);
        }
        else
        {
            m_pmScale->Id();
        }
    }
    return m_pmScale;
}

void ERModel::DeallocateScaleMatrix()
{
    if (m_pmScale)
    {
        _modelman.Free(m_pmScale);
        m_pmScale = NULL;
    }
}

void ERModel::CalcOrientedBoundSphere(const EMat4& mOrient, EBoundSphere& sphereOut)
{
    float maxScale = mOrient.GetMaxScale();
    sphereOut.vCenter = m_boundSphere.vCenter * mOrient;
    sphereOut.radius = m_boundSphere.radius * maxScale;
}

void ERModel::DrawGeometry(ERC* prc)
{
    for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
    {
        m_subModels[cSubModel].DrawGeometry(prc);
    }
}

void ERModel::DrawAsShadow(ERC* prc)
{
    for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
    {
        m_subModels[cSubModel].DrawAsShadow(prc);
    }
}

void ERModel::Draw(ERC* prc)
{
    for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
    {
        m_subModels[cSubModel].Draw(prc);
    }
}

static inline void MakePlane(EVec4& plane, const EVec3& point, const EVec3& normal)
{
    (EVec3&)plane = normal;
    ((EVec3&)plane).Normalize();
    plane.w = 1.0f;
    plane.w = -(point * (EVec3&)plane);
}

void ERModel::DrawHierarchical(ERC* prc, EMat4* mNodes, EACNodeState* nodeStates, int nNodes)
{
    if (nNodes)
    {
        if (mNodes)
        {
            if (m_matsInDLs)
            {
                prc->ModelMatrixList(mNodes, nNodes);
            }
            else
            {
                prc->ModelMatrices(mNodes, nNodes);
            }
            E3DWindow* pWindow = EWindow::m_pCurrent3DWindow;
            if (m_mdfData.drawSorted && pWindow)
            {
                EVec4 vPlane;
                MakePlane(vPlane, EWindow::m_pCurrent3DWindow->m_lookPos, EWindow::m_pCurrent3DWindow->m_lookDir);
                TFloatTree<ESubModel*> sortedSubModels;
                for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
                {
                    if (m_subModels[cSubModel].m_nNode >= 0)
                    {
                        if (!(nodeStates[m_subModels[cSubModel].m_nNode].flags & E_ACNS_HIDDEN))
                        {
                            float dist = vPlane.x * mNodes[m_subModels[cSubModel].m_nNode][3].x +
                                         vPlane.y * mNodes[m_subModels[cSubModel].m_nNode][3].y +
                                         vPlane.z * mNodes[m_subModels[cSubModel].m_nNode][3].z + vPlane.w;
                            sortedSubModels.Insert(dist, (unsigned int)&m_subModels[cSubModel], true);
                        }
                    }
                    else
                    {
                        m_subModels[cSubModel].Draw(prc);
                    }
                }
                FTIteratorPtrType* fi = sortedSubModels.Tail();
                while (fi)
                {
                    TFloatTree<ESubModel*>::GetValue(fi)->Draw(prc);
                    fi = EFloatTree::Last(fi);
                }
                sortedSubModels.RemoveAll();
            }
            else
            {
                for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
                {
                    int nodeIx = m_subModels[cSubModel].m_nNode;
                    if (nodeIx >= 0)
                    {
                        if (nodeStates[nodeIx].flags & E_ACNS_HIDDEN)
                        {
                            continue;
                        }
                    }
                    m_subModels[cSubModel].Draw(prc);
                }
            }
        }
    }
}

inline int ERoundToInt(float f) { return (int)(f + (f < 0.0f ? -0.5f : 0.5f)); }

inline void EGetIntVertPos(EVec3& v, const void* vertPositions, unsigned int cv)
{
    const short* ps = (const short*)vertPositions;
    for (int d = 0; d < 3; d++)
    {
        v[d] = (float)ps[cv * 4 + d];
    }
}

struct EWeldVert
{
    EVec3 GetPos(bool intVerts) const
    {
        if (intVerts)
        {
            short* ps = (short*)pvPos;
            return EVec3((float)ps[0], (float)ps[1], (float)ps[2]);
        }
        return (*(EVec3*)pvPos);
    }
    void SetPos(const EVec3& v, bool intVerts)
    {
        if (intVerts)
        {
            short* ps = (short*)pvPos;
            for (int d = 0; d < 3; d++)
            {
                ps[d] = (short)ERoundToInt(v[d]);
            }
        }
        else
        {
            *(EVec3*)pvPos = v;
        }
    }

    void* pvPos;
    signed char* normal;
    unsigned char changed;
};

void ERModel::WeldSharedVerts(ERModel* pOther, float weldDistance)
{
    static const int kNumModels = 2;
    if (!this || !pOther)
    {
        return;
    }
    if (!IsWeldable() || !pOther->IsWeldable())
    {
        return;
    }
    bool intVerts = IsIntVerts();
    weldDistance = weldDistance / m_scaler;
    float wd2 = weldDistance * weldDistance;
    ERModel* pModels[kNumModels];
    pModels[0] = this;
    pModels[1] = pOther;
    int longestAxis = 0;
    float longestAxisLength;
    for (int d = 0; d < 3; d++)
    {
        float axisLength = m_boundBox.vMax[d] - m_boundBox.vMin[d];
        if (d == 0 || axisLength > longestAxisLength)
        {
            longestAxis = d;
            longestAxisLength = axisLength;
        }
    }
    EAllocGroup ag(0x1000);
    TFloatTree<EWeldVert*> weldVerts[kNumModels];
    int csm;
    for (int cm = 0; cm < kNumModels; cm++)
    {
        for (csm = 0; csm < pModels[cm]->m_subModels.GetSize(); csm++)
        {
            ESubModel* psm = &pModels[cm]->m_subModels[csm];
            for (int csms = 0; csms < psm->GetSubModelShaders().GetSize(); csms++)
            {
                ESubModelShader* psms = &psm->GetSubModelShaders()[csms];
                for (int cstrip = 0; cstrip < psms->GetStrips().GetSize(); cstrip++)
                {
                    ESMSStrip* pstrip = &psms->GetStrips()[cstrip];
                    for (unsigned int cv = 0; cv < pstrip->nVerts; cv++)
                    {
                        EWeldVert* pwv = (EWeldVert*)ag.Alloc(sizeof(*pwv), 0x20);
                        float longestAxisValue;
                        if (intVerts)
                        {
                            pwv->pvPos = (short*)pstrip->vertPositions + cv * 4;
                            longestAxisValue = (float)((const short*)pwv->pvPos)[(unsigned int)longestAxis];
                        }
                        else
                        {
                            pwv->pvPos = (float*)pstrip->vertPositions + cv * 4;
                            longestAxisValue = ((const float*)pwv->pvPos)[(unsigned int)longestAxis];
                        }
                        if (pstrip->vertNormals)
                        {
                            pwv->normal = pstrip->vertNormals + cv * 4;
                        }
                        else
                        {
                            pwv->normal = NULL;
                        }
                        pwv->changed = 0;
                        weldVerts[cm].Insert(longestAxisValue, (unsigned int)pwv, true);
                    }
                }
            }
        }
    }
    for (csm = 0; csm < pModels[1]->m_subModels.GetSize(); csm++)
    {
        ESubModel* psm = &pModels[1]->m_subModels[csm];
        for (int csms = 0; csms < psm->GetSubModelShaders().GetSize(); csms++)
        {
            ESubModelShader* psms = &psm->GetSubModelShaders()[csms];
            for (int cstrip = 0; cstrip < psms->GetStrips().GetSize(); cstrip++)
            {
                ESMSStrip* pstrip = &psms->GetStrips()[cstrip];
                unsigned int cv = 0;
                if (pstrip->nVerts == 0)
                {
                    continue;
                }
                for (; cv < pstrip->nVerts; cv++)
                {
                    EVec3 vPos;
                    if (intVerts)
                    {
                        EGetIntVertPos(vPos, pstrip->vertPositions, cv);
                    }
                    else
                    {
                        vPos = (*(EVec3*)((float*)pstrip->vertPositions + cv * 4));
                    }
                    float axisPos = vPos[longestAxis];
                    EVec3 vTotalPos[kNumModels];
                    EVec3 vTotalNormal[kNumModels];
                    int nWelds[kNumModels];
                    FTIteratorPtrType* i[kNumModels];
                    for (int cnm = 0; cnm < kNumModels; cnm++)
                    {
                        vTotalPos[cnm] = EVec3(0.0f);
                        vTotalNormal[cnm] = EVec3(0.0f);
                        nWelds[cnm] = 0;
                        i[cnm] = weldVerts[cnm].Insert(axisPos, 0, true);
                        for (FTIteratorPtrType* li = weldVerts[cnm].Last(i[cnm]); li != NULL;
                             li = weldVerts[cnm].Last(li))
                        {
                            float key = weldVerts[cnm].GetKey(li);
                            if (axisPos - key > weldDistance)
                            {
                                break;
                            }
                            EWeldVert* pwv = weldVerts[cnm].GetValue(li);
                            if (!pwv->changed)
                            {
                                EVec3 pwvPos = pwv->GetPos(IsIntVerts());
                                if ((pwvPos - vPos).MagSq() < wd2)
                                {
                                    vTotalPos[cnm] += pwvPos;
                                    if (pwv->normal)
                                    {
                                        EVec3 vNormal;
                                        vNormal.FromS8s(pwv->normal);
                                        vTotalNormal[cnm] += vNormal;
                                    }
                                    nWelds[cnm]++;
                                }
                            }
                        }
                        for (FTIteratorPtrType* ni = weldVerts[cnm].Next(i[cnm]); ni != NULL;
                             ni = weldVerts[cnm].Next(ni))
                        {
                            float key = weldVerts[cnm].GetKey(ni);
                            if (key - axisPos > weldDistance)
                            {
                                break;
                            }
                            EWeldVert* pwv = weldVerts[cnm].GetValue(ni);
                            if (!pwv->changed)
                            {
                                EVec3 pwvPos = pwv->GetPos(IsIntVerts());
                                if ((pwvPos - vPos).MagSq() < wd2)
                                {
                                    vTotalPos[cnm] += pwvPos;
                                    if (pwv->normal)
                                    {
                                        EVec3 vNormal;
                                        vNormal.FromS8s(pwv->normal);
                                        vTotalNormal[cnm] += vNormal;
                                    }
                                    nWelds[cnm]++;
                                }
                            }
                        }
                        if (nWelds[0] == 0)
                        {
                            break;
                        }
                    }
                    if (nWelds[0] > 0 && nWelds[1] > 0)
                    {
                        EVec3 vAveragePos = 0.5f * (vTotalPos[0] / (float)nWelds[0] + vTotalPos[1] / nWelds[1]);
                        // RETAIL BUG (possibly intentional): only this model's normals are averaged; vTotalNormal[1] is summed above and never read
                        EVec3 vAverageNormal = vTotalNormal[0] / nWelds[0];
                        vAverageNormal.Normalize();
                        for (int cnm = 0; cnm < kNumModels; cnm++)
                        {
                            for (FTIteratorPtrType* li = weldVerts[cnm].Last(i[cnm]); li != NULL;
                                 li = weldVerts[cnm].Last(li))
                            {
                                float key = weldVerts[cnm].GetKey(li);
                                if (axisPos - key > weldDistance)
                                {
                                    break;
                                }
                                EWeldVert* pwv = weldVerts[cnm].GetValue(li);
                                if (!pwv->changed)
                                {
                                    EVec3 pwvPos = pwv->GetPos(IsIntVerts());
                                    if ((pwvPos - vPos).MagSq() < wd2)
                                    {
                                        pwv->SetPos(vAveragePos, IsIntVerts());
                                        if (pwv->normal)
                                        {
                                            vAverageNormal.ToS8s(pwv->normal);
                                        }
                                        pwv->changed = 1;
                                    }
                                }
                            }
                            for (FTIteratorPtrType* ni = weldVerts[cnm].Next(i[cnm]); ni != NULL;
                                 ni = weldVerts[cnm].Next(ni))
                            {
                                float key = weldVerts[cnm].GetKey(ni);
                                if (key - axisPos > weldDistance)
                                {
                                    break;
                                }
                                EWeldVert* pwv = weldVerts[cnm].GetValue(ni);
                                if (!pwv->changed)
                                {
                                    EVec3 pwvPos = pwv->GetPos(IsIntVerts());
                                    if ((pwvPos - vPos).MagSq() < wd2)
                                    {
                                        pwv->SetPos(vAveragePos, IsIntVerts());
                                        if (pwv->normal)
                                        {
                                            vAverageNormal.ToS8s(pwv->normal);
                                        }
                                        pwv->changed = 1;
                                    }
                                }
                            }
                        }
                    }
                    if (nWelds[0] != 0)
                    {
                        weldVerts[1].Remove(i[1]);
                    }
                    weldVerts[0].Remove(i[0]);
                }
            }
        }
    }
    weldVerts[1].RemoveAll();
    weldVerts[0].RemoveAll();
}

void ERModel::RebuildAfterWelding() {}

void ERModel::AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions)
{
    if (m_userSelectedMorphTargetArray)
    {
        MainHeap()->Free(m_userSelectedMorphTargetArray);
        m_userSelectedMorphTargetArray = NULL;
    }
    if (m_userSelectedMorphTargetWeightArray)
    {
        MainHeap()->Free(m_userSelectedMorphTargetWeightArray);
        m_userSelectedMorphTargetWeightArray = NULL;
    }
    if (m_currentBrowseMorphTargetArray)
    {
        MainHeap()->Free(m_currentBrowseMorphTargetArray);
        m_currentBrowseMorphTargetArray = NULL;
    }
    if (m_currentBrowseMorphTargetWeightArray)
    {
        MainHeap()->Free(m_currentBrowseMorphTargetWeightArray);
        m_currentBrowseMorphTargetWeightArray = NULL;
    }
    m_userSelectedMorphTargetArraySize = numMorphRegions * 2;
    m_userSelectedMorphTargetArray = (ERModel**)MainHeap()->MallocWrapper(
        m_userSelectedMorphTargetArraySize * sizeof(*m_userSelectedMorphTargetArray), 0);
    m_userSelectedMorphTargetWeightArray = (float*)MainHeap()->MallocWrapper(
        m_userSelectedMorphTargetArraySize * sizeof(*m_userSelectedMorphTargetWeightArray), 0);
    m_currentBrowseMorphTargetArraySize = numCurrentBrowseMorphTargets;
    m_currentBrowseMorphTargetArray = (ERModel**)MainHeap()->MallocWrapper(
        m_currentBrowseMorphTargetArraySize * sizeof(*m_currentBrowseMorphTargetArray), 0);
    m_currentBrowseMorphTargetWeightArray = (float*)MainHeap()->MallocWrapper(
        m_currentBrowseMorphTargetArraySize * sizeof(*m_currentBrowseMorphTargetWeightArray), 0);
    for (int i = 0; i < m_userSelectedMorphTargetArraySize; i++)
    {
        m_userSelectedMorphTargetArray[i] = NULL;
        m_userSelectedMorphTargetWeightArray[i] = 0.0f;
    }
    for (int i = 0; i < m_currentBrowseMorphTargetArraySize; i++)
    {
        m_currentBrowseMorphTargetArray[i] = NULL;
        m_currentBrowseMorphTargetWeightArray[i] = 0.0f;
    }
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].AllocateMorphTargetArray(numCurrentBrowseMorphTargets, numMorphRegions);
    }
}

bool ERModel::RegisterCurrentBrowseMorphTarget(ERModel* pMorphTarget, int currentBrowseMorphTargetIndex)
{
    if (currentBrowseMorphTargetIndex < 0 || currentBrowseMorphTargetIndex > m_currentBrowseMorphTargetArraySize)
    {
        return false;
    }
    if (m_subModels.GetSize() != pMorphTarget->m_subModels.GetSize())
    {
        return false;
    }
    if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] &&
        m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] != pMorphTarget)
    {
        UnregisterCurrentBrowseMorphTarget(m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex]);
        m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL;
        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
    }
    if (!m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex])
    {
        m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = pMorphTarget;
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            m_subModels[i].RegisterCurrentBrowseMorphTarget(&pMorphTarget->m_subModels[i],
                                                            currentBrowseMorphTargetIndex);
        }
        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
    }
    return true;
}

ERModel* ERModel::RegisterCurrentBrowseMorphTarget(unsigned int morphTargetId, int currentBrowseMorphTargetIndex)
{
    ERModel* pMorphTarget = _modelman.AddRef(morphTargetId, NULL, 0);
    if (!pMorphTarget)
    {
        return NULL;
    }
    bool status = RegisterCurrentBrowseMorphTarget(pMorphTarget, currentBrowseMorphTargetIndex);
    if (status)
    {
        return pMorphTarget;
    }
    pMorphTarget->DelRef();
    return NULL;
}

void ERModel::UnregisterAllMorphTargets()
{
    for (int currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
         currentBrowseMorphTargetIndex++)
    {
        UnregisterCurrentBrowseMorphTarget(currentBrowseMorphTargetIndex);
    }
    for (int userSelectedMorphTargetIndex = 0; userSelectedMorphTargetIndex < m_userSelectedMorphTargetArraySize;
         userSelectedMorphTargetIndex++)
    {
        UnregisterUserSelectedMorphTarget(userSelectedMorphTargetIndex);
    }
}

void ERModel::UnregisterCurrentBrowseMorphTargets()
{
    if (m_currentBrowseMorphTargetArraySize)
    {
        for (int morphTargetIndex = 0; morphTargetIndex < m_currentBrowseMorphTargetArraySize; morphTargetIndex++)
        {
            if (m_currentBrowseMorphTargetArray[morphTargetIndex])
            {
                UnregisterCurrentBrowseMorphTarget(morphTargetIndex);
            }
        }
    }
}

#pragma auto_inline off
void ERModel::UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex)
{
    if (m_currentBrowseMorphTargetArraySize)
    {
        if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex])
        {
            if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex]->GetNumRefs() > 0)
            {
                m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex]->DelRef();
                m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL;
                m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
                for (int i = 0; i < m_subModels.GetSize(); i++)
                {
                    m_subModels[i].UnregisterCurrentBrowseMorphTarget(currentBrowseMorphTargetIndex);
                }
            }
        }
    }
}
#pragma auto_inline reset

void ERModel::UnregisterCurrentBrowseMorphTarget(ERModel* pMorphTarget)
{
    if (pMorphTarget)
    {
        if (m_currentBrowseMorphTargetArraySize)
        {
            bool found = false;
            int currentBrowseMorphTargetIndex;
            for (currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
                 currentBrowseMorphTargetIndex++)
            {
                if (pMorphTarget == m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex])
                {
                    found = true;
                    break;
                }
            }
            if (found)
            {
                UnregisterCurrentBrowseMorphTarget(currentBrowseMorphTargetIndex);
            }
        }
    }
}

void ERModel::CopyWeightsFromUserSelectedToCurrentBrowse(int morphRegionIndex)
{
    if (m_userSelectedMorphTargetArraySize)
    {
        for (int i = 0; i < 2; i++)
        {
            int userSelectedMorphTargetIndex = morphRegionIndex * 2 + i;
            ERModel* pUserSelectedMorphTarget = m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex];
            if (pUserSelectedMorphTarget)
            {
                for (int currentBrowseMorphTargetIndex = 0;
                     currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
                     currentBrowseMorphTargetIndex++)
                {
                    ERModel* pCurrentBrowseMorphTarget = m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex];
                    if (pCurrentBrowseMorphTarget)
                    {
                        if (pUserSelectedMorphTarget->GetResId() == pCurrentBrowseMorphTarget->GetResId())
                        {
                            m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] =
                                m_userSelectedMorphTargetWeightArray[userSelectedMorphTargetIndex];
                        }
                    }
                }
            }
        }
    }
}

void ERModel::UnregisterUserSelectedMorphTargetInRegion(int morphRegionIndex)
{
    for (int i = 0; i < 2; i++)
    {
        UnregisterUserSelectedMorphTarget(morphRegionIndex * 2 + i);
    }
}

#pragma auto_inline off
void ERModel::UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex)
{
    if (m_userSelectedMorphTargetArraySize)
    {
        if (m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex])
        {
            if (m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex]->GetNumRefs() > 0)
            {
                m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex]->DelRef();
                m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex] = NULL;
                m_userSelectedMorphTargetWeightArray[userSelectedMorphTargetIndex] = 0.0f;
                for (int i = 0; i < m_subModels.GetSize(); i++)
                {
                    m_subModels[i].UnregisterUserSelectedMorphTarget(userSelectedMorphTargetIndex);
                }
            }
        }
    }
}
#pragma auto_inline reset

void ERModel::PromoteCurrentBrowseMorphTarget(int morphRegionIndex)
{
    static const int kMaxPromotions = 2;
    int currentBrowseMorphTargetIndex;
    int promotionIndexArray[kMaxPromotions];
    if (m_currentBrowseMorphTargetArraySize)
    {
        promotionIndexArray[0] = -1;
        promotionIndexArray[1] = -1;
        int promotionIndex = 0;
        for (currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
             currentBrowseMorphTargetIndex++)
        {
            if (m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] > 0.0f &&
                promotionIndex < kMaxPromotions)
            {
                promotionIndexArray[promotionIndex++] = currentBrowseMorphTargetIndex;
            }
        }
        if (promotionIndex)
        {
            for (int i = 0; i < kMaxPromotions; i++)
            {
                int userSelectedMorphTargetIndex = morphRegionIndex * 2 + i;
                currentBrowseMorphTargetIndex = promotionIndexArray[i];
                if (currentBrowseMorphTargetIndex != -1 &&
                    m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] &&
                    !m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex])
                {
                    m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex] =
                        m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex];
                    m_userSelectedMorphTargetWeightArray[userSelectedMorphTargetIndex] =
                        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex];
                    m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL;
                    m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
                }
            }
            for (int i = 0; i < m_subModels.GetSize(); i++)
            {
                m_subModels[i].PromoteCurrentBrowseMorphTarget(promotionIndexArray, morphRegionIndex);
            }
        }
    }
}

bool ERModel::SetCurrentBrowseMorphTargetWeight(int currentBrowseMorphTargetIndex, float weight, float scale)
{
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return false;
    }
    if (currentBrowseMorphTargetIndex < 0 || currentBrowseMorphTargetIndex > m_currentBrowseMorphTargetArraySize)
    {
        return false;
    }
    if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex])
    {
        if (m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] != scale * weight)
        {
            m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = scale * weight;
            m_morphDirty = true;
        }
    }
    return true;
}

void ERModel::ClearCurrentBrowseMorphTargetWeights()
{
    if (m_currentBrowseMorphTargetArraySize)
    {
        for (int currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
             currentBrowseMorphTargetIndex++)
        {
            m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
        }
        m_morphDirty = true;
    }
}

void ERModel::ResetStripsMorph()
{
    if (m_morphDirty)
    {
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            m_subModels[i].ResetStripsMorph();
        }
    }
}

bool ERModel::ApplyMorphTargetsToStripsMorph()
{
    bool status = true;
    if (m_morphDirty && m_currentBrowseMorphTargetWeightArray && m_userSelectedMorphTargetWeightArray)
    {
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            status = status & m_subModels[i].ApplyMorphTargetsToStripsMorph(m_currentBrowseMorphTargetWeightArray,
                                                                            m_userSelectedMorphTargetWeightArray);
            if (!status)
            {
                return status;
            }
        }
    }
    return status;
}

void ERModel::ApplyLatticesToStripsMorph()
{
    if (m_morphDirty)
    {
        for (int i = 0; i < m_latticeList.GetSize(); i++)
        {
            m_latticeList[i].BlendVolumes();
        }
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            m_subModels[i].ApplyLatticesToStripsMorph();
        }
    }
}

void ERModel::BuildDisplayListStripsMorph()
{
    if (m_morphDirty)
    {
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            m_subModels[i].BuildDisplayListStripsMorph();
        }
        m_morphDirty = false;
    }
}

void ERModel::CleanMorphTargets(bool bNoReset)
{
    UnregisterAllMorphTargets();
    if (!bNoReset)
    {
        m_morphDirty = true;
    }
    MainHeap()->Free(m_userSelectedMorphTargetArray);
    m_userSelectedMorphTargetArray = NULL;
    MainHeap()->Free(m_userSelectedMorphTargetWeightArray);
    m_userSelectedMorphTargetWeightArray = NULL;
    m_userSelectedMorphTargetArraySize = 0;
    MainHeap()->Free(m_currentBrowseMorphTargetArray);
    m_currentBrowseMorphTargetArray = NULL;
    MainHeap()->Free(m_currentBrowseMorphTargetWeightArray);
    m_currentBrowseMorphTargetWeightArray = NULL;
    m_currentBrowseMorphTargetArraySize = 0;
}

void ERModel::FreeAllMorphTargetAndLatticeResource(bool bNoReset)
{
    UnregisterAllMorphTargets();
    if (!bNoReset)
    {
        m_morphDirty = true;
    }
    MainHeap()->Free(m_userSelectedMorphTargetArray);
    m_userSelectedMorphTargetArray = NULL;
    MainHeap()->Free(m_userSelectedMorphTargetWeightArray);
    m_userSelectedMorphTargetWeightArray = NULL;
    m_userSelectedMorphTargetArraySize = 0;
    MainHeap()->Free(m_currentBrowseMorphTargetArray);
    m_currentBrowseMorphTargetArray = NULL;
    MainHeap()->Free(m_currentBrowseMorphTargetWeightArray);
    m_currentBrowseMorphTargetWeightArray = NULL;
    m_currentBrowseMorphTargetArraySize = 0;
    m_latticeList.Deallocate();
    FreeLatticeResource();
}

void ERModel::SetLatticeWeight(int latticeIndex, int keyIndex, float weight)
{
    if (m_latticeList[latticeIndex].SetWeight(keyIndex, weight))
    {
        m_morphDirty = true;
    }
}

int ERModel::GetNumLatticeKeyframes(int latticeIndex) { return m_latticeList[latticeIndex].GetNumKeyframes(); }

int ERModel::GetNumLattices() { return m_latticeList.GetSize(); }

void ERModel::CreateLatticeParameterVerts()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].CreateLatticeParameterVerts(&m_latticeList);
    }
}

void ERModel::FreeLatticeResource()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].FreeLatticeResource();
    }
}

bool ERModel::HasModifiableColor()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        if (m_subModels[i].HasModifiableColor())
        {
            return true;
        }
    }
    return false;
}

void ERModel::TransformModelUV(const EVec2& scale,
                               const EVec2& translate,
                               unsigned int altShaderID,
                               const EVec2& altScale,
                               const EVec2& altTranslate,
                               bool bTranslateFirstUV)
{
    if (!m_modelUVTransformed)
    {
        m_modelUVTransformed = true;
        for (int i = 0; i < m_subModels.GetSize(); i++)
        {
            m_subModels[i].TransformModelUV(scale, translate, altShaderID, altScale, altTranslate, IsWeldable(),
                                            bTranslateFirstUV);
        }
    }
}
