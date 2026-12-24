#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORTREE_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_BEHAVIORTREE_H

#include <stddef.h>
#include "common/base/core/fastallocpool.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/behaviortree_enums.h"

struct BehaviorNode;
class EREdithTreeSet;
struct EdithBehaviorTree;
class FastAllocPool;
class ObjectDataID;
class StringBuffer;

static const unsigned int kIID_ObjectDataBehaviorTree = 0x2BEB2426;

class ObjectDataBehaviorTree : public IObjectDataResource
{
public:
    virtual ObjectDataID GetDataID() const { return m_objDataID; }
    virtual bool GetResourceName(StringBuffer& name) const;
    virtual bool SetResourceName(const StringBuffer& name);
    virtual ~ObjectDataBehaviorTree();
    virtual bool GetFromDataID(const ObjectDataID& id) = 0;
    ObjectDataBehaviorTree();
    signed short GetStructVersion() const;
    signed short GetNumNodes() const;
    unsigned char GetType() const;
    void SetType(unsigned char type);
    unsigned char GetNumParams() const;
    void SetNumParams(unsigned char numParams);
    unsigned char GetNumLocals() const;
    void SetNumLocals(unsigned char numLocals);
    unsigned char GetTreeVersion() const;
    BehaviorNode* GetNode(unsigned int i) const;
    void SetResID(short resID);

    friend class Behavior;

protected:
    signed short mResID;
    bool mbOwnData;
    StackString<64> mResourceName;
    EdithBehaviorTree* mpData;
    ObjectDataID m_objDataID;
};

class ResourceBehaviorTree : public ObjectDataBehaviorTree
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int id, int index);
    virtual bool SaveDataByID(const ObjectDataID&);
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeResource; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int id, int index);
    virtual ~ResourceBehaviorTree();
    virtual bool GetFromDataID(const ObjectDataID& id);
    ResourceBehaviorTree();
    void* operator new(size_t size);
    void operator delete(void* p);

private:
    EREdithTreeSet* m_resource;
    unsigned int mRefCount;
};

class IFFBehaviorTree : public ObjectDataBehaviorTree
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int id, int index);
    virtual bool SaveDataByID(const ObjectDataID& id);
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeIFF; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int id, int index);
    virtual ~IFFBehaviorTree();
    virtual bool GetFromDataID(const ObjectDataID& id);
    IFFBehaviorTree();

private:
    unsigned int mRefCount;
};

static const int kBehaviorTreePoolCount = 5;

extern FastAllocPool g_poolResourceBehaviorTree;
extern unsigned char g_rbTreePoolBuffer[kBehaviorTreePoolCount * sizeof(ResourceBehaviorTree) + kPoolBufferAlign];

#endif
