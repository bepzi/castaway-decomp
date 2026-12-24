#include "target/game/simulator/core/objectmodule.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/slots.h"
#include <stdio.h>
#include <string.h>
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/simulator/core/portal.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/simulator/utility/bstring.h"
#include "target/game/espriterenderman.h"
#include "target/game/influencemap.h"
#include "target/game/e_simsdataman.h"

static const int kGlobalRoutingSlotsID = 100;

static const int kRelationshipUpdateTicks = 40;
static const int kMinSelectionSwitchTicks = 20;

static const int kErrorBufferSize = 256;

static const int kFirstObjectID = 1;
static const int kFirstClientObjectID = 1025;
static const int kFirstHighPileID = 16384;

static const int kIdleStatusMask = 0xFFFF;
static const int kSimFlagShift = 16;

static const bool kDumpObjectWorth = false;

ObjectModule::ObjectModule()
    : fInited(false)
    , fPersonRelationshipsChanged(false)
    , fFirst(NULL)
    , fLast(NULL)
    , fTutorialObject(NULL)
    , m_clearingWorld(false)
    , m_KillingAllObjects(false)
{ memset(highPile, 0, sizeof(highPile)); }

int ObjectModule::Save(iResFile* pFile)
{
    int version = GetSaveFileVersion();
    GetObjectFolder()->PrepareForModuleSave(pFile);

    int currentLot = _globals._pCurHouse->GetLotNum();
    GetNeighborhood()->ResetFlagsForLot(currentLot);

    for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
    {
        obj->PreSave();

        ObjSelector* pSel = obj->GetSelector();
        ObjDefinition* pDef = pSel->GetDefinition();
        if (!pDef->pResData)
        {
            continue;
        }

        eastl::vector<unsigned int, eastl::allocator> resList;
        resList.reserve(1);
        collectResInfoForSel(pSel, resList);
        unsigned int datasetID = resList[0];
        GetNeighborhood()->FlagDatasetForLot(datasetID, currentLot, true);
    }

    ResetRelMatrixStats();
    int err = ReconSaveObject(this, pFile, 'ObjM', 1, version);
    LogRelMatrixStats();

    StackString<64> dummy;
    pFile->Add(NULL, 'DUMP', 1, dummy, !kIsBigEndian);
    return err;
}

int ObjectModule::Load(iResFile* pFile)
{
    ObjectFolder* const pFolder = GetObjectFolder();
    pFolder->FreeUnusedData();
    pFolder->PrepareForModuleLoad(pFile);
    KillAllObjects();

    ResetRelMatrixStats();
    int version;
    int err = ReconLoadObject(this, pFile, 'ObjM', 1, &version);
    LogRelMatrixStats();

    memset(fObjectMap, 0, sizeof(fObjectMap));
    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        CTilePt objLoc = srch->GetCTilePt();
        unsigned int x = objLoc.GetX();
        unsigned int y = objLoc.GetY();
        if (x < kObjectMapSize && y < kObjectMapSize && srch->GetData(cXObject::kObjDataHierContainerID) == 0)
        {
            short parentID = srch->GetID();
            SetTileObjectID(objLoc, parentID);
        }
    }

    if (err == 0)
    {
        UpdateSimObjects();
        CheckIntegrity();
    }

    fPersonRelationshipsChanged = true;
    return err;
}

void ObjectModule::killDemolishedObjects(iResFile* pFile)
{
    Memory::HandleNode* handle = pFile->GetByID('DUMP', 1, NULL);
    eastl::vector<short, eastl::allocator> killList;
    if (Memory::HGetSize(handle))
    {
        int* const pGuid = (int*)Memory::HLock(handle);
        int iSize = Memory::HGetSize(handle) / (int)sizeof(int);
        int i;
        for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
        {
            int guid = obj->GetDef()->guid;
            for (i = 0; i < iSize; i++)
            {
                if (pGuid[i] == guid)
                {
                    killList.push_back(obj->GetID());
                }
            }
        }

        Memory::HUnlock(handle);
    }

    int iNumObjects = killList.size();
    for (int i = 0; i < iNumObjects; i++)
    {
        if (GetObjectFromID(killList[i]))
        {
            KillObject(killList[i]);
        }
    }
}

void ObjectModule::PostLoad(iResFile* pFile, int version, Globs::TransitionType transitionType)
{
    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        srch->PostLoad(version, transitionType);
    }

    killDemolishedObjects(pFile);
    KillQueueFlush();
}

void ObjectModule::SelectPlayerSims()
{
    cXPerson* sim = NULL;
    int neighborId = _gd.GetInitialSimSelection();
    if (neighborId)
    {
        Neighbor* neighbor = GetNeighborhood()->FindNeighborByID(neighborId);
        if (neighbor)
        {
            sim = GetObjectModule()->GetPersonByGUID(neighbor->GetGUID());
        }
    }

    _globals.SetSelectedPerson(sim);
}

void ObjectModule::DoReconObject(ReconBuffer* r, cXObject** obj)
{
    short objID;
    if (!r->IsReading())
    {
        objID = *obj ? (*obj)->GetID() : 0;
    }
    r->Recon16(&objID, 1);
    if (r->IsReading())
    {
        *obj = GetObjectFromID(objID);
    }
}

void ObjectModule::DoReconPerson(ReconBuffer* r, cXPerson** p)
{
    cXObject* obj = (cXObject*)*p;
    DoReconObject(r, &obj);
    if (r->IsReading())
    {
        if (obj)
        {
            *p = obj->GetPerson();
        }
        else
        {
            *p = NULL;
        }
    }
}

void ObjectModule::DoStream(ReconBuffer* r, int version)
{
    if (version >= 47)
    {
        bool compress = true;
        r->ReconBool(&compress);
        if (compress)
        {
            r->EnableCompression();
        }

        ObjSelector* placeHolder = GetObjectFolder()->GetPlaceholder();
        if (!r->IsReading())
        {
            for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
            {
                short id = obj->GetID();
                r->Recon16(&id, 1);
                ObjSelector* sel = obj->GetSelector();
                GetObjectFolder()->ReconSelector(&sel, r, true, version);
            }

            short zero = 0;
            r->Recon16(&zero, 1);
        }
        else
        {
            short id;
            r->Recon16(&id, 1);
            while (id != 0)
            {
                ObjSelector* sel;
                GetObjectFolder()->ReconSelector(&sel, r, true, version);
                if (sel && sel->GetDefinition()->type == kObjTypeMouseType)
                {
                    sel = GetObjectFolder()->GetSelectorByGUID(kGUID_placeholder);
                }

                cXObject* newObj = ConstructObject(sel, NULL);
                AddObject(newObj, id, true);
                r->Recon16(&id, 1);
            }
        }
        r->ReconMark();

        for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
        {
            ObjSelector* sel = obj->GetSelector();
            bool bIsPlaceHolder = sel == placeHolder || sel->GetDefinition()->guid == kGUID_placeholder;
            if (r->IsReading())
            {
                obj->Initialize();
                obj->ReconStream(r, version, bIsPlaceHolder);
                obj->SetMiscFlag(cXObject::kMF_Initialized, true);
            }
            else
            {
                obj->ReconStream(r, version, bIsPlaceHolder);
            }

            if (version >= 54)
            {
                r->ReconInt(&fIdleMap[obj->GetID() - 1], 1);
                if (version < 57)
                {
                    fIdleMap[obj->GetID() - 1] &= kIdleStatusMask;
                    fIdleMap[obj->GetID() - 1] |= kSF_Enabled << kSimFlagShift;
                }
            }

            if (r->IsReading())
            {
                r->ReadToNextMark();
            }
            r->ReconMark();
        }

        for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
        {
            GetEORGlobals()->AllocInstance(obj);
        }
    }

    DoReconObject(r, &fTutorialObject);
    if (version >= 52)
    {
        int disablerCount = fDisablers.size();
        r->ReconInt(&disablerCount, 1);
        fDisablers.resize(disablerCount);
        for (unsigned int i = 0; i < fDisablers.size(); i++)
        {
            DoReconObject(r, &fDisablers[i]);
        }

        if (version < 64)
        {
            BString tmp;
            r->ReconString(tmp);
        }
        else
        {
            r->ReconString(cXObject::sLastUserTypedName);
        }
    }

    for (cXObject* obj = fFirst; obj;)
    {
        ObjSelector* sel = obj->GetSelector();
        bool bIsPlaceHolder = sel->GetDefinition()->guid == kGUID_placeholder;
        if (bIsPlaceHolder)
        {
            KillObject(obj->GetID());
            obj = fFirst;
        }
        else
        {
            obj = obj->GetNext();
        }
    }

    PassiveInfluenceSystem* piSystem = GetSimulator()->GetPassiveInfluenceSystem();
    if (!piSystem)
    {
        return;
    }

    for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
    {
        if (obj->IsInWorld())
        {
            piSystem->MoveObjectInWorld(obj);
        }
    }
}

void ObjectModule::Init()
{
    if (fInited)
    {
        return;
    }

    fObjectTable.clear();
    memset(highPile, 0, sizeof(highPile));
    fIdleMap.clear();
    fInited = true;
    LoadGlobalRoutingSlots();
}

void ObjectModule::LoadGlobalRoutingSlots()
{
    fGlobalRoutingSlots.clear();
    SlotLoader sl(ObjectFolder::GetGlobNamespaceID());
    sl.Load(kGlobalRoutingSlotsID, NULL, &fGlobalRoutingSlots, NULL, NULL);
}

void ObjectModule::Destroy()
{
    cXObject** i;
    cXObject* o;
    if (!fInited)
    {
        return;
    }

    for (i = fObjectTable.begin(); i != fObjectTable.end(); ++i)
    {
        o = *i;
        if (o)
        {
            RemoveObject(o);
            delete o;
        }
    }

    for (int i = 0; i < kMaxHighPile; i++)
    {
        o = highPile[i];
        if (o)
        {
            RemoveObject(o);
            delete o;
        }
    }

    FREE_VECTOR(cXObject*, fObjectTable);
    memset(highPile, 0, sizeof(highPile));
    FREE_VECTOR(int, fIdleMap);
    fInited = false;
}

cXObject* ObjectModule::GetObjectByGUID(int inGUID)
{
    ObjSelector* sel = GetObjectFolder()->GetSelectorByGUID(inGUID);
    cXObject** i;
    cXObject** end = fObjectTable.end();
    for (i = fObjectTable.begin(); i != end; ++i)
    {
        if (!i)
        {
            break;
        }
        if (*i && (*i)->GetSelector() == sel)
        {
            return *i;
        }
    }

    for (int j = 0; j < kMaxHighPile; j++)
    {
        if (highPile[j] && highPile[j]->GetSelector() == sel)
        {
            return highPile[j];
        }
    }
    return NULL;
}

cXPerson* ObjectModule::GetPersonByGUID(int guid)
{
    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
    {
        if ((*i)->GetSelector()->GetGUID() == guid)
        {
            return *i;
        }
    }
    return NULL;
}

cXObject* ObjectModule::ConstructObject(ObjSelector* sel, cXMTObject* mtLead)
{
    const ObjDefinition* def = sel->GetDefinition();
    if (def->IsSingleTile())
    {
        switch (sel->GetDefinition()->type)
        {
            case kObjTypePortal:
            case kObjTypeMouseType:
                return NULL;
            case kObjTypeFood:
            case kObjTypeContainer:
            case kObjTypeFurniture:
            case kObjTypeStructure:
            case kObjTypeAnimal:
            case kObjTypeSimType:
                return new cXObject(sel, this);
            default:
                return new cXObject(sel, this);
            case kObjTypePerson:
                return new cXPerson(sel, this);
        }
    }

    switch (sel->GetDefinition()->type)
    {
        case kObjTypePortal:
            return new cXPortal(sel, mtLead, this);
        default:
            return new cXMTObject(sel, mtLead, this);
    }
}

signed short ObjectModule::MakeNewOutOfWorldObject(ObjSelector* objSel, short* pIDToUse)
{
    short idToUse = 0;
    short newID = 0;
    objSel->GetFile()->ValidFile();
    if (pIDToUse)
    {
        idToUse = *pIDToUse;
        pIDToUse++;
    }

    const ObjDefinition* header = objSel->GetDefinition();
    if (!header->IsSingleTile())
    {
        if (header->IsMasterObject())
        {
            bool failed = false;
            cXMTObject* leadObj = NULL;
            cXMTObject* newObj = NULL;
            ObjSelector* subSel = GetObjectFolder()->GetLeadSelector(objSel);
            int n = 0;
            for (; subSel; subSel = GetObjectFolder()->GetNthSubSelector(objSel, n++))
            {
                E_ASSERT(subSel->GetDefinition());
                if (leadObj != NULL && leadObj->GetSelector() == subSel)
                {
                    continue;
                }

                newObj = ConstructObject(subSel, leadObj)->GetMTObject();
                if (newObj == NULL || AddObject(newObj, idToUse) == 0)
                {
                    delete newObj;
                    failed = true;
                }
                else
                {
                    newObj->Initialize();
                    GetEORGlobals()->AllocInstance(newObj);
                    newObj->JustBorn();
                    if (leadObj == NULL)
                    {
                        leadObj = newObj;
                    }
                }

                static bool bAsserted = false;
                if (!bAsserted && pIDToUse != NULL && idToUse == 0)
                {
                    bAsserted = true;
                }

                if (idToUse != 0 && pIDToUse != NULL)
                {
                    idToUse = *pIDToUse;
                    pIDToUse++;
                }
            }

            if (failed || leadObj == NULL)
            {
                if (leadObj)
                {
                    KillOutOfWorldObject(leadObj->GetID(), false);
                }
            }
            else
            {
                newID = leadObj->GetID();
                leadObj->SetData(cXObject::kObjDataCurrentValue, header->price);
                newObj->Reset(true);

                for (newObj = leadObj; newObj; newObj = newObj->GetNextMultiTileObject())
                {
                    newObj->SetMiscFlag(cXObject::kMF_Initialized, true);
                    SetSimFlag(newObj->GetID(), kSF_Enabled, true);
                }
            }
        }
    }
    else
    {
        cXObject* newObj = ConstructObject(objSel, NULL);
        if (newObj == NULL)
        {
            return 0;
        }

        newID = AddObject(newObj, idToUse);
        if (newID != 0)
        {
            newObj->Initialize();
            GetEORGlobals()->AllocInstance(newObj);
            newObj->JustBorn();
            newObj->SetMiscFlag(cXObject::kMF_Initialized, true);
            newObj->Reset(true);
            newObj->SetData(cXObject::kObjDataCurrentValue, header->price);
            SetSimFlag(newObj->GetID(), kSF_Enabled, true);
        }
        else
        {
            delete newObj;
        }
    }

    if (newID != 0)
    {
        GlobalDispatch(kCommandObjectCreated, newID);
    }
    return newID;
}

void ObjectModule::KillOutOfWorldObject(short id, bool multiPart)
{
    cXObject* obj = GetObjectFromID(id);
    if (!obj)
    {
        return;
    }

    if (obj->GetDef()->hasAmbientSound != 0)
    {
        ISimInstance* pInstance = obj->GetISimInstance();
        TreeBranchManager::GetManager()->RemoveEdithObjectInstance(pInstance);
    }
    ClearAwarenessOfObject(obj);

    ObjDefinition* def = obj->GetDef();
    cXMTObject* mobj = obj->GetMTObject();
    if (!multiPart && mobj)
    {
        E_ASSERT(def->IsMasterObject());
        if (mobj->fLeadObject)
        {
            KillOutOfWorldObject(mobj->fLeadObject->GetID(), false);
            return;
        }

        cXMTObject* nextObj;
        for (nextObj = mobj; nextObj; nextObj = nextObj->GetNextMultiTileObject())
        {
            nextObj->SetMiscFlag(cXObject::kMF_Dead, true);
        }

        while (mobj)
        {
            nextObj = mobj->fMultiNext;
            KillOutOfWorldObject(mobj->GetID(), true);
            mobj = nextObj;
        }
        return;
    }

    GlobalDispatch(kCommandKillingObject, id);
    obj->SetMiscFlag(cXObject::kMF_Dead, true);

    if (obj == fTutorialObject)
    {
        SetTutorialObject(NULL);
    }

    if (obj == (cXObject*)GetSelectedPerson())
    {
        AdvanceSelectedPerson();
        if (obj == (cXObject*)GetSelectedPerson())
        {
            GetEORGlobals()->SetSelectedPerson(NULL);
        }
    }

    CleanupPeople(obj);
    obj->Cleanup(NULL);

    E_ASSERT(obj->IsInWorld());
    int n = obj->CountObjectSlots();
    for (int i = 0; i < n; i++)
    {
        short contID = obj->GetObjectSlot(i)->GetObjectID();
        if (contID != 0)
        {
            KillObject(contID);
        }
    }

    E_ASSERT(obj->GetContainer());
    obj->HierSever();
    RemoveObject(obj);

    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject() &&
        _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject() == obj)
    {
        _gd.m_pH2DTarget->m_pActionMenu->SetSelectedObject(NULL);
    }

    delete obj;

    if (_gd.m_pLiveMode && !_gd.m_pLiveMode->m_bSettingUp)
    {
        _gd.GetMemoryMeterWin()->PollMemoryLevels();
    }

    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        srch->GetRelMatrix().RemoveArray(id);
    }
    GlobalDispatch(kCommandObjectKilled, id);
}

void ObjectModule::KillObject(short id)
{
    cXObject* obj = GetObjectFromID(id);
    if (!obj)
    {
        return;
    }

    obj->SetBeingKilled(true);
    bool hasRoomImpact = obj->GetData(cXObject::kObjDataRoomImpact) != 0;
    short room = obj->GetRoom();

    if (obj->IsMultiTile())
    {
        cXMTObject* nextTile = obj->GetMTObject();
        nextTile = nextTile->GetFirstMultiTileObject();
        do
        {
            nextTile->SetBeingKilled(true);
            nextTile->ExtractContainedSims();
            nextTile = nextTile->GetNextMultiTileObject();
        } while (nextTile);
    }
    else
    {
        obj->ExtractContainedSims();
    }
    obj->Pickup();

    if (!m_clearingWorld && (obj->GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask) && _globals._pCurHouse)
    {
        _globals._pCurHouse->ReCalcHouse();
    }

    if (!IsKillingAllObjects() && _globals._pCurHouse)
    {
        int nObjectType = obj->GetType();
        if (nObjectType == kObjTypePortal || nObjectType == kObjTypeRoofs || nObjectType == kObjTypeStructure)
        {
            GetFixedWorld()->UpdateRoomStyles();
            ERLevel* pLevel = _globals._pCurHouse->GetRLevel();
            pLevel->UpdateWallPosts(obj);
        }
    }

    KillOutOfWorldObject(id, false);
    if (hasRoomImpact && !m_clearingWorld)
    {
        GlobalDispatch(kCommandRoomScoreChanged, room);
    }
}

void ObjectModule::KillQueueFlush()
{
    while (fKillQueue.size() != 0)
    {
        short killID = fKillQueue[0];
        fKillQueue.erase(fKillQueue.begin());

        cXObject* obj = GetObjectFromID(killID);
        if (!obj)
        {
            continue;
        }

        if (obj->IsMultiTile())
        {
            cXMTObject* mtObj = obj->GetMTObject();
            if (mtObj && mtObj->IsDynamic())
            {
                mtObj->RemoveFromDynamic();
            }
        }
        KillObject(killID);
    }
}

bool ObjectModule::PostSim(bool skipFlush)
{
    if (!skipFlush)
    {
        KillQueueFlush();
        if (fPersonRelationshipsChanged && GetSimulator()->GetTicks() % kRelationshipUpdateTicks == 0)
        {
            GetNeighborhood()->PostSim();
            fPersonRelationshipsChanged = false;
        }
    }

    cXPerson* selected = GetSelectedPerson();
    if (!selected)
    {
        AdvanceSelectedPerson();
    }
    return false;
}

void ObjectModule::DayChanged()
{
    for (cXObject* srch = GetFirst(); srch; srch = srch->GetNext())
    {
        srch->DayPassed();
    }
}

void ObjectModule::UpdateRooms(int inLevel)
{
    for (cXObject* obj = GetFirst(); obj; obj = obj->GetNext())
    {
        if (obj->GetLevel() == 0)
        {
            obj->SetLevel(1);
        }

        if (inLevel != 0 && obj->GetLevel() != inLevel)
        {
            continue;
        }

        obj->SetData(cXObject::kObjDataRoom, GetFixedWorld()->ResolveRoomID(obj->GetLocation(), obj->GetLevel()));
        if (obj->GetType() == kObjTypePerson)
        {
            cXPerson* p = obj->GetPerson();
            if (p)
            {
                p->UpdateCurrentRoom();
            }
        }
    }

    for (cXObject* obj = GetFirst(); obj; obj = obj->GetNext())
    {
        if (inLevel == 0 || obj->GetLevel() == inLevel)
        {
            obj->RunTree(kOEP_roomChanged, 0, NULL);
        }
    }
}

void ObjectModule::UpdateInteractionInfluences()
{
    InfluenceMap* influenceMap = GetFixedWorld()->GetInfluenceMap();
    influenceMap->RemoveAll();

    for (cXObject* obj = GetFirst(); obj; obj = obj->GetNext())
    {
        if (!obj->IsPerson())
        {
            influenceMap->AddObjectToMap(obj);
        }
    }
}

int ObjectModule::KillAllObjects()
{
    m_KillingAllObjects = true;
    if (cXObject::sCameraAnimPending)
    {
        _animman.DelRefAsync(cXObject::sCameraAnimPending, EResourceManager::ENABLE_CACHING);
        cXObject::sCameraAnimPending = 0;
    }

    for (cXObject* pObj = GetFirst(); pObj; pObj = pObj->GetNext())
    {
        pObj->RunTree(kOEP_lotShutdown, 0, NULL);
    }

    m_clearingWorld = true;
    while (GetFirst())
    {
        KillObject(GetFirst()->GetID());
    }
    m_clearingWorld = false;

    FREE_VECTOR(cXObject*, fObjectTable);
    memset(highPile, 0, sizeof(highPile));
    FREE_VECTOR(int, fIdleMap);

    if (_globals.m_pSpriteMan)
    {
        _globals.m_pSpriteMan->RemoveMarkedSprites();
    }

    PassiveInfluenceSystem* piSys = GetSimulator()->GetPassiveInfluenceSystem();
    if (piSys)
    {
        piSys->FlushSystem();
    }

    m_KillingAllObjects = false;
    return 0;
}

int ObjectModule::KillObjectsOutsideBounds(int minX, int minY, int maxX, int maxY)
{
    cXObject* cur_obj = fFirst;
    while (cur_obj)
    {
        CTilePt where = cur_obj->GetCTilePt();
        cXObject* next_obj = cur_obj->GetNext();
        if (where.mX != -1 || where.mY != -1)
        {
            bool outside = (where.mX < minX + 1 || where.mX >= maxX - 1 || where.mY < minY + 1 || where.mY >= maxY - 1);
            if (outside)
            {
                if (cur_obj->IsMultiTile())
                {
                    cXObject* leader = cur_obj->GetMTObject()->fLeadObject;
                    while (next_obj && next_obj->IsMultiTile() &&
                           (leader == next_obj || leader == next_obj->GetMTObject()->fLeadObject))
                    {
                        next_obj = next_obj->GetNext();
                    }
                }
                KillObject(cur_obj->GetID());
            }
        }
        cur_obj = next_obj;
    }
    return 0;
}

void ObjectModule::UpdateSimObjects()
{
    eastl::vector<cXObject*> simObjects;
    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        ObjDefinition* def = srch->GetDef();
        if (def->globalSimulationObject != 0)
        {
            simObjects.push_back(srch);
        }
    }

    ObjSelector* sel = NULL;
    while ((sel = GetObjectFolder()->GetNextSelector(sel)) != NULL)
    {
        if (sel->GetDefinition()->type != kObjTypeSimType)
        {
            continue;
        }

        const ObjDefinition* def = sel->GetDefinition();
    again:
        if (def->globalSimulationObject == 0)
        {
            continue;
        }

        short foundID = 0;
        for (cXObject** i = simObjects.begin(); i != simObjects.end(); ++i)
        {
            if ((*i)->GetSelector() != sel)
            {
                continue;
            }

            if (foundID != 0)
            {
                KillObject((*i)->GetID());
                simObjects.erase(i);
                goto again;
            }
            foundID = (*i)->GetID();
        }

        if (foundID == 0)
        {
            MakeNewOutOfWorldObject(sel, NULL);
        }
    }
}

void ObjectModule::AddToKillQueue(short id, bool cleanup)
{
    cXObject* obj = GetObjectFromID(id);
    if (!obj)
    {
        return;
    }

    if (obj->IsMultiTile())
    {
        cXMTObject* mtObj = obj->GetMTObject();
        if (!mtObj)
        {
            return;
        }

        if (!mtObj->IsDynamic())
        {
            cXMTObject* lead = mtObj->GetFirstMultiTileObject();
            obj = lead;
            id = obj->GetID();
        }
    }

    cXObject* rootSrch = obj;
    while (rootSrch->GetContainer())
    {
        rootSrch = rootSrch->GetContainer();
        for (int i = fKillQueue.size() - 1; i >= 0; i--)
        {
            if (fKillQueue[i] == rootSrch->GetID())
            {
                return;
            }
        }
    }

    for (int i = fKillQueue.size() - 1; i >= 0; i--)
    {
        if (fKillQueue[i] == id)
        {
            return;
        }
    }

    obj->Pickup();
    obj->SetMiscFlag(cXObject::kMF_KillNoCleanup, !cleanup);
    fKillQueue.push_back(id);
}

bool ObjectModule::IsFamilyMemberAwakeAndVisible()
{
    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
    {
        if (!(*i)->IsSleeping() && (*i)->IsInWorld() && !(*i)->IsPet() && (*i)->IsSelectableByPlayer())
        {
            return true;
        }
    }
    return false;
}

bool ObjectModule::DoCommand(short cmd, int info)
{
    switch (cmd)
    {
        case kCommandReloadGlobalRoutingSlots:
        {
            fGlobalRoutingSlots.clear();
            SlotLoader sl(ObjectFolder::GetGlobNamespaceID());
            sl.Load(kGlobalRoutingSlotsID, NULL, &fGlobalRoutingSlots, NULL, NULL);
            break;
        }
        case kCommandLotSizeChanged:
            UpdateSimObjects();
            break;
        case kCommandObjectLightingChanged:
        {
            cXObject* obj = GetObjectFromID(info);
            if (obj && obj->GetRoom() != Room::kInvalidRoomID)
            {
                GetRoomManager()->RoomLightingChanged(obj->GetRoom());
            }
            break;
        }
        case kCommandUpdateWallAdjacencies:
            UpdateWallAdjacencies();
            break;
        default:
            return false;
    }
    return true;
}

signed short ObjectModule::AddObject(cXObject* obj, short newID, bool eol)
{
    char errorBuffer[kErrorBufferSize];
    cXPerson* person;
    cXPortal* portal;

    if (newID == 0)
    {
        signed short iStart;
        switch (_pApp->GetGameState())
        {
            case GAME_STATE_CLIENT:
                iStart = kFirstClientObjectID;
                break;
            default:
                iStart = kFirstObjectID;
                break;
        }

        newID = iStart;
        while ((unsigned short)newID <= fObjectTable.size())
        {
            if (fObjectTable[newID - 1] == NULL)
            {
                break;
            }
            newID++;
        }
    }

    if (newID < kFirstObjectID)
    {
        return 0;
    }

    if (newID == kFirstHighPileID - 1 && newID < kFirstHighPileID + kMaxHighPile - 1)
    {
        newID += 1;
        // POTENTIAL RETAIL BUG: last slot may be taken
        for (; newID < kFirstHighPileID + kMaxHighPile - 1; newID++)
        {
            if (highPile[newID - kFirstHighPileID] == NULL)
            {
                break;
            }
        }
    }
    else
    {
        while (fObjectTable.size() < (unsigned short)newID)
        {
            fObjectTable.push_back((cXObject*)NULL);
            fIdleMap.push_back(0);
        }

        if (fObjectTable[newID - 1] != NULL)
        {
            E_ASSERT(fObjectTable[newID - 1]->GetID() == newID);

            Sprintf(errorBuffer, "overwriting object [id %d] %s with object %s.\n", newID,
                    fObjectTable[newID - 1]->GetSelector()->GetName(), obj->GetSelector()->GetName());
            errorBuffer[kErrorBufferSize - 1] = 0;
            return 0;
        }
    }

    if (obj->GetID() != 0)
    {
        E_ASSERT(obj->GetID());
    }

    if (newID >= kFirstHighPileID && newID < kFirstHighPileID + kMaxHighPile)
    {
        highPile[newID - kFirstHighPileID] = obj;
    }
    else
    {
        fObjectTable[newID - 1] = obj;
        fIdleMap[newID - 1] = kIdleStatusMask;
    }
    obj->SetID(newID);

    if (eol)
    {
        if (fLast == NULL)
        {
            fLast = obj;
            fFirst = obj;
        }
        else
        {
            fLast->SetNext(obj);
            fLast = obj;
        }

        E_ASSERT(obj->GetNext());
    }
    else
    {
        obj->SetNext(fFirst);
        fFirst = obj;
        if (fLast == NULL)
        {
            fLast = obj;
        }
    }

    person = obj->GetPerson();
    if (person)
    {
        fPeople.push_back(person);
    }
    portal = obj->GetPortal();
    if (portal && portal->GetTreeID(kOEP_portal) != 0)
    {
        fPortals.push_back(portal);
    }

    if (_gd.m_pLiveMode && !_gd.m_pLiveMode->m_bSettingUp)
    {
        _gd.GetMemoryMeterWin()->PollMemoryLevels();
    }
    return newID;
}

void ObjectModule::RemoveObject(cXObject* obj)
{
    short id = obj->GetID();
    if (fObjectTable[id - 1] != obj) // POTENTIAL RETAIL BUG: ignores highPile objects
    {
        return;
    }

    fObjectTable[id - 1] = NULL;

    cXObject* last = NULL;
    for (cXObject* i = fFirst; i; i = i->GetNext())
    {
        if (i == obj)
        {
            if (last)
            {
                last->SetNext(i->GetNext());
            }
            if (obj == fFirst)
            {
                fFirst = obj->GetNext();
            }
            if (obj == fLast)
            {
                fLast = last;
            }
            break;
        }

        last = i;
    }

    short* it = fKillQueue.begin();
    while (it != fKillQueue.end())
    {
        if (*it == id)
        {
            it = fKillQueue.erase(it);
        }
        else
        {
            ++it;
        }
    }

    cXPerson* person = obj->GetPerson();
    if (person)
    {
        for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
        {
            if (*i == person)
            {
                fPeople.erase(i);
                break;
            }
        }
    }

    cXPortal* portal = obj->GetPortal();
    if (portal)
    {
        for (cXPortal** i = fPortals.begin(); i != fPortals.end(); ++i)
        {
            if (*i == portal)
            {
                fPortals.erase(i);
                break;
            }
        }
    }

    bool found;
    do
    {
        found = false;
        for (cXObject** i = fDisablers.begin(); i != fDisablers.end(); ++i)
        {
            if (*i == obj)
            {
                EnableBuyAndBuild(obj);
                found = true;
                break;
            }
        }
    } while (found);
}

void ObjectModule::DisableBuyAndBuild(cXObject* disabler) { fDisablers.push_back(disabler); }

void ObjectModule::EnableBuyAndBuild(cXObject* enabler)
{
    for (cXObject** i = fDisablers.begin(); i != fDisablers.end(); ++i)
    {
        if (*i == enabler)
        {
            fDisablers.erase(i);
            break;
        }
    }
}

bool ObjectModule::CheckIntegrity()
{
    cFixedWorld* world = GetFixedWorld();
    int xSize = world->GetXSize();
    int ySize = world->GetYSize();

    bool checkTiles = false;
    if (checkTiles)
    {
        for (int y = 0; y < ySize; y++)
        {
            for (int x = 0; x < xSize; x++)
            {
                CTilePt loc(x, y, 1);
                short tileObjID = GetTileObjectID(loc);
                if (tileObjID != 0)
                {
                    E_ASSERT(GetObjectFromID(tileObjID)->GetCTilePt() == loc);
                }
            }
        }
    }

    for (cXObject* obj = fFirst; obj; obj = obj->GetNext())
    {
        CTilePt objLoc = obj->GetCTilePt();
        cXObject* root = obj;
        while (root->HierGetParent())
        {
            root = root->HierGetParent();
        }

        if (root != obj)
        {
            CTilePt rootLoc = root->GetCTilePt();
            E_ASSERT(rootLoc != objLoc);
        }
        else if (!world->OutOfBounds(objLoc))
        {
            short tileObjID = GetTileObjectID(objLoc);
            E_ASSERT(tileObjID == obj->GetID());
        }
    }
    return true;
}

void ObjectModule::ClearAwarenessOfObject(cXObject* objToBeCleared)
{
    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
    {
        cXPerson* pPerson = (*i)->GetPerson();
        if (pPerson)
        {
            pPerson->SetAwareOfObjectKilled(objToBeCleared);
        }
    }
}

void ObjectModule::CleanupPeople(cXObject* respect)
{
    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
    {
        if (*i != respect)
        {
            (*i)->Cleanup(respect);
        }
    }
}

void ObjectModule::BroadcastMessage(const char* message, int param)
{
    short stackVars[kNumNodeParams];
    stackVars[0] = param;
    stackVars[1] = 0;
    stackVars[2] = 0;
    stackVars[3] = 0;

    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        Behavior* b = srch->GetBehavior();
        short treeID = b->GetTreeIDByName(message);
        if (treeID)
        {
            srch->RunOneTickTree(b, 0, treeID, stackVars);
        }
    }
}

void ObjectModule::ShowSituationInfo(short personID)
{
    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        srch->RunTree("show situation info", personID, NULL);
    }
}

void ObjectModule::UpdateWallAdjacencies()
{
    for (cXObject* srch = fFirst; srch; srch = srch->GetNext())
    {
        if (srch->RequiresWallAdjacency())
        {
            srch->UpdateWallAdjacency();
        }
    }
}

void ObjectModule::InvalidateAllRoutes()
{
    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); ++i)
    {
        (*i)->InvalidateRoutes();
    }
    cXPortal::DirtyAllRoutes(this);
}

void ObjectModule::RelationshipAccessed(Neighbor* from, Neighbor* to, int, bool changed)
{
    if (changed)
    {
        GetNeighborhood()->RelationshipsChanged(from);
        GetNeighborhood()->RelationshipsChanged(to);
        fPersonRelationshipsChanged = true;
    }
}

void ObjectModule::OffsetObjectMap(const CTilePt& inOffset)
{
    short tempObjectMap[kObjectMapSize][kObjectMapSize];
    int x;
    for (int y = 0; y < kObjectMapSize; y++)
    {
        for (x = 0; x < kObjectMapSize; x++)
        {
            bool outOfRange;
            int copyX = x - inOffset.GetX();
            int copyY = y - inOffset.GetY();
            outOfRange = false;
            if (copyX < 0 || copyY < 0 || copyX >= kObjectMapSize || copyY >= kObjectMapSize)
            {
                outOfRange = true;
            }

            tempObjectMap[y][x] = outOfRange ? 0 : fObjectMap[copyY][copyX];
        }
    }

    memcpy(fObjectMap, tempObjectMap, sizeof(fObjectMap));
}

void ObjectModule::OffsetWorld(const CTilePt& inOffset)
{
    InvalidateAllRoutes();

    int minX = -inOffset.GetX();
    int minY = -inOffset.GetY();
    int maxX = GetFixedWorld()->GetXSize() - inOffset.GetX();
    int maxY = GetFixedWorld()->GetYSize() - inOffset.GetY();
    minX = minX < 0 ? 0 : minX;
    minY = minY < 0 ? 0 : minY;
    maxX = maxX > GetFixedWorld()->GetXSize() ? GetFixedWorld()->GetXSize() : maxX;
    maxY = maxY > GetFixedWorld()->GetYSize() ? GetFixedWorld()->GetYSize() : maxY;

    KillObjectsOutsideBounds(minX, minY, maxX, maxY);
    OffsetObjectMap(inOffset);

    cXObject* anObject = fFirst;
    while (anObject)
    {
        bool bInWorld = anObject->IsInWorld();
        if (anObject->IsMultiTile())
        {
            cXMTObject* mt_obj = anObject->GetMTObject();
            cXObject* leader = mt_obj->fLeadObject;
            cXObject* next_obj = mt_obj->GetNext();
            while (next_obj && next_obj->IsMultiTile() &&
                   (leader == next_obj || leader == (next_obj->GetMTObject())->fLeadObject))
            {
                next_obj = next_obj->GetNext();
            }

            while (anObject && anObject != next_obj)
            {
                FTilePt loc(anObject->GetLocation());
                loc += FTilePt(inOffset.GetX(), inOffset.GetY());
                if (bInWorld)
                {
                    if (GetFixedWorld()->OutOfBounds(CTilePt(loc, 0)))
                    {
                        KillObject(anObject->GetID());
                        break;
                    }

                    anObject->SetLocation(loc, anObject->GetLevel());
                }

                anObject = anObject->GetNext();
            }

            anObject = next_obj;
            continue;
        }

        FTilePt loc(anObject->GetLocation());
        loc += FTilePt(inOffset.GetX(), inOffset.GetY());
        cXObject* next = anObject->GetNext();
        if (bInWorld)
        {
            if (GetFixedWorld()->OutOfBounds(CTilePt(loc, 0)))
            {
                KillObject(anObject->GetID());
            }
            else
            {
                anObject->SetLocation(loc, anObject->GetLevel());
            }
        }
        anObject = next;
    }
}

bool ObjectModule::SetTutorialObject(cXObject* obj)
{
    if (fTutorialObject && obj)
    {
        return false;
    }
    if (fTutorialObject == obj)
    {
        return true;
    }

    fTutorialObject = obj;
    return true;
}

cXObject* ObjectModule::GetObjectByCategory(short category)
{
    for (cXObject* obj = GetFirst(); obj; obj = obj->GetNext())
    {
        if (obj->GetData(cXObject::kObjDataCategory) == category)
        {
            return obj;
        }
    }

    return NULL;
}

void ObjectModule::ComputeStats(int* familyObjectsValue,
                                int* lotObjectsValue,
                                bool* outHasPhone,
                                bool* outHasBaby,
                                bool* hasUserPlacedObjects)
{
    *familyObjectsValue = 0;
    *lotObjectsValue = 0;
    *outHasPhone = false;
    *outHasBaby = false;
    *hasUserPlacedObjects = false;

    FILE* objWorthFile = NULL;
    FILE* lotWorthFile = NULL;
    if (kDumpObjectWorth)
    {
        objWorthFile = fopen("./ObjWorth.txt", "w");
        lotWorthFile = fopen("./LotWorth.txt", "w");
        fprintf(objWorthFile, "Name\tID\tValue\n");
        fprintf(lotWorthFile, "Name\tID\tValue\n");
    }

    cXObject* next;
    for (cXObject* srch = GetFirst(); srch; srch = next)
    {
        next = srch->GetNext();
        switch (srch->GetData(cXObject::kObjDataCategory))
        {
            case kObjCategoryPhone:
                *outHasPhone = true;
                break;
            case kObjCategoryBaby:
                *outHasBaby = true;
                break;
        }

        if (srch->GetType() == kObjTypeSimType)
        {
            continue;
        }
        if (srch->IsMultiTile())
        {
            cXMTObject* mtSrch = srch->GetMTObject();
            if (mtSrch != NULL && mtSrch != mtSrch->GetFirstMultiTileObject())
            {
                continue;
            }
        }

        if (*hasUserPlacedObjects != true && srch->IsInWorld() && srch->IsFromCatalog() &&
            !(GetFixedWorld()->GetFlags(srch->GetCTilePt()) & kTileFlagNotEditable))
        {
            *hasUserPlacedObjects = true;
        }

        if (srch->IsDeletedByEvict())
        {
            *familyObjectsValue += srch->GetCurrentValue();
            if (kDumpObjectWorth)
            {
                fprintf(objWorthFile, "%s\t%d\t%d\n", srch->GetName(), srch->GetID(), srch->GetCurrentValue());
            }
        }
        else
        {
            switch (srch->GetBuildModeType())
            {
                case kBuildModeTypeNone:
                case kBuildModeTypeUnknown4:
                    break;
                default:
                    *lotObjectsValue += srch->GetCurrentValue();
                    if (kDumpObjectWorth)
                    {
                        fprintf(lotWorthFile, "%s\t%d\t%d\n", srch->GetName(), srch->GetID(), srch->GetCurrentValue());
                    }
                    break;
            }
        }
    }

    if (kDumpObjectWorth)
    {
        fclose(objWorthFile);
        fclose(lotWorthFile);
    }
}

bool ObjectModule::IsSelectionSwitchingAllowed()
{
    if (!GetNeighborhood())
    {
        return false;
    }
    if (_gd.IsAuthorMode())
    {
        return true;
    }
    if (!GetSimulator() || GetSimulator()->GetTicks() < kMinSelectionSwitchTicks)
    {
        return false;
    }
    return true;
}

bool ObjectModule::IsValidObject(const cXObject* object)
{
    for (cXObject* srch = GetFirst(); srch; srch = srch->GetNext())
    {
        if (srch == object)
        {
            return true;
        }
    }
    return false;
}

void ObjectModule::AdvanceSelectedPerson() { GetEORGlobals()->AdvanceSelectedPerson(); }

cXPerson* ObjectModule::GetSelectedPerson() { return GetEORGlobals()->GetSelectedPerson(); }

void ObjectModule::ClearIdleStatus(int id)
{
    cXObject* obj = GetObjectFromID(id);
    if (obj)
    {
        StackElem* objElem = obj->GetMainSimElem();
        if (objElem)
        {
            BehaviorNode node;
            bool nodeExists = objElem->fBehavior->GetNode(objElem->GetTreeID(), objElem->fNodeNum, &node);
            if (nodeExists && node.GetPrimCode() == kIdle)
            {
                short idleStatus = GetIdleStatus(id);
                if (idleStatus >= 0)
                {
                    objElem->GetParams()[0] = idleStatus;
                }
            }
        }
    }

    SetIdleStatus(id, kIdleStatusCleared);
}

void ObjectModule::SetSimFlag(int id, ObjectModule::SimFlag simFlag, bool on)
{
    int flag = simFlag << kSimFlagShift;
    fIdleMap[id - 1] &= ~flag;
    if (on)
    {
        fIdleMap[id - 1] |= flag;
    }
}

bool ObjectModule::GetSimFlag(int id, ObjectModule::SimFlag flag)
{ return (fIdleMap[id - 1] & (flag << kSimFlagShift)) != 0; }

int ObjectModule::GetIdleStatus(int id) { return (short)(fIdleMap[id - 1] & kIdleStatusMask); }

void ObjectModule::SetIdleStatus(int id, int ticks)
{
    fIdleMap[id - 1] &= ~kIdleStatusMask;
    fIdleMap[id - 1] |= (ticks & kIdleStatusMask);
}

cXObject* ObjectModule::GetObjectFromID(int id)
{
    if (id < kFirstObjectID || id > (int)fObjectTable.size())
    {
        return NULL;
    }
    return fObjectTable[id - 1];
}

signed short ObjectModule::GetTileObjectID(const CTilePt& in)
{
    int x = in.GetX();
    int y = in.GetY();
    if (x >= kObjectMapSize || y >= kObjectMapSize || x < 0 || y < 0)
    {
        return 0;
    }
    return fObjectMap[y][x];
}

void ObjectModule::SetTileObjectID(const CTilePt& in, short objID)
{
    unsigned int x = in.GetX();
    unsigned int y = in.GetY();
    if (x < kObjectMapSize && y < kObjectMapSize)
    {
        fObjectMap[y][x] = objID;
    }
}

cXPerson* ObjectModule::CreateNeighbor(Neighbor* n)
{
    ObjSelector* objSel = n->GetSelector();
    short newObjectID = MakeNewOutOfWorldObject(objSel, NULL);
    cXObject* newObj = GetObjectFromID(newObjectID);
    cXPerson* newPerson = newObj->GetPerson();
    return newPerson;
}

cXObject* ObjectModule::GetObject(int id)
{
    if (id >= kFirstHighPileID && id < kFirstHighPileID + kMaxHighPile)
    {
        return highPile[id - kFirstHighPileID];
    }
    return fObjectTable[id];
}

int ObjectModule::GetNumObjects()
{
    int iCount = 0;
    for (int i = 0; i < kMaxHighPile; i++)
    {
        if (highPile[i])
        {
            iCount++;
        }
    }
    return fObjectTable.size() + iCount;
}

cXPerson* ObjectModule::GetNextPerson(unsigned short personID)
{
    int size = fPeople.size();
    if (size == 0)
    {
        return NULL;
    }
    if (personID == 0)
    {
        return fPeople[0];
    }

    for (cXPerson** i = fPeople.begin(); i != fPeople.end(); i++)
    {
        if ((*i)->GetID() == personID)
        {
            i++;
            if (i == fPeople.end())
            {
                return NULL;
            }
            return *i;
        }
    }
    return NULL;
}
