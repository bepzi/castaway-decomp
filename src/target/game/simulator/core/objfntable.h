#ifndef TARGET_GAME_SIMULATOR_CORE_OBJFNTABLE_H
#define TARGET_GAME_SIMULATOR_CORE_OBJFNTABLE_H

#include "target/game/simulator/objectdata/objfntableimpl_enums.h"
#include "target/game/simulator/objectdata/iobjectdataresource.h"

struct ObjDefinition;

static const unsigned int kIID_ObjFnTable = 0x4BE348E2;

class ObjFnTable : public IObjectDataResource
{
public:
    virtual ~ObjFnTable() {}
    virtual void BuildFromOldEntries(const ObjDefinition*) = 0;
    virtual signed short GetTreeID(ObjEntryPoint) const = 0;
    virtual signed short GetCheckTreeID(ObjEntryPoint) = 0;
    virtual void SetTreeID(ObjEntryPoint, short) = 0;
    virtual void SetCheckTreeID(ObjEntryPoint, short) = 0;
    virtual int Load(unsigned int fileID, short id) = 0;
    static ObjFnTable* CreateInstance();
    static void DestroyInstance(ObjFnTable* p);
    ObjFnTable() {}
};

#endif
