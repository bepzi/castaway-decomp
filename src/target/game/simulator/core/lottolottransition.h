#ifndef TARGET_GAME_SIMULATOR_CORE_LOTTOLOTTRANSITION_H
#define TARGET_GAME_SIMULATOR_CORE_LOTTOLOTTRANSITION_H

#include "target/game/simulator/core/intrusive_list_node.h"
#include "target/game/eorhouse.h"

class Neighbor;

class LotToLotTransition
{
public:
    static const int kNumTransitions = 72;
    static const int kNumLots = kLotCount - 1;
    static const int kMaxTransitionsPerLot = 5;

public:
    struct LotNode;
    class Transition;
    struct LotNode : public intrusive_list_node
    {
        enum Status
        {
            kStatusUnvisited = 0,
            kStatusOpen = 1,
            kStatusClosed = 2
        };

        int m_CostFunction;
        signed short m_EnergyCost;
        unsigned char m_LotID;
        unsigned char m_TransitionID;
        unsigned char m_SourceLotID;
        unsigned char m_Status;
        unsigned char m_TransitionIndexCount;
        unsigned char m_TransitionIndex[kMaxTransitionsPerLot];
    };
    class Transition
    {
    public:
        bool IsAvailable();

        signed short m_TimeCost;
        signed short m_HygieneCost;
        signed short m_EnergyCost;
        signed short m_EnergyRequirement;
        signed short m_BodySkillRequirement;
        signed short m_MinBodyForDiscount;
        signed short m_EnergyCostDiscount;
        unsigned char m_SourceLotID;
        unsigned char m_DestinationLotID;
        unsigned char m_TransitionID;
        bool m_IsAvailableToAutonomy;
    };

    static void Initialize();
    static void UpdateAvailability(Neighbor* neighbor);
    bool BuildTransitionList(unsigned char sourceLot,
                             unsigned char destinationLot,
                             short neighborID,
                             short& energyCost,
                             float& timeCost,
                             short& hygieneCost,
                             unsigned char* pTransitions);
    static signed short GetTransitionEnd(short transitionID);
    void GetTransitionCost(signed char transitionID,
                           short neighborID,
                           short& energyCost,
                           float& timeCost,
                           short& hygieneCost);
    static bool IsTransitionAvailable(short transitionID);
    static LotToLotTransition::LotNode* FindLotNode(LotToLotTransition::LotNode* nodes, unsigned char id)
    {
        int first = 0;
        int last = kNumLots - 1;
        while (first <= last)
        {
            int mid = (first + last) / 2;
            if (id > nodes[mid].m_LotID)
            {
                first = mid + 1;
            }
            else if (id < nodes[mid].m_LotID)
            {
                last = mid - 1;
            }
            else
            {
                return &nodes[mid];
            }
        }

        return NULL;
    }

    static LotToLotTransition::Transition* FindTransition(LotToLotTransition::Transition* transitions, unsigned char id)
    {
        int transitionIndex = id - 1;
        if (transitionIndex < 0 || transitionIndex >= kNumTransitions)
        {
            return NULL;
        }
        return &transitions[transitionIndex];
    }

    static bool m_Initialized;
    static LotToLotTransition::Transition m_Transitions[kNumTransitions];
};

#endif
