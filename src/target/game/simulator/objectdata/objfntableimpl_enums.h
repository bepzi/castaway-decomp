#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNTABLEIMPL_ENUMS_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNTABLEIMPL_ENUMS_H

enum ObjEntryPoint
{
    kOEP_init = 0,
    kOEP_main = 1,
    kOEP_load = 2,
    kOEP_cleanup = 3,
    kOEP_queueSkipped = 4,
    kOEP_allowIntersection = 5,
    kOEP_wallAdjacencyChanged = 6,
    kOEP_roomChanged = 7,
    kOEP_mtAdjUpdate = 8,
    kOEP_placement = 9,
    kOEP_pickup = 10,
    kOEP_userPlacement = 11,
    kOEP_userPickup = 12,
    kOEP_influence = 13,
    kOEP_servingSurface = 14,
    kOEP_portal = 15,
    kOEP_gardening = 16,
    kOEP_lotShutdown = 17,
    kOEP_prep = 18,
    kOEP_cook = 19,
    kOEP_surface = 20,
    kOEP_dispose = 21,
    kOEP_food = 22,
    kOEP_pickupFromSlot = 23,
    kOEP_washDish = 24,
    kOEP_eatingSurface = 25,
    kOEP_sit = 26,
    kOEP_stand = 27,
    kOEP_clean = 28,
    kOEP_repair = 29,
    kOEP_inventoryAdd = 30,
    kOEP_inventoryRemove = 31,
    kOEP_weatherEffects = 32,
    kOEP_listenForInput = 33,
    kOEP_buildModeNotify = 34,

    kOEP_numEntryPoints
};

#endif
