#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORCONSTANTS_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORCONSTANTS_H

#include "common/base/core/fastallocpool.h"
#include "target/game/simulator/qdata/bhavdata.h"
#include <stddef.h>
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/utility/stringbuffer.h"

class BString;
struct BehaviorConstants;
class FastAllocPool;
namespace Memory
{
    struct HandleNode;
}
class ObjectDataID;
class StringBuffer;
class iResFile;

enum BehaviorConstantsFlag
{
    kBehaviorConstantsTuning = 1 << 15,
};

static const int kBehaviorConstantsCountMask = 0x7FFF;

struct EdithBehaviorConstants
{
    signed short CountValues() const { return flags & kBehaviorConstantsCountMask; }
    bool IsTuning() const { return (flags & kBehaviorConstantsTuning) != 0; }
    void SetValueCount(int count)
    { flags = (signed short)(flags & ~kBehaviorConstantsCountMask) | (count & kBehaviorConstantsCountMask); }

    void SetIsTuning(bool tuning)
    {
        flags &= ~kBehaviorConstantsTuning;
        if (tuning)
        {
            flags |= kBehaviorConstantsTuning;
        }
    }

    signed short flags;
    signed short values[1];
};

static const unsigned int kIID_ObjectDataBehaviorConstants = 0xEBD8CAB4;

class ObjectDataBehaviorConstants : public IObjectDataResource
{
public:
    virtual void SetValueCount(int count);
    virtual signed short GetValue(int index) const { return values[index]; }
    virtual ObjectDataID GetDataID() const { return m_objDataID; }
    virtual bool GetResourceName(StringBuffer& name) const;
    virtual bool SetResourceName(const StringBuffer&);
    virtual ~ObjectDataBehaviorConstants();
    ObjectDataBehaviorConstants();
    ObjectDataBehaviorConstants& operator=(const ObjectDataBehaviorConstants& other);
    signed short CountValues() const;
    const char* GetValueName(int index) const;
    void SetValueName(int index, const char* name);
    void SetValue(int index, signed short value);
    bool IsTuning() const;
    void SetIsTuning(bool tuning);

    signed short flags;

protected:
    ObjectDataID m_objDataID;
    BString* valueNames;
    signed short* values;
};

class QuickDataBehaviorConstants : public ObjectDataBehaviorConstants
{
public:
    QuickDataBehaviorConstants() { mRefCount = 0; }
    virtual ~QuickDataBehaviorConstants() {}
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int fileID, int index);
    virtual signed short GetValue(int index) const
    {
        if (!m_qdConsts)
        {
            return 0;
        }
        return m_qdConsts->values[index].value;
    }
    virtual bool SaveDataByID(const ObjectDataID&) { return false; }
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeQuickData; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }
    virtual void SetValueCount(int);
    void* operator new(size_t size);
    void operator delete(void* p);

private:
    const BehaviorConstants* m_qdConsts;
    unsigned int mRefCount;
};

class IFFBehaviorConstants : public ObjectDataBehaviorConstants
{
public:
    IFFBehaviorConstants() : mResName(""), mRefCount(0) {}
    virtual ~IFFBehaviorConstants() {}
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int fileID, int index);
    virtual bool SaveDataByID(const ObjectDataID& id);
    virtual bool GetResourceName(StringBuffer& name) const;
    virtual bool SetResourceName(const StringBuffer& name);
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeIFF; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int fileID, int index);
    void LoadData(iResFile* file, Memory::HandleNode* handle);

private:
    StackString<64> mResName;
    unsigned int mRefCount;
};

static const int kQdBconPoolCount = 50;

extern FastAllocPool g_poolQdBcon;
extern unsigned char g_qdBconPoolBuffer[kQdBconPoolCount * sizeof(QuickDataBehaviorConstants) + kPoolBufferAlign];

#endif
