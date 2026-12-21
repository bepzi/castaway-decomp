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
bool LotToLotTransition::m_Initialized;

bool LotToLotTransition::Transition::IsAvailable()
{ return LotManager::Instance()->HasTransitionBeenUsed(m_TransitionID); }

void LotToLotTransition::Initialize()
{
    if (!m_Initialized)
    {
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
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcDestinationLotID(
                ns->GetBehaviorConstants(kTransitionDestinationLotID));
            E_ASSERT(bcDestinationLotID != NULL);
            for (unsigned char transitionID = 1; transitionID < bcDestinationLotID->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_DestinationLotID = bcDestinationLotID->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcTimeCost(
                ns->GetBehaviorConstants(kTransitionTimeCostID));
            E_ASSERT(bcTimeCost != NULL);
            for (unsigned char transitionID = 1; transitionID < bcTimeCost->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_TimeCost = bcTimeCost->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcHygieneCost(
                ns->GetBehaviorConstants(kTransitionHygieneCostID));
            E_ASSERT(bcHygieneCost != NULL);
            for (unsigned char transitionID = 1; transitionID < bcHygieneCost->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_HygieneCost = bcHygieneCost->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcEnergyCost(
                ns->GetBehaviorConstants(kTransitionEnergyCostID));
            E_ASSERT(bcEnergyCost != NULL);
            for (unsigned char transitionID = 1; transitionID < bcEnergyCost->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_EnergyCost = bcEnergyCost->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcEnergyRequirement(
                ns->GetBehaviorConstants(kTransitionEnergyRequirementID));
            E_ASSERT(bcEnergyRequirement != NULL);
            for (unsigned char transitionID = 1; transitionID < bcEnergyRequirement->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_EnergyRequirement = bcEnergyRequirement->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcBodySkillRequirement(
                ns->GetBehaviorConstants(kTransitionBodySkillRequirementID));
            E_ASSERT(bcBodySkillRequirement != NULL);
            for (unsigned char transitionID = 1; transitionID < bcBodySkillRequirement->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_BodySkillRequirement = bcBodySkillRequirement->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcMinBodyForDiscount(
                ns->GetBehaviorConstants(kTransitionMinBodyForDiscountID));
            E_ASSERT(bcMinBodyForDiscount != NULL);
            for (unsigned char transitionID = 1; transitionID < bcMinBodyForDiscount->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_MinBodyForDiscount = bcMinBodyForDiscount->GetValue(transitionID);
            }
        }
        {
            ConsoleAutoRefCount<ObjectDataBehaviorConstants> bcEnergyCostDiscount(
                ns->GetBehaviorConstants(kTransitionEnergyCostDiscountID));
            E_ASSERT(bcEnergyCostDiscount != NULL);
            for (unsigned char transitionID = 1; transitionID < bcEnergyCostDiscount->CountValues(); transitionID++)
            {
                m_Transitions[transitionID - 1].m_EnergyCostDiscount = bcEnergyCostDiscount->GetValue(transitionID);
            }
        }
    }
}

void LotToLotTransition::UpdateAvailability(Neighbor* neighbor)
{
    bool autonomous = false;
    if (neighbor && neighbor->GetPerson() && neighbor->GetPerson() != _globals._pSelectedSim)
    {
        autonomous = true;
    }
    if (autonomous)
    {
        for (int transitionIndex = 0; transitionIndex < kNumTransitions; transitionIndex++)
        {
            m_Transitions[transitionIndex].m_IsAvailableToAutonomy =
                LotManager::Instance()->IsTransitionOpen(m_Transitions[transitionIndex].m_TransitionID, true);
        }
    }
}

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
    LotNode lotNodes[LotManager::kNumLots];
    eastl::intrusive_list<LotNode> nlOpen;
    for (unsigned char i = 0; i < LotManager::kNumLots; i++)
    {
        lotNodes[i].m_LotID = i + 1;
        lotNodes[i].m_TransitionIndexCount = 0;
        lotNodes[i].m_TransitionID = 0;
        lotNodes[i].m_SourceLotID = 0;
        lotNodes[i].m_CostFunction = 0;
        lotNodes[i].m_EnergyCost = 0;
        if (sourceLot == lotNodes[i].m_LotID)
        {
            lotNodes[i].m_Status = LotNode::kStatusOpen;
            nlOpen.push_front(lotNodes[i]);
        }
        else
        {
            lotNodes[i].m_Status = LotNode::kStatusUnvisited;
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
                    timeCost = 0.25f + timeCost;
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
            if (t.m_SourceLotID == b->m_LotID && t.IsAvailable())
            {
                LotNode* l = FindLotNode(lotNodes, t.m_DestinationLotID);
                if (l->m_Status != LotNode::kStatusClosed)
                {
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
                    int costFunction = h + b->m_CostFunction + 1;
                    const float motiveWeight = 0.3f;
                    costFunction += (int)((float)transEnergyCost + motiveWeight * t.m_TimeCost);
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
    if (t)
    {
        Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(neighborID);
        if (neighbor)
        {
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
    }
}
