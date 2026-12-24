#include "target/game/ui/targets/hutio.h"
#include "common/base/core/e_nodelist.h"
#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include "common/engine/resource/e_rbinary.h"
#include "common/engine/manager/e_binaryman.h"
#include "target/game/iobject.h"
#include "target/game/memorymeterwin.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/mtobject.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/iobjectman.h"
#include "target/game/isiminstance.h"
#include "target/game/eorhouse.h"
#include "target/game/interactor/interactorutils.h"
#include "target/game/simulator/utility/swizzle.h"

bool HUTIO::ReadHutRecipe(HutRecipe* pHutRecipe, unsigned int hutFileResId)
{
    ERBinary* pBinaryHutData = _binaryman.AddRef(hutFileResId, NULL, 0);
    if (!pBinaryHutData)
    {
        return false;
    }

    int* pData = (int*)pBinaryHutData->GetData();
    int dataSize = pBinaryHutData->GetDataSize();
    int* pDataEnd = pData + dataSize / sizeof(int);
    int* pD = pData;

    TNodeList<HRFloorRecord*> floorList(true);
    TNodeList<HRWallRecord*> wallList(true);
    TNodeList<HRObjectRecord*> objectList(true);
    TNodeList<HRObjectFloorRecord*> objectFloorList(true);

    do
    {
        int record = *pD;
        if (kIsBigEndian)
        {
            Swizzle4(&record);
        }
        int record_marker = record >> 24;
        int record_size = record & 0xff;
        CTilePt cTilePt;

        switch (record_marker)
        {
            case 'd':
            case 'g':
            case 'h':
            case 'o':
            case 'r':
            case 's':
            case 'w':
            {
                int x = pD[1];
                int y = pD[2];
                int rot = pD[3];
                int guid = pD[4];
                if (kIsBigEndian)
                {
                    Swizzle4(&x);
                    Swizzle4(&y);
                    Swizzle4(&rot);
                    Swizzle4(&guid);
                }
                cTilePt = CTilePt(y, x, 1);
                objectList.AddTail(new HRObjectRecord(cTilePt, rot, guid));
                break;
            }

            case 'f':
            {
                int x = pD[1];
                int y = pD[2];
                if (kIsBigEndian)
                {
                    Swizzle4(&x);
                    Swizzle4(&y);
                }
                cTilePt = CTilePt(y, x, 1);
                objectFloorList.AddTail(new HRObjectFloorRecord(cTilePt));
                break;
            }
        }

        pD += record_size + 1;
    } while (pD < pDataEnd);

    _binaryman.DelRef(hutFileResId, EResourceManager::ENABLE_CACHING);
    eastl::vector<CTilePt, eastl::allocator> allTiles;
    int allTilesCount = floorList.GetCount() + wallList.GetCount() + objectFloorList.GetCount();
    allTiles.reserve(allTilesCount);

    if (floorList.GetCount() > 0)
    {
        for (NLIteratorPtrType* fit = floorList.Head(); fit != NULL; fit = ENodeList::Next(fit))
        {
            HRFloorRecord* rec = TNodeList<HRFloorRecord*>::GetData(fit);
            allTiles.push_back(rec->cTilePt);
        }
    }
    if (wallList.GetCount() > 0)
    {
        for (NLIteratorPtrType* wit = wallList.Head(); wit != NULL; wit = ENodeList::Next(wit))
        {
            HRWallRecord* rec = TNodeList<HRWallRecord*>::GetData(wit);
            allTiles.push_back(rec->cTilePt);
        }
    }
    if (objectFloorList.GetCount() > 0)
    {
        for (NLIteratorPtrType* ofit = objectFloorList.Head(); ofit != NULL; ofit = ENodeList::Next(ofit))
        {
            HRObjectFloorRecord* rec = TNodeList<HRObjectFloorRecord*>::GetData(ofit);
            allTiles.push_back(rec->cTilePt);
        }
    }

    pHutRecipe->m_footprintList.reserve(allTiles.size());
    int minx = 128;
    int maxx = 0;
    int miny = 128;
    int maxy = 0;
    const CTilePt* ait;
    for (ait = allTiles.begin(); ait != allTiles.end(); ++ait)
    {
        CTilePt t(*ait);
        if (t.GetX() < minx)
            minx = t.GetX();
        if (t.GetX() > maxx)
            maxx = t.GetX();
        if (t.GetY() < miny)
            miny = t.GetY();
        if (t.GetY() > maxy)
            maxy = t.GetY();
    }

    pHutRecipe->m_sizeX = maxx - minx + 1;
    pHutRecipe->m_sizeY = maxy - miny + 1;

    int fCount = 0;
    for (ait = allTiles.begin(); ait != allTiles.end(); ++ait)
    {
        CTilePt t(*ait);
        t.SetX(t.GetX() - minx);
        t.SetY(t.GetY() - miny);
        const CTilePt* eit = eastl::find(pHutRecipe->m_footprintList.begin(), pHutRecipe->m_footprintList.end(), t);
        if (eit == pHutRecipe->m_footprintList.end())
        {
            pHutRecipe->m_footprintList.push_back(t);
            fCount++;
        }
    }
    pHutRecipe->m_footprintList.resize(fCount);
    allTiles.clear();

    if (floorList.GetCount() > 0)
    {
        for (NLIteratorPtrType* fit = floorList.Head(); fit != NULL; fit = ENodeList::Next(fit))
        {
            HRFloorRecord* rec = TNodeList<HRFloorRecord*>::GetData(fit);
            rec->cTilePt.SetX(rec->cTilePt.GetX() - minx);
            rec->cTilePt.SetY(rec->cTilePt.GetY() - miny);
            pHutRecipe->m_floorList.AddTail(rec);
        }
    }

    if (wallList.GetCount() > 0)
    {
        for (NLIteratorPtrType* wit = wallList.Head(); wit != NULL; wit = ENodeList::Next(wit))
        {
            HRWallRecord* rec = TNodeList<HRWallRecord*>::GetData(wit);
            rec->cTilePt.SetX(rec->cTilePt.GetX() - minx);
            rec->cTilePt.SetY(rec->cTilePt.GetY() - miny);
            pHutRecipe->m_wallList.AddTail(rec);
        }
    }

    if (objectList.GetCount() > 0)
    {
        for (NLIteratorPtrType* oit = objectList.Head(); oit != NULL; oit = ENodeList::Next(oit))
        {
            HRObjectRecord* rec = TNodeList<HRObjectRecord*>::GetData(oit);
            rec->cTilePt.SetX(rec->cTilePt.GetX() - minx);
            rec->cTilePt.SetY(rec->cTilePt.GetY() - miny);
            pHutRecipe->m_objectList.AddTail(rec);
        }
    }

    pHutRecipe->m_initialized = true;
    return true;
}

bool HUTIO::RotatePoint(CTilePt& in_cTilePt, CTilePt& out_cTilePt, int sizeX, int sizeY, unsigned int direction)
{
    if ((direction & kRightAngleDirectionMask) == 0)
    {
        out_cTilePt.SetX(in_cTilePt.GetX());
        out_cTilePt.SetY(in_cTilePt.GetY());
        return true;
    }

    int cX = sizeX / 2;
    int cY = sizeY / 2;
    int ix = in_cTilePt.GetX() - cX;
    int iy = in_cTilePt.GetY() - cY;

    int x = 0;
    int y = 0;
    switch (direction)
    {
        case kTileDirectionWest:
            x = iy;
            y = -ix;
            break;
        case kTileDirectionSouth:
            x = -ix;
            y = -iy;
            break;
        case kTileDirectionEast:
            x = -iy;
            y = ix;
            break;
    }

    out_cTilePt.SetX(x + cX);
    out_cTilePt.SetY(y + cY);
    return true;
}

bool HUTIO::PlaceHut(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt, int direction)
{
    if (pHutRecipe && pHutRecipe->IsInitialized())
    {
        CTilePt cTempPt;
        CTilePt cRotPt;
        CTilePt cOffsetPt(in_cOffsetPt);
        cOffsetPt.mLevel = 0;
        _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(true);
        pHutRecipe->m_objectList.Head();

        for (NLIteratorPtrType* oit = pHutRecipe->m_objectList.Head(); oit != NULL; oit = ENodeList::Next(oit))
        {
            HRObjectRecord* rec = TNodeList<HRObjectRecord*>::GetData(oit);
            if (rec->guid == 0)
            {
                continue;
            }

            RotatePoint(rec->cTilePt, cRotPt, pHutRecipe->m_sizeX, pHutRecipe->m_sizeY, direction);
            cTempPt = cRotPt + cOffsetPt;
            AddObject(cTempPt, rec->rotation + direction, rec->guid);
        }

        _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(false);
        GetFixedWorld()->CommitWallChanges();
        GetFixedWorld()->ComputeRooms(0);

        if (_globals._pCurHouse->m_pObjectMan)
        {
            _globals._pCurHouse->m_pObjectMan->ReOrientHouse(false);
        }
        _globals.RecalcHouse();
    }
    else
    {
        return false;
    }
    return true;
}

bool HUTIO::PlaceFloors(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt)
{
    if (!pHutRecipe || !pHutRecipe->IsInitialized())
    {
        return false;
    }

    bool rc = true;
    cFixedWorld* world = GetFixedWorld();
    world->PrepareFloorUndoBuffer();
    for (NLIteratorPtrType* fit = pHutRecipe->m_floorList.Head(); fit != NULL; fit = ENodeList::Next(fit))
    {
        HRFloorRecord* rec = TNodeList<HRFloorRecord*>::GetData(fit);
        CTilePt cTilePt = rec->cTilePt + in_cOffsetPt;
        if (!world->OutOfBounds(cTilePt))
        {
            world->SetFloor(cTilePt, rec->pattern);
        }
        else
        {
            rc = false;
        }
    }

    if (rc)
    {
        world->CommitFloorChanges();
    }
    else
    {
        world->UndoFloorChanges();
    }
    return rc;
}

bool HUTIO::RemoveObjects(HutRecipe* pHutRecipe, const CTilePt& in_cOffsetPt)
{
    bool rc = false;
    for (const CTilePt* it = pHutRecipe->m_footprintList.begin(); it != pHutRecipe->m_footprintList.end(); ++it)
    {
        CTilePt cTilePt = *it + in_cOffsetPt;
        short objectID = GetObjectModule()->GetTileObjectID(cTilePt);
        if (objectID)
        {
            GetObjectModule()->KillObject(objectID);
            rc = true;
        }
    }
    return rc;
}

bool HUTIO::AddObject(const CTilePt& cTilePt, int direction, int guid)
{
    InteractorModule::PlacementObject placer;
    cXObject* pObject = InteractorModule::CreateObjectFromGUID(guid);
    if (pObject->IsMultiTile())
    {
        cXMTObject* pMTObject = pObject->GetMTObject()->GetFirstMultiTileObject();
        pMTObject->Turn(direction / pMTObject->GetData(cXObject::kObjDataTurnIncrement));
        FTilePt fpt = cTilePt.ToFTilePt();
        pMTObject->UserPlace(fpt, 1, NULL, 0);
        pMTObject->SetWasPlacedByPlayer(true);
        if (_gd.IsAuthorMode())
        {
            pObject = pMTObject->GetInteractionLeader();
            Behavior* beh = pObject->GetBehavior();
            pObject->RunCheckTree(beh, pObject->GetID(), kTreeHutObjectForceCompletion, NULL);
        }
    }

    return true;
}

bool HUTIO::MakeHutPlacementObject(HutRecipe* pHutRecipe)
{
    if (!pHutRecipe || !pHutRecipe->IsInitialized())
    {
        return false;
    }

    bool rc = true;
    ObjectModule* pObjectModule = GetObjectModule();
    ObjSelector* pGridSelector = GetObjectFolder()->GetSelectorByGUID(kGUID_cursor_tile);
    int cX = pHutRecipe->m_sizeX / 2;
    int cY = pHutRecipe->m_sizeY / 2;
    _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(true);
    m_placementObject = NULL;

    for (const CTilePt* it = pHutRecipe->m_footprintList.begin(); it != pHutRecipe->m_footprintList.end(); ++it)
    {
        cXMTObject* pMTObject = new cXMTObject(pGridSelector, m_placementObject, pObjectModule);
        if (!pMTObject)
        {
            rc = false;
            continue;
        }

        if (!m_placementObject)
        {
            m_placementObject = pMTObject;
        }

        pObjectModule->AddObject(pMTObject, 0);
        pMTObject->Initialize();
        GetEORGlobals()->AllocInstance(pMTObject);
        pMTObject->fNormXOff = it->GetX() - cX;
        pMTObject->fNormYOff = it->GetY() - cY;
        pMTObject->fNormLevelOff = 0;

        pMTObject->SetData(cXObject::kObjDataDirection, 0);
        pMTObject->SetData(cXObject::kObjDataPlacementFlags, kPlacementFlagAllowOnGrass);
        pMTObject->SetData(cXObject::kObjDataAllowedHeightFlags, 1 << (kHeightGround - 1));
    }

    _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(false);
    if (m_placementObject)
    {
        m_placementObject->AssignOffsets();
    }
    else
    {
        rc = false;
    }
    return rc;
}

bool HUTIO::IsValidFinalHutLocation(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction)
{
    if (!m_placementObject || !pHutRecipe || !pHutRecipe->IsInitialized())
    {
        return false;
    }

    int direction = in_direction & kRightAngleDirectionMask;
    m_placementObject->Pickup();
    bool bIsMultiWall = true;
    for (NLIteratorPtrType* oit = pHutRecipe->m_objectList.Head(); oit != NULL; oit = ENodeList::Next(oit))
    {
        HRObjectRecord* rec = TNodeList<HRObjectRecord*>::GetData(oit);
        if (!rec || !rec->guid)
        {
            continue;
        }

        ObjSelector* pSelector = GetObjectFolder()->GetSelectorByGUID(rec->guid);
        if (pSelector && pSelector->GetDefinition()->type == kObjTypeRoofs)
        {
            bIsMultiWall = false;
        }
    }

    cXMTObject* pMTObject;
    for (pMTObject = m_placementObject; pMTObject != NULL; pMTObject = pMTObject->GetNextMultiTileObject())
    {
        pMTObject->SetData(cXObject::kObjDataDirection, direction);
    }
    m_placementObject->AssignOffsets();

    CTilePt cPlacePt;
    cPlacePt.SetX(pHutRecipe->m_sizeX / 2 + m_placementObject->fNormXOff);
    cPlacePt.SetY(pHutRecipe->m_sizeY / 2 + m_placementObject->fNormYOff);
    RotatePoint(cPlacePt, cPlacePt, pHutRecipe->m_sizeX, pHutRecipe->m_sizeY, direction);
    cPlacePt.SetX(cPlacePt.GetX() + in_cTilePt.GetX());
    cPlacePt.SetY(cPlacePt.GetY() + in_cTilePt.GetY());
    FTilePt fTilePt = cPlacePt.ToFTilePt();

    bool bPlaceOk = true;
    int wallCollisionCount = 0;
    cFixedWorld* world = GetFixedWorld();

    for (pMTObject = m_placementObject; pMTObject != NULL && bPlaceOk; pMTObject = pMTObject->GetNextMultiTileObject())
    {
        CTilePt offsetPt(pMTObject->fXOff, pMTObject->fYOff, 0);
        CTilePt testPt = cPlacePt + offsetPt;
        if (world->HasWalls(testPt))
        {
            bPlaceOk = false;
        }
        if (!world->IsBuildable(testPt))
        {
            bPlaceOk = false;
        }

        short objectID = GetObjectModule()->GetTileObjectID(testPt);
        if (objectID != 0)
        {
            cXObject* pObj = GetObjectModule()->GetObjectFromID(objectID);
            if (pObj->GetType() != kObjTypePlacement && pObj->GetType() != kObjTypeMouseType &&
                pObj->GetType() != kObjTypePerson)
            {
                if (bIsMultiWall)
                {
                    if (pObj->IsStructure() || pObj->IsDoor() || pObj->IsGate() || pObj->IsWindow())
                    {
                        wallCollisionCount++;
                    }
                    else if (!pObj->IsRoof())
                    {
                        bPlaceOk = false;
                    }
                }
                else
                {
                    bPlaceOk = false;
                }
            }
        }
    }

    if (wallCollisionCount > 1)
    {
        bPlaceOk = false;
    }

    SetColor(cPlacePt, m_placementObject, bPlaceOk);
    return bPlaceOk;
}

bool HUTIO::IsHutPlacementObjectInBounds(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction)
{
    if (!m_placementObject || !pHutRecipe || !pHutRecipe->IsInitialized())
    {
        return false;
    }

    bool rc = true;
    int direction = in_direction & kRightAngleDirectionMask;
    for (const CTilePt* it = pHutRecipe->m_footprintList.begin(); it != pHutRecipe->m_footprintList.end() && rc; ++it)
    {
        CTilePt cPlacePt(*it);
        RotatePoint(cPlacePt, cPlacePt, pHutRecipe->m_sizeX, pHutRecipe->m_sizeY, direction);
        cPlacePt.SetX(cPlacePt.GetX() + in_cTilePt.GetX());
        cPlacePt.SetY(cPlacePt.GetY() + in_cTilePt.GetY());
        if (GetFixedWorld()->OutOfBounds(cPlacePt))
        {
            rc = false;
        }
    }
    return rc;
}

bool HUTIO::PlaceHutPlacementObject(HutRecipe* pHutRecipe, const CTilePt& in_cTilePt, int in_direction)
{
    if (!IsHutPlacementObjectInBounds(pHutRecipe, in_cTilePt, in_direction))
    {
        return false;
    }

    bool bGoodPlace = IsValidFinalHutLocation(pHutRecipe, in_cTilePt, in_direction);
    CTilePt cPlacePt;
    cPlacePt.SetX(pHutRecipe->m_sizeX / 2 + m_placementObject->fNormXOff);
    cPlacePt.SetY(pHutRecipe->m_sizeY / 2 + m_placementObject->fNormYOff);
    RotatePoint(cPlacePt, cPlacePt, pHutRecipe->m_sizeX, pHutRecipe->m_sizeY, in_direction & kRightAngleDirectionMask);
    cPlacePt.SetX(cPlacePt.GetX() + in_cTilePt.GetX());
    cPlacePt.SetY(cPlacePt.GetY() + in_cTilePt.GetY());
    FTilePt fTilePt = cPlacePt.ToFTilePt();

    _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(true);
    m_placementObject->Place(fTilePt, 1, NULL, 0);
    _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(false);
    return bGoodPlace;
}

void HUTIO::DeleteHutPlacementObject()
{
    if (m_placementObject)
    {
        _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(true);
        GetObjectModule()->KillObject(m_placementObject->GetID());
        m_placementObject = NULL;
        _gd.GetMemoryMeterWin()->SkipPollMemoryLevels(false);
    }
}

void HUTIO::SetColor(const CTilePt& cPlacePt, cXMTObject* pMTObjectLead, bool bCanPlace)
{
    if (m_objInHand)
    {
        InteractorModule::ShadeModelToShowValidState(m_objInHand, bCanPlace);
    }

    cFixedWorld* world = GetFixedWorld();
    for (cXMTObject* pMTObject = pMTObjectLead->GetFirstMultiTileObject(); pMTObject != NULL;
         pMTObject = pMTObject->GetNextMultiTileObject())
    {
        bool bIsValid = bCanPlace;
        if (!bCanPlace)
        {
            CTilePt curLoc = cPlacePt + CTilePt(pMTObject->fXOff, pMTObject->fYOff, 0);
            if (!world->OutOfBounds(curLoc) && world->IsBuildable(curLoc))
            {
                bIsValid = true;
            }
        }

        ISimInstance* pInstance = pMTObject->GetISimInstance();
        pInstance->SetHighlight(kCursFlagPlacementValid, bIsValid);
        pInstance->SetHighlight(kCursFlagPlacementError, !bIsValid);
    }
}
