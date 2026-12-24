#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/familyimpl.h"
#include "target/game/simulator/core/reconvector.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/simulator.h"
#include "common/base/e_standard_macros.h"

Family* Family::CreateInstance(int number) { return new FamilyImpl(number); }

void Family::DestroyInstance(Family* p) { delete p; }

Family::~Family() {}

FamilyImpl::FamilyImpl(int number) : fNumber(number)
{
    mInventory.SetFamily(this);
    fHouseNumber = 0;
    fCreationOrder = -1;
    m_Funds = 0;
    m_PetPoints = 0;
    fHouseValue = 0;
    fFriendCount = 0;
    fName.erase();
    fFlags = 0;
    fFriendCountDirty = true;
}

FamilyImpl::FamilyImpl(FamilyImpl* inFam)
    : fNumber(inFam->fNumber)
    , fHouseNumber(inFam->fHouseNumber)
    , fCreationOrder(inFam->fCreationOrder)
    , m_Funds(inFam->m_Funds)
    , m_PetPoints(inFam->m_PetPoints)
    , fHouseValue(inFam->fHouseValue)
    , fFriendCount(inFam->fFriendCount)
    , fFriendCountDirty(true)
    , fMembers(inFam->fMembers)
    , fFlags(inFam->fFlags)
{
    fName = inFam->fName;
    mInventory.SetFamily(this);
}

FamilyImpl::~FamilyImpl() {}

void FamilyImpl::CreateFamilyInLot()
{
    RemoveFamilyFromLot();
    ObjectModule* pObjMod = GetObjectModule();
    for (int j = 0; j < (int)fMembers.size(); j++)
    {
        const FamilyMember* member = &fMembers[j];
        Neighbor* neighbor = GetNeighborhood()->FindNeighborByGUID(member->GetGUID());
        pObjMod->CreateNeighbor(neighbor);
    }
}

void FamilyImpl::RemoveFamilyFromLot()
{
    ObjectModule* pObjMod = GetObjectModule();
    for (int j = 0; j < (int)fMembers.size(); j++)
    {
        const FamilyMember* member = &fMembers[j];
        Neighbor* neighbor = GetNeighborhood()->FindNeighborByGUID(member->GetGUID());
        cXPerson* oldPerson = pObjMod->GetPersonByGUID(neighbor->GetGUID());
        if (oldPerson)
        {
            pObjMod->KillObject(oldPerson->GetID());
        }
    }
}

bool FamilyImpl::TestMember(const cXPerson* p) const
{
    int guid = p->GetSelector()->GetGUID();
    return TestMember(guid);
}

FamilyMember* FamilyImpl::GetMemberByGUID(int guid)
{
    for (FamilyMember* i = fMembers.begin(); i != fMembers.end(); i++)
    {
        if (i->GetGUID() == guid)
        {
            return i;
        }
    }
    return NULL;
}

bool FamilyImpl::TestMember(int guid) const
{
    for (const FamilyMember* i = fMembers.begin(); i != fMembers.end(); i++)
    {
        if (i->GetGUID() == guid)
        {
            return true;
        }
    }
    return false;
}

FamilyMember* FamilyImpl::GetIndexedMember(int index)
{
    if (index < 0 || index >= (int)fMembers.size())
    {
        return NULL;
    }
    return fMembers.begin() + index;
}

void FamilyImpl::GetName(StringBuffer2* name) { name->copy(fName.c_str()); }

int FamilyImpl::CountMembers() { return fMembers.size(); }

int FamilyImpl::GetFriendCount() { return GetNeighborhood()->GetFamilyFriendsCount(this); }

void FamilyImpl::SetFunds(int funds)
{
    if (funds <= cSimulator::MAX_FUNDS)
    {
        m_Funds = funds;
        return;
    }

    m_Funds = cSimulator::MAX_FUNDS;
}

static const int kMaxPetPoints = 999999;

void FamilyImpl::SetPetPoints(int points)
{
    if (points <= kMaxPetPoints)
    {
        m_PetPoints = points;
        return;
    }

    m_PetPoints = kMaxPetPoints;
}

int FamilyImpl::GetNetWorth() { return GetNeighborhood()->GetFamilyNetWorth(this); }

bool FamilyImpl::LoadFamily(iResFile* file, int number)
{
    if (number >= 0)
    {
        fNumber = number;
        int version = 0;
        return LoadByResID(file, GetResfileStorageId(number), &version);
    }

    fNumber = -1;
    fName.erase();
    return false;
}

void FamilyImpl::ClearFamily()
{
    SetHouseNumber(0);
    m_Funds = 0;
    m_PetPoints = 0;
    fHouseValue = 0;
    fFriendCount = 0;
}

void FamilyImpl::DoStream(ReconBuffer* rb, int version)
{
    rb->ReconInt(&fHouseNumber, 1);
    rb->ReconInt(&fCreationOrder, 1);
    SetFunds(m_Funds);
    rb->ReconInt(&m_Funds, 1);
    if (version > 101)
    {
        SetPetPoints(m_PetPoints);
        rb->ReconInt(&m_PetPoints, 1);
    }

    rb->ReconInt(&fHouseValue, 1);
    rb->ReconInt(&fFriendCount, 1);
    rb->ReconInt(&fFlags, 1);
    DoContainerStream(fMembers, fMembers.begin(), rb, version);
    rb->ReconString(fName);

    if (rb->IsReading())
    {
        if (GetNeighborhood()->IsFreeplayLot(fHouseNumber))
        {
            GetEORGlobals()->GetNghFamilyName(fName);
        }
        else
        {
            GetEORGlobals()->GetNghHouseName(fName);
        }
    }

    if (version >= 102)
    {
        mInventory.DoStream(rb, version);
    }
    mInventory.SetFamily(this);

    if (version < 115)
    {
        SetHasFinishedCaf(true);
    }
}

bool FamilyImpl::LoadByResID(iResFile* file, short id, int* version)
{
    FREE_VECTOR(FamilyMember, fMembers);
    int err = ReconLoadObject<FamilyImpl>(this, file, 'FAMI', id, version);
    return err == 0;
}

bool FamilyImpl::SaveFamily(iResFile* file, int version)
{
    if (fNumber == -1)
    {
        return false;
    }

    short storedSectionId = GetResfileStorageId(fNumber);
    int err = ReconSaveObject<FamilyImpl>(this, file, 'FAMI', storedSectionId, version);
    return err == 0;
}

void FamilyImpl::SetName(const StringBuffer2* name) { fName.assign(name->c_str()); }

bool FamilyImpl::MyDoCommand(short, int) { return false; }

void FamilyImpl::AddMember(int guid)
{
    for (FamilyMember* i = fMembers.begin(); i != fMembers.end(); i++)
    {
        if (i->GetGUID() == guid)
        {
            return;
        }
    }
    fMembers.push_back(FamilyMember(guid));
}

void FamilyImpl::RemoveMember(int guid)
{
    for (FamilyMember* i = fMembers.begin(); i != fMembers.end(); i++)
    {
        if (i->GetGUID() == guid)
        {
            fMembers.erase(i);
            return;
        }
    }
}

void FamilyImpl::RemoveAllMembers()
{
restart:
    int nNumMembers = CountMembers();
    for (int i = 0; i < nNumMembers; i++)
    {
        FamilyMember* pFamilyMember = GetIndexedMember(i);
        if (pFamilyMember)
        {
            RemoveMember(pFamilyMember->GetGUID());
            goto restart;
        }
    }
}

void FamilyMember::DoStream(ReconBuffer* r, int version) { r->Recon32(&fGUID, 1); }

void FamilyImpl::GetExportName(StringBuffer2* name)
{
    GetName(name);
    name->append((const unsigned short*)L"_", -1);
    name->appendNum(fNumber);
}

short FamilyImpl::FindInstancedFamilyMember()
{
    int count = CountMembers();
    for (int i = 0; i < count; i++)
    {
        const FamilyMember* member = GetIndexedMember(i);
        int guid = member->GetGUID();
        cXObject* obj = GetObjectModule()->GetObjectByGUID(guid);
        if (obj)
        {
            return obj->GetID();
        }
    }

    return 0;
}
