#ifndef TARGET_GAME_SIMULATOR_CORE_PENALTYRECT_H
#define TARGET_GAME_SIMULATOR_CORE_PENALTYRECT_H

#include "target/game/simulator/utility/irect.h"

class PenaltyRect
{
public:
    PenaltyRect(IRect* r, int penalty);
    PenaltyRect(int l, int t, int r, int b, int penalty);

    IRect bounds;
    int penalty;
};

#endif
