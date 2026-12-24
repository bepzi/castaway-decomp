#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_OBJECTDATAOBJDEFINITION_H

#include <EASTL/allocator.h>
#include <EASTL/string.h>
#include "target/game/simulator/objectdata/objectdatainterface.h"

struct ObjDefinition;
class StringBuffer;

class ObjectDataObjDefinition : public ObjectDataInterface
{
public:
    virtual bool QueryInterface(unsigned int riid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool GetResourceName(StringBuffer* name) const;
    virtual unsigned int GetResourceType() const;
    virtual bool LoadFromQDataByID(unsigned int fileID, short id);
    virtual bool LoadFromIFFByID(unsigned int fileID, short id);
    virtual bool SaveToIFFFile(unsigned int fileID, short id, StringBuffer& name);
    virtual bool LoadFromDBByID(unsigned int, short);
    virtual bool SaveToDB(unsigned int, short, StringBuffer&);
    virtual ~ObjectDataObjDefinition();
    ObjDefinition* GetData() { return mpData; }
    ObjDefinition* GetData() const { return mpData; }
    ObjectDataObjDefinition();
    void Detach();
    void Reset();

    ObjectDataObjDefinition& operator=(const ObjectDataObjDefinition& from);
    ObjectDataObjDefinition& operator=(const ObjDefinition& from);

    void SetOwnDefinition(ObjDefinition* from);
    void SetResourceName(StringBuffer* name);
    void SetResID(short resID);

private:
    eastl::basic_string<char, eastl::allocator> m_resourceName;
    unsigned int mRefCount;
    signed short mResID;
    unsigned char mbOwnData;
    unsigned char m_bOwnResData;
    ObjDefinition* mpData;
};

#endif
