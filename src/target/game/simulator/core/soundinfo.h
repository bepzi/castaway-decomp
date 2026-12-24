#ifndef TARGET_GAME_SIMULATOR_CORE_SOUNDINFO_H
#define TARGET_GAME_SIMULATOR_CORE_SOUNDINFO_H

#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/behaviortree_enums.h"

class ObjectDataID;
class StringBuffer;

static const unsigned int kIID_SoundInfo = 0x6BF17876;

class SoundInfo : public IObjectDataResource
{
public:
    virtual ObjectDataID GetDataID() const { return m_objDataID; }
    virtual bool GetResourceName(StringBuffer& name) const
    {
        name.copy(soundEventName.c_str());
        return true;
    }
    virtual bool SetResourceName(const StringBuffer& name)
    {
        soundEventName.copy(name.c_str());
        return true;
    }
    SoundInfo() : soundEventName(""), soundEventID(0), m_objDataID(-1, 0) {}

    unsigned int GetSoundEventID() { return soundEventID; }
    bool GetSoundEventName(StringBuffer& name) const;

protected:
    StackString<64> soundEventName;
    unsigned int soundEventID;
    ObjectDataID m_objDataID;
};

class QuickDataSoundInfo : public SoundInfo
{
public:
    QuickDataSoundInfo() { mRefCount = 0; }
    virtual ~QuickDataSoundInfo() {}

    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool LoadFromDataID(const ObjectDataID& id);
    virtual bool LoadFromIndex(unsigned int, int) { return false; }
    virtual bool SaveDataByID(const ObjectDataID&) { return false; }
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeQuickData; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }

private:
    unsigned int mRefCount;
};

#endif
