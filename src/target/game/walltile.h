#ifndef TARGET_GAME_WALLTILE_H
#define TARGET_GAME_WALLTILE_H

#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vector.h"

struct WallTile
{
    enum CATEGORY
    {
        kWallTile_DoNotUse0 = 0,
        kWallTile_Outdoor = 1,
        kWallTile_IndoorPanel = 2,
        kWallTile_IndoorWallpaper = 3,
        kWallTile_IndoorTile = 4,
        kWallTile_IndoorDrywall = 5
    };

    unsigned int cost;
    ELocString name;
    unsigned int shaderID;
    WallTile::CATEGORY category;
    unsigned char displayInCatalog;
    signed short cultureFlags;
};

struct WallSet : public VECTOR<WallTile*>
{
};

#endif
