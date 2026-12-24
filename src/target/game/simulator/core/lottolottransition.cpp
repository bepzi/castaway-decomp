#include "target/game/simulator/core/lottolottransition.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "common/base/core/e_debug.h"
#include <EASTL/intrusive_list.h>
#include "target/game/simulator/objectdata/resourceids.h"

LotToLotTransition::Transition LotToLotTransition::m_Transitions[kNumTransitions];
bool LotToLotTransition::m_Initialized = false;

bool LotToLotTransition::Transition::IsAvailable()
{ return LotManager::Instance()->HasTransitionBeenUsed(m_TransitionID); }

#define LOAD_TRANSITION_VALUES(constants, constantsID, member)                                             \
    {                                                                                                      \
        ConsoleAutoRefCount<ObjectDataBehaviorConstants> constants(ns->GetBehaviorConstants(constantsID)); \
        E_ASSERT(constants != NULL);                                                                       \
        for (unsigned char transitionID = 1; transitionID < constants->CountValues(); transitionID++)      \
        {                                                                                                  \
            Transition& t = m_Transitions[transitionID - 1];                                               \
            t.member = constants->GetValue(transitionID);                                                  \
        }                                                                                                  \
    }

void LotToLotTransition::Initialize()
{
    if (m_Initialized)
    {
        return;
    }

    m_Initialized = true;
    ObjectFolder* objFolder = GetObjectFolder();
    ObjSelector* os = objFolder->GetSelectorByGUID(kGUID_portal_basic);
    unsigned int fileID = os->GetSemiNamespaceID();
    NamespaceSelector* ns = objFolder->GetNamespaceSelector(fileID);

    {
        ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcSourceLotID(
            ns->GetBehaviorConstants(kTransitionSourceLotID));
        E_ASSERT(bcSourceLotID != NULL);
        for (unsigned char transitionID = 1; transitionID < bcSourceLotID->CountValues(); transitionID++)
        {
            Transition& t = m_Transitions[transitionID - 1];
            t.m_TransitionID = transitionID;
            t.m_SourceLotID = bcSourceLotID->GetValue(transitionID);
        }
    }

    LOAD_TRANSITION_VALUES(bcDestinationLotID, kTransitionDestinationLotID, m_DestinationLotID);
    LOAD_TRANSITION_VALUES(bcTimeCost, kTransitionTimeCostID, m_TimeCost);
    LOAD_TRANSITION_VALUES(bcHygieneCost, kTransitionHygieneCostID, m_HygieneCost);
    LOAD_TRANSITION_VALUES(bcEnergyCost, kTransitionEnergyCostID, m_EnergyCost);
    LOAD_TRANSITION_VALUES(bcEnergyRequirement, kTransitionEnergyRequirementID, m_EnergyRequirement);
    LOAD_TRANSITION_VALUES(bcBodySkillRequirement, kTransitionBodySkillRequirementID, m_BodySkillRequirement);
    LOAD_TRANSITION_VALUES(bcMinBodyForDiscount, kTransitionMinBodyForDiscountID, m_MinBodyForDiscount);
    LOAD_TRANSITION_VALUES(bcEnergyCostDiscount, kTransitionEnergyCostDiscountID, m_EnergyCostDiscount);

    for (int i = 0; i < kNumTransitions; i++)
    {
        E_ASSERT(m_Transitions[i].m_TransitionID == i + 1);
    }
}

void LotToLotTransition::UpdateAvailability(Neighbor* neighbor)
{
    bool autonomous = false;
    if (neighbor && neighbor->GetPerson() && neighbor->GetPerson() != _globals._pSelectedSim)
    {
        autonomous = true;
    }
    if (!autonomous)
    {
        return;
    }

    for (int transitionIndex = 0; transitionIndex < kNumTransitions; transitionIndex++)
    {
        Transition& t = m_Transitions[transitionIndex];
        t.m_IsAvailableToAutonomy = LotManager::Instance()->IsTransitionOpen(t.m_TransitionID, true);
    }
}

static const float kDefaultTimeCost = 0.25f;

bool LotToLotTransition::BuildTransitionList(unsigned char sourceLot,
                                             unsigned char destinationLot,
                                             short neighborID,
                                             short& energyCost,
                                             float& timeCost,
                                             short& hygieneCost,
                                             unsigned char* pTransitions)
{
    Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (neighbor == NULL)
    {
        return false;
    }

    energyCost = 0;
    hygieneCost = 0;
    timeCost = 0.0f;

    short bodySkill = neighbor->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill);
    Initialize();
    UpdateAvailability(neighbor);

    if (pTransitions)
    {
        pTransitions[0] = 0;
    }

    LotNode lotNodes[kNumLots];
    eastl::intrusive_list<LotNode> nlOpen;
    for (unsigned char i = 0; i < kNumLots; i++)
    {
        LotNode& node = lotNodes[i];
        node.m_LotID = i + 1;
        node.m_TransitionIndexCount = 0;
        node.m_TransitionID = 0;
        node.m_SourceLotID = 0;
        node.m_CostFunction = 0;
        node.m_EnergyCost = 0;

        if (lotNodes[i].m_LotID == sourceLot)
        {
            node.m_Status = LotNode::kStatusOpen;
            nlOpen.push_front(node);
        }
        else
        {
            node.m_Status = LotNode::kStatusUnvisited;
        }
    }

    for (unsigned char ti = 0; ti < kNumTransitions; ti++)
    {
        LotNode* n = FindLotNode(lotNodes, m_Transitions[ti].m_SourceLotID);
        n->m_TransitionIndex[n->m_TransitionIndexCount++] = ti;
    }

    while (!nlOpen.empty())
    {
        LotNode* b = NULL;
        eastl::intrusive_list<LotNode>::iterator it = nlOpen.begin();
        eastl::intrusive_list<LotNode>::iterator end = nlOpen.end();
        for (; it != end; ++it)
        {
            if (b == NULL)
            {
                b = it.mpNode;
            }
            else if (it->m_CostFunction < b->m_CostFunction)
            {
                b = it.mpNode;
            }
        }
        if (b == NULL)
        {
            return false;
        }

        if (b->m_LotID == destinationLot)
        {
            int transitionCount = 0;
            LotNode* n = b;
            while (n->m_TransitionID != 0)
            {
                Transition* t = FindTransition(m_Transitions, n->m_TransitionID);
                if (pTransitions)
                {
                    pTransitions[transitionCount++] = n->m_TransitionID;
                }

                energyCost += n->m_EnergyCost;
                hygieneCost += t->m_HygieneCost;
                if (t->m_TimeCost != 0)
                {
                    timeCost += t->m_TimeCost;
                }
                else
                {
                    timeCost = kDefaultTimeCost + timeCost;
                }
                n = FindLotNode(lotNodes, n->m_SourceLotID);
            }

            if (pTransitions)
            {
                pTransitions[transitionCount] = 0;
                for (int i = 0; i < transitionCount / 2; i++)
                {
                    int r = transitionCount - 1 - i;
                    unsigned char tmp = pTransitions[i];
                    pTransitions[i] = pTransitions[r];
                    pTransitions[r] = tmp;
                }
            }

            return true;
        }

        nlOpen.remove(*b);
        b->m_Status = LotNode::kStatusClosed;

        for (unsigned char i = 0; i < b->m_TransitionIndexCount; i++)
        {
            Transition& t = m_Transitions[b->m_TransitionIndex[i]];
            if (t.m_SourceLotID != b->m_LotID || !t.IsAvailable())
            {
                continue;
            }

            LotNode* l = FindLotNode(lotNodes, t.m_DestinationLotID);
            if (l->m_Status == LotNode::kStatusClosed)
            {
                continue;
            }

            int h = 0;
            if (!(sourceLot < l->m_LotID && l->m_LotID < destinationLot) &&
                !(destinationLot < l->m_LotID && l->m_LotID < sourceLot))
            {
                h = EABS(destinationLot - l->m_LotID);
            }

            short transEnergyCost;
            if (bodySkill >= t.m_MinBodyForDiscount)
            {
                transEnergyCost = t.m_EnergyCost - t.m_EnergyCostDiscount;
            }
            else
            {
                transEnergyCost = t.m_EnergyCost;
            }

            int costFunction = b->m_CostFunction + 1 + h;
            float motiveWeight = transEnergyCost + 0.3f * t.m_TimeCost;
            costFunction += (int)motiveWeight;

            if (l->m_Status == LotNode::kStatusOpen)
            {
                if (l->m_CostFunction > costFunction)
                {
                    l->m_CostFunction = costFunction;
                    l->m_EnergyCost = transEnergyCost;
                    l->m_TransitionID = t.m_TransitionID;
                    l->m_SourceLotID = b->m_LotID;
                }
            }
            else
            {
                l->m_CostFunction = costFunction;
                l->m_EnergyCost = transEnergyCost;
                l->m_TransitionID = t.m_TransitionID;
                l->m_SourceLotID = b->m_LotID;
                l->m_Status = LotNode::kStatusOpen;
                nlOpen.push_front(*l);
            }
        }
    }

    return false;
}

signed short LotToLotTransition::GetTransitionEnd(short transitionID)
{
    Initialize();
    Transition* t = FindTransition(m_Transitions, transitionID);
    if (t)
    {
        return t->m_DestinationLotID;
    }
    return 0;
}

void LotToLotTransition::GetTransitionCost(signed char transitionID,
                                           short neighborID,
                                           short& energyCost,
                                           float& timeCost,
                                           short& hygieneCost)
{
    Initialize();
    energyCost = 0;
    timeCost = 0.0f;
    hygieneCost = 0;

    Transition* t = FindTransition(m_Transitions, transitionID);
    if (!t)
    {
        return;
    }

    Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
    if (!neighbor)
    {
        return;
    }

    short bodySkill = neighbor->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill);
    if (bodySkill >= t->m_MinBodyForDiscount)
    {
        energyCost = t->m_EnergyCost - t->m_EnergyCostDiscount;
    }
    else
    {
        energyCost = t->m_EnergyCost;
    }

    timeCost = t->m_TimeCost;
    hygieneCost = t->m_HygieneCost;
}

bool LotToLotTransition::IsTransitionAvailable(short transitionID)
{
    Initialize();
    Transition* t = FindTransition(m_Transitions, transitionID);
    if (t)
    {
        return t->IsAvailable();
    }
    return false;
}
