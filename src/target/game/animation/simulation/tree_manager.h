#ifndef TARGET_GAME_ANIMATION_SIMULATION_TREE_MANAGER_H
#define TARGET_GAME_ANIMATION_SIMULATION_TREE_MANAGER_H

#include "target/game/level/tree_instance_enums.h"

struct EACNodeState;
class EACTrack;
class EMat4;
class ERCharacter;
class LinearSpring2D;

class TreeManager
{
public:
    static const int NUM_TREE_TRUNKS = WindTree::kTotalTreeTypes;
    static const float DEFAULT_WIND_FORCE_MULTIPLICATION_FACTOR;
    static const float DEFAULT_MAX_TRUNK_POSITION;
    static const float DEFAULT_MAX_TRUNK_VELOCITY;

public:
    float GetWindForceMultiplier() const { return m_windForceMultiplier; }
    TreeManager();
    ~TreeManager();
    void Update();
    static TreeManager* GetManager();
    void Init();
    static void AnimateTree(unsigned int userData, EACTrack* pTrack, const EMat4&, ERCharacter*, EACNodeState* nodes);
    static void AnimateEdithTree(unsigned int userData,
                                 EACTrack* pTrack,
                                 const EMat4&,
                                 ERCharacter*,
                                 EACNodeState* nodes);
    LinearSpring2D* GetTreeTrunkSpring(WindTree::eTreeType type);
    void CalculateConstants(float fElasticMod, float fStiffMulFactor, float fDragMulFactor);
    void Reset();

    static TreeManager* s_pTreeManager;

private:
    LinearSpring2D* m_pTreeTrunk[NUM_TREE_TRUNKS];
    float m_windForceMultiplier;
    float m_maxTrunkPosition;
    float m_maxTrunkVelocity;
};

#endif
