#ifndef TARGET_GAME_SIMULATOR_CORE_NEIGHBOR_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_NEIGHBOR_ENUMS_H

enum tRelationshipType
{
    Rel_All = 0,
    Rel_NemesisUnused = 1,
    Rel_Enemy = 2,
    Rel_Dislike = 3,
    Rel_Neutral = 4,
    Rel_LikeUnused = 5,
    Rel_Friend = 6,
    Rel_BestFriend = 7,
    Rel_Crush = 8,
    Rel_Lover = 9,

    Rel_NumTypes
};

static const int Rel_None = -1;

enum JobID
{
    kJobNone = 0,
    kJobCollector = 1,
    kJobCook = 2,
    kJobFarmer = 3,
    kJobFisherman = 4,
    kJobGatherer = 5
};

#endif
