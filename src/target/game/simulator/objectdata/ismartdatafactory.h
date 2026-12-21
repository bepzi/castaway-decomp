#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_ISMARTDATAFACTORY_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_ISMARTDATAFACTORY_H

#include "target/game/simulator/core/iconsoleunknown.h"

class ObjectDataID;

static const unsigned int kIID_ISmartDataFactory = 0x0BC37D68;

class ISmartDataFactory : public IConsoleUnknown
{
public:
    enum tDataProvider
    {
        kFromQuickData = 0,
        kFromIFF = 1,
        kFromDatabase = 2,
        kFromResource = 3,
        kDefaultDataProvider = 4
    };

public:
    virtual bool CreateObject(unsigned int, const ObjectDataID&, void**) = 0;
    virtual bool CreateObject(unsigned int, unsigned int, void**) = 0;
    virtual void SetDataProvider(unsigned int, const ObjectDataID&, ISmartDataFactory::tDataProvider) = 0;
};

#endif
