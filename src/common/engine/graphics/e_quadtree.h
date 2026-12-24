#ifndef COMMON_ENGINE_GRAPHICS_E_QUADTREE_H
#define COMMON_ENGINE_GRAPHICS_E_QUADTREE_H

#include "common/base/core/e_array.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_vec3.h"

class E3DWindow;
class EBound3;
class ESubModelShader;
class EVec3;
class TArrayDefaultAllocator;

class EQuadTree
{
public:
    enum eQuadrants
    {
        kQuadrantMinXMaxY = 0,
        kQuadrantMaxXMaxY = 1,
        kQuadrantMaxXMinY = 2,
        kQuadrantMinXMinY = 3
    };

public:
    virtual ~EQuadTree();
    EQuadTree(EQuadTree* pParent, EQuadTree::eQuadrants quadrant);
    EQuadTree(const EVec3& vMin, const EVec3& vMax);
    EQuadTree* GetRoot();
    void SetChild(EQuadTree::eQuadrants quadrant, EQuadTree* pChild);
    void RemoveChild(EQuadTree* pChild);
    EBound3 GetChildBoundingBox(EQuadTree::eQuadrants quadrant);
    void SetupBoundingBoxFromParent(EQuadTree::eQuadrants quadrant);
    void SetQuadTreeSMS(ESubModelShader* pSMS);
    void SetActualBoundingBoxFromSMS();
    EQuadTree* ComputeParentForSMS(EBound3& smsBB, unsigned int depth);
    ESubModelShader* GetSMSForPoint(const EVec3& vPos);
    void UpdateActualBoundingBox();
    void GetSMSListForRayIntersection(EVec3 ray, TArray<ESubModelShader*, TArrayDefaultAllocator>& smsArray);
    void GetSMSListForFrustumVisibility(E3DWindow* pWin, TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray);
    void GetSMSListForFrustumVisibility(E3DWindow* pWin,
                                        TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray,
                                        TArray<unsigned int, TArrayDefaultAllocator>& smsCheckArray,
                                        TArray<EVec3, TArrayDefaultAllocator>& smsCenters);
    void GetSMSList(TArray<unsigned int, TArrayDefaultAllocator>& smsIdArray);

    static unsigned int kTriangleThreshold;
    static float kActualBBZHeight;

protected:
    EBound3 m_AABBox;
    EBound3 m_ActualAABBox;
    ESubModelShader* m_pSMS;
    EQuadTree* m_parent;
    EQuadTree* m_childQuadArr[4];
    unsigned int m_depth;
    int m_quadrantId;
};

#endif
