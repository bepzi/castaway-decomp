#include "target/game/hoodmanager.h"
#include "common/base/core/e_debug.h"

#include "target/game/houserecon.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/familyimpl.h"
#include "target/game/simulator/core/playerfamilyimpl.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/igoalunlock.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/relmatrix.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/reconvector.h"

static const int kHouseNameLength = 16;

bool GuidIsOk(int guid)
{
    switch (guid)
    {
        case kGUID_portal_pedestrian:
        case kGUID_scenery_outerlot_06:
        case kGUID_scenery_outerlot_14:
        case kGUID_wants_check_trees:
        case kGUID_scenery_outerlot_10:
        case kGUID_scenery_outerlot_09:
        case kGUID_game_event_handler:
        case kGUID_roadblock:
        case kGUID_scenery_outerlot_15:
        case kGUID_mailbox:
        case kGUID_scenery_outerlot_05:
        case kGUID_generator_visit:
        case kGUID_scenery_outerlot_08:
        case kGUID_scenery_outerlot_01:
        case kGUID_trashcan_outdoor_bottomless:
        case kGUID_controller_party:
        case kGUID_scenery_outerlot_11:
        case kGUID_scenery_outerlot_07:
        case kGUID_scenery_outerlot_16:
        case kGUID_sniff_game_seeder_original:
        case kGUID_event_messenger:
        case kGUID_stereo_speakers_music_controller:
        case kGUID_scenery_outerlot_13:
        case kGUID_portal_green_arrow:
        case kGUID_animal_flies_controller:
        case kGUID_zz_move_a__tron:
        case kGUID_scenery_outerlot_04:
        case kGUID_generator_scenario_sp:
        case kGUID_object_instance_manager:
        case kGUID_scenery_outerlot_12:
        case kGUID_scenery_outerlot_03:
        case kGUID_npc_controller:
        case kGUID_scenery_outerlot_02:
            return false;
    }

    return true;
}

static bool DeleteSelectorOnEvict(int guid)
{
    switch (guid)
    {
        case kGUID_efx_fire:
            return true;
        default:
            return false;
    }
}

static void AddFamilyToPool(int iHouseSelection, int iAssets)
{
    Family* f = GetNeighborhood()->GetFamilyInHouse(iHouseSelection);
    if (!f)
    {
        return;
    }

    f->SetFunds(f->GetFunds() + iAssets);
    f->SetHouseNumber(0);
    f->SetHouseValue(0);
    GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
}

bool HoodManager::MoveInFamily(int iWhichHouse0, Family* f)
{
    if (!GetNeighborhood()->MoveIn(f, iWhichHouse0, true))
    {
        f->SetFunds(0);
        f->SaveFamily(GetNghResFile(), GetSaveFileVersion());
        f->SetJustMovedIn(true);
        UnmarkFamilyForDeletion(iWhichHouse0, f);
        return true;
    }

    return false;
}

void HoodManager::UnmarkFamilyForDeletion(int iWhichHouse0, Family* f)
{
    GetNghResFile()->LoadHouseContents(iWhichHouse0, NULL, false);
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);
    HouseRecon* recon = new HouseRecon();
    recon->LoadHouseData(GetNghResFile());
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);

    for (int i = 0; i < recon->m_iNumSelectors; i++)
    {
        if (recon->m_selectors[i].pObjSel && recon->m_selectors[i].pObjSel->GetDefinition() &&
            recon->m_selectors[i].bDiscard && f->TestMember(recon->m_selectors[i].pObjSel->GetDefinition()->guid))
        {
            recon->m_selectors[i].bDiscard = false;
        }
    }

    int version;
    ReconLoadObject(GetSimulator(), GetNghResFile(), 'SIMI', kSimulatorResourceID, &version);
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalHasHouse, 1);
    ReconSaveObject(GetSimulator(), GetNghResFile(), 'SIMI', kSimulatorResourceID, version);

    recon->SaveHouseData(GetNghResFile(), GetSaveFileVersion());
    GetNghResFile()->SaveHouseContents(iWhichHouse0, NULL);
    GetNghResFile()->FlushHouseContents(iWhichHouse0);
    delete recon;
}

int HoodManager::FindAffordableHouse(Family* f)
{
    Neighborhood* neighborhood = GetNeighborhood();
    int funds = f->GetFunds();
    for (int i = 0; i < neighborhood->GetNumNeighborHouses(); i++)
    {
        int houseNum = neighborhood->GetNeighborHouseByIndex(i);
        HouseInfo HInfo;
        neighborhood->SetHouseNum(houseNum);
        neighborhood->GetHouseInfo(GetNghResFile(), houseNum, &HInfo);
        if (HInfo.mMoveInAllowed && HInfo.mPrice <= funds)
        {
            return houseNum;
        }
    }

    return -1;
}

void HoodManager::EvictFamily(int iWhichHouse0, bool bRefundMoney)
{
    GetNghResFile()->LoadHouseContents(iWhichHouse0, NULL, false);
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);
    HouseRecon* recon = new HouseRecon();
    recon->LoadHouseData(GetNghResFile());
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);

    int iAssets = 0;
    if (bRefundMoney)
    {
        HouseInfo HInfo;
        Neighborhood* neighborhood = GetNeighborhood();
        neighborhood->SetHouseNum(iWhichHouse0);
        neighborhood->GetHouseInfo(GetNghResFile(), iWhichHouse0, &HInfo);
        iAssets = HInfo.mPrice;
    }

    for (int i = 0; i < recon->m_iNumSelectors; i++)
    {
        if (!recon->m_selectors[i].pObjSel || !recon->m_selectors[i].pObjSel->GetDefinition())
        {
            continue;
        }

        switch (recon->m_selectors[i].pObjSel->GetDefinition()->type)
        {
            case kObjTypeFurniture:
                if (DeleteSelectorOnEvict(recon->m_selectors[i].pObjSel->GetDefinition()->guid))
                {
                    recon->m_selectors[i].bDiscard = true;
                }
                break;
            case kObjTypePerson:
            case kObjTypeUnused34:
                if (GuidIsOk(recon->m_selectors[i].pObjSel->GetDefinition()->guid))
                {
                    recon->m_selectors[i].bDiscard = true;
                }
                break;
        }
    }

    recon->SaveHouseData(GetNghResFile(), GetSaveFileVersion());
    GetNghResFile()->SaveHouseContents(iWhichHouse0, NULL);
    GetNghResFile()->FlushHouseContents(iWhichHouse0);
    AddFamilyToPool(iWhichHouse0, iAssets);
    delete recon;
}

int HoodManager::GetObjectsValueOnEvict(int iWhichHouse0)
{
    GetNghResFile()->LoadHouseContents(iWhichHouse0, NULL, false);
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);
    HouseRecon* recon = new HouseRecon();
    recon->LoadHouseData(GetNghResFile());
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);

    int value = 0;
    for (int i = 0; i < recon->m_iNumSelectors; i++)
    {
        ObjSelector* sel = recon->m_selectors[i].pObjSel;
        if (ShouldObjectBeDeletedOnEvict(sel))
        {
            value += sel->GetDefinition()->price;
        }
    }

    delete recon;
    return value;
}

void HoodManager::BulldozeHouse(int iWhichHouse0)
{
    GetNghResFile()->LoadHouseContents(iWhichHouse0, NULL, false);
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);
    HouseRecon* recon = new HouseRecon();
    recon->LoadHouseData(GetNghResFile());
    GetNghResFile()->SetCurrentHouse(iWhichHouse0);

    for (int i = 0; i < recon->m_iNumSelectors; i++)
    {
        if (!recon->m_selectors[i].pObjSel || !recon->m_selectors[i].pObjSel->GetDefinition())
        {
            continue;
        }

        switch (recon->m_selectors[i].pObjSel->GetDefinition()->type)
        {
            case kObjTypeUnknown:
            case kObjTypeFood:
            case kObjTypePerson:
            case kObjTypeContainer:
            case kObjTypeFurniture:
            case kObjTypeStructure:
            case kObjTypeAnimal:
            case kObjTypePortal:
            case kObjTypeMouseType:
            case kObjTypeTransition:
            case kObjTypeUnused34:
                if (GuidIsOk(recon->m_selectors[i].pObjSel->GetDefinition()->guid))
                {
                    recon->m_selectors[i].bDiscard = true;
                }
                break;
        }
    }

    TileWalls noWalls;
    cFixedWorld* pWorld = GetFixedWorld();
    int version;
    ReconLoadObject(GetSimulator(), GetNghResFile(), 'SIMI', kSimulatorResourceID, &version);
    GetFixedWorld()->Load(GetNghResFile(), version);

    for (int level = 1; level <= 1; level++)
    {
        for (int y = 1; y < pWorld->GetYSize() - 1; y++)
        {
            for (int x = 1; x < pWorld->GetXSize() - 1; x++)
            {
                CTilePt pt(x, y, level);
                if (!(pWorld->GetFlags(pt) & kTileFlagNotEditable))
                {
                    pWorld->SetFloor(pt, kNoFloor);
                    pWorld->SetWall(pt, noWalls);
                }
            }
        }
    }

    GetSimulator()->SetObjectsValue(0);
    GetSimulator()->SetArchValue(0);
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalHasHouse, 0);
    ReconSaveObject(GetSimulator(), GetNghResFile(), 'SIMI', kSimulatorResourceID, version);
    pWorld->Save(GetNghResFile(), GetSaveFileVersion());

    recon->SaveHouseData(GetNghResFile(), GetSaveFileVersion());
    GetNghResFile()->SaveHouseContents(iWhichHouse0, NULL);
    GetNghResFile()->FlushHouseContents(iWhichHouse0);
    delete recon;
}

bool HoodManager::ShouldObjectBeDeletedOnEvict(ObjSelector* sel)
{
    if (!sel || !sel->GetDefinition())
    {
        return false;
    }

    switch (sel->GetDefinition()->type)
    {
        case kObjTypeFood:
        case kObjTypePerson:
        case kObjTypeContainer:
        case kObjTypeFurniture:
        case kObjTypeStructure:
        case kObjTypeAnimal:
        case kObjTypeMouseType:
        case kObjTypeTransition:
        case kObjTypeUnused34:
            if (GuidIsOk(sel->GetDefinition()->guid))
            {
                return true;
            }
            break;
    }

    return false;
}

bool HoodManager::ResetToPristine()
{
    int err = 0;
    int i;
    int version = Globs::iSaveFileVersion;
    NghResFile* pFile = GetNghResFile();
    cXObject* pObj;
    ObjectModule* pOM = GetObjectModule();

    while ((pObj = pOM->GetObjectByGUID(kGUID_newspaper)) != NULL)
    {
        pOM->KillObject(pObj->GetID());
    }

    bool bIsFreeplayLot = Neighborhood::IsFreeplayLot(GetNeighborhood()->GetHouseNumber());

    cXObject* pNextObj;
    for (pObj = pOM->GetFirst(); pObj; pObj = pNextObj)
    {
        pNextObj = pObj->GetNext();
        short category = pObj->GetData(cXObject::kObjDataCategory);
        if (category == kObjCategoryScenario || category == kObjCategoryScenarioVisitor)
        {
            pOM->KillObject(pObj->GetID());
        }
        else if (pObj->GetSelector()->GetGUID() == kGUID_event_messenger)
        {
            pOM->KillObject(pObj->GetID());
        }
        else
        {
            short oldGraphicState = pObj->GetData(cXObject::kObjDataGraphic);
            pObj->GetData(cXObject::kObjDataCurrentValue);
            short nNewPrice = pObj->GetSelector()->GetMasterSelector()->GetDefinition()->depreciationLimit;
            pObj->SetData(cXObject::kObjDataCurrentValue, nNewPrice);
            pObj->ClearAttributes();
            pObj->Reset(false);
            pObj->SetData(cXObject::kObjDataGraphic, oldGraphicState);

            if (bIsFreeplayLot)
            {
                pObj->SetWasPlacedByPlayer(true);
            }
        }
    }

    for (pObj = pOM->GetFirst(); pObj; pObj = pObj->GetNext())
    {
        pObj->UpdateChairFacing();
    }

    if ((pObj = pOM->GetFirst()) != NULL)
    {
        GetHouse()->ComputeAndStoreLotData();
        if (!bIsFreeplayLot)
        {
            GetSimulator()->SetFunds(0);
        }

        GetObjectModule()->BroadcastMessage("msg:show special", 0);
        GetNeighborhood()->SaveHouse(pFile);
    }

    GetNeighborhood()->GetGoalAndUnlockData()->ClearGoalsAndUnlocks();
    int famCnt = pFile->Count('FAMI');
    for (i = 0; i < famCnt; i++)
    {
        Memory::HandleNode* h = pFile->GetByIndex('FAMI', i + 1, NULL);
        if (!h)
        {
            continue;
        }

        short famNum = -1;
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
            f = new FamilyImpl(-1);
        }

        f->LoadFamily(pFile, famNum);

        if (bIsPlayerFamily)
        {
            int nextMemberCount = 0;
            FamilyMember* member = f->GetIndexedMember(0);
            while (member)
            {
                nextMemberCount++;
                member = f->GetIndexedMember(nextMemberCount);
            }

            int houseNum = 0;
            int funds = 0;
            int petPoints = 0;
            int houseValue = 0;
            if (f->GetNumber() >= 1 && f->GetNumber() <= (int)pFile->GetNumModifiableFamilies())
            {
                houseNum = f->GetHouseNumber();
                funds = f->GetFunds();
                petPoints = f->GetPetPoints();
                houseValue = f->GetHouseValue();
            }

            f->ClearFamily();
            f->SetHouseNumber(houseNum);
            f->SetFunds(funds);
            f->SetPetPoints(petPoints);
            f->SetHouseValue(houseValue);
        }

        if (famNum < 1 || famNum > (int)pFile->GetNumModifiableFamilies())
        {
            char szHouseName[kHouseNameLength];
            int nHouseNumber = f->GetHouseNumber();
            Sprintf(szHouseName, "#house%02d", nHouseNumber);

            unsigned short wideHouseName[kHouseNameLength];
            StackString2<kHouseNameLength> sFinalHouseName;
            CopyCharStrToWString(szHouseName, wideHouseName, kHouseNameLength);
            sFinalHouseName.copy(wideHouseName);
            f->SetName(&sFinalHouseName);
        }

        bool succeeded = f->SaveFamily(pFile, version);
        // POTENTIAL RETAIL BUG: keeps only the last result
        err = succeeded ? 0 : -1;
        delete f;
    }

    if (err)
    {
        return false;
    }
    if (!ResetNeighbors())
    {
        return false;
    }

    int nCharCount = pFile->Count('User');
    for (int nChar = 1; nChar <= nCharCount; nChar++)
    {
        UserDataSaveLoad userData;
        Memory::HandleNode* handle = pFile->GetByIndex('User', nChar, NULL);
        if (!handle)
        {
            continue;
        }

        ReconLoadObject(&userData, handle, 'User', NULL);
    }

    return true;
}

static const float kResetMotiveValue = 20.0f;

bool HoodManager::ResetNeighbors()
{
    int version = Globs::iSaveFileVersion;
    NghResFile* pFile = GetNghResFile();
    NeighborList fNeighbors;

    int err = ReconLoadPtrVector(fNeighbors, pFile, 'NBRS', 1, NULL);
    if (err == 0)
    {
        for (Neighbor** n = fNeighbors.begin(); n != fNeighbors.end(); n++)
        {
            Neighbor* pNeighbor = *n;
            if (!pNeighbor)
            {
                continue;
            }

            Motives* pMot = pNeighbor->GetMotives();
            for (int i = 0; i < kMotiveCount; i++)
            {
                switch (i)
                {
                    case kMotiveEnergy:
                    case kMotiveComfort:
                    case kMotiveHunger:
                    case kMotiveHygiene:
                    case kMotiveBladder:
                    case kMotiveScratch:
                    case kMotiveChew:
                    case kMotiveRoom:
                    case kMotiveSocial:
                    case kMotiveFun:
                        pMot->Motive[i] = pMot->oldMotive[i] = kResetMotiveValue;
                        break;
                    case kMotiveSleepState:
                        pMot->Motive[i] = pMot->oldMotive[i] = 0.0f;
                        break;
                    default:
                        pMot->Motive[i] = pMot->oldMotive[i] = 0.0f;
                        break;
                }
            }
        }

        err = ReconSavePtrVector(fNeighbors, pFile, 'NBRS', 1, version);
    }

    fNeighbors.DeleteAll();
    if (err)
    {
        return false;
    }
    return true;
}

bool HoodManager::GetMatrix(Neighbor* n1, Neighbor* n2, RelMatrix** matrix, int* key)
{
    *matrix = &n1->GetRelations();
    *key = n2->GetID();
    return true;
}

class RelationsCmp
{
public:
    RelationsCmp(int player) : m_player(player) {}
    ~RelationsCmp() {}
    bool operator()(Neighbor* n1, Neighbor* n2) const;

    int m_player;
};

bool RelationsCmp::operator()(Neighbor* n1, Neighbor* n2) const
{
    if (!n1 || !n2)
    {
        return true;
    }

    bool inFamily1 = false;
    bool inFamily2 = false;
    bool isAPlayer1 = false;
    bool isAPlayer2 = false;

    if (n1->GetFamily())
    {
        isAPlayer1 = n1->GetFamily()->GetNumber() == _gd.GetSelectedFamily();
    }
    if (n2->GetFamily())
    {
        isAPlayer2 = n2->GetFamily()->GetNumber() == _gd.GetSelectedFamily();
    }

    cXPerson* p1 = GetObjectModule()->GetPersonByGUID(n1->GetGUID());
    cXPerson* p2 = GetObjectModule()->GetPersonByGUID(n2->GetGUID());
    E_ASSERT(p1);
    E_ASSERT(p2);

    if (isAPlayer1)
    {
        inFamily1 = true;
    }
    if (isAPlayer2)
    {
        inFamily2 = true;
    }

    if (inFamily1 && !inFamily2)
    {
        return true;
    }
    if (inFamily2 && !inFamily1)
    {
        return false;
    }

    bool inst1 = GetObjectModule()->GetPersonByGUID(n1->GetGUID()) != NULL;
    bool inst2 = GetObjectModule()->GetPersonByGUID(n2->GetGUID()) != NULL;
    if (inst1 && !inst2)
    {
        return true;
    }
    if (inst2 && !inst1)
    {
        return false;
    }

    Neighborhood& hood = *GetNeighborhood();
    int guid = _globals._pSelectedSim->GetDef()->guid;
    Neighbor* nSelf = hood.FindNeighborByGUID(guid);
    int relValue1;
    int relValue2;
    if (!nSelf->GetRelationship(n1, relValue1))
    {
        relValue1 = 0;
    }
    if (!nSelf->GetRelationship(n2, relValue2))
    {
        relValue2 = 0;
    }

    if (relValue1 > relValue2)
    {
        return true;
    }
    if (relValue1 < relValue2)
    {
        return false;
    }
    return n1 < n2;
}

void HoodManager::GetRelatedPeople(int player, cXPerson* pSelf, void* pPeople)
{
    eastl::vector<Neighbor*, eastl::allocator>& people = *(eastl::vector<Neighbor*, eastl::allocator>*)pPeople;
    people.clear();

    Neighborhood& hood = *GetNeighborhood();
    Neighbor* theNeighbor = hood.FindNeighborByGUID(((cXObject*)pSelf)->GetDef()->guid);

    short neighborID = 0;
    while ((neighborID = hood.GetNextNeighborID(neighborID)) != 0)
    {
        Neighbor* n = hood.FindNeighborByID(neighborID);
        if (n && n != theNeighbor)
        {
            E_ASSERT(n->GetSelector()->GetGUID());
            RelMatrix* matrix;
            int key;
            if (GetMatrix(theNeighbor, n, &matrix, &key) && matrix->GetArraySize(key) > 0)
            {
                people.push_back(n);
            }
        }
    }

    if (people.size() > 1)
    {
        RelationsCmp cmp(player);
        eastl::sort(people.begin(), people.end(), cmp);
    }
}
