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

static const unsigned int kModelVersionMin = 57;
static const unsigned int kModelVersionShadowFlags = 69;
static const unsigned int kModelVersionMax = 69;

#if defined(EA_PLATFORM_REVOLUTION)
static eastl::hash_map<unsigned int, bool>* weWantFourBones;
#endif
static float _collideAnimMaxRot = ANGLE_DTOR(90.0f);

EVec3 RotateByCollideAnim(const EVec3& v, const EVec3& vAxis, float amount)
{
    EMat4 rot;
    rot.Rotate(vAxis, amount * _collideAnimMaxRot);
    return rot.VectorRotate(v);
}

E_IMPLEMENT_TYPE(ERModel, 4);
E_IMPLEMENT_TYPE_STREAMING(ERModel)

#if defined(EA_PLATFORM_REVOLUTION)
void ERModel::InitializeWhatShouldBeMetaData()
{
    weWantFourBones = new eastl::hash_map<unsigned int, bool>;
    (*weWantFourBones)[kModel_ispalmtreeleaf] = true;
}
#endif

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
    , m_attachColor(0)
    , m_attachID(-1)
    , m_numAttachVerts(0)
    , m_attachmentVerts(NULL)
    , m_numLightPos(0)
{
    m_pmScale = NULL;
    m_flags = 0;
    m_modelUVTransformed = false;
    m_morphDirty = true;
#if defined(EA_PLATFORM_REVOLUTION)
    m_shouldFullyAnimate = false;
#endif
    m_boundBox.vMin = m_boundBox.vMax = EVec3(0.0f);
    m_localBoundBox.vMin = m_localBoundBox.vMax = EVec3(0.0f);
    memset(m_lightPosition, 0, sizeof(m_lightPosition));
}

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

void ReadFlag(bool& flag, EFile* s)
{
    unsigned char b;
    s->Read(&b, 1);
    flag = b != 0;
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
    if (!resourceHeader.Read(*s, 'MODL', kModelVersionMin, kModelVersionMax))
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
        m_attachmentVerts = (EAttachmentVert*)_modelman.Alloc(m_numAttachVerts * sizeof(*m_attachmentVerts), 16);
        s->Read(m_attachmentVerts, m_numAttachVerts * sizeof(*m_attachmentVerts));
    }

    CopyTArray(m_latticeList, s);
    CopyTArray(m_dummies, s);
    CopyTArray(m_cameras, s);
    CopyTArray(m_lightInfos, s);
    ReadFlag(m_mdfData.drawSorted, s);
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
    ReadFlag(m_matsInDLs, s);
    ReadFlag(m_mdfData.intVerts, s);
    ReadFlag(m_mdfData.drawSorted, s);
    if (resourceHeader.m_nVersion >= kModelVersionShadowFlags)
    {
        ReadFlag(m_mdfData.castsShadows, s);
        ReadFlag(m_mdfData.receivesShadows, s);
        ReadFlag(m_mdfData.dynamicSubdivision, s);
    }

    FinishLoad(m_flags);
}

void ERModel::LoadModel(EFile* s)
{
    if (!s)
    {
        return;
    }

    LoadFromFile(s);
    return;

    // Unused old loader
    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*s, 'MODL', kModelVersionMin, kModelVersionMax))
    {
        return;
    }

    SetResSize(resourceHeader.m_nSize);
    DeallocateScaleMatrix();

    unsigned int size;
    s->Read(&size, sizeof(size));
    m_subModels.SetSize(0, 0);
    m_subModels.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        m_subModels[i].m_pParent = this;
        m_subModels[i].Read(s, resourceHeader.m_nVersion);
    }

    s->Read(&m_flags, 1);
    ReadFlag(m_matsInDLs, s);
    ReadFlag(m_mdfData.intVerts, s);
    ReadFlag(m_mdfData.drawSorted, s);
    FinishLoad(m_flags);
}

void ERModel::FinishLoad(char flags)
{
#if defined(EA_PLATFORM_REVOLUTION)
    unsigned int id = GetResId();
    if (weWantFourBones->find(id) != weWantFourBones->end())
    {
        m_shouldFullyAnimate = true;
    }
    else
    {
        m_shouldFullyAnimate = false;
    }
#endif

    m_mdfData.hierarchical = (flags & E_RMODEL_HIERARCHICAL) != 0;
    m_mdfData.weldable = (flags & E_RMODEL_WELDABLE) != 0;
    m_mdfData.dontFrontPlaneFade = (flags & E_RMODEL_DONTFRONTPLANEFADE) != 0;
#if defined(EA_PLATFORM_PS2)
    m_mdfData.isWall = (flags & E_RMODEL_ISWALL) != 0;
#else
    m_mdfData.isWall = false;
#endif
    m_mdfData.morphTarget = (flags & E_RMODEL_MORPHTARGET) != 0;
    m_mdfData.useLattice = (flags & E_RMODEL_USELATTICE) != 0;
    m_mdfData.dontInterestFade = (flags & E_RMODEL_DONTINTERESTFADE) != 0;
    m_mdfData.dontCull = (flags & E_RMODEL_DONTCULL) != 0;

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

void ERModel::DrawHierarchicalSorted(ERC* prc, EMat4* mNodes, EACNodeState* nodeStates, int nNodes)
{
    E3DWindow* pWindow = EWindow::m_pCurrent3DWindow;
    if (!nNodes || !mNodes || !pWindow)
    {
        return;
    }

    if (m_matsInDLs)
    {
        prc->ModelMatrixList(mNodes, nNodes);
    }
    else
    {
        prc->ModelMatrices(mNodes, nNodes);
    }

    EVec4 vPlane;
    MakePlane(vPlane, pWindow->m_lookPos, pWindow->m_lookDir);
    TFloatTree<ESubModel*> sortedSubModels;
    for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
    {
        if (m_subModels[cSubModel].m_nNode >= 0)
        {
            if (nodeStates[m_subModels[cSubModel].m_nNode].flags & E_ACNS_HIDDEN)
            {
                continue;
            }

            float dist = vPlane.x * mNodes[m_subModels[cSubModel].m_nNode][3].x +
                         vPlane.y * mNodes[m_subModels[cSubModel].m_nNode][3].y +
                         vPlane.z * mNodes[m_subModels[cSubModel].m_nNode][3].z + vPlane.w;
            sortedSubModels.Insert(dist, &m_subModels[cSubModel], true);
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
}

void ERModel::DrawHierarchical(ERC* prc, EMat4* mNodes, EACNodeState* nodeStates, int nNodes)
{
    if (!nNodes)
    {
        return;
    }
    if (!mNodes)
    {
        return;
    }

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
                if (nodeStates[m_subModels[cSubModel].m_nNode].flags & E_ACNS_HIDDEN)
                {
                    continue;
                }

                float dist = vPlane.x * mNodes[m_subModels[cSubModel].m_nNode][3].x +
                             vPlane.y * mNodes[m_subModels[cSubModel].m_nNode][3].y +
                             vPlane.z * mNodes[m_subModels[cSubModel].m_nNode][3].z + vPlane.w;
                sortedSubModels.Insert(dist, &m_subModels[cSubModel], true);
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
    }
    else
    {
        for (int cSubModel = 0; cSubModel < m_subModels.GetSize(); cSubModel++)
        {
            int nodeIx = m_subModels[cSubModel].m_nNode;
            if (nodeIx >= 0 && (nodeStates[nodeIx].flags & E_ACNS_HIDDEN))
            {
                continue;
            }

            m_subModels[cSubModel].Draw(prc);
        }
    }
}

struct EWeldVert
{
    void* pvPos;
    signed char* normal;
    bool changed;
};

EVec3 ERModel::GetWeldVertPos(const EWeldVert* pwv)
{
    if (IsIntVerts())
    {
        const short* ps = (const short*)pwv->pvPos;
        return EVec3(ps[0], ps[1], ps[2]);
    }

    return *(EVec3*)pwv->pvPos;
}

void ERModel::SetWeldVertPos(EWeldVert* pwv, const EVec3& v)
{
    if (IsIntVerts())
    {
        short* ps = (short*)pwv->pvPos;
        for (int d = 0; d < 3; d++)
        {
            float f = v[d];
            f += f < 0.0f ? -0.5f : 0.5f;
            ps[d] = (short)f;
        }
    }
    else
    {
        *(EVec3*)pwv->pvPos = v;
    }
}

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

    weldDistance /= m_scaler;
    bool intVerts = IsIntVerts();
    float wd2 = weldDistance * weldDistance;
    ERModel* pModels[kNumModels];
    pModels[0] = this;
    pModels[1] = pOther;

    int longestAxis = 0;
    float longestAxisLength = 0.0f;
    for (int d = 0; d < 3; d++)
    {
        float axisLength = m_boundBox.Size(d);
        if (d == 0 || axisLength > longestAxisLength)
        {
            longestAxisLength = axisLength;
            longestAxis = d;
        }
    }

    EAllocGroup ag(4096);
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
                        EWeldVert* pwv = (EWeldVert*)ag.Alloc(sizeof(*pwv), kVertexDataAlign);
                        float longestAxisValue;
                        if (intVerts)
                        {
                            pwv->pvPos = (short*)pstrip->vertPositions + cv * kShortsPerPosition;
                            longestAxisValue = ((const short*)pwv->pvPos)[(unsigned int)longestAxis];
                        }
                        else
                        {
                            pwv->pvPos = (float*)pstrip->vertPositions + cv * kFloatsPerPosition;
                            longestAxisValue = ((const float*)pwv->pvPos)[(unsigned int)longestAxis];
                        }

                        if (pstrip->vertNormals)
                        {
                            pwv->normal = pstrip->vertNormals + cv * kBytesPerNormal;
                        }
                        else
                        {
                            pwv->normal = NULL;
                        }

                        pwv->changed = false;
                        weldVerts[cm].Insert(longestAxisValue, pwv, true);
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
                for (unsigned int cv = 0; cv < pstrip->nVerts; cv++)
                {
                    EVec3 vPos;
                    if (intVerts)
                    {
                        for (int d = 0; d < 3; d++)
                        {
                            vPos[d] = ((const short*)pstrip->vertPositions)[cv * kShortsPerPosition + d];
                        }
                    }
                    else
                    {
                        vPos = *(EVec3*)((float*)pstrip->vertPositions + cv * kFloatsPerPosition);
                    }

                    float axisPos = vPos[longestAxis];
                    EVec3 vTotalPos[kNumModels];
                    EVec3 vTotalNormal[kNumModels];
                    int nWelds[kNumModels];
                    FTIteratorPtrType* i[kNumModels];
                    int cnm;
                    for (cnm = 0; cnm < kNumModels; cnm++)
                    {
                        vTotalPos[cnm] = EVec3(0.0f);
                        vTotalNormal[cnm] = EVec3(0.0f);
                        nWelds[cnm] = 0;
                        i[cnm] = weldVerts[cnm].Insert(axisPos, NULL, true);

                        for (FTIteratorPtrType* li = weldVerts[cnm].Last(i[cnm]); li != NULL;
                             li = weldVerts[cnm].Last(li))
                        {
                            float key = weldVerts[cnm].GetKey(li);
                            E_ASSERT(axisPos - key >= 0.0f);
                            if (axisPos - key > weldDistance)
                            {
                                break;
                            }

                            EWeldVert* pwv = weldVerts[cnm].GetValue(li);
                            if (pwv->changed)
                            {
                                continue;
                            }

                            EVec3 pwvPos = GetWeldVertPos(pwv);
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

                        for (FTIteratorPtrType* ni = weldVerts[cnm].Next(i[cnm]); ni != NULL;
                             ni = weldVerts[cnm].Next(ni))
                        {
                            float key = weldVerts[cnm].GetKey(ni);
                            E_ASSERT(key - axisPos >= 0.0f);
                            if (key - axisPos > weldDistance)
                            {
                                break;
                            }

                            EWeldVert* pwv = weldVerts[cnm].GetValue(ni);
                            if (pwv->changed)
                            {
                                continue;
                            }

                            EVec3 pwvPos = GetWeldVertPos(pwv);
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

                        if (nWelds[0] == 0)
                        {
                            break;
                        }
                    }

                    if (nWelds[0] > 0 && nWelds[1] > 0)
                    {
                        EVec3 vAveragePos = 0.5f * (vTotalPos[0] / nWelds[0] + vTotalPos[1] / nWelds[1]);
                        // RETAIL BUG (possibly intentional): only this model's normals are averaged; vTotalNormal[1] is summed above and never read
                        EVec3 vAverageNormal = vTotalNormal[0] / nWelds[0];
                        vAverageNormal.Normalize();

                        for (cnm = 0; cnm < kNumModels; cnm++)
                        {
                            for (FTIteratorPtrType* li = weldVerts[cnm].Last(i[cnm]); li != NULL;
                                 li = weldVerts[cnm].Last(li))
                            {
                                float key = weldVerts[cnm].GetKey(li);
                                E_ASSERT(axisPos - key >= 0.0f);
                                if (axisPos - key > weldDistance)
                                {
                                    break;
                                }

                                EWeldVert* pwv = weldVerts[cnm].GetValue(li);
                                if (pwv->changed)
                                {
                                    continue;
                                }

                                EVec3 pwvPos = GetWeldVertPos(pwv);
                                if ((pwvPos - vPos).MagSq() < wd2)
                                {
                                    SetWeldVertPos(pwv, vAveragePos);
                                    if (pwv->normal)
                                    {
                                        vAverageNormal.ToS8s(pwv->normal);
                                    }
                                    pwv->changed = true;
                                }
                            }

                            for (FTIteratorPtrType* ni = weldVerts[cnm].Next(i[cnm]); ni != NULL;
                                 ni = weldVerts[cnm].Next(ni))
                            {
                                float key = weldVerts[cnm].GetKey(ni);
                                E_ASSERT(key - axisPos >= 0.0f);
                                if (key - axisPos > weldDistance)
                                {
                                    break;
                                }

                                EWeldVert* pwv = weldVerts[cnm].GetValue(ni);
                                if (pwv->changed)
                                {
                                    continue;
                                }

                                EVec3 pwvPos = GetWeldVertPos(pwv);
                                if ((pwvPos - vPos).MagSq() < wd2)
                                {
                                    SetWeldVertPos(pwv, vAveragePos);
                                    if (pwv->normal)
                                    {
                                        vAverageNormal.ToS8s(pwv->normal);
                                    }
                                    pwv->changed = true;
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
}

void ERModel::WeldVerts(float weldDistance)
{
    if (!IsWeldable())
    {
        return;
    }

    weldDistance /= m_scaler;
    bool intVerts = IsIntVerts();

    int longestAxis = 0;
    float longestAxisLength = 0.0f;
    for (int d = 0; d < 3; d++)
    {
        float axisLength = m_boundBox.Size(d);
        if (d == 0 || axisLength > longestAxisLength)
        {
            longestAxisLength = axisLength;
            longestAxis = d;
        }
    }

    EAllocGroup ag(4096);
    TFloatTree<EWeldVert*> weldVerts;
    int csm;
    for (csm = 0; csm < m_subModels.GetSize(); csm++)
    {
        ESubModel* psm = &m_subModels[csm];
        for (int csms = 0; csms < psm->GetSubModelShaders().GetSize(); csms++)
        {
            ESubModelShader* psms = &psm->GetSubModelShaders()[csms];
            for (int cstrip = 0; cstrip < psms->GetStrips().GetSize(); cstrip++)
            {
                ESMSStrip* pstrip = &psms->GetStrips()[cstrip];
                for (unsigned int cv = 0; cv < pstrip->nVerts; cv++)
                {
                    EWeldVert* pwv = (EWeldVert*)ag.Alloc(sizeof(*pwv), kVertexDataAlign);
                    float longestAxisValue;
                    if (intVerts)
                    {
                        pwv->pvPos = (short*)pstrip->vertPositions + cv * kShortsPerPosition;
                        longestAxisValue = ((const short*)pwv->pvPos)[(unsigned int)longestAxis];
                    }
                    else
                    {
                        pwv->pvPos = (float*)pstrip->vertPositions + cv * kFloatsPerPosition;
                        longestAxisValue = ((const float*)pwv->pvPos)[(unsigned int)longestAxis];
                    }

                    if (pstrip->vertNormals)
                    {
                        pwv->normal = pstrip->vertNormals + cv * kBytesPerNormal;
                    }
                    else
                    {
                        pwv->normal = NULL;
                    }

                    pwv->changed = false;
                    weldVerts.Insert(longestAxisValue, pwv, true);
                }
            }
        }
    }

    for (csm = 0; csm < m_subModels.GetSize(); csm++)
    {
        ESubModel* psm = &m_subModels[csm];
        for (int csms = 0; csms < psm->GetSubModelShaders().GetSize(); csms++)
        {
            ESubModelShader* psms = &psm->GetSubModelShaders()[csms];
            for (int cstrip = 0; cstrip < psms->GetStrips().GetSize(); cstrip++)
            {
                ESMSStrip* pstrip = &psms->GetStrips()[cstrip];
                for (unsigned int cv = 0; cv < pstrip->nVerts; cv++)
                {
                    EVec3 vPos;
                    if (intVerts)
                    {
                        for (int d = 0; d < 3; d++)
                        {
                            vPos[d] = ((const short*)pstrip->vertPositions)[cv * kShortsPerPosition + d];
                        }
                    }
                    else
                    {
                        vPos = *(EVec3*)((float*)pstrip->vertPositions + cv * kFloatsPerPosition);
                    }

                    float axisPos = vPos[longestAxis];
                    EVec3 vTotalPos(0.0f);
                    EVec3 vTotalNormal(0.0f);
                    int nWelds = 0;
                    FTIteratorPtrType* i = weldVerts.Insert(axisPos, NULL, true);

                    for (FTIteratorPtrType* li = weldVerts.Last(i); li != NULL; li = weldVerts.Last(li))
                    {
                        if (axisPos - weldVerts.GetKey(li) > weldDistance)
                        {
                            break;
                        }

                        EWeldVert* pwv = weldVerts.GetValue(li);
                        if (pwv->changed)
                        {
                            continue;
                        }

                        EVec3 pwvPos = GetWeldVertPos(pwv);
                        if ((pwvPos - vPos).MagSq() < weldDistance * weldDistance)
                        {
                            vTotalPos += pwvPos;
                            if (pwv->normal)
                            {
                                EVec3 vNormal;
                                vNormal.FromS8s(pwv->normal);
                                vTotalNormal += vNormal;
                            }
                            nWelds++;
                        }
                    }

                    for (FTIteratorPtrType* ni = weldVerts.Next(i); ni != NULL; ni = weldVerts.Next(ni))
                    {
                        if (weldVerts.GetKey(ni) - axisPos > weldDistance)
                        {
                            break;
                        }

                        EWeldVert* pwv = weldVerts.GetValue(ni);
                        if (pwv->changed)
                        {
                            continue;
                        }

                        EVec3 pwvPos = GetWeldVertPos(pwv);
                        if ((pwvPos - vPos).MagSq() < weldDistance * weldDistance)
                        {
                            vTotalPos += pwvPos;
                            if (pwv->normal)
                            {
                                EVec3 vNormal;
                                vNormal.FromS8s(pwv->normal);
                                vTotalNormal += vNormal;
                            }
                            nWelds++;
                        }
                    }

                    if (nWelds > 1)
                    {
                        EVec3 vAveragePos = vTotalPos / nWelds;
                        EVec3 vAverageNormal = vTotalNormal / nWelds;
                        vAverageNormal.Normalize();

                        for (FTIteratorPtrType* li = weldVerts.Last(i); li != NULL; li = weldVerts.Last(li))
                        {
                            if (axisPos - weldVerts.GetKey(li) > weldDistance)
                            {
                                break;
                            }

                            EWeldVert* pwv = weldVerts.GetValue(li);
                            if (pwv->changed)
                            {
                                continue;
                            }

                            EVec3 pwvPos = GetWeldVertPos(pwv);
                            if ((pwvPos - vPos).MagSq() < weldDistance * weldDistance)
                            {
                                SetWeldVertPos(pwv, vAveragePos);
                                if (pwv->normal)
                                {
                                    vAverageNormal.ToS8s(pwv->normal);
                                }
                                pwv->changed = true;
                            }
                        }

                        for (FTIteratorPtrType* ni = weldVerts.Next(i); ni != NULL; ni = weldVerts.Next(ni))
                        {
                            if (weldVerts.GetKey(ni) - axisPos > weldDistance)
                            {
                                break;
                            }

                            EWeldVert* pwv = weldVerts.GetValue(ni);
                            if (pwv->changed)
                            {
                                continue;
                            }

                            EVec3 pwvPos = GetWeldVertPos(pwv);
                            if ((pwvPos - vPos).MagSq() < weldDistance * weldDistance)
                            {
                                SetWeldVertPos(pwv, vAveragePos);
                                if (pwv->normal)
                                {
                                    vAverageNormal.ToS8s(pwv->normal);
                                }
                                pwv->changed = true;
                            }
                        }
                    }

                    weldVerts.Remove(i);
                }
            }
        }
    }
}

void ERModel::RebuildAfterWelding()
{
#if !defined(EA_PLATFORM_REVOLUTION)
    if (!this || !IsWeldable())
    {
        return;
    }

    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].BuildDisplayList(IsWeldable(), GetResName(), false, 0.0f, 0.0f);
    }
    m_morphDirty = true;
#endif
}

void ERModel::BuildDisplayLists()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].BuildDisplayList(IsWeldable(), GetResName(), false, 0.0f, 0.0f);
    }
}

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

    m_userSelectedMorphTargetArraySize = numMorphRegions * kMorphTargetsPerRegion;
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
    // POTENTIAL RETAIL BUG: off by one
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
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return;
    }

    for (int morphTargetIndex = 0; morphTargetIndex < m_currentBrowseMorphTargetArraySize; morphTargetIndex++)
    {
        if (m_currentBrowseMorphTargetArray[morphTargetIndex])
        {
            UnregisterCurrentBrowseMorphTarget(morphTargetIndex);
        }
    }
}

#pragma auto_inline off
void ERModel::UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex)
{
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return;
    }
    if (!m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex])
    {
        return;
    }
    if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex]->GetNumRefs() <= 0)
    {
        return;
    }

    m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex]->DelRef();
    m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL;
    m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].UnregisterCurrentBrowseMorphTarget(currentBrowseMorphTargetIndex);
    }
}
#pragma auto_inline reset

void ERModel::UnregisterCurrentBrowseMorphTarget(ERModel* pMorphTarget)
{
    if (!pMorphTarget)
    {
        return;
    }
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return;
    }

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

void ERModel::CopyWeightsFromUserSelectedToCurrentBrowse(int morphRegionIndex)
{
    if (!m_userSelectedMorphTargetArraySize)
    {
        return;
    }

    for (int i = 0; i < kMorphTargetsPerRegion; i++)
    {
        int userSelectedMorphTargetIndex = morphRegionIndex * kMorphTargetsPerRegion + i;
        ERModel* pUserSelectedMorphTarget = m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex];
        if (!pUserSelectedMorphTarget)
        {
            continue;
        }

        for (int currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
             currentBrowseMorphTargetIndex++)
        {
            ERModel* pCurrentBrowseMorphTarget = m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex];
            if (pCurrentBrowseMorphTarget &&
                pUserSelectedMorphTarget->GetResId() == pCurrentBrowseMorphTarget->GetResId())
            {
                m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] =
                    m_userSelectedMorphTargetWeightArray[userSelectedMorphTargetIndex];
            }
        }
    }
}

void ERModel::UnregisterUserSelectedMorphTargetInRegion(int morphRegionIndex)
{
    for (int i = 0; i < kMorphTargetsPerRegion; i++)
    {
        UnregisterUserSelectedMorphTarget(morphRegionIndex * kMorphTargetsPerRegion + i);
    }
}

#pragma auto_inline off
void ERModel::UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex)
{
    if (!m_userSelectedMorphTargetArraySize)
    {
        return;
    }
    if (!m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex])
    {
        return;
    }
    if (m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex]->GetNumRefs() <= 0)
    {
        return;
    }

    m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex]->DelRef();
    m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex] = NULL;
    m_userSelectedMorphTargetWeightArray[userSelectedMorphTargetIndex] = 0.0f;
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].UnregisterUserSelectedMorphTarget(userSelectedMorphTargetIndex);
    }
}
#pragma auto_inline reset

void ERModel::PromoteCurrentBrowseMorphTarget(int morphRegionIndex)
{
    static const int kMaxPromotions = kMorphTargetsPerRegion;

    int currentBrowseMorphTargetIndex;
    int promotionIndexArray[kMaxPromotions];

    if (!m_currentBrowseMorphTargetArraySize)
    {
        return;
    }

    int i;
    for (i = 0; i < kMaxPromotions; i++)
    {
        promotionIndexArray[i] = -1;
    }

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
    if (!promotionIndex)
    {
        return;
    }

    for (i = 0; i < kMaxPromotions; i++)
    {
        int userSelectedMorphTargetIndex = morphRegionIndex * kMorphTargetsPerRegion + i;
        currentBrowseMorphTargetIndex = promotionIndexArray[i];
        if (currentBrowseMorphTargetIndex != -1 && m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] &&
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

    for (i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].PromoteCurrentBrowseMorphTarget(promotionIndexArray, morphRegionIndex);
    }
}

bool ERModel::SetCurrentBrowseMorphTargetWeight(int currentBrowseMorphTargetIndex, float weight, float scale)
{
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return false;
    }
    // POTENTIAL RETAIL BUG: off by one
    if (currentBrowseMorphTargetIndex < 0 || currentBrowseMorphTargetIndex > m_currentBrowseMorphTargetArraySize)
    {
        return false;
    }

    if (m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] &&
        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] != scale * weight)
    {
        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = scale * weight;
        m_morphDirty = true;
    }

    return true;
}

void ERModel::ClearCurrentBrowseMorphTargetWeights()
{
    if (!m_currentBrowseMorphTargetArraySize)
    {
        return;
    }

    for (int currentBrowseMorphTargetIndex = 0; currentBrowseMorphTargetIndex < m_currentBrowseMorphTargetArraySize;
         currentBrowseMorphTargetIndex++)
    {
        m_currentBrowseMorphTargetWeightArray[currentBrowseMorphTargetIndex] = 0.0f;
    }
    m_morphDirty = true;
}

void ERModel::ResetStripsMorph()
{
    if (!m_morphDirty)
    {
        return;
    }

    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].ResetStripsMorph();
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
    if (!m_morphDirty)
    {
        return;
    }

    for (int i = 0; i < m_latticeList.GetSize(); i++)
    {
        m_latticeList[i].BlendVolumes();
    }
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].ApplyLatticesToStripsMorph();
    }
}

void ERModel::BuildDisplayListStripsMorph()
{
    if (!m_morphDirty)
    {
        return;
    }

    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].BuildDisplayListStripsMorph();
    }
    m_morphDirty = false;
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
    CleanMorphTargets(bNoReset);
    m_latticeList.Deallocate();
    FreeLatticeResource();
}

void ERModel::FreeStripResource()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].FreeStripResource();
    }
}

void ERModel::FreeMorphStripResource()
{
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].FreeMorphStripResource();
    }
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

bool ERModel::RaycastIntersection(const EVec3& ray_pos,
                                  const EVec3& ray_dir,
                                  EMat4* mNodes,
                                  EVec3& hit_pos,
                                  float& hit_dist,
                                  RaycastLastHit* lastHit)
{
    bool bHit = false;
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        EMat4 mOrient = *GetScaleMatrix();
        int nNode = m_subModels[i].m_nNode;
        if (mNodes && nNode >= 0)
        {
            mOrient = mOrient * mNodes[nNode];
        }

        EMat4 mInvOrient;
        mInvOrient.Invert(mOrient);
        EVec3 modelRayPos = ray_pos * mInvOrient;
        EVec3 modelRayDir = mInvOrient.VectorRotate(ray_dir);
        if (IsIntVerts())
        {
            modelRayPos *= kModelFixedToFloat;
        }

        EVec3 modelHitPos;
        float modelHitDist = hit_dist;
        if (m_subModels[i].RaycastIntersection(ray_pos, modelRayPos, modelRayDir, modelHitPos, modelHitDist, true, true,
                                               lastHit) &&
            modelHitDist < hit_dist)
        {
            if (IsIntVerts())
            {
                modelHitPos *= kModelFloatToFixed;
            }
            hit_pos = modelHitPos * mOrient;
            hit_dist = modelHitDist;
            bHit = true;
            if (lastHit)
            {
                lastHit->iSubModel = i;
            }
        }
    }
    return bHit;
}

void ERModel::TransformModelUV(const EVec2& scale,
                               const EVec2& translate,
                               unsigned int altShaderID,
                               const EVec2& altScale,
                               const EVec2& altTranslate,
                               bool bTranslateFirstUV)
{
    if (m_modelUVTransformed)
    {
        return;
    }

    m_modelUVTransformed = true;
    for (int i = 0; i < m_subModels.GetSize(); i++)
    {
        m_subModels[i].TransformModelUV(scale, translate, altShaderID, altScale, altTranslate, IsWeldable(),
                                        bTranslateFirstUV);
    }
}
