#ifndef TARGET_GAME_SIMULATOR_CORE_GLOBALCONSTANTSCLIENT_H
#define TARGET_GAME_SIMULATOR_CORE_GLOBALCONSTANTSCLIENT_H

#include "target/game/simulator/core/constantsclient.h"

class GlobalConstantsClient : public ConstantsClient
{
public:
    virtual unsigned int GetFileID();
    virtual signed short GetID();
    GlobalConstantsClient(short id);

private:
    signed short fID;
};

#endif
