#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNTABLEIMPL_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJFNTABLEIMPL_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/objectdata/objfntableimpl_enums.h"
#include "target/game/simulator/core/objfntable.h"
#include "target/game/simulator/objectdata/objectdataid.h"

struct ObjDefinition;
struct ObjFnData;
class ObjectDataID;
class StringBuffer;
class iResFile;

class ObjFnTableQuickData : public ObjFnTable
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual ObjectDataID GetDataID() const;
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int, int) { return false; }
    virtual bool SaveDataByID(const ObjectDataID&);
    virtual bool GetResourceName(StringBuffer&) const;
    virtual bool SetResourceName(const StringBuffer&);
    virtual tObjectDataType GetDataSourceType() const;
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }
    virtual ~ObjFnTableQuickData();
    virtual void BuildFromOldEntries(const ObjDefinition*);
    virtual signed short GetTreeID(ObjEntryPoint ep) const;
    virtual signed short GetCheckTreeID(ObjEntryPoint ep);
    virtual void SetTreeID(ObjEntryPoint, short);
    virtual void SetCheckTreeID(ObjEntryPoint, short);
    virtual int Load(unsigned int fileID, short id);
    static ObjFnTableQuickData* CreateInstance();
    static void DestroyInstance(ObjFnTableQuickData* p);
    ObjFnTableQuickData();
    int Load(iResFile* pFile, short id);

private:
    ObjectDataID mDataID;
    const ObjFnData* m_pFunction;
    ObjFnData* m_pRTFunction;
    unsigned int mRefCount;
};

#endif
