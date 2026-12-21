#ifndef TARGET_GAME_SIMULATOR_CORE_ROUTEGOAL_H
#define TARGET_GAME_SIMULATOR_CORE_ROUTEGOAL_H

#include "target/game/simulator/core/tiles.h"

struct RouteGoal
{
    FTilePt loc;
    int score;
    signed short chairID;
    signed short entryDirFlag;
};

#endif
