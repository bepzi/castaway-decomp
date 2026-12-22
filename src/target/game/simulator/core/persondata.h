#ifndef TARGET_GAME_SIMULATOR_CORE_PERSONDATA_H
#define TARGET_GAME_SIMULATOR_CORE_PERSONDATA_H

#include "target/game/simulator/core/neighbor.h"

namespace PersistentData
{
    inline bool IsSkill(int i)
    { return i >= Neighbor::kNeighborDataCleaningSkill && i <= Neighbor::kNeighborDataLogicSkill; }
    inline bool IsPersonality(int i) { return i >= Neighbor::kNeighborDataNice && i <= Neighbor::kNeighborDataNeat; }
} // namespace PersistentData

#endif
