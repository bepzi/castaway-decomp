#include "target/game/level/tree_instance.h"

TreeInstance::TreeInstance(WindTree::eTreeType eType, MidLotObject* pObj)
    : EMidLotInstance(pObj, EMidLotInstance::kGenericObject)
{ m_eTreeType = eType; }

TreeInstance::~TreeInstance() { TreeBranchManager::GetManager()->RemoveMidLotObjectInstance(this); }

void TreeInstance::Init() { EMidLotInstance::Init(); }

void TreeInstance::SetupCharacter()
{
    if (m_pObjectData->charID != 0)
    {
        m_AC.Init(m_pObjectData->charID, E_AC_OBJECT_WITH_OVERLAY_TYPE, 0);
        m_AC.SetModelScaler(m_instanceData.m_pModel->m_scaler);
        RegisterTreeInstance();
        WindTree::eBranchStyle ebranchStyle;
        switch (m_eObjectStyle)
        {
            case kPalmBranch:
                ebranchStyle = WindTree::kPalmBranch;
                break;
            case kDateBranch:
                ebranchStyle = WindTree::kDateBranch;
                break;
            case kBananaBranch:
                ebranchStyle = WindTree::kBananaBranch;
                break;
            case kPapayaBranch:
                ebranchStyle = WindTree::kPapayaBranch;
                break;
            default:
                ebranchStyle = (WindTree::eBranchStyle)m_eTreeType;
                break;
        }
        RegisterBranchStyle(ebranchStyle);
    }
}

float TreeInstance::GetLength() const { return m_pObjectData->fScale.z; }

float TreeInstance::GetArea() const
{
    float area = m_pObjectData->fScale.x * m_pObjectData->fScale.y;
    return area;
}

void TreeInstance::RegisterTreeInstance()
{
    if (m_pObjectData->charID != 0)
    {
        m_AC.SetProceduralTrack(E_AC_GENERIC_PROCEDURAL_OVERLAY_TRACK, NULL, TreeManager::AnimateTree,
                                (unsigned int)this);
    }
}

void TreeInstance::RegisterBranchStyle(WindTree::eBranchStyle branchStyle)
{
    TreeBranchManager::GetManager()->AssignRandomBranches(this);
    m_eBranchType = branchStyle;
}

EVec3 TreeInstance::GetTreeTipPos()
{
    int numNodes = m_AC.GetNodeCount();
    if (numNodes != 0)
    {
        EMat4 pos;
        m_AC.CalcNodeOrient(numNodes - 1, pos);
        EVec3 retVal = pos[3];
        return retVal;
    }
    return EVec3(0.0f);
}
