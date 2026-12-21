#ifndef TARGET_GAME_SIMULATOR_CORE_PERSONDATA_H
#define TARGET_GAME_SIMULATOR_CORE_PERSONDATA_H

namespace PersistentData
{
    inline bool IsSkill(int i) { return i >= 8 && i <= 17; }
    inline bool IsPersonality(int i) { return i >= 1 && i <= 6; }
} // namespace PersistentData

#endif
