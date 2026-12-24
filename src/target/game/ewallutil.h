#ifndef TARGET_GAME_EWALLUTIL_H
#define TARGET_GAME_EWALLUTIL_H

#include "target/game/eroom_enums.h"
#include "target/game/level/e_instance.h"

class EWallSetup
{
public:
    EWallSetup(const EWallSetup& o) { memcpy(this, &o, sizeof(EWallSetup)); }
    EWallSetup(float x, float y, float r) : xoff(x), yoff(y), rot(r), pad(0.0f) {}

    ~EWallSetup() {}

    float xoff;
    float yoff;
    float rot;
    float pad;
};

int RemapWallId(TileWallsSegment id);
unsigned int RemapWallpaperId(unsigned int);
unsigned int RemapFloorId(unsigned int id);
unsigned int RemapWallShadowId(unsigned int id);
extern TileWallsSegment s_wallConfigIdMap[kNumTileWallsSegments];
extern EWallSetup g_wallConfigs[kNumTileWallsSegments];

struct WallResSet
{
    unsigned int wall[NUM_WALL_VARIANTS];
    EPortalType portalType;
};

struct WallTable
{
    static const int kNumWindows = 10;

    static const int kNumDoors = 4;

    WallResSet standard;
    WallResSet door[kNumDoors];
    WallResSet window[kNumWindows];
};
extern WallTable g_wallTable;
struct DiagWallTable
{ unsigned int wall[9]; };
extern DiagWallTable g_diagWallTable;

#endif
