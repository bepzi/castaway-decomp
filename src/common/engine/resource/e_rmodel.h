#ifndef COMMON_ENGINE_RESOURCE_E_RMODEL_H
#define COMMON_ENGINE_RESOURCE_E_RMODEL_H

#include "common/base/core/e_array.h"
#include "common/engine/manager/tarraymodelallocator.h"
#include "common/base/core/e_nlattice.h"
#include "common/base/core/e_ndummy.h"
#include "common/base/core/e_ncamera.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/base/core/lightinfo.h"
#include "common/engine/resource/bsplinevolume.h"
#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_bound3.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_modelman.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/mdfdata.h"

struct EACNodeState;
struct EAttachmentVert;
struct EWeldVert;
class EBound3;
class EBoundSphere;
class EFile;
class RaycastLastHit;
class EMat4;
class ENDummy;
class ERC;
class ETypeInfo;
class EVec2;

enum ERModelFlags
{
    E_RMODEL_HIERARCHICAL = 1 << 0,
    E_RMODEL_WELDABLE = 1 << 1,
    E_RMODEL_DONTFRONTPLANEFADE = 1 << 2,
    E_RMODEL_ISWALL = 1 << 3,
    E_RMODEL_MORPHTARGET = 1 << 4,
    E_RMODEL_USELATTICE = 1 << 5,
    E_RMODEL_DONTINTERESTFADE = 1 << 6,
    E_RMODEL_DONTCULL = 1 << 7
};

class ERModel : public EResource
{
public:
    static const int kMorphTargetsPerRegion = 2;

    E_DECLARE_INSTANCE_TYPE(ERModel, EResource);
    void* operator new(size_t size) { return _modelman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _modelman.Free(p); }
    virtual ~ERModel();
    virtual void Refresh(EFile* pFile);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    void CalcOrientedBoundBox(const EMat4& mOrient, EBound3& boxOut) { boxOut.Compute(m_boundBox, mOrient); }
    ENDummy* GetDummy(int i) { return &m_dummies[i]; }
    ENCamera* GetCamera(int i) { return &m_cameras[i]; }
    ENLattice* GetLattice(int i) { return &m_lattices[i]; }
    void SetAttachID(signed char id) { m_attachID = id; }
    void ClearAttachID() { m_attachID = -1; }
    bool IsHierarchical() { return m_mdfData.hierarchical; }
    bool IsWeldable() { return m_mdfData.weldable; }
    bool AreMatsInDLs() { return m_matsInDLs; }
    bool DontFrontPlaneFade() { return m_mdfData.dontFrontPlaneFade; }
    bool DontInterestFade() { return m_mdfData.dontInterestFade; }
    bool DontCull() { return m_mdfData.dontCull; }
    bool IsIntVerts() { return m_mdfData.intVerts; }
    void SetMorphDirtyFlag(bool dirty) { m_morphDirty = dirty; }
#if defined(EA_PLATFORM_REVOLUTION)
    static void InitializeWhatShouldBeMetaData();
#endif
    ERModel();
    void LoadFromFile(EFile* s);
    void LoadModel(EFile* s);
    void FinishLoad(char flags);
    int GetShaderCount();
    EMat4* GetScaleMatrix();
    void DeallocateScaleMatrix();
    void CalcOrientedBoundSphere(const EMat4& mOrient, EBoundSphere& sphereOut);
    void DrawGeometry(ERC* prc);
    void DrawAsShadow(ERC* prc);
    void Draw(ERC* prc);
    void DrawHierarchicalSorted(ERC* prc, EMat4* mNodes, EACNodeState* nodeStates, int nNodes);
    void DrawHierarchical(ERC* prc, EMat4* mNodes, EACNodeState* nodeStates, int nNodes);
    EVec3 GetWeldVertPos(const EWeldVert* pwv);
    void SetWeldVertPos(EWeldVert* pwv, const EVec3& v);
    void WeldSharedVerts(ERModel* pOther, float weldDistance);
    void WeldVerts(float weldDistance);
    void RebuildAfterWelding();
    void BuildDisplayLists();
    void AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions);
    bool RegisterCurrentBrowseMorphTarget(ERModel* pMorphTarget, int currentBrowseMorphTargetIndex);
    ERModel* RegisterCurrentBrowseMorphTarget(unsigned int morphTargetId, int currentBrowseMorphTargetIndex);
    void UnregisterAllMorphTargets();
    void UnregisterCurrentBrowseMorphTargets();
    void UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex);
    void UnregisterCurrentBrowseMorphTarget(ERModel* pMorphTarget);
    void CopyWeightsFromUserSelectedToCurrentBrowse(int morphRegionIndex);
    void UnregisterUserSelectedMorphTargetInRegion(int morphRegionIndex);
    void UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex);
    void PromoteCurrentBrowseMorphTarget(int morphRegionIndex);
    bool SetCurrentBrowseMorphTargetWeight(int currentBrowseMorphTargetIndex, float weight, float scale);
    void ClearCurrentBrowseMorphTargetWeights();
    void ResetStripsMorph();
    bool ApplyMorphTargetsToStripsMorph();
    void ApplyLatticesToStripsMorph();
    void BuildDisplayListStripsMorph();
    void CleanMorphTargets(bool bNoReset);
    void FreeAllMorphTargetAndLatticeResource(bool bNoReset);
    void FreeStripResource();
    void FreeMorphStripResource();
    void SetLatticeWeight(int latticeIndex, int keyIndex, float weight);
    int GetNumLatticeKeyframes(int latticeIndex);
    int GetNumLattices();
    void CreateLatticeParameterVerts();
    void FreeLatticeResource();
    bool HasModifiableColor();
    bool RaycastIntersection(const EVec3& ray_pos,
                             const EVec3& ray_dir,
                             EMat4* mNodes,
                             EVec3& hit_pos,
                             float& hit_dist,
                             RaycastLastHit* lastHit);
    void TransformModelUV(const EVec2& scale,
                          const EVec2& translate,
                          unsigned int altShaderID,
                          const EVec2& altScale,
                          const EVec2& altTranslate,
                          bool bTranslateFirstUV);

    MdfData m_mdfData;
    TArray<ESubModel, TArrayERModelAllocator> m_subModels;
    EBoundSphere m_boundSphere;
    EBound3 m_boundBox;
    EBound3 m_localBoundBox;
    float m_scaler;
    bool m_matsInDLs;
    TArray<SimsLightInfo, TArrayERModelAllocator> m_lightInfos;
    ERModel** m_currentBrowseMorphTargetArray;
    float* m_currentBrowseMorphTargetWeightArray;
    unsigned char m_currentBrowseMorphTargetArraySize;
    ERModel** m_userSelectedMorphTargetArray;
    float* m_userSelectedMorphTargetWeightArray;
    unsigned char m_userSelectedMorphTargetArraySize;
    bool m_hasAlphaShaders;
    TArray<BSplineVolume, TArrayERModelAllocator> m_latticeList;
    TArray<ENLattice, TArrayERModelAllocator> m_lattices;
    TArray<ENDummy, TArrayERModelAllocator> m_dummies;
    TArray<ENCamera, TArrayERModelAllocator> m_cameras;
    unsigned char m_attachColor;
    signed char m_attachID;
    int m_numAttachVerts;
    EAttachmentVert* m_attachmentVerts;
    int m_numLightPos;
    EVec3 m_lightPosition[4];

protected:
    EMat4* m_pmScale;
    unsigned char m_flags;
    bool m_modelUVTransformed;
    bool m_morphDirty;

#if defined(EA_PLATFORM_REVOLUTION)
public:
    bool m_shouldFullyAnimate;
#endif
};

#endif
