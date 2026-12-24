#ifndef COMMON_ENGINE_GRAPHICS_E_SUBMODEL_H
#define COMMON_ENGINE_GRAPHICS_E_SUBMODEL_H

#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_array.h"
#include "common/engine/manager/tarraymodelallocator.h"

class EFile;
class ESubModelShader;
class EQuadTree;
class ERC;
class ERModel;
class BSplineVolume;
struct ESMBuildDisplayListData;
class EVec2;
class EVec3;
class RaycastLastHit;

class ESubModel
{
public:
    TArray<ESubModelShader, TArrayERModelAllocator>& GetSubModelShaders() { return m_subModelShaders; }
    ESubModel();
    ~ESubModel();
    void DelRefSubResources();
    void AddRefSubResources();
    bool TryIncrementSubResources();
    void Read(EFile* s, int modelVersion);
    void Draw(ERC* prc);
    void DrawGeometry(ERC* prc);
    void DrawAsShadow(ERC* prc);
    void DrawWireFrame(ERC* prc);
    void BuildDisplayList(bool keepStripData, const char* owner, bool wallMode, float minX, float maxX);
    void BuildDisplayList(ESMBuildDisplayListData* pDataExchange);
    void GetMinMaxX(float* minX, float* maxX);
    bool BuildDisplayListStripsMorph();
    void ResetStripsMorph();
    bool ApplyMorphTargetsToStripsMorph(float* currentBrowseMorphTargetWeightList,
                                        float* userSelectedMorphTargetWeightList);
    void ApplyLatticesToStripsMorph();
    void AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions);
    bool RegisterCurrentBrowseMorphTarget(ESubModel* pMorphTarget, int currentBrowseMorphTargetIndex);
    void UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex);
    void UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex);
    void PromoteCurrentBrowseMorphTarget(int* currentBrowseMorphTargetIndexArray, int morphRegionIndex);
    bool CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList);
    void CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList);
    void FreeStripResource();
    void FreeMorphStripResource();
    void FreeLatticeResource();
    bool HasModifiableColor();
    void ModifyColor(unsigned int color);
    bool GetModifiableColor(unsigned int& color);
    void TransformModelUV(const EVec2& scale,
                          const EVec2& translate,
                          unsigned int altShaderID,
                          const EVec2& altScale,
                          const EVec2& altTranslate,
                          bool bIsWeldable,
                          bool bTranslateFirstUV);
    bool RaycastIntersection(const EVec3& ray_pos_unModified,
                             const EVec3& ray_pos,
                             const EVec3& ray_dir,
                             EVec3& hit_pos,
                             float& hit_dist,
                             bool bFirst,
                             bool bIgnoreLast,
                             RaycastLastHit* lastHit);
    void CreateQuadTrees();

    TArray<ESubModelShader, TArrayERModelAllocator> m_subModelShaders;
    int m_nNode;
    ERModel* m_pParent;
    TRedBlackTree<unsigned int, EQuadTree*> m_quadTreeMap;
};

#include "common/engine/graphics/e_submodelshader.h"

#endif
