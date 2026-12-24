#include "target/game/simulator/core/neighborhood.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include <EASTL/sort.h>
#include <EASTL/heap.h>
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/simulator/utility/irect.h"
#include "target/game/simulator/core/familyimpl.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/esim.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/reconvector.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/object.h"
#include <string.h>
#include "target/game/simulator/core/playerfamilyimpl.h"
#include "target/game/simulator/core/motive.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/global.h"
#include "target/game/simulator/core/globalconstantsclient.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "common/base/e_standard_macros.h"

enum NeighborInfo
{
    kNeighborInfoPersonID = 0,
    kNeighborInfoInHouseFamily = 1,
    kNeighborInfoAge = 2,
    kNeighborInfoUnknown3 = 3,
    kNeighborInfoUnknown4 = 4,
    kNeighborInfoFriendCount = 5,
    kNeighborInfoHouseNum = 6,
    kNeighborInfoHasPhone = 7,
    kNeighborInfoHasBaby = 8,
    kNeighborInfoFamilyFriendCount = 9,
    kNeighborInfoUnknown10 = 10
};

class NeighborhoodConstants : public GlobalConstantsClient
{
public:
    virtual void UpdateConstants();
    NeighborhoodConstants();
};

static const int kNumLotPositions = 10;
static const int kMaxAspirationPoints = 999999;
static const int kAspirationPointsHighUnit = 10000;

static IPoint fLotPos[kNumLotPositions] = {
    IPoint(162, 122), IPoint(636, 102), IPoint(359, 230), IPoint(209, 305), IPoint(522, 381),
    IPoint(105, 482), IPoint(376, 454), IPoint(672, 477), IPoint(277, 555), IPoint(527, 548),
};

float gArchValueMultiplier;
int gNewFamilyStartHour;
float gPerfectFriendCount;
float gHouseSizeWeight;
int gMoneyForNewFamily;
float gYardScoreMultiplier;
static NeighborhoodConstants NeighborhoodConstants_sTheClient;
static bool sNeighborhoodConstantsLoaded = false;

ConstantsClient* GetNeighborhoodConstantsClient() { return &NeighborhoodConstants_sTheClient; }

void NeighborhoodConstants::UpdateConstants()
{
    unsigned int fileID = GetFileID();
    signed short id = GetID();
    ConsoleAutoRefCount<FloatConstants> mc(FloatConstants::CreateInstance());
    if (fileID != 0xFFFFFFFF)
    {
        mc->Load(fileID, id);
    }

    gArchValueMultiplier = mc->Get("architecture value multiplier", 0.7f, true);
    gNewFamilyStartHour = mc->Get("new family start hour", 7.0f, true);
    gPerfectFriendCount = mc->Get("perfect family friend count", 15.0f, true);
    gHouseSizeWeight = mc->Get("weight of house size in overall score", 3.0f, true);
    gMoneyForNewFamily = mc->Get("money for new family", 20000.0f, true);
    gYardScoreMultiplier = mc->Get("yard score multiplier", 0.33f, true);
}

void NeighborList::DeleteAll()
{
    for (Neighbor** i = begin(); i != end(); i++)
    {
        delete *i;
    }

    FREE_VECTOR(Neighbor*, *this);
}

Neighborhood::Neighborhood() : fHouseNum(0), m_nEventFlags1(0), m_nEventFlags2(0), m_nOldTransitionType(0)
{
    for (int i = 0; i < kNeighborhoodVarCount; i++)
    {
        fVars[i] = 0;
    }

    SetNeighborhoodVar(kNeighborhoodVarUnknown18, 1);
    PlanManager::GetInstance()->Reset();
    LotManager::Instance()->Reset();
}

Neighborhood::~Neighborhood()
{
    for (FamilyImpl** j = fFamilies.begin(); j != fFamilies.end(); ++j)
    {
        Family::DestroyInstance(*j);
    }
    fFamilies.clear();
}

void Neighborhood::RelationshipsChanged(Neighbor* n)
{
    n->m_relationshipDirty = true;
    FamilyImpl* f = (FamilyImpl*)GetFamily(n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum));
    if (f)
    {
        f->fFriendCountDirty = true;
    }
}

void Neighborhood::PostSim() {}

static bool SortFamilyByCreation(Family* const& a, Family* const& b)
{
    int ca = a->GetCreationOrder();
    int cb = b->GetCreationOrder();
    if (ca == cb)
    {
        return a->GetNumber() > b->GetNumber();
    }
    return cb < ca;
}

void Neighborhood::Unload()
{
    FamilyImpl** i;
    _gd.UnloadPlayerFamilyThumbnails();
    fNeighbors.DeleteAll();
    GetObjectFolder()->DeleteUserSelectors();
    GetObjectFolder()->DeleteSelectorAnimLists();

    for (i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        Family::DestroyInstance(*i);
    }

    FREE_VECTOR(FamilyImpl*, fFamilies);
}

int Neighborhood::Load(NghResFile* pFile)
{
    static bool sConstantsLoaded = false;
    if (!sConstantsLoaded)
    {
        NeighborhoodConstants_sTheClient.UpdateConstants();
        sConstantsLoaded = true;
    }

    ObjectFolder* f = GetObjectFolder();
    int currentVersion;
    Unload();

    int err = ReconLoadObject<Neighborhood>(this, (iResFile*)pFile, 'NGBH', 1, &currentVersion);
    m_nOldTransitionType = GetNeighborhoodVar(kNeighborhoodVarTransitionType);
    f->LoadUserData((iResFile*)pFile);

    if (!err)
    {
        Neighbor** n;
        ResetRelMatrixStats();
        err = ReconLoadPtrVector<Neighbor>(fNeighbors, (iResFile*)pFile, 'NBRS', 1, NULL);
        LogRelMatrixStats();

        for (n = fNeighbors.begin(); n != fNeighbors.end(); n++)
        {
            if (*n && !(*n)->GetSelector())
            {
                RemoveNeighbor(*n);
            }
        }

        if (!_globals.Cheats.m_casEnableSimNpcEditing)
        {
            for (n = fNeighbors.begin(); n != fNeighbors.end(); n++)
            {
                if (!*n || !(*n)->GetSelector())
                {
                    continue;
                }

                switch ((*n)->GetSimType())
                {
                    case PersistentData::kAdult:
                    case PersistentData::kChimp:
                    case PersistentData::kBoar:
                        break;
                    case PersistentData::kCat:
                    case PersistentData::kLargeDog:
                    case PersistentData::kSmallDog:
                        (*n)->SetSimType((*n)->GetSelector()->GetSimDescription()->GetSimType());
                        break;
                    default:
                        E_ASSERT((*n)->GetSelector()->GetSimDescription());
                        break;
                }

                if (!(*n)->GetSelector()->GetSimDescription())
                {
                    continue;
                }

                CasSimDescription* pSimDesc = (*n)->GetSelector()->GetSimDescription();
                if ((pSimDesc->GetFlag(kCharacterFlagMale) &&
                     (*n)->GetNeighborPersonData(Neighbor::kNeighborDataGender) == Sim::kFemale) ||
                    (!pSimDesc->GetFlag(kCharacterFlagMale) &&
                     (*n)->GetNeighborPersonData(Neighbor::kNeighborDataGender) == Sim::kMale))
                {
                    (*n)->SetNeighborPersonData(Neighbor::kNeighborDataGender,
                                                pSimDesc->GetFlag(kCharacterFlagMale) ? Sim::kMale : Sim::kFemale);
                }
            }
        }

        f->Load((iResFile*)pFile);
    }

    if (err == kResErrResourceNotFound)
    {
        err = 0;
    }

    int famCnt = pFile->Count('FAMI');
    for (int i = 0; i < famCnt; i++)
    {
        Memory::HandleNode* h = pFile->GetByIndex('FAMI', i + 1, NULL);
        if (!h)
        {
            continue;
        }

        signed short famNum = -1;
        pFile->GetID(h, &famNum);
        if (famNum == -1)
        {
            continue;
        }

        FamilyImpl* f;
        bool bIsPlayerFamily = false;
        if (famNum & PlayerFamilyImpl::kResfileStorageFlag)
        {
            bIsPlayerFamily = true;
            f = new PlayerFamilyImpl(-1);
            famNum &= ~PlayerFamilyImpl::kResfileStorageFlag;
        }
        else
        {
            bIsPlayerFamily = false;
            f = new FamilyImpl(-1);
        }

        f->LoadFamily((iResFile*)pFile, famNum);
        FamilyImpl* replacementFamily = NULL;
        if (!bIsPlayerFamily && f->GetNumber() >= 1 && f->GetNumber() <= (int)NghResFile::GetNumModifiableFamilies())
        {
            replacementFamily = new PlayerFamilyImpl(f);
            eastl::swap(replacementFamily, f);
        }
        else if (bIsPlayerFamily && f->GetNumber() > (int)NghResFile::GetNumModifiableFamilies())
        {
            replacementFamily = new FamilyImpl(f);
            eastl::swap(replacementFamily, f);
        }

        SAFE_DELETE(replacementFamily);
        fFamilies.push_back(f);

    restart:
        int numMembers = f->CountMembers();
        for (int m = 0; m < numMembers; m++)
        {
            const FamilyMember* fm = f->GetIndexedMember(m);
            if (fm && !FindNeighborByGUID(fm->GetGUID()))
            {
                f->RemoveMember(fm->GetGUID());
                goto restart;
            }
        }
    }

    if (!GetFamily(0))
    {
        FamilyImpl* f = new FamilyImpl(0);
        StackString2<256> name((const unsigned short*)L"Default");
        f->SetName(&name);
        fFamilies.push_back(f);
    }

    if (fFamilies.size() > 1)
    {
        eastl::sort(fFamilies.begin(), fFamilies.end(), SortFamilyByCreation);
    }

    ObjSelector* sel = NULL;
    while ((sel = f->GetNextSelector(sel)) != NULL)
    {
        if (sel->GetDefinition()->type == kObjTypePerson && !FindNeighborByType(sel) && sel->GetSimDescription())
        {
            AddNewNeighbor(sel);
        }
    }

    UpdateFamilyNumbers();
    if (_globals.m_playerFamilyNumber)
    {
        Neighbor* pNeighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
        if (pNeighbor)
        {
            int p1NeighborID = _gd.GetPlayer()->GetPrimaryNeighbor()->GetID();
            SetNeighborhoodVar(kNeighborhoodVarPlayer1NeighborID, p1NeighborID);
        }
        else
        {
            SetNeighborhoodVar(kNeighborhoodVarPlayer1NeighborID, 0);
        }
    }

    SetNeighborhoodVar(kNeighborhoodVarPlayer2NeighborID, 0);
    return err;
}

int Neighborhood::GetNumberOfFamiliesOnIslands()
{
    int count = 0;
    FamilyImpl** i;
    for (i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        int famNum = (*i)->GetNumber();
        if (famNum >= kFirstIslandFamily && famNum <= kLastIslandFamily)
        {
            count++;
        }
    }
    return count;
}

void Neighborhood::UpdateFamilyNumbers()
{
    for (Neighbor** n = fNeighbors.begin(); n != fNeighbors.end(); n++)
    {
        if (*n)
        {
            (*n)->SetNeighborPersonData(Neighbor::kNeighborDataFamilyNum, 0);
        }
    }

    for (FamilyImpl** i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        for (int n = 0; n < (*i)->CountMembers(); n++)
        {
            const FamilyMember* fm = (*i)->GetIndexedMember(n);
            Neighbor* neighbor = FindNeighborByGUID(fm->GetGUID());
            if (neighbor)
            {
                neighbor->SetNeighborPersonData(Neighbor::kNeighborDataFamilyNum, (*i)->GetNumber());
            }
        }
    }
}

int Neighborhood::Save(NghResFile* pFile, int version)
{
    cSimulator* sim = GetSimulator();
    pFile->FlushCharacterData(false);
    pFile->FlushNeighborData();

    if (sim->GetGlobal(cSimulator::kSimGlobalIsTutorial))
    {
        fVars[kNeighborhoodVarTutorialHouse] = fHouseNum;
    }

    signed short nCurrentTransitionType = GetNeighborhoodVar(kNeighborhoodVarTransitionType);
    SetNeighborhoodVar(kNeighborhoodVarTransitionType, m_nOldTransitionType);
    int err = ReconSaveObject<Neighborhood>(this, (iResFile*)pFile, 'NGBH', 1, version);
    SetNeighborhoodVar(kNeighborhoodVarTransitionType, nCurrentTransitionType);

    if (!err)
    {
        ResetRelMatrixStats();
        err = ReconSavePtrVector<Neighbor>(fNeighbors, (iResFile*)pFile, 'NBRS', 1, version);
        LogRelMatrixStats();
    }

    for (FamilyImpl** i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        if ((*i)->GetHouseNumber() && (*i)->GetHouseNumber() == fHouseNum)
        {
            int objectsValue = sim->GetObjectsValue();
            float archValue = sim->GetArchValue();
            archValue *= gArchValueMultiplier;
            (*i)->SetHouseValue(objectsValue + (int)archValue + sim->GetLotValue());
        }

        GetFamilyFriendsCount(*i);
        (*i)->SaveFamily((iResFile*)pFile, version);
    }

    GetObjectFolder()->Save((iResFile*)pFile);
    GetObjectFolder()->SaveUserData((iResFile*)pFile);
    return err;
}

void Neighborhood::DoStream(ReconBuffer* r, int version)
{
    signed short tutorialState = fVars[kNeighborhoodVarTutorialStage];
    r->Recon16(fVars, kNeighborhoodVarCount);

    if (r->IsReading())
    {
        fVars[kNeighborhoodVarTutorialStage] = tutorialState;
        EGlobal* pGlobal = GetEORGlobals();
        if ((unsigned int)fVars[kNeighborhoodVarTutorialStage] > 1)
        {
            SetNeighborhoodVar(kNeighborhoodVarTutorialStage, 0);
        }

        if (pGlobal->Cheats.m_debugOverrideNghTutorialStage != ECheatVariables::kNoDebugOverride)
        {
            SetNeighborhoodVar(kNeighborhoodVarTutorialStage, pGlobal->Cheats.m_debugOverrideNghTutorialStage);
        }
        if (pGlobal->Cheats.m_debugOverrideNghTutorialHouse != ECheatVariables::kNoDebugOverride)
        {
            SetNeighborhoodVar(kNeighborhoodVarTutorialHouse, pGlobal->Cheats.m_debugOverrideNghTutorialHouse);
        }
    }

    r->ReconString(fNeighborhoodName);
    if (version >= 123)
    {
        r->Recon32((int*)&m_nEventFlags1, 1);
        r->Recon32((int*)&m_nEventFlags2, 1);
    }

    if (version >= 110)
    {
        m_goalUnlock.DoStream(r, version);
    }
    if (version >= 119)
    {
        PlanManager::GetInstance()->DoStream(r, version);
    }
    if (version >= 120)
    {
        LotManager::Instance()->DoStream(r, version);
    }

    if (version >= 126)
    {
        WeatherManager* pWeatherManager = GetWeatherManager();
        if (pWeatherManager)
        {
            pWeatherManager->DoStream(r, version);
        }
    }

    if (version >= 127)
    {
        m_LotHelper.DoStream(r, version);
    }
}

Neighbor* Neighborhood::FindNeighborByID(int id)
{
    if (id < 1 || id > fNeighbors.size())
    {
        return NULL;
    }

    Neighbor* n = fNeighbors[id - 1];
    E_ASSERT(n && n->GetID());
    return n;
}

Neighbor* Neighborhood::FindNeighborByGUID(int guid)
{
    Neighbor** i;
    if (!guid)
    {
        return NULL;
    }

    Neighbor* n = NULL;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        if (*i && (*i)->GetGUID() == guid && !n)
        {
            n = *i;
        }
    }

    return n;
}

Neighbor* Neighborhood::FindNeighborByType(const ObjSelector* sel)
{
    Neighbor** i;
    Neighbor* n = NULL;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        if (*i && (*i)->GetSelector() == sel && !n)
        {
            n = *i;
        }
    }
    return n;
}

Neighbor* Neighborhood::AddNewNeighbor(ObjSelector* sel)
{
    Neighbor** i;
    if (!sel)
    {
        return NULL;
    }

    int newID = 0;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        if (!*i)
        {
            newID = (i - fNeighbors.begin()) + 1;
        }
    }

    if (!newID)
    {
        fNeighbors.push_back(NULL);
        newID = fNeighbors.size();
    }

    Neighbor* n = new Neighbor(newID, sel);
    fNeighbors[newID - 1] = n;
    return n;
}

void Neighborhood::LoadPersistentData(cXPerson* person)
{
    Neighbor* n = FindNeighborByType(person->GetSelector());
    if (!n)
    {
        n = AddNewNeighbor(person->GetSelector());
        person->SetNeighborID(n->GetID());
        person->SetNeighbor(n);
        return;
    }

    person->SetNeighbor(n);
    person->SetNeighborID(n->GetID());

    int i;
    Family* neighborFamily = n->GetFamily();
    if (neighborFamily && neighborFamily->ShouldSerializeMotives())
    {
        Motives* pSrcMotives = n->GetMotives();
        Motives* pDestMotives = person->GetMotives();
        for (i = 0; i < kMotiveCount; i++)
        {
            if (i != kMotiveSleepState)
            {
                pDestMotives->Motive[i] = pSrcMotives->Motive[i];
                pDestMotives->oldMotive[i] = pSrcMotives->oldMotive[i];
            }
        }
    }
    else
    {
        for (i = 0; i < kMotiveCount; i++)
        {
            if (i != kMotiveSleepState)
            {
                person->SetMotive(i, 50.0f);
            }
        }
    }
}

void Neighborhood::RemoveNeighborRelationships(Neighbor* n)
{
    int id;
    Neighbor** i;
    id = n->GetID();
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        Neighbor* otherNeighbor = *i;
        if (otherNeighbor)
        {
            otherNeighbor->GetRelations().RemoveArray(id);
        }
    }

    n->RemoveAllRelationships();
}

void Neighborhood::RemoveNeighbor(Neighbor* n)
{
    int id = n->GetID();
    GlobalDispatch(kCommandRemovingNeighbor, id);
    E_ASSERT(id > 0 && id <= (int)fNeighbors.size());
    E_ASSERT(fNeighbors[id - 1] == n);
    fNeighbors[id - 1] = NULL;
    RemoveNeighborRelationships(n);
    delete n;
}

void Neighborhood::SavePersistentData(cXPerson* person)
{
    Neighbor* n = FindNeighborByID(person->GetNeighborID());
    if (!n)
    {
        return;
    }

    n->fPersonDataVersion = Neighbor::GetLatestPersDataVersion();
    Family* neighborFamily = n->GetFamily();

    if (neighborFamily && neighborFamily->ShouldSerializeMotives())
    {
        Motives* pSrcMotives = person->GetMotives();
        Motives* pDestMotives = n->GetMotives();
        for (int i = 0; i < kMotiveCount; i++)
        {
            pDestMotives->Motive[i] = pSrcMotives->Motive[i];
            pDestMotives->oldMotive[i] = pSrcMotives->oldMotive[i];
        }
    }
}

ObjSelector* Neighborhood::GetNeighborSelector(int id)
{
    Neighbor* n = FindNeighborByID(id);
    if (n)
    {
        return n->GetSelector();
    }
    return NULL;
}

signed short Neighborhood::GetNextNeighborID(short startID)
{
    while (startID < fNeighbors.size())
    {
        startID++;
        if (fNeighbors[startID - 1])
        {
            return startID;
        }
    }
    return 0;
}

signed short Neighborhood::GetNeighborData(short neighborID, short dataIndex, const short** ref)
{
    Neighbor* n = FindNeighborByID(neighborID);
    if (ref)
    {
        *ref = NULL;
    }

    if (!n)
    {
        return 0;
    }

    switch (dataIndex)
    {
        case kNeighborInfoPersonID:
        {
            cXPerson* p = NULL;
            int iNumPeople = GetObjectModule()->GetNumPeople();
            for (int i = 0; i < iNumPeople; i++)
            {
                cXPerson* t = GetObjectModule()->GetPeople(i);
                if (!t || t->GetSelector() != n->GetSelector())
                {
                    continue;
                }

                p = t;
                break;
            }

            return p ? p->GetID() : 0;
        }

        case kNeighborInfoInHouseFamily:
        {
            Family* f = GetHouse()->GetFamily();
            if (f == NULL)
            {
                return 0;
            }

            return f->TestMember(n->GetSelector()->GetGUID());
        }

        case kNeighborInfoAge:
            return n->GetNeighborPersonData(Neighbor::kNeighborDataAge);
        case kNeighborInfoUnknown3:
            return 0;
        case kNeighborInfoUnknown4:
            return 0;
        case kNeighborInfoFriendCount:
            return n->GetFriendCount();
        case kNeighborInfoUnknown10:
            return 0;

        case kNeighborInfoHouseNum:
        {
            for (FamilyImpl** i = fFamilies.begin(); i != fFamilies.end(); i++)
            {
                if ((*i)->TestMember(n->GetGUID()))
                {
                    return (*i)->GetHouseNumber();
                }
            }

            return 0;
        }

        case kNeighborInfoHasPhone:
        {
            int fnum = n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum);
            if (!fnum)
            {
                return 0;
            }

            Family* f = GetFamily(fnum);
            if (!f || !f->GetHouseNumber())
            {
                return 0;
            }

            return f->GetHasPhone() ? 1 : 0;
        }

        case kNeighborInfoHasBaby:
        {
            int fnum = n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum);
            if (!fnum)
            {
                return 0;
            }

            Family* f = GetFamily(fnum);
            if (!f || !f->GetHouseNumber())
            {
                return 0;
            }

            return f->GetHasBaby() ? 1 : 0;
        }

        case kNeighborInfoFamilyFriendCount:
            return n->GetFriendCount();
    }

    return 0;
}

Family* Neighborhood::GetFamily(int number)
{
    for (FamilyImpl** i = fFamilies.begin(); i != fFamilies.end(); ++i)
    {
        if ((*i)->GetNumber() == number)
        {
            return *i;
        }
    }
    return NULL;
}

Family* Neighborhood::GetFamilyInHouse(int houseNumber)
{
    FamilyImpl** i;
    for (i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        if ((*i)->GetHouseNumber() == houseNumber)
        {
            return *i;
        }
    }
    return NULL;
}

int Neighborhood::GetNumFamilies() { return fFamilies.size(); }

int Neighborhood::GetNextUnusedFamilyNum()
{
    int maxFamilies = NghResFile::GetNumModifiableFamilies() + 1;
    eastl::vector<int> familyUsed;
    familyUsed.resize(maxFamilies);
    memset(&familyUsed[0], 0, maxFamilies * sizeof(int));

    for (FamilyImpl** iter = fFamilies.begin(); iter != fFamilies.end(); iter++)
    {
        int nFamilyNum = (*iter)->GetNumber();
        if (nFamilyNum < maxFamilies && nFamilyNum >= 1)
        {
            familyUsed[nFamilyNum] = 1;
        }
    }

    for (int i = 1; i < maxFamilies; i++)
    {
        if (!familyUsed[i])
        {
            return i;
        }
    }

    return -1;
}

Family* Neighborhood::GetFamilyByIndex(int index) { return fFamilies[index]; }

Family* Neighborhood::MakeNewFreePlayFamily(int nFamilyNum)
{
    if (GetFamily(nFamilyNum))
    {
        return NULL;
    }
    return BaseMakeNewFamily(true, nFamilyNum);
}

Family* Neighborhood::BaseMakeNewFamily(bool bFreePlay, int number)
{
    int newNumber = number;
    if (number < 0)
    {
        int unusedNumber = 1;
        while (GetFamily(unusedNumber))
        {
            unusedNumber++;
        }

        newNumber = unusedNumber;
        if (newNumber > INT16_MAX)
        {
            return NULL;
        }
    }

    int highestOrder = 1;
    for (FamilyImpl** fi = fFamilies.begin(); fi != fFamilies.end(); fi++)
    {
        if ((*fi)->GetCreationOrder() >= highestOrder)
        {
            highestOrder = (*fi)->GetCreationOrder() + 1;
        }
    }

    FamilyImpl* pFamily = NULL;
    if (bFreePlay)
    {
        pFamily = new PlayerFamilyImpl(newNumber);
    }
    else
    {
        pFamily = new FamilyImpl(newNumber);
    }

    if (pFamily)
    {
        pFamily->ClearFamily();
        pFamily->SetCreationOrder(highestOrder);
        pFamily->SetFunds(gMoneyForNewFamily);
        fFamilies.push_back(pFamily);

        if (fFamilies.size() > 1)
        {
            eastl::sort(fFamilies.begin(), fFamilies.end(), SortFamilyByCreation);
        }
    }

    return pFamily;
}

int Neighborhood::RemoveFamily(Family* f)
{
    FamilyImpl** i;
    if (!f->GetNumber())
    {
        return -1;
    }
    if (f->GetHouseNumber())
    {
        return -1;
    }

    for (i = fFamilies.begin(); i != fFamilies.end(); i++)
    {
        if (*i == f)
        {
            fFamilies.erase(i);
            Family::DestroyInstance(f);
            return 0;
        }
    }

    return -1;
}

int Neighborhood::AddToFamily(Neighbor* n, Family* f)
{
    if (f->TestMember(n->GetGUID()))
    {
        return -1;
    }

    E_ASSERT(n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum) == 0);
    f->AddMember(n->GetGUID());
    UpdateInstanceVisitorTypes();

    const FamilyMember* fm = f->GetMemberByGUID(n->GetGUID());
    if (!fm)
    {
        return -1;
    }

    n->SetNeighborPersonData(Neighbor::kNeighborDataFamilyNum, f->GetNumber());
    n->SetNeighborPersonData(Neighbor::kNeighborDataHouseNum, 0);
    f->SetFriendCountDirty(true);
    return 0;
}

int Neighborhood::RemoveFromFamily(Neighbor* n, bool bSilent)
{
    int familyNumber = n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum);
    if (!familyNumber)
    {
        return -1;
    }

    FamilyImpl* f = (FamilyImpl*)GetFamily(familyNumber);
    if (!f)
    {
        return -1;
    }

    const FamilyMember* fm = f->GetMemberByGUID(n->GetGUID());
    if (!fm)
    {
        return -1;
    }

    n->SetNeighborPersonData(Neighbor::kNeighborDataFamilyNum, 0);
    f->RemoveMember(n->GetGUID());
    UpdateInstanceVisitorTypes();
    f->fFriendCountDirty = true;

    if (_gd.m_pH2DTarget)
    {
        if (bSilent)
        {
            _gd.m_pH2DTarget->RelationshipChangeOccured(0);
        }
        else
        {
            _gd.m_pH2DTarget->RelationshipChangeOccured(-1);
        }
    }

    return 0;
}

int Neighborhood::AddNewCharacter(Neighbor** outNewNeighbor, bool bIsPet)
{
    ObjSelector* newSel = GetObjectFolder()->CreateNewUserSelector(bIsPet);
    Neighbor* newNeighbor = AddNewNeighbor(newSel);
    if (!newNeighbor)
    {
        return -1;
    }

    newNeighbor->InitDefaultValues();
    *outNewNeighbor = newNeighbor;
    return 0;
}

int Neighborhood::DeleteCharacter(Neighbor* n)
{
    ObjSelector* sel;
    int guid;
    ObjectModule* om;
    cXObject* obj;
    FamilyImpl** f;

    if (!n->IsCharacter())
    {
        return -1;
    }

    sel = n->GetSelector();
    guid = sel->GetGUID();
    om = GetObjectModule();

    for (f = fFamilies.begin(); f != fFamilies.end(); f++)
    {
        if ((*f)->TestMember(guid))
        {
            return -1;
        }
    }

    while ((obj = om->GetObjectByGUID(guid)) != NULL)
    {
        int id = obj->GetID();
        obj->Kill();
        E_ASSERT(!om->GetObjectFromID(id));
    }

    ObjectFolder* of = GetObjectFolder();
    if (n->IsCharacter())
    {
        of->RemoveSelector(sel);
    }

    RemoveNeighbor(n);
    return 0;
}

int Neighborhood::CountCharacters()
{
    int count = 0;
    Neighbor** i;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        if (*i && (*i)->IsCharacter())
        {
            count++;
        }
    }
    return count;
}

int Neighborhood::GetFamilyFriendsCount(Family* family)
{
    FamilyImpl* f = (FamilyImpl*)family;
    if (f->fFriendCountDirty)
    {
        UpdateFamilyFriendsCount(f);
    }
    return f->fFriendCount;
}

int Neighborhood::GetFamilyNetWorth(Family* family)
{
    FamilyImpl* f = (FamilyImpl*)family;
    int funds = f->GetFunds();
    int houseValue = f->fHouseValue;

    if (fHouseNum && f->GetHouseNumber() == fHouseNum)
    {
        cSimulator* sim = GetSimulator();
        int objectsValue = sim->GetObjectsValue();
        float archValue = sim->GetArchValue();
        archValue *= gArchValueMultiplier;
        houseValue = objectsValue + (int)archValue + sim->GetLotValue();
        funds = sim->GetFunds();
    }

    return funds + houseValue;
}

SimCache& Neighborhood::GetSimCache() { return m_SimCache; }

int Neighborhood::GetTotalAspirationPoints() const
{
    int points = GetNeighborhoodVar(kNeighborhoodVarAspirationPointsLow);
    points += GetNeighborhoodVar(kNeighborhoodVarAspirationPointsHigh) * kAspirationPointsHighUnit;
    return points;
}

void Neighborhood::SetTotalAspirationPoints(int points)
{
    if (points > kMaxAspirationPoints)
    {
        points = kMaxAspirationPoints;
    }
    SetNeighborhoodVar(kNeighborhoodVarAspirationPointsLow, points % kAspirationPointsHighUnit);
    SetNeighborhoodVar(kNeighborhoodVarAspirationPointsHigh, points / kAspirationPointsHighUnit);
}

int Neighborhood::GetPlayer1AspirationPoints() const
{
    int points = GetNeighborhoodVar(kNeighborhoodVarUnknown14);
    points += GetNeighborhoodVar(kNeighborhoodVarUnknown15) * kAspirationPointsHighUnit;
    return points;
}

void Neighborhood::SetPlayer1AspirationPoints(int points)
{
    if (points > kMaxAspirationPoints)
    {
        points = kMaxAspirationPoints;
    }
    SetNeighborhoodVar(kNeighborhoodVarUnknown14, points % kAspirationPointsHighUnit);
    SetNeighborhoodVar(kNeighborhoodVarUnknown15, points / kAspirationPointsHighUnit);
}

int Neighborhood::GetPlayer2AspirationPoints() const
{
    int points = GetNeighborhoodVar(kNeighborhoodVarUnknown16);
    points += GetNeighborhoodVar(kNeighborhoodVarUnknown17) * kAspirationPointsHighUnit;
    return points;
}

void Neighborhood::SetPlayer2AspirationPoints(int points)
{
    if (points > kMaxAspirationPoints)
    {
        points = kMaxAspirationPoints;
    }
    SetNeighborhoodVar(kNeighborhoodVarUnknown16, points % kAspirationPointsHighUnit);
    SetNeighborhoodVar(kNeighborhoodVarUnknown17, points / kAspirationPointsHighUnit);
}

int Neighborhood::MoveIn(Family* f, int houseNum, bool bIsTransition)
{
    if (houseNum < 1 || houseNum > (int)NghResFile::GetNumHouses())
    {
        return -1;
    }

    f->SetHouseNumber(houseNum);
    f->SetJustMovedIn(bIsTransition);
    f->SetHasFinishedCaf(true);
    return 0;
}

void Neighborhood::UpdateFamilyFriendsCount(Family* f)
{
    int friendCnt = 0;
    Neighbor** i;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        Neighbor* n = *i;
        if (!n || f->TestMember(n->GetGUID()) || !n->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum))
        {
            continue;
        }

        for (int famCnt = 0; famCnt < f->CountMembers(); famCnt++)
        {
            const FamilyMember* fm = f->GetIndexedMember(famCnt);
            Neighbor* fn = FindNeighborByGUID(fm->GetGUID());
            if (!fn)
            {
                continue;
            }

            tRelationshipType relType = (tRelationshipType)fn->CalculateRelationshipLevel(n);
            if (Neighbor::RelCountsAsRel(relType, Rel_Friend))
            {
                friendCnt++;
                break;
            }
        }
    }

    f->SetFriendCount(friendCnt);
}

int Neighborhood::GetNumberOfPeopleOnIslands()
{
    int humanCnt = 0;
    Neighbor** i;
    for (i = fNeighbors.begin(); i != fNeighbors.end(); i++)
    {
        Neighbor* n = *i;
        if (!n || !n->IsCharacter())
        {
            continue;
        }

        Family* pFamily = n->GetFamily();
        int famNum = pFamily->GetNumber();
        if (famNum >= kFirstIslandFamily && famNum <= kLastIslandFamily)
        {
            humanCnt++;
        }
    }

    return humanCnt;
}

int Neighborhood::GetHousePrice(cSimulator* sim) const
{ return sim->GetLotValue() + sim->GetObjectsValue() + (int)(gArchValueMultiplier * sim->GetArchValue()); }

bool Neighborhood::GetFamilyInfo(Family* f, FamilyInfo* info, bool inNgh) const
{
    StackString2<256> str;
    f->GetName(&str);

    info->mName = StackString2<128>(str.c_str());
    info->mNetWorth = f->GetNetWorth();
    info->mFriendCount = 0;
    info->mLotNumber = f->GetHouseNumber();
    if (inNgh)
    {
        info->mFriendCount = f->GetFriendCount();
    }

    return true;
}

bool Neighborhood::GetFamilyInfo(int number, FamilyInfo* info)
{
    Family* f = GetFamily(number);
    if (f)
    {
        return GetFamilyInfo(f, info, true);
    }
    return false;
}

bool Neighborhood::GetHouseInfo(NghResFile* pFile, int houseNumber, HouseInfo* info)
{
    if (houseNumber < 1 || houseNumber > (int)NghResFile::GetNumHouses())
    {
        return false;
    }

    pFile->SetCurrentHouse(houseNumber);
    if (!GetHouseInfo(pFile, info))
    {
        return false;
    }

    Family* f = GetFamilyInHouse(houseNumber);
    if (f)
    {
        info->mOccupants = f->GetNumber();
        GetFamilyInfo(info->mOccupants, &info->mOccupantInfo);
    }
    else
    {
        info->mOccupants = -1;
    }

    info->mHouseNumber = houseNumber;
    return true;
}

bool Neighborhood::GetHouseInfo(NghResFile* pFile, HouseInfo* info)
{ return GetHouseFileInfo(pFile, &info->mPrice, (&info->mIsTutorial), (&info->mHasHouse), &info->mMoveInAllowed); }

bool Neighborhood::GetHouseFileInfo(NghResFile* inFile,
                                    int* price,
                                    bool* isTutorial,
                                    bool* hasHouse,
                                    bool* moveInAllowed)
{
    int version;
    cSimulator* sim = GetSimulator();
    int err = ReconLoadObject<cSimulator>(sim, (iResFile*)inFile, 'SIMI', kSimulatorResourceID, &version);
    if (err)
    {
        return false;
    }

    *hasHouse = sim->GetGlobal(cSimulator::kSimGlobalHasHouse) != 0;
    *isTutorial = sim->GetGlobal(cSimulator::kSimGlobalIsTutorial) != 0;
    *moveInAllowed = !*isTutorial && !sim->GetGlobal(cSimulator::kSimGlobalMoveInDisabled);
    *price = GetHousePrice(sim);
    return true;
}

bool Neighborhood::compareHouses(const int& h1, const int& h2)
{
    int originx;
    int originy;
    int p1x;
    int p1y;
    int p2x;
    int p2y;

    Neighborhood* n = GetNeighborhood();
    n->GetLotPosition(n->fHouseNum, &originx, &originy);
    n->GetLotPosition(h1, &p1x, &p1y);
    n->GetLotPosition(h2, &p2x, &p2y);

    return (p1x - originx) * (p1x - originx) + (p1y - originy) * (p1y - originy) <
           (p2x - originx) * (p2x - originx) + (p2y - originy) * (p2y - originy);
}

int Neighborhood::LoadHouse(NghResFile* pFile, int houseNum, Globs::TransitionType transitionType)
{
    cSimulator* simulator = GetSimulator();
    int err;
    E_ASSERT(pFile->AreHouseContentsLoaded(houseNum));
    FREE_VECTOR(int, fNeighborHouses);

    House* houseToLoad = GetHouse();
    ObjectModule* objmodule = GetObjectModule();
    houseToLoad->fFamily = GetFamily(0);
    pFile->SetCurrentHouse(houseNum);

    int houseVersion;
    signed short year = GameTime::GameStartYear;
    signed short month = GameTime::GameStartMonth;
    signed short day = GameTime::GameStartDay;
    signed short hour = GameTime::GameStartHour;
    signed short minute = GameTime::GameStartMinute;
    signed short second = GameTime::GameStartSecond;

    {
        Globs::TransitionType transitionType = _globals.GetTransitionType();
        switch (transitionType)
        {
            case Globs::kTTUninitialized:
            case Globs::kTTNewGame:
            case Globs::kTTSavedGame:
            case Globs::kTTDevMenu:
                break;
            case Globs::kTTViaMap:
            {
                GameTime t(GetNeighborhood()->GetLastTransitionSimulatorTime());
                t.GetTimeParts(year, month, day, hour, minute, second);
                break;
            }

            case Globs::kTTViaPortal:
            case Globs::kTTAutoTest:
            default:
                year = simulator->GetGlobal(cSimulator::kSimGlobalYear);
                month = simulator->GetGlobal(cSimulator::kSimGlobalMonth);
                day = simulator->GetGlobal(cSimulator::kSimGlobalDay);
                hour = simulator->GetGlobal(cSimulator::kSimGlobalHour);
                minute = simulator->GetGlobal(cSimulator::kSimGlobalMinute);
                second = simulator->GetGlobal(cSimulator::kSimGlobalSecond);
                break;
        }

        err = houseToLoad->LoadFile((iResFile*)pFile, &houseVersion);
        switch (transitionType)
        {
            case Globs::kTTUninitialized:
            case Globs::kTTSavedGame:
                break;
            case Globs::kTTNewGame:
            case Globs::kTTViaPortal:
            case Globs::kTTViaMap:
            case Globs::kTTDevMenu:
            case Globs::kTTAutoTest:
                simulator->SetGameTime(year, month, day, hour, minute, second);
                break;
        }
    }

    LotManager::Instance()->SetTimeSinceLastLotExit();
    ERShader::InitDayNightShaders(simulator->GetGlobal(cSimulator::kSimGlobalHour),
                                  simulator->GetGlobal(cSimulator::kSimGlobalMinute));

    if (!err)
    {
        fHouseNum = houseNum;
        Family* f = GetNeighborhood()->GetFamily(kPlayerFamilyNumber);
        if (!f)
        {
            f = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
        }

        if (!f || !houseNum)
        {
            f = GetFamily(0);
        }

        houseToLoad->fFamily = f;
        simulator->SetGlobal(cSimulator::kSimGlobalFamilyNum, kPlayerFamilyNumber);
        simulator->SetGlobal(cSimulator::kSimGlobalHouseNum, houseNum);

        if (!houseNum)
        {
            objmodule->KillAllObjects();
        }
        if (houseNum)
        {
            for (unsigned int i = 1; i < kNumLotPositions; i++)
            {
                if (i != houseNum)
                {
                    fNeighborHouses.push_back(i);
                }
            }

            if (fNeighborHouses.size() > 1)
            {
                eastl::sort(fNeighborHouses.begin(), fNeighborHouses.end(), compareHouses);
            }
        }

        objmodule->PostLoad((iResFile*)pFile, houseVersion, transitionType);
    restart:
        int iNumPeople = objmodule->GetNumPeople();
        for (int iter = 0; iter < iNumPeople; iter++)
        {
            cXPerson* p = objmodule->GetPeople(iter);
            if (!p->GetSelector()->FromUserObject())
            {
                continue;
            }

            bool isStray = !p->GetNeighbor()->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum) &&
                           p->GetNeighbor()->GetNeighborPersonData(Neighbor::kNeighborDataHouseNum) != fHouseNum;
            if (isStray)
            {
                objmodule->KillObject(p->GetID());
                goto restart;
            }
        }

        Family* playerFamily = GetFamily(_gd.GetSelectedFamily());
        int funds = 0;
        if (playerFamily)
        {
            funds = playerFamily->GetFunds();
            if (playerFamily->GetHouseNumber() != houseNum || playerFamily->GetJustMovedIn())
            {
                if (_gd.IsAuthorMode())
                {
                    playerFamily->CreateFamilyInLot();
                }
                playerFamily->SetJustMovedIn(false);
            }
        }

        simulator->SetFunds(funds);
        UpdateInstanceVisitorTypes();
        GlobalDispatch(kCommandHouseLoaded, 0);
    }

    return err;
}

int Neighborhood::SaveHouse(NghResFile* pFile)
{
    ObjectModule* pObjMod;
    unsigned int i;
    int err;
    Neighbor** n;

    if (!_gd.IsAuthorMode())
    {
        pObjMod = GetObjectModule();
        unsigned int numPpl = pObjMod->GetNumPeople();

        for (i = 0; i < numPpl; i++)
        {
            cXPerson* pPerson = pObjMod->GetPeople(i);
            pPerson->GetSAnimator()->ResetAwarenessManager();
        }
    }

    House* h = GetHouse();
    cSimulator* s = GetSimulator();
    int playerFunds = s->GetFunds();

    Family* playerFamily = GetFamily(_gd.GetSelectedFamily());
    if (playerFamily)
    {
        playerFamily->SetFunds(playerFunds);
    }

    pFile->FlushHouseData(pFile->GetCurrentHouse());
    err = h->SaveFile(pFile);

restart:
    for (n = fNeighbors.begin(); n != fNeighbors.end(); n++)
    {
        if (*n && (*n)->GetSelector()->FromUserObject() &&
            !(*n)->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum) &&
            !(*n)->GetNeighborPersonData(Neighbor::kNeighborDataHouseNum) && DeleteCharacter(*n) == 0)
        {
            goto restart;
        }
    }

    if (!err)
    {
        Save(pFile, GetSaveFileVersion());
    }

    return err;
}

int Neighborhood::GetHouseNumber() { return fHouseNum; }

void Neighborhood::GetLotPosition(int lot, int* x, int* y)
{
    if (lot < 1 || (unsigned int)lot >= kNumLotPositions)
    {
        *y = 0;
        *x = 0;
        return;
    }

    *x = fLotPos[lot].x;
    *y = fLotPos[lot].y;
}

void Neighborhood::UpdateInstanceVisitorTypes()
{
    House* house;
    int j;

    int iNumPeople = GetObjectModule()->GetNumPeople();
    house = GetHouse();

    for (j = 0; j < iNumPeople; j++)
    {
        cXPerson* p = GetObjectModule()->GetPeople(j);
        int visType = p->GetPersonData(cXPerson::kPersonDataPersonType);
        if (visType == cXPerson::kPersonTypeFamilyMember)
        {
            visType = cXPerson::kPersonTypeVisitor;
        }
        if (house->IsResident(p))
        {
            visType = cXPerson::kPersonTypeFamilyMember;
        }

        p->SetPersonData(cXPerson::kPersonDataPersonType, visType);
    }
}

bool Neighborhood::GetEventFlag(int flag)
{
    if (flag < kNumEventFlags1)
    {
        return m_nEventFlags1[flag];
    }
    if (flag < kNumEventFlags)
    {
        return m_nEventFlags2[flag - kNumEventFlags1];
    }
    return false;
}

void Neighborhood::SetEventFlag(int flag, bool b)
{
    if (flag < kNumEventFlags1)
    {
        m_nEventFlags1.setFlag(flag, b);
        return;
    }

    if (flag < kNumEventFlags)
    {
        // RETAIL BUG: writes the second word's flags into the first word (retail-bugs.md 32)
        m_nEventFlags1.setFlag(flag - kNumEventFlags1, b);
    }
}

NeighborhoodConstants::NeighborhoodConstants() : GlobalConstantsClient(kNeighborhoodConstantsID) {}
