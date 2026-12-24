#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_FLOATCONSTANTSIMPL_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_FLOATCONSTANTSIMPL_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/core/floatconstants.h"
#include "target/game/simulator/objectdata/objectdataid.h"

struct FloatConstantItem;
struct FloatConstantsData;
class ObjectDataID;
class StringBuffer;
class iResFile;

class FloatConstantsQuickData : public FloatConstants
{
public:
    virtual bool QueryInterface(unsigned int riid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual ObjectDataID GetDataID() const;
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int, int) { return false; }
    virtual bool SaveDataByID(const ObjectDataID&);
    virtual bool GetResourceName(StringBuffer&) const { return false; }
    virtual bool SetResourceName(const StringBuffer&) { return false; }
    virtual tObjectDataType GetDataSourceType() const;
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }
    virtual ~FloatConstantsQuickData();
    virtual float Get(const char* name, float defaultValue, bool);
    virtual bool Has(const char* name);
    virtual int Load(unsigned int fileID, short id);
    static FloatConstantsQuickData* CreateInstance();
    static void DestroyInstance(FloatConstantsQuickData* p);
    FloatConstantsQuickData();
    int Load(iResFile* pFile, short id);
    static const FloatConstantItem* findItem(const FloatConstantItem* begin,
                                             const FloatConstantItem* end,
                                             const char* name);

private:
    ObjectDataID mDataID;
    const FloatConstantsData* m_pData;
    unsigned int mRefCount;
};

#endif
