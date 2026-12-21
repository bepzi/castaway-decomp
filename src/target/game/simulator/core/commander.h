#ifndef TARGET_GAME_SIMULATOR_CORE_COMMANDER_H
#define TARGET_GAME_SIMULATOR_CORE_COMMANDER_H

class Globs;

enum GlobalCommand
{
    kCommandKillingObject = 0x83,
    kCommandObjectKilled = 0x84,
    kCommandComputeRooms = 0x86,
    kCommandRemoveAllListeners = 0x87,
    kCommandAllRoomsLightingChanged = 0x88,
    kCommandObjectFolderChanged = 0x89,
    kCommandObjectCreated = 0x8A,
    kCommandUpdateRooms = 0x8B,
    kCommandRoomLightingChanged = 0x8C,
    kCommandObjectLightingChanged = 0x8D,
    kCommandRoomScoreChanged = 0x8E,
    kCommandHouseLoaded = 0x90,
    kCommandRemovingNeighbor = 0x91,
    kCommandUpdateWallAdjacencies = 0x94,
    kCommandSelectorRemoved = 0x95,
    kCommandSetLotSize = 0x96,
    kCommandLotSizeChanged = 0x97,
    kCommandOffsetWorld = 0x98,
    kCommandReloadGlobalRoutingSlots = 0x9A
};

class Commander
{
public:
    Commander* fNext;
    int fWhat;
    int fId;

    virtual ~Commander();
    virtual bool DoCommand(short, int);
    Commander();

    static Commander* sList;
    static int sId;
};

bool GlobalDispatch(short command, int info);
extern Globs* globs;

#endif
