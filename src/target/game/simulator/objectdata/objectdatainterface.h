#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAINTERFACE_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAINTERFACE_H

#include "target/game/simulator/core/iconsoleunknown.h"

class StringBuffer;

static const unsigned int kIID_ObjectDataInterface = 0x4BFB20D4;

class ObjectDataInterface : public IConsoleUnknown
{
public:
    virtual unsigned char GetResourceName(StringBuffer* name) const = 0;
    virtual unsigned int GetResourceType() const = 0;
    virtual bool LoadFromQDataByID(unsigned int fileID, short id) = 0;
    virtual bool LoadFromIFFByID(unsigned int fileID, short id) = 0;
    virtual bool SaveToIFFFile(unsigned int fileID, short id, StringBuffer& name) = 0;
    virtual bool LoadFromDBByID(unsigned int, short) = 0;
    virtual bool SaveToDB(unsigned int, short, StringBuffer&) = 0;
};

#endif
