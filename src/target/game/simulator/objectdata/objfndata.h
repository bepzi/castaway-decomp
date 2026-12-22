#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNDATA_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNDATA_H

#include "target/game/simulator/objectdata/objfntableimpl_enums.h"

struct ObjFnData
{
    int resID;
    signed short fTreeID[kOEP_numEntryPoints];
    signed short fCheckTreeID[kOEP_numEntryPoints];
};

#endif
