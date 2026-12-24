#ifndef TARGET_GAME_SIMULATOR_CORE_FLOATCONSTANTS_H
#define TARGET_GAME_SIMULATOR_CORE_FLOATCONSTANTS_H

#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/core/constantsclient.h"

static const unsigned int kIID_FloatConstants = 0x2BEC8A06;

class FloatConstants : public IObjectDataResource
{
public:
    virtual ~FloatConstants() {}
    virtual float Get(const char*, float, bool) = 0;
    virtual bool Has(const char* name) = 0;
    virtual int Load(unsigned int fileID, short id) = 0;
    static FloatConstants* CreateInstance();
    static void DestroyInstance(FloatConstants* p);
    FloatConstants() {}
};

#endif
