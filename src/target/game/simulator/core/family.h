#ifndef TARGET_GAME_SIMULATOR_CORE_FAMILY_H
#define TARGET_GAME_SIMULATOR_CORE_FAMILY_H

class FamilyMember;
class InventoryItems;
class ReconBuffer;
class StringBuffer2;
class cXPerson;
class iResFile;

static const int kMaxSimsPerFamily = 6;
static const int kPlayerFamilyNumber = 1;

class Family
{
public:
    virtual ~Family();
    virtual void CreateFamilyInLot() = 0;
    virtual void RemoveFamilyFromLot() = 0;
    virtual void AddMember(int guid) = 0;
    virtual void RemoveMember(int guid) = 0;
    virtual void RemoveAllMembers() = 0;
    virtual bool MyDoCommand(short, int) = 0;
    virtual int CountMembers() = 0;
    virtual FamilyMember* GetIndexedMember(int index) = 0;
    virtual signed short GetResfileStorageId(short) = 0;
    virtual FamilyMember* GetMemberByGUID(int guid) = 0;
    virtual bool TestMember(const cXPerson*) const = 0;
    virtual bool TestMember(int guid) const = 0;
    virtual bool LoadFamily(iResFile*, int) = 0;
    virtual bool SaveFamily(iResFile* file, int version) = 0;
    virtual void ClearFamily() = 0;
    virtual void DoStream(ReconBuffer* rb, int version) = 0;
    virtual void GetName(StringBuffer2* name) = 0;
    virtual void SetName(const StringBuffer2*) = 0;
    virtual void GetExportName(StringBuffer2* name) = 0;
    virtual int GetNumber() = 0;
    virtual void SetNumber(int) = 0;
    virtual int GetHouseNumber() = 0;
    virtual void SetHouseNumber(int) = 0;
    virtual int GetCreationOrder() = 0;
    virtual void SetCreationOrder(int) = 0;
    virtual int GetFunds() = 0;
    virtual void SetFunds(int) = 0;
    virtual int GetPetPoints() = 0;
    virtual void SetPetPoints(int) = 0;
    virtual int GetHouseValue() = 0;
    virtual void SetHouseValue(int) = 0;
    virtual int GetNetWorth() = 0;
    virtual int GetFriendCount() = 0;
    virtual void SetFriendCount(int) = 0;
    virtual void SetFriendCountDirty(bool) = 0;
    virtual void SetHasPhone(bool) = 0;
    virtual bool GetHasPhone() = 0;
    virtual void SetHasBaby(bool) = 0;
    virtual bool GetHasBaby() = 0;
    virtual void SetJustMovedIn(bool) = 0;
    virtual bool GetJustMovedIn() = 0;
    virtual void SetIsFreeplay(bool) = 0;
    virtual bool GetIsFreeplay() = 0;
    virtual void SetHasFinishedCaf(bool) = 0;
    virtual bool GetHasFinishedCaf() = 0;
    virtual InventoryItems* GetInventory() = 0;
    virtual signed short GetStatValue(int) const = 0;
    virtual bool GetStatRef(int, const short**) = 0;
    virtual signed short FindInstancedFamilyMember() = 0;
    virtual bool ShouldSerializeMotives() = 0;
    static Family* CreateInstance(int number);
    static void DestroyInstance(Family* p);
    Family() {}
};

class FamilyMember
{
public:
    void DoStream(ReconBuffer* r, int version);
    FamilyMember() { fGUID = 0; }
    FamilyMember(int p0) { fGUID = p0; }

    int GetGUID() const { return fGUID; }

private:
    int fGUID;
};

#endif
