#ifndef TARGET_GAME_SIMULATOR_CORE_WALLSTYLES_H
#define TARGET_GAME_SIMULATOR_CORE_WALLSTYLES_H

#include "target/game/simulator/core/wallstyles_enums.h"

inline bool IsNormalStyle(WallStyle in)
{
    return in == kNormalStyle || in == kCutawayTransitionLeft || in == kCutawayTransitionRight ||
           in == kCutawayTransitionThickLeft;
}
inline bool IsFenceStyle(WallStyle in)
{ return in == kFenceStyle1 || in == kFenceStyle2 || in == kFenceStyle3 || in == kFenceStyle4 || in == kFenceStyle5; }
inline bool IsGateStyle(WallStyle in) { return (unsigned int)(in - kGateStyle1) <= kGateStyle5 - kGateStyle1; }
inline bool IsDoorStyle(WallStyle in)
{
    return in == kDoorStyle || in == kDoorLeftStyle || in == kDoorRightStyle || in == kFrenchDoorStyle ||
           in == kCustomDoorStyle;
}
inline bool IsDoorlikeStyle(WallStyle in)
{
    bool result = false;
    if (IsDoorStyle(in) || IsGateStyle(in))
    {
        result = true;
    }
    return result;
}
inline bool IsWindowStyle(WallStyle in)
{
    if (in == kCustomWindowStyle)
    {
        return true;
    }
    return false;
}

#endif
