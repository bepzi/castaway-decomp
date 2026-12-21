#ifndef TARGET_GAME_INTERACTOR_FLOORTILE_H
#define TARGET_GAME_INTERACTOR_FLOORTILE_H

#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vector.h"

struct FloorTile
{
    enum CATEGORY
    {
        kFloorTile_Tiles = 0,
        kFloorTile_Carpet = 1,
        kFloorTile_Landscape = 2,
        kFloorTile_Hardwood = 3,
        kFloorTile_Grass = 9,
        kFloorTile_Invisible = 10
    };

    enum SOUND
    {
        sHARD = 0,
        sMEDIUM = 1,
        sSOFT = 2,
        sSQUISHY = 3,
        sGRASS = 4,
        sTRASH = 5,
        sDIRT = 6,
        sSAND = 7,
        sPUDDLE = 8,
        sWOOD = 9,
        sTILE = 10,
        sCARPET = 11,
        sMETAL = 12,
        sCONCRETE = 13,

        sNumSounds
    };

    unsigned int cost;
    ELocString name;
    SOUND sound;
    unsigned int shaderID;
    FloorTile::CATEGORY category;
    unsigned char displayInCatalog;
    signed short cultureFlags;
};

struct FloorSet : public VECTOR<FloorTile*>
{
};

#endif
