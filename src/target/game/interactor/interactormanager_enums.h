#ifndef TARGET_GAME_INTERACTOR_INTERACTORMANAGER_ENUMS_H
#define TARGET_GAME_INTERACTOR_INTERACTORMANAGER_ENUMS_H

namespace InteractorModule
{
    enum InteractorType
    {
        INVALID_TYPE = -1,
        DIRECT_INTERACTOR = 0,
        RAY_INTERACTOR = 1,
        SIM_INTERACTOR = 2,
        GRAB_MANIPULATOR = 3,
        WALL_MANIPULATOR = 4,
        WALL_PAINTER = 5,
        FLOOR_PAINTER = 6,
        PLACE_MANIPULATOR = 7,
        SOCIALMODE_INTERACTOR = 8,
        HUT_PLACE_MANIPULATOR = 9,

        INTERACTOR_TYPE_COUNT
    };
} // namespace InteractorModule

#endif
