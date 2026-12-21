#include "target/game/simulator/core/mtobject.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/qdata/resdata.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/core/world.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/simulator/core/objectplacement.h"
#include "common/base/core/e_debug.h"

cXMTObject::cXMTObject(ObjSelector* sel, cXMTObject* leader, ObjectModule* module) : cXObject(sel, module)
{
    setMTObject(this);
    SetLeader(leader);
    fLevelOff = 0;
    fYOff = 0;
    fXOff = 0;
    fNormLevelOff = 0;
    fNormYOff = 0;
    fNormXOff = 0;
}

cXMTObject::~cXMTObject() { RemoveFromChain(); }

void cXMTObject::Initialize()
{
    cXObject::Initialize();
    GetDef()->GetMultiTileOffsets(&fNormXOff, &fNormYOff);
    fNormLevelOff = GetDef()->levelOffset;
}

void cXMTObject::SetLeader(cXMTObject* leader)
{
    cXMTObject** srch;
    fLeadObject = leader;
    fMultiNext = NULL;
    if (leader)
    {
        for (srch = &leader->fMultiNext; *srch; srch = &(*srch)->fMultiNext) {}
        *srch = this;
    }
}

ISimInstance* cXMTObject::GetISimInstance()
{
    cXMTObject* mtobj;
    ObjDefinition* pDef = GetDef();
    int groupId = pDef->interactionGroup;
    unsigned char isInteractionGroupLead = groupId < 0;
    int isMtModel = pDef->pResData ? pDef->pResData->bIsMtModelMtObj != false : 0;
    ISimInstance* p = TreeSim::GetISimInstance();
    if (p)
    {
        return p;
    }
    if (!IsDynamic() && pDef->guid != kGUID_cursor_tile && pDef->guid != kGUID_cursor_wall && !isMtModel)
    {
        for (mtobj = GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
        {
            ISimInstance* pRet = mtobj->GetISimInstanceBaseVer();
            if (pRet)
            {
                return pRet;
            }
        }
        return NULL;
    }
    else if (isMtModel)
    {
        if (!isInteractionGroupLead)
        {
            for (mtobj = GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
            {
                ISimInstance* pRet = mtobj->GetISimInstanceBaseVer();
                int g = EABS(mtobj->GetDef()->interactionGroup);
                int h = EABS(groupId);
                bool gorupidmatch = h == g;
                if (pRet && gorupidmatch)
                {
                    return pRet;
                }
            }
            return NULL;
        }
        return NULL;
    }
    return NULL;
}

void cXMTObject::RemoveFromChain()
{
    if (fLeadObject == NULL)
    {
        cXMTObject* newLeader = fMultiNext;
        for (cXMTObject* scan = GetFirstMultiTileObject(); scan; scan = scan->GetNextMultiTileObject())
        {
            scan->fLeadObject = newLeader;
        }
        if (newLeader)
        {
            newLeader->fLeadObject = NULL;
        }
    }
    else
    {
        cXMTObject** srch = &fLeadObject;
        while (*srch)
        {
            if (*srch == this)
            {
                *srch = (*srch)->fMultiNext;
            }
            else
            {
                srch = &(*srch)->fMultiNext;
            }
        }
    }
    fMultiNext = NULL;
    fLeadObject = NULL;
}

void cXMTObject::Turn(int notches)
{
    FTilePt oldLoc(fLocation);
    int level = fLevel;
    int dirinc;
    Pickup();
    dirinc = (notches * fData[kObjDataTurnIncrement]) & TILE_DIRECTION_MASK;
    if (dirinc != 0)
    {
        cXMTObject* srch = fLeadObject;
        if (!srch)
        {
            srch = this;
        }
        for (; srch; srch = srch->fMultiNext)
        {
            signed short newDir = (short)dirinc + srch->fData[kObjDataDirection];
            srch->SetData(kObjDataDirection, newDir & TILE_DIRECTION_MASK);
        }
        AssignOffsets();
        if (!CanPlace(oldLoc, level, NULL, 0) && !GetFixedWorld()->OutOfBounds(CTilePt(oldLoc, 0)))
        {
            srch = fLeadObject;
            if (!srch)
            {
                srch = this;
            }
            for (; srch; srch = srch->fMultiNext)
            {
                signed short newDir = srch->fData[kObjDataDirection] - (short)dirinc;
                srch->SetData(kObjDataDirection, newDir & TILE_DIRECTION_MASK);
            }
            AssignOffsets();
        }
        if (CanPlace(oldLoc, level, NULL, 0))
        {
            Place(oldLoc, level, NULL, 0);
        }
    }
}

void cXMTObject::AssignOffsets()
{
    cXMTObject* lead = fLeadObject;
    if (!lead)
    {
        lead = this;
    }
    int x0 = lead->fNormXOff;
    int y0 = lead->fNormYOff;
    int l0 = lead->fNormLevelOff;
    int direction = lead->fData[kObjDataDirection];
    for (cXMTObject* srch = lead; srch; srch = srch->fMultiNext)
    {
        srch->fXOff = srch->fNormXOff;
        srch->fYOff = srch->fNormYOff;
        srch->fLevelOff = srch->fNormLevelOff;
        srch->fXOff -= x0;
        srch->fYOff -= y0;
        srch->fLevelOff -= l0;
        E_ASSERT(srch->fData[kObjDataDirection] == direction);
        CardinalRotateCoords<int>(direction, srch->fXOff, srch->fYOff);
    }
}

bool cXMTObject::CanPlace(const FTilePt& newLoc0, int inLevel, cXObject* ontop, int slotNum)
{
    if (ontop)
    {
        gPlacementError = kPlacementErrorMultiTileInSlot;
        return false;
    }
    FTilePt curLoc;
    FTilePt newLoc(newLoc0);
    cXMTObject* curObj = fLeadObject;
    if (!curObj)
    {
        curObj = this;
    }
    newLoc -= FTilePt(fXOff, fYOff);
    inLevel -= fLevelOff;
    if (GetFixedWorld()->OutOfBounds(CTilePt(newLoc, 0)))
    {
        gPlacementError = kPlacementErrorOutOfBounds;
        return false;
    }
    int error = kPlacementErrorNone;
    for (; curObj; curObj = curObj->fMultiNext)
    {
        curLoc = newLoc;
        curLoc += FTilePt(curObj->fXOff, curObj->fYOff);
        PlacementSpec newPs(curLoc, inLevel + curObj->fLevelOff, ontop, slotNum);
        if (!curObj->TestPlace(&newPs))
        {
            if (error == kPlacementErrorNone || gPlacementError == kPlacementErrorUnknown30 ||
                gPlacementError == kPlacementErrorUnknown31)
            {
                error = gPlacementError;
            }
        }
        else if (!_gd.IsAuthorMode() && !GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
        {
            int flags = GetFixedWorld()->GetFlags(CTilePt(newPs.location, 1));
            if (IsMultiTile())
            {
                if (!(flags & kTileFlagBuildable))
                {
                    short pflags = curObj->GetData(kObjDataPlacementFlags);
                    if (!(pflags & kPlacementFlagAllowOnUnbuildable))
                    {
                        if (error == kPlacementErrorNone)
                        {
                            error = kPlacementErrorCannotBeOnGrass;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (error)
    {
        gPlacementError = error;
        return false;
    }
    return true;
}

void cXMTObject::Place(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum)
{
    cXMTObject* lead;
    FTilePt curLoc;
    FTilePt newLoc(loc);
    lead = fLeadObject ? fLeadObject : this;
    newLoc -= FTilePt(fXOff, fYOff);
    inLevel -= fLevelOff;
    for (cXMTObject* curObj = lead; curObj; curObj = curObj->fMultiNext)
    {
        curLoc = newLoc;
        curLoc += FTilePt(curObj->fXOff, curObj->fYOff);
        int level = inLevel + curObj->fLevelOff;
        if (GetFixedWorld()->OutOfBounds(CTilePt(curLoc, 0)))
        {
            curObj->cXObject::Pickup();
        }
        else
        {
            curObj->cXObject::Place(curLoc, level, ontop, slotNum);
        }
    }
    SimObjectPlaced(GetISimInstance());
    for (; lead; lead = lead->fMultiNext)
    {
        lead->RunTree(kOEP_placement, 0, NULL);
    }
    if (IsDynamic())
    {
        MergeInPlace();
    }
}

void cXMTObject::Pickup()
{
    cXMTObject* lead = fLeadObject ? fLeadObject : this;
    if (IsDynamic())
    {
        RemoveFromDynamic();
    }
    for (cXMTObject* curObj = lead; curObj; curObj = curObj->fMultiNext)
    {
        curObj->RunTree(kOEP_pickup, 0, NULL);
    }
    for (; lead; lead = lead->fMultiNext)
    {
        lead->cXObject::Pickup();
    }
}

bool cXMTObject::UserCanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum)
{
    FTilePt firstLoc(newLoc);
    int firstLevel = inLevel;
    cXMTObject* first = GetFirstMultiTileObject();
    if (this != first)
    {
        firstLoc -= FTilePt(fXOff, fYOff);
        firstLevel -= fLevelOff;
    }
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        FTilePt loc(firstLoc);
        loc += FTilePt(mtObj->fXOff, mtObj->fYOff);
        int level = firstLevel + mtObj->fLevelOff;
        if (!mtObj->cXObject::UserCanPlace(loc, level, NULL, 0))
        {
            return false;
        }
    }
    return true;
}

void cXMTObject::UserPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum)
{
    cXObject::UserPlace(newLoc, inLevel, ontop, slotNum);
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        mtObj->RunTree(kOEP_userPlacement, 0, NULL);
        int N = mtObj->CountObjectSlots();
        for (int i = 0; i < N; i++)
        {
            if (mtObj->GetContainedObject(i))
            {
                mtObj->GetContainedObject(i)->RunTree(kOEP_userPlacement, 0, NULL);
            }
        }
    }
    if (IsDynamic())
    {
        MergeInPlace();
    }
}

bool cXMTObject::UserCanPickup()
{
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        if (!mtObj->cXObject::UserCanPickup())
        {
            return false;
        }
    }
    return true;
}

void cXMTObject::UserPickup(bool b)
{
    if (b && IsDynamic())
    {
        RemoveFromDynamic();
    }
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        mtObj->RunTree(kOEP_userPickup, 0, NULL);
        int N = mtObj->CountObjectSlots();
        for (int i = 0; i < N; i++)
        {
            if (mtObj->GetContainedObject(i))
            {
                mtObj->GetContainedObject(i)->RunTree(kOEP_userPickup, 0, NULL);
            }
        }
    }
    cXObject::UserPickup(false);
}

bool cXMTObject::UserCanDelete()
{
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        if (!mtObj->cXObject::UserCanDelete())
        {
            return false;
        }
    }
    return true;
}

bool cXMTObject::IsPartOfMe(cXObject* o)
{
    for (cXMTObject* srch = fLeadObject ? fLeadObject : this; srch; srch = srch->fMultiNext)
    {
        if (srch == o)
        {
            return true;
        }
    }
    return false;
}

void cXMTObject::Reset(bool simonce)
{
    if (fLeadObject)
    {
        fLeadObject->Reset(simonce);
    }
    else
    {
        cXMTObject* curObj;
        for (curObj = this; curObj; curObj = curObj->fMultiNext)
        {
            curObj->cXObject::Reset(simonce);
        }
        AssignOffsets();
        for (curObj = this; curObj; curObj = curObj->fMultiNext)
        {
            curObj->RunTree(kOEP_init, 0, NULL);
            if (simonce && !_gd.IsAuthorMode())
            {
                curObj->Simulate(0);
            }
            curObj->UpdateSimFlags();
        }
    }
}

int cXMTObject::ReconType() { return 'XMTO'; }

void cXMTObject::ReconStream(ReconBuffer* r, int version, bool placeHolder)
{
    cXObject::ReconStream(r, version, placeHolder);
    r->ReconInt(&fXOff, 1);
    r->ReconInt(&fYOff, 1);
    if (version >= 58)
    {
        r->ReconInt(&fLevelOff, 1);
    }
    if (version >= 40)
    {
        r->ReconInt(&fNormXOff, 1);
        r->ReconInt(&fNormYOff, 1);
        r->ReconInt(&fNormLevelOff, 1);
    }
    cXMTObject* leader = fLeadObject;
    short leadid = leader ? leader->GetID() : 0;
    r->Recon16(&leadid, 1);
    if (r->IsReading())
    {
        if (leadid != 0)
        {
            SetLeader(GetObjectFromID(leadid)->GetMTObject());
        }
    }
}

void cXMTObject::PostLoad(int version, Globs::TransitionType t)
{
    cXObject::PostLoad(version, t);
    if (version < 58)
    {
        AssignOffsets();
    }
    if (IsDynamic())
    {
        MergeInPlace();
    }
}

static ObjectIterator ObjectsAtTile(const FTilePt& pt, int level)
{
    CTilePt cpt(pt, level);
    ObjectIterator oi(cpt, ObjectIterator::kAll);
    return oi;
}

void cXMTObject::MergeDynamic(cXMTObject* mtObject)
{
    if (IsDynamic())
    {
        E_ASSERT(mtObject->IsDynamic());
    }
    IsInWorld();
    cXMTObject* myFirst = GetFirstMultiTileObject();
    cXMTObject* otherFirst = mtObject->GetFirstMultiTileObject();
    if (myFirst != otherFirst)
    {
        cXMTObject** srch = &fMultiNext;
        while (*srch)
        {
            srch = &(*srch)->fMultiNext;
        }
        *srch = otherFirst;
        FTilePt origin(myFirst->fLocation);
        FTilePt offsetOrigin(myFirst->fXOff, myFirst->fYOff);
        int direction = myFirst->fData[kObjDataDirection];
        for (cXMTObject* srch = otherFirst; srch; srch = srch->fMultiNext)
        {
            srch->fLeadObject = myFirst;
            srch->SetData(kObjDataDirection, direction);
            FTilePt delta(srch->fLocation);
            delta -= origin;
            delta += offsetOrigin;
            srch->fXOff = delta.x.Integer();
            srch->fYOff = delta.y.Integer();
            srch->fNormXOff = srch->fXOff;
            srch->fNormYOff = srch->fYOff;
            CardinalRotateCoords(-direction, srch->fNormXOff, srch->fNormYOff);
        }
        otherFirst->fLeadObject = myFirst;
    }
}

bool cXMTObject::IsDynamic() { return GetTreeID(kOEP_mtAdjUpdate) != 0; }

void cXMTObject::RemoveFromDynamic()
{
    IsDynamic();
    cXMTObject* oldLead = GetFirstMultiTileObject();
    if (oldLead == this)
    {
        oldLead = oldLead->GetNextMultiTileObject();
    }
    RemoveFromChain();
    if (oldLead)
    {
        oldLead->UpdateAllAdjacecy();
    }
    if (IsInWorld())
    {
        UpdateAllAdjacecy();
    }
}

void cXMTObject::UpdateAllAdjacecy()
{
    if (IsInWorld())
    {
        for (cXMTObject* part = GetFirstMultiTileObject(); part; part = part->GetNextMultiTileObject())
        {
            part->UpdateDynAdjacency();
        }
    }
}

void cXMTObject::UpdateDynAdjacency()
{
    if (IsInWorld())
    {
        short adjFlags = 0;
        for (int dir = 0; dir < kTileDirectionCount; dir++)
        {
            int effDir = (dir + fData[kObjDataDirection]) % kTileDirectionCount;
            FTilePt testLoc(fLocation);
            testLoc += FTilePt(effDir);
            for (ObjectIterator oi = ObjectsAtTile(testLoc, fLevel); !oi.finished(); ++oi)
            {
                if (IsPartOfMe(*oi))
                {
                    adjFlags |= (1 << dir);
                }
            }
        }
        short locals[4] = { 0, 0, 0, 0 };
        locals[0] = adjFlags;
        RunTree(kOEP_mtAdjUpdate, 0, locals);
    }
}

void cXMTObject::MergeInPlace()
{
    int level;
    ObjSelector* sel;
    if (IsInWorld())
    {
        FTilePt location(fLocation);
        level = fLevel;
        sel = fObjSel;
        for (int dir = 0; dir < kTileDirectionCount; dir += 2)
        {
            FTilePt testLoc(location);
            testLoc += FTilePt(dir);
            for (ObjectIterator oi = ObjectsAtTile(testLoc, level); !oi.finished(); ++oi)
            {
                if ((*oi)->GetSelector() == sel)
                {
                    cXMTObject* mtObj = (*oi)->GetMTObject();
                    mtObj->MergeDynamic(this);
                }
            }
        }
        UpdateAllAdjacecy();
    }
}

FTilePt cXMTObject::GetAverageLocation() const
{
    FTilePt loc;
    cXMTObject* mtobj;
    loc.Set(0, 0);
    int numPieces = 0;
    for (mtobj = ((cXMTObject*)this)->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
    {
        FTilePt tloc(mtobj->GetLocation());
        loc += tloc;
        numPieces++;
    }
    loc.x.whole /= numPieces;
    loc.y.whole /= numPieces;
    return loc;
}

void cXMTObject::GetNumTiles(int& xSize, int& ySize)
{
    xSize = 1;
    ySize = 1;
    for (cXMTObject* mtObj = GetFirstMultiTileObject(); mtObj; mtObj = mtObj->GetNextMultiTileObject())
    {
        short subIndex = mtObj->GetDef()->subIndex;
        int newX = (subIndex >> 8) + 1;
        int newY = (subIndex & 0xff) + 1;
        if (newX > xSize)
        {
            xSize = newX;
        }
        if (newY > ySize)
        {
            ySize = newY;
        }
    }
}

cXMTObject* cXMTObject::GetAnchorTile()
{
    for (cXMTObject* pCurrent = this; pCurrent; pCurrent = pCurrent->fMultiNext)
    {
        ObjDefinition* pObjDefinition = pCurrent->GetDef();
        if (pObjDefinition && pObjDefinition->multiTileLeadObject > 0)
        {
            return pCurrent;
        }
    }
    return NULL;
}
