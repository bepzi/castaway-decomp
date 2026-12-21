#ifndef TARGET_GAME_LEVEL_BRANCH_INSTANCE_H
#define TARGET_GAME_LEVEL_BRANCH_INSTANCE_H

#include "target/game/level/branch_instance_enums.h"
#include "target/game/level/tree_instance_enums.h"
#include "target/game/level/e_midlotinstance.h"

class DigestGeomShaderPtr;
class E3DWindow;
struct ELevelDrawData;
class EOrderTableData;
class ERC;
class ERLevel;
class EVec3;
class ISimInstance;
class InstanceData;
struct MidLotObject;
class TreeInstance;

class BranchInstance : public EMidLotInstance
{
public:
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual ~BranchInstance();
    virtual void Init();
    virtual void SetupCharacter();
    virtual void DrawDigest(ERC* prc, const DigestGeomShaderPtr* pDigest);
    virtual void Draw(ERC* prc, TreeInstance* pTree, InstanceData* pInstanceData);
    virtual void Draw(ERC* prc, ISimInstance* pTree, InstanceData* pInstanceData);
    void SetBranchOrientation(WindTree::eBranchOrientation o) { m_eBranchOrientation = o; }
    WindTree::eBranchOrientation GetBranchOrient() const { return m_eBranchOrientation; }
    BranchInstance(MidLotObject* pObj);
    void UpdateDrawPosition(EVec3& drawPos);
    void UpdateDrawRotation(EVec3& drawRot);
    void RegisterBranchInstance();
    void SetLevel(ERLevel* pLevel);
    static void BranchMidOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);
    static void BranchSimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* otd);

protected:
    WindTree::eBranchStyle m_eBranchStyle;
    WindTree::eBranchOrientation m_eBranchOrientation;
};

#endif
