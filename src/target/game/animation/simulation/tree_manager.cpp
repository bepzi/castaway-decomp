#include "target/game/animation/simulation/tree_manager.h"
#include "target/game/animation/simulation/linear_spring2d.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/level/tree_instance.h"
#include "target/game/isiminstance.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_animcontroller.h"

TreeManager* TreeManager::s_pTreeManager = NULL;
const float TreeManager::DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR = 50.0f;
const float TreeManager::DEFAULT_MAX_TRUNK_POSITION = 20.0f;
const float TreeManager::DEFAULT_MAX_TRUNK_VELOCITY = 10.0f;

TreeManager::TreeManager() { Init(); }

TreeManager::~TreeManager()
{
    for (unsigned int i = 0; i < NUM_TREE_TRUNKS; i++)
    {
        delete m_pTreeTrunk[i];
    }
}

void TreeManager::Update()
{
    if (GetWeatherManager()->IsTreeTrunkAnimationDisabled())
    {
        return;
    }

    if (!GetWeatherManager()->IsForceRain() && (GetSimulator()->IsPausedAtAll() || GetSimulator()->IsStopped()))
    {
        return;
    }

    for (int i = 0; i < NUM_TREE_TRUNKS; i++)
    {
        m_pTreeTrunk[i]->Update(_dt);
    }
}

TreeManager* TreeManager::GetManager()
{
    if (!s_pTreeManager)
    {
        s_pTreeManager = new TreeManager;
    }
    return s_pTreeManager;
}

void TreeManager::Init()
{
    m_windForceMultiplier = DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR;
    m_maxTrunkPosition = DEFAULT_MAX_TRUNK_POSITION;
    m_maxTrunkVelocity = DEFAULT_MAX_TRUNK_VELOCITY;

    m_pTreeTrunk[WindTree::kPalmTree] = new LinearSpring2D(13.0f, 4.0f, 500.0f);
    m_pTreeTrunk[WindTree::kDateTree] = new LinearSpring2D(15.0f, 4.0f, 600.0f);
    m_pTreeTrunk[WindTree::kBananaTree] = new LinearSpring2D(10.0f, 4.0f, 800.0f);
    m_pTreeTrunk[WindTree::kPapayaTree] = new LinearSpring2D(12.0f, 4.0f, 600.0f);
}

#if defined(EA_PLATFORM_REVOLUTION)
static const float kNumTrunkBendNodes = 3.0f;
#else
static const float kNumTrunkBendNodes = 1.0f;
#endif

void TreeManager::AnimateTree(unsigned int userData, EACTrack* pTrack, const EMat4&, ERCharacter*, EACNodeState* nodes)
{
    if (!userData || !pTrack)
    {
        return;
    }

    TreeInstance* pTree = (TreeInstance*)userData;
    LinearSpring2D* pTrunk = GetManager()->GetTreeTrunkSpring(pTree->GetTreeType());
    unsigned int nNodes = pTree->GetAnimController().GetNodeCount();

    for (unsigned int i = 2; i < nNodes; i++)
    {
        EACNodeState newNodeState;
        float mulfac = 1.0f / kNumTrunkBendNodes;
        pTrunk->ComputeTipRotationTranslation(pTree->GetLength(), pTree->GetArea(), newNodeState.qRot,
                                              newNodeState.vTrans, mulfac);
        newNodeState.vScale = EVec3(1.0f);
        newNodeState.flags |= E_ACNS_ANIMATED;
        pTree->GetAnimController().Layer(1.0f, nodes[i], newNodeState);
    }
}

void TreeManager::AnimateEdithTree(unsigned int userData,
                                   EACTrack* pTrack,
                                   const EMat4&,
                                   ERCharacter*,
                                   EACNodeState* nodes)
{
    if (!userData || !pTrack)
    {
        return;
    }

    ISimInstance* pTree = (ISimInstance*)userData;
    LinearSpring2D* pTrunk = GetManager()->GetTreeTrunkSpring(pTree->GetTreeType());
    unsigned int nNodes = pTree->GetAnimController()->GetNodeCount();

    for (unsigned int i = 2; i < nNodes; i++)
    {
        EACNodeState newNodeState;
        float mulfac = 1.0f / kNumTrunkBendNodes;
        pTrunk->ComputeTipRotationTranslation(1.0f, 1.0f, newNodeState.qRot, newNodeState.vTrans, mulfac);
        newNodeState.vScale = EVec3(1.0f);
        newNodeState.flags |= E_ACNS_ANIMATED;
        pTree->GetAnimController()->Layer(1.0f, nodes[i], newNodeState);
    }
}

LinearSpring2D* TreeManager::GetTreeTrunkSpring(WindTree::eTreeType type)
{
    if (type < WindTree::kTotalTreeTypes)
    {
        return m_pTreeTrunk[type];
    }
    return NULL;
}

void TreeManager::CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor)
{
    for (unsigned int i = 0; i < NUM_TREE_TRUNKS; i++)
    {
        m_pTreeTrunk[i]->CalculateConstants(fElasticMod, fStiffMulFactor, fDragMulFactor);
    }
}

void TreeManager::Reset()
{
    for (unsigned int i = 0; i < NUM_TREE_TRUNKS; i++)
    {
        m_pTreeTrunk[i]->Reset();
    }
}
