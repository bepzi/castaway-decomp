#ifndef TARGET_GAME_LEVEL_TREE_INSTANCE_H
#define TARGET_GAME_LEVEL_TREE_INSTANCE_H

#include "target/game/level/tree_instance_enums.h"
#include "target/game/level/e_midlotinstance.h"
#include "common/base/core/e_vec3.h"

struct MidLotObject;

class TreeInstance : public EMidLotInstance
{
public:
    virtual ~TreeInstance();
    virtual void Init();
    virtual void SetupCharacter();
    WindTree::eTreeType GetTreeType() const { return m_eTreeType; }
    WindTree::eBranchStyle GetBranchStyle() const { return m_eBranchType; }
    TreeInstance(WindTree::eTreeType eType, MidLotObject* pObj);
    float GetLength() const;
    float GetArea() const;
    void RegisterTreeInstance();
    void RegisterBranchStyle(WindTree::eBranchStyle branchStyle);
    EVec3 GetTreeTipPos();

protected:
    WindTree::eTreeType m_eTreeType;
    WindTree::eBranchStyle m_eBranchType;
};

#endif
