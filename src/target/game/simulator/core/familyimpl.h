#ifndef TARGET_GAME_SIMULATOR_CORE_FAMILYIMPL_H
#define TARGET_GAME_SIMULATOR_CORE_FAMILYIMPL_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "target/game/simulator/core/inventory.h"

class FamilyMember;
class InventoryItems;
class ReconBuffer;
class StringBuffer2;
class cXPerson;
class iResFile;

enum FamilyFlag
{
    kFamilyFlagHasPhone = 1 << 0,
    kFamilyFlagHasBaby = 1 << 1,
    kFamilyFlagJustMovedIn = 1 << 2,
    kFamilyFlagIsFreeplay = 1 << 3,
    kFamilyFlagHasFinishedCaf = 1 << 4
};

class FamilyImpl : public Family
{
public:
    virtual ~FamilyImpl();
    virtual void CreateFamilyInLot();
    virtual void RemoveFamilyFromLot();
    virtual void AddMember(int guid);
    virtual void RemoveMember(int guid);
    virtual void RemoveAllMembers();
    virtual bool MyDoCommand(short, int);
    virtual int CountMembers();
    virtual FamilyMember* GetIndexedMember(int index);
    virtual signed short GetResfileStorageId(short p0) { return p0; }
    virtual FamilyMember* GetMemberByGUID(int guid);
    virtual bool TestMember(const cXPerson* p) const;
    virtual bool TestMember(int guid) const;
    virtual bool LoadFamily(iResFile* file, int number);
    virtual bool SaveFamily(iResFile* file, int version);
    virtual void ClearFamily();
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual void GetName(StringBuffer2* name);
    virtual void SetName(const StringBuffer2* name);
    virtual void GetExportName(StringBuffer2* name);
    virtual int GetNumber() { return fNumber; }
    virtual void SetNumber(int number) { fNumber = number; }
    virtual int GetHouseNumber() { return fHouseNumber; }
    virtual void SetHouseNumber(int houseNumber) { fHouseNumber = houseNumber; }
    virtual int GetCreationOrder() { return fCreationOrder; }
    virtual void SetCreationOrder(int creationOrder) { fCreationOrder = creationOrder; }
    virtual int GetFunds() { return m_Funds; }
    virtual void SetFunds(int funds);
    virtual int GetPetPoints() { return m_PetPoints; }
    virtual void SetPetPoints(int points);
    virtual int GetHouseValue() { return fHouseValue; }
    virtual void SetHouseValue(int houseValue) { fHouseValue = houseValue; }
    virtual int GetNetWorth();
    virtual int GetFriendCount();
    virtual void SetFriendCount(int friendCount)
    {
        fFriendCount = friendCount;
        fFriendCountDirty = false;
    }
    virtual void SetFriendCountDirty(bool friendCountDirty) { fFriendCountDirty = friendCountDirty; }
    virtual void SetHasPhone(bool b)
    {
        fFlags &= ~kFamilyFlagHasPhone;
        if (b)
        {
            fFlags |= kFamilyFlagHasPhone;
        }
    }
    virtual bool GetHasPhone() { return (fFlags & kFamilyFlagHasPhone) != 0; }
    virtual void SetHasBaby(bool b)
    {
        fFlags &= ~kFamilyFlagHasBaby;
        if (b)
        {
            fFlags |= kFamilyFlagHasBaby;
        }
    }
    virtual bool GetHasBaby() { return (fFlags & kFamilyFlagHasBaby) != 0; }
    virtual void SetJustMovedIn(bool b)
    {
        fFlags &= ~kFamilyFlagJustMovedIn;
        if (b)
        {
            fFlags |= kFamilyFlagJustMovedIn;
        }
    }
    virtual bool GetJustMovedIn() { return (fFlags & kFamilyFlagJustMovedIn) != 0; }
    virtual void SetIsFreeplay(bool b)
    {
        fFlags &= ~kFamilyFlagIsFreeplay;
        if (b)
        {
            fFlags |= kFamilyFlagIsFreeplay;
        }
    }
    virtual bool GetIsFreeplay() { return (fFlags & kFamilyFlagIsFreeplay) != 0; }
    virtual void SetHasFinishedCaf(bool b)
    {
        fFlags &= ~kFamilyFlagHasFinishedCaf;
        if (b)
        {
            fFlags |= kFamilyFlagHasFinishedCaf;
        }
    }
    virtual bool GetHasFinishedCaf() { return (fFlags & kFamilyFlagHasFinishedCaf) != 0; }
    virtual InventoryItems* GetInventory() { return &mInventory; }
    virtual signed short GetStatValue(int) const { return 0; }
    virtual bool GetStatRef(int, const short**) { return false; }
    virtual signed short FindInstancedFamilyMember();
    virtual bool ShouldSerializeMotives() { return false; }
    FamilyImpl(int number);
    FamilyImpl(FamilyImpl* inFam);
    bool LoadByResID(iResFile* file, short id, int* version);

    BString2 fName;
    int fNumber;
    int fHouseNumber;
    int fCreationOrder;
    int m_Funds;
    int m_PetPoints;
    int fHouseValue;
    int fFriendCount;
    bool fFriendCountDirty;
    eastl::vector<FamilyMember, eastl::allocator> fMembers;

private:
    friend class Neighborhood;

    int fFlags;
    InventoryItems mInventory;
};

#endif
