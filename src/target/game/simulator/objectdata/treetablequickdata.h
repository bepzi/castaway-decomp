#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_TREETABLEQUICKDATA_H

#include "target/game/simulator/objectdata/itreetablead.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/qdata/treetabdata.h"
#include "target/game/simulator/core/resfile.h"

class BString2;
class ITreeTableAd;
class ITreeTableEntry;
class ObjectDataID;
class StringBuffer;
class TreeTable;
class TreeTableAd;
class TreeTableAdQuickData;
class TreeTableEntry;
class TreeTableEntryQuickData;

class TreeTableAdQuickData : public ITreeTableAd
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual int GetPersonalityAd() const { return mpTreeTableAd->GetPersonalityAd(); }
    virtual int GetMin() const { return mpTreeTableAd->GetMin(); }
    virtual int GetMax() const { return mpTreeTableAd->GetMax(); }
    virtual int GetRange() const { return mpTreeTableAd->GetRange(); }

    virtual ITreeTableAd& operator=(const ITreeTableAd&) { return *this; }

    virtual void SetPersonalityAd(int) {}
    virtual void SetMin(int) {}
    virtual void SetMax(int) {}
    virtual void SetRange(int) {}
    virtual ~TreeTableAdQuickData();
    TreeTableAdQuickData(const TreeTableAd* pTreeTableAd);

private:
    const TreeTableAd* mpTreeTableAd;
    unsigned int mRefCount;
};

class TreeTableEntryQuickData : public ITreeTableEntry
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual const ITreeTableAd* GetAd(int motiveNum) const;
    virtual int GetIndex() const { return mpTreeTableEntry->GetIndex(); }
    virtual int GetOrderIndex() const { return mpTreeTableEntry->GetOrderIndex(); }
    virtual bool GetAvailableToVisitors() const { return mpTreeTableEntry->GetAvailableToVisitors(); }
    virtual bool GetCanJoin() const { return mpTreeTableEntry->GetCanJoin(); }
    virtual bool GetImmediate() const { return mpTreeTableEntry->GetImmediate(); }
    virtual bool GetAllowConsecutive() const { return mpTreeTableEntry->GetAllowConsecutive(); }
    virtual bool GetAvailableToGhosts() const { return mpTreeTableEntry->GetAvailableToGhosts(); }
    virtual bool GetAvailableToAdults() const { return mpTreeTableEntry->GetAvailableToAdults(); }
    virtual bool GetAvailableToCats() const { return mpTreeTableEntry->GetAvailableToCats(); }
    virtual bool GetAvailableToLargeDogs() const { return mpTreeTableEntry->GetAvailableToLargeDogs(); }
    virtual bool GetAvailableToSmallDogs() const { return mpTreeTableEntry->GetAvailableToSmallDogs(); }
    virtual bool GetAvailableToChimps() const { return mpTreeTableEntry->GetAvailableToChimps(); }
    virtual bool GetAvailableToBoars() const { return mpTreeTableEntry->GetAvailableToBoars(); }
    virtual bool GetAvailableInDemo() const { return mpTreeTableEntry->GetAvailableInDemo(); }
    virtual bool GetAllowOnSelf() const { return mpTreeTableEntry->GetAllowOnSelf(); }
    virtual int GetJoinIndex() const { return mpTreeTableEntry->GetJoinIndex(); }
    virtual bool GetDebugOnly() const { return mpTreeTableEntry->GetDebugOnly(); }
    virtual bool GetAutoFirstSelect() const { return mpTreeTableEntry->GetAutoFirstSelect(); }
    virtual bool GetAvailableToVisitingPlayers() const { return mpTreeTableEntry->GetAvailableToVisitingPlayers(); }
    virtual bool GetManualOnly() const { return mpTreeTableEntry->GetManualOnly(); }
    virtual int CountAds() const { return mpTreeTableEntry->CountAds(); }
    virtual bool GetIgnorePrefixTree() const { return mpTreeTableEntry->GetIgnorePrefixTree(); }
    virtual bool GetMustRun() const { return mpTreeTableEntry->GetMustRun(); }
    virtual bool GetAllowDynamicAds() const { return mpTreeTableEntry->GetAllowDynamicAds(); }
    virtual signed short* GetRangeRef(int a) const { return mpTreeTableEntry->GetRangeRef(a); }
    virtual signed short* GetMinRef(int a) const { return mpTreeTableEntry->GetMinRef(a); }
    virtual signed short* GetPersonalityVarRef(int a) const { return mpTreeTableEntry->GetPersonalityVarRef(a); }
    virtual signed short GetActionTreeID() const { return mpTreeTableEntry->GetActionTreeID(); }
    virtual signed short GetCheckTreeID() const { return mpTreeTableEntry->GetCheckTreeID(); }
    virtual ITreeTableEntry::Attenuation GetAttenuation() const
    { return (ITreeTableEntry::Attenuation)(unsigned short)mpTreeTableEntry->GetAttenuation(); }
    virtual float GetAttenuationValue(bool a) const { return mpTreeTableEntry->GetAttenuationValue(a); }
    virtual float GetCustomAttenuationValue() const { return mpTreeTableEntry->GetCustomAttenuationValue(); }
    virtual signed short GetAutonomyThreshold() const { return mpTreeTableEntry->GetAutonomyThreshold(); }
    virtual int GetFlags() const { return mpTreeTableEntry->GetFlags(); }
    virtual bool GetUseCustomActivation() const { return mpTreeTableEntry->GetUseCustomActivation(); }
    virtual void GetActivationSubtile(unsigned char& a, unsigned char& b) const
    { mpTreeTableEntry->GetActivationSubtile(a, b); }
    virtual void GetActivationExtents(unsigned char& a, unsigned char& b, unsigned char& c, unsigned char& d) const
    { mpTreeTableEntry->GetActivationExtents(a, b, c, d); }
    virtual void SetOrderIndex(int) {}
    virtual void SetAvailableToVisitors(bool) {}
    virtual void SetCanJoin(bool) {}
    virtual void SetImmediate(bool) {}
    virtual void SetAllowConsecutive(bool) {}
    virtual void SetAvailableToGhosts(bool) {}
    virtual void SetAvailableToAdults(bool) {}
    virtual void SetAvailableToCats(bool) {}
    virtual void SetAvailableToLargeDogs(bool) {}
    virtual void SetAvailableToSmallDogs(bool) {}
    virtual void SetAvailableToChimps(bool) {}
    virtual void SetAvailableToBoars(bool) {}
    virtual void SetAvailableInDemo(bool) {}
    virtual void SetAllowOnSelf(bool) {}
    virtual void SetJoinIndex(int) {}
    virtual void SetDebugOnly(bool) {}
    virtual void SetAutoFirstSelect(bool) {}
    virtual void SetAvailableToVisitingPlayers(bool) {}
    virtual void SetIgnorePrefixTree(bool) {}
    virtual void SetMustRun(bool) {}
    virtual void SetAllowDynamicAds(bool) {}
    virtual ITreeTableAd* GetAd(int motiveNum) { return NULL; }
    virtual void SetAd(int, const ITreeTableAd&) {}
    virtual void SetActionTreeID(short) {}
    virtual const unsigned short* GetName() const;
    virtual void SetCheckTreeID(short) {}
    virtual void SetAttenuation(ITreeTableEntry::Attenuation) {}
    virtual void SetCustomAttenuation(float) {}
    virtual void SetAutonomyThreshold(short) {}
    virtual void SetName(const BString2&) {}
    virtual void SetUseCustomActivation(bool) {}
    virtual void SetActivationSubtile(unsigned char, unsigned char) {}
    virtual void SetActivationExtents(unsigned char, unsigned char, unsigned char, unsigned char) {}
    virtual ~TreeTableEntryQuickData();
    TreeTableEntryQuickData(const TreeTableEntry* pTreeTableEntry);
    const TreeTableEntry* GetImplementation() const { return mpTreeTableEntry; }

    static TreeTableAd ZERO_AD;

private:
    const TreeTableEntry* mpTreeTableEntry;
    mutable eastl::vector<ConsoleAutoRefCount<TreeTableAdQuickData>, eastl::allocator> mTreeTableAds;
    unsigned int mRefCount;

    static TreeTableAdQuickData* ZERO_AD_QD;
};

class TreeTableQuickData : public ITreeTable
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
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
    virtual signed short GetID() const { return mpTreeTable ? mpTreeTable->GetID() : 0; }
    virtual int CountMotiveAds() const { return mpTreeTable ? mpTreeTable->CountMotiveAds() : 0; }
    virtual int CountEntries() const { return mpTreeTable ? mpTreeTable->CountEntries() : 0; }
    virtual signed short GetPrefixCheckTreeID() const { return mpTreeTable ? mpTreeTable->GetPrefixCheckTreeID() : 0; }
    virtual ITreeTableEntry* GetNthEntry(int num) const;
    virtual ITreeTableEntry* GetEntryByIndex(int resID) const;
    virtual ITreeTableEntry* GetEntryByTreeID(short checkTreeID, short actionTreeID) const;
    virtual ITreeTableEntry* GetNthOrderedEntry(int num) const;
    virtual void SwapEntries(int, int) {}
    virtual ITreeTableEntry* GetNthEntry(int num) { return NULL; }
    virtual ITreeTableEntry* GetEntryByIndex(int resID) { return NULL; }
    virtual ITreeTableEntry* GetNthOrderedEntry(int num) { return NULL; }
    virtual void SetName(const StringBuffer&) {}
    virtual bool AreOrderIndicesValid() const { return true; }
    virtual int Save(unsigned int fileID, short resID) { return kResErrNotWritable; }
    virtual int Save() { return kResErrNotWritable; }
    virtual bool GetIsTuned() const { return false; }
    virtual void SetIsTuned(bool) {}
    virtual bool AddEntry(short, short) { return false; }
    virtual bool RemoveEntry(const ITreeTableEntry*) { return false; }
    virtual void SetPrefixCheckTreeID(short) {}
    virtual ~TreeTableQuickData();
    virtual int Load(unsigned int fileID, short resID);
    TreeTableQuickData();
    static TreeTableQuickData* CreateInstance();
    const TreeTable* GetImplementation() const { return mpTreeTable; }

private:
    const TreeTable* mpTreeTable;
    mutable eastl::vector<ConsoleAutoRefCount<TreeTableEntryQuickData>, eastl::allocator> mTreeTableEntries;
    ObjectDataID mObjectDataID;
    unsigned int mRefCount;
};

#endif
