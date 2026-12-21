#ifndef TARGET_GAME_SIMULATOR_CORE_STUBOBJECT_H
#define TARGET_GAME_SIMULATOR_CORE_STUBOBJECT_H

#include "target/game/simulator/utility/stringbuffer.h"

class StubObject
{
public:
    static unsigned int MakeNewGUID();

    StackString<64> fName;
    StackString<kMaxPathLength> fNewFileName;
    unsigned char fKeepOldNames;
    bool fUsePrefix;
};

#endif
