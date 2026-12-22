#ifndef TARGET_GAME_INTERACTOR_INTERACTORTYPES_H
#define TARGET_GAME_INTERACTOR_INTERACTORTYPES_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/wallpainter_enums.h"

enum TexGenMode
{
    kTexGenModeConstant = 0,
    kTexGenModeAlongS = 1,
    kTexGenModeAlongT = 2
};

namespace InteractorModule
{
    enum IMSnapType
    {
        IM_SNAP_NONE = 0,
        IM_SNAP_CENTER = 1,
        IM_SNAP_CORNER = 2,
        IM_SNAP_X_EDGE = 3,
        IM_SNAP_Y_EDGE = 4
    };
    struct InteractorInfo
    {
        InteractorInfo() : m_floorPos(0.0f, 0.0f), m_extents(0.0f, 0.0f) {}

        EVec2 m_floorPos;
        EVec2 m_extents;
    };
    struct PatternSellCount
    {
        WallPattern pattern;
        unsigned int sellCount;
    };
    struct InvStock
    {
        int guid;
        int count;
    };
} // namespace InteractorModule

#endif
