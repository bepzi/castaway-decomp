#ifndef TARGET_GAME_ANIMATION_SIMULATION_TREE_BRANCH_MANAGER_H
#define TARGET_GAME_ANIMATION_SIMULATION_TREE_BRANCH_MANAGER_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include <EASTL/allocator.h>
#include <EASTL/list.h>
#include "target/game/level/branch_instance_enums.h"
#include "target/game/level/tree_instance_enums.h"
#include "common/base/core/e_vec3.h"
#include "target/game/level/e_igameinstance.h"
#include "target/game/level/e_midlotinstance.h"

class AngularSpring;
class BranchInstance;
struct EACNodeState;
class EACTrack;
class EMat4;
class ERC;
class ERCharacter;
class ERLevel;
class EVec3;
class ISimInstance;
class TreeInstance;

namespace WindTree
{
    enum eBranchAnimControllers
    {
        kPalmBranchController = 0,
        kDateBranchController = 0,
        kPapayaBranchController = 0,
        kBananaBranchController = 1,

        kTotalBranchControllers
    };
    enum eBranchPitch
    {
        kBranchUp = 0,
        kBranchNeutral = 1,
        kBranchDown = 2,

        kTotalBranchPitches
    };
    enum ePalmBranchType
    {
        kPalmBranchTypePalm = 0,
        kPalmBranchTypeDate = 1,
        kPalmBranchTypePapaya = 2,

        kTotalPalmBranchTypes
    };
} // namespace WindTree

struct BranchTreeInfo
{
    void Init() {}
    void Add(TreeInstance* pInstance) { fTreeInstanceList.push_back(pInstance); }
    void Add(ISimInstance* pInstance) { fObjInstanceList.push_back(pInstance); }
    void Remove(ISimInstance* pInstance) { fObjInstanceList.remove(pInstance); }
    void Remove(TreeInstance* pInstance) { fTreeInstanceList.remove(pInstance); }

    eastl::list<TreeInstance*, eastl::allocator>& GetMopList() { return fTreeInstanceList; }

    eastl::list<ISimInstance*, eastl::allocator>& GetEdithObjList() { return fObjInstanceList; }

    eastl::list<TreeInstance*, eastl::allocator> fTreeInstanceList;
    eastl::list<ISimInstance*, eastl::allocator> fObjInstanceList;
};

class TreeBranchManager
{
public:
    static const int BRANCH_ANGLES_PER_QUADRANT = 3;
    static const int NUM_BRANCH_QUADRANTS = 4;
    static const int NUM_RANDOM_BRANCHES = (BRANCH_ANGLES_PER_QUADRANT - 1) * NUM_BRANCH_QUADRANTS;
    static const float DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR;
    static const float DEFAULT_MAX_ANGULAR_VELOCITY;

public:
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    float GetWindForceMultiplier() const { return m_windForceMultiplier; }
    TreeBranchManager();
    ~TreeBranchManager();
    void Update();
    WindTree::eBranchAnimControllers GetBranchControllerForStyle(WindTree::eBranchStyle style);
    static TreeBranchManager* GetManager();
    void Init();
    void ComputeMidLotData();
    unsigned int GetBranchCharID(WindTree::eBranchAnimControllers controller);
    unsigned int GetBranchModelID(WindTree::eBranchAnimControllers controller);
    unsigned int GetPalmBranchModelID(WindTree::ePalmBranchType type);
    void InitAddtionalPalmBranchInstances();
    void BuildBranchDigests(unsigned int idx);
    void DoLightingCalculations(unsigned int idx);
    void AssignRandomBranches(TreeInstance* pTree);
    void AssignRandomBranches(ISimInstance* pTree);
    AngularSpring* CreateAngularSpring(EVec3& orient, float mass, float xArea, bool bEnableGravityUpdate);
    EVec3 GetBranchCompositeEulerRotation(WindTree::eBranchOrientation branch);
    EVec3 GetBranchDirection(WindTree::eBranchOrientation branch);
    static void AnimateBranch(unsigned int userData, EACTrack* pTrack, const EMat4&, ERCharacter*, EACNodeState* nodes);
    AngularSpring* GetBranchSpring(WindTree::eBranchOrientation branch);
    EVec3& GetLastPosition(unsigned int branchStyle, unsigned int branchOrient);
    void SetLastPosition(const EVec3& vec, unsigned int branchStyle, unsigned int branchOrient);
    void Draw(ERC* prc);
    void SetLevel(ERLevel* pLevel);
    void DoAnimation();
    void CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor);
    void RemoveEdithObjectInstance(ISimInstance* pInstance);
    void RemoveMidLotObjectInstance(TreeInstance* pInstance);
    void Reset();

    static TreeBranchManager* s_pTreeBranchManager;

private:
    EVec3 m_lastPosition[WindTree::kTotalBranchControllers][WindTree::kTotalBranchOrientations];
    BranchInstance* m_pBranchInstances[WindTree::kTotalBranchControllers][WindTree::kTotalBranchOrientations];
    AngularSpring* m_pAngularSprings[WindTree::kTotalBranchOrientations];
    MidLotObject m_BranchData[WindTree::kTotalBranchControllers][WindTree::kTotalBranchOrientations];
    InstanceData m_AdditionalBranchInstances[WindTree::kTotalPalmBranchTypes - 1];
    BranchTreeInfo m_TreeBranchAssociation[WindTree::kTotalBranchControllers][WindTree::kTotalBranchOrientations];
    float m_windForceMultiplier;
    float m_maxAngularVelocity;
    ERLevel* m_pLevel;
};

#endif
