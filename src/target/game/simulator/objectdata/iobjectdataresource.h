#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_IOBJECTDATARESOURCE_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_IOBJECTDATARESOURCE_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "target/game/simulator/objectdata/objectdataid.h"

class StringBuffer;

class IObjectDataResource : public IConsoleUnknown
{
public:
    virtual ObjectDataID GetDataID() const = 0;
    virtual bool LoadFromDataID(const ObjectDataID& id) = 0;
    virtual bool LoadFromIndex(unsigned int id, int index) = 0;
    virtual bool SaveDataByID(const ObjectDataID&) = 0;
    virtual unsigned char GetResourceName(StringBuffer& name) const = 0;
    virtual bool SetResourceName(const StringBuffer&) = 0;
    virtual tObjectDataType GetDataSourceType() const = 0;
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) = 0;
};

#endif
