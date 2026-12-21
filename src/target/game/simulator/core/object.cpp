#include "target/game/simulator/core/object.h"
#include "common/base/core/e_mat4.h"
#include "target/game/byte_key_map.h"
#include "target/game/simulator/core/timeofday.h"
#include <EASTL/bitset.h>
#include "target/game/isiminstance.h"
#include "target/game/simulator/utility/bstring2.h"
#include "passiveinfluencemap.h"
#include "target/game/simulator/utility/strset.h"
#include "objectplacement.h"
#include "mtobject.h"
#include "slots.h"
#include "objectfolder.h"
#include "objectmodule.h"
#include "namespaceselector.h"
#include "simulator.h"
#include "target/game/gamedata.h"
#include "relmatrix.h"
#include "gamesound.h"
#include "target/game/hoodmanager.h"
#include "target/game/collisionmap.h"
#include "target/game/influencemap.h"
#include "target/game/ui/targets/hudtarget.h"
#include "objfntable.h"
#include "treesim.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/utility/coordconversions.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/walls.h"


const unsigned char EdithVariableSet::s_VariablesUsed[kNumVariables] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};
const unsigned char EdithVariableSet::s_IsForcedInstanceVariable[kNumVariables] = {
    0, 1, 0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1
};
int cXObject::sXDirTable[kTileDirectionCount + 1] = { 0, 1, 1, 1, 0, -1, -1, -1 };
int cXObject::sYDirTable[kTileDirectionCount + 1] = { -1, -1, 0, 1, 1, 1, 0, -1 };

int cXObject::gPersonWidth = 6;
bool cXObject::sFreeWill = true;
unsigned char cXObject::sFreeWillClassic = 1;
BString2 cXObject::sLastUserTypedName;
simstd::byte_key_map<18, simstd::byte_key_map<EdithVariableSet::kNumVariables, short> >
    EdithVariableSet::s_CategoryVariableMapSet;
unsigned int cXObject::sCameraAnimPending;
int gPlacementError;
cXObject* gPlacementConflict;
unsigned char EdithVariableSet::s_serializing;
bool EdithVariableSet::s_bTaggedGraphicField;

cXObject::~cXObject()
{
    GetObjectModule()->ClearAwarenessOfObject(this);
    if (m_pEoRInstance)
    {
        GetEORGlobals()->DestroyInstance(&m_pEoRInstance);
    }
    m_pEoRInstance = NULL;
    m_pEoRPerson = NULL;
    GetEORGlobals()->FreeSpriteRenderer(this);
    GetObjectFolder()->DeletingInstance(fObjSel);
    if (fAttrs)
        delete[] fAttrs;
    if (fSemiAttrs)
        delete[] fSemiAttrs;
    if (fStaticAttrs)
        delete[] fStaticAttrs;
    if (fDynSpriteFlags)
        delete[] fDynSpriteFlags;
    if (GetSoundPlayer())
    {
        GetSoundPlayer()->QuietBySourceID(fID);
    }
    RelMatrix::DestroyInstance(fInstMatrix);
    GetSimulator()->GetPassiveInfluenceSystem()->RemoveObjectFromMap(this);
}

int cXObject::GetPersonWidth() { return cXObject::gPersonWidth; }

signed short cXObject::GetGlobalInitTreeID() { return 271; }

signed short cXObject::GetGlobalMainTreeID() { return 391; }

cXObject::cXObject(ObjSelector* selector, ObjectModule* module)
{
    setObject(this);
    m_bDirectControl = false;
    fObjSel = selector;
    fModule = module;
    GetObjectFolder()->CreatingInstance(fObjSel);
    fInstMatrix = RelMatrix::CreateInstance();
    fMiscFlags = 0;
    fID = 0;
    fDef = fObjSel->GetDefinition();
    fLocation.Set(0, 0);
    fLevel = 0;
    fElevation = 0.0f;
    fRect.SetWhole(0, 0, 0, 0);
    fNext = NULL;
    SetMiscFlag(kMF_Unknown9, true);
    fNumAttr = GetDef()->numAttributes;
    if (fNumAttr == 0)
        fNumAttr = 8;
    fAttrs = new signed short[fNumAttr];
    fNumSemiAttr = 0;
    fSemiAttrs = NULL;
    fStaticAttrs = NULL;
    fNumStaticAttr = GetDef()->numStaticAttributes;
    if (fNumStaticAttr > 0)
        fStaticAttrs = new signed short[fNumStaticAttr];
    fCatalogResource = NULL;
    unsigned int semiNameSpace = fObjSel->GetSemiNamespaceID();
    if (semiNameSpace != 0xFFFFFFFFu)
    {
        NamespaceSelector* semiNameSpaceSelector = GetObjectFolder()->GetNamespaceSelector(semiNameSpace);
        ConsoleAutoRefCount<StringSet> pStringSet(semiNameSpaceSelector->GetStringSet(kSemiAttributeLabelsID));
        if (pStringSet && pStringSet->size() > 0)
        {
            fNumSemiAttr = pStringSet->size();
            fSemiAttrs = new signed short[fNumSemiAttr];
        }
    }
    int cnt;
    for (cnt = 0; cnt < fNumAttr; cnt++)
    {
        fAttrs[cnt] = 0;
    }
    for (cnt = 0; cnt < fNumSemiAttr; cnt++)
    {
        fSemiAttrs[cnt] = 0;
    }
    for (cnt = 0; cnt < fNumStaticAttr; cnt++)
    {
        fStaticAttrs[cnt] = 0;
    }
    fTemp[0] = 0;
    fTemp[1] = 0;
    fTemp[2] = 0;
    fTemp[3] = 0;
    fTemp[4] = 0;
    fTemp[5] = 0;
    fTemp[6] = 0;
    fTemp[7] = 0;
    fDynSpriteFlags = NULL;
    fNumDynSprites = 0;
    m_SyncObject = NULL;
    m_SyncTimeOut = 0.0f;
    m_WaitingForSync = false;
    m_SyncAnimStartFrame = _framecount;
}

void cXObject::Initialize()
{
    unsigned int fileID;
    unsigned int ns_id = GetSelector()->GetNamespaceID();
    m_SyncObject = NULL;
    m_SyncTimeOut = 0.0f;
    m_WaitingForSync = false;
    m_SyncAnimStartFrame = _framecount;
    GetObjectFolder()->GetNamespaceSelector(ns_id);
    TreeSim::Initialize(fObjSel->GetDefinition()->initialStackSize, fTemp);
    ObjectSlot sibSlot;
    fHierSlots.push_back(sibSlot);
    if (GetDef()->slotsID != 0)
    {
        signed short slotsID = GetDef()->slotsID;
        if (slotsID < 1000)
        {
            fileID = ns_id;
        }
        else
        {
            fileID = GetSelector()->GetSemiNamespaceID();
        }
        SlotLoader sl(fileID);
        sl.Load(slotsID, &fHierSlots, &fRoutingSlots, &fSpriteSlots, this);
    }
    fData.Initialize(this);
    FTilePt loc;
    loc.Set(-1, -1);
    SetLocation(loc, 1);
    fNumDynSprites = fDef->numDynSprites;
    if (fNumDynSprites != 0)
    {
        fDynSpriteFlags = new signed short[fNumDynSprites];
    }
    else
    {
        fDynSpriteFlags = NULL;
    }
    for (int i = 0; i < fNumDynSprites; i++)
    {
        fDynSpriteFlags[i] = 0;
    }
    CalcRoomScoreImpact();
}

void cXObject::Reset(bool simonce)
{
    m_SyncObject = NULL;
    m_SyncTimeOut = 0.0f;
    m_WaitingForSync = false;
    m_SyncAnimStartFrame = _framecount;
    HierarchySite hs(this);
    HierSever();
    bool bWasPlacedFromInventory = GetWasPlacedByPlayer();
    EdithVariableSet saveData(fData);
    fData.Reset();
    SetData(kObjDataRoom, saveData[kObjDataRoom]);
    SetData(kObjDataDirection, saveData[kObjDataDirection]);
    SetData(kObjDataCurrentValue, saveData[kObjDataCurrentValue]);
    SetData(kObjDataBirthYear, saveData[kObjDataBirthYear]);
    SetData(kObjDataBirthMonth, saveData[kObjDataBirthMonth]);
    SetData(kObjDataBirthDay, saveData[kObjDataBirthDay]);
    SetData(kObjDataBirthHour, saveData[kObjDataBirthHour]);
    SetData(kObjDataBirthMinute, saveData[kObjDataBirthMinute]);
    SetData(kObjDataLastSlotNum, saveData[kObjDataLastSlotNum]);
    SetData(kObjDataObjectID, fID);
    SetData(kObjDataObjectVersion, GetDef()->objectVersion);
    CalcRoomScoreImpact();
    SetWasPlacedByPlayer(bWasPlacedFromInventory);
    int cnt;
    for (cnt = 0; cnt < fNumAttr; cnt++)
    {
        fAttrs[cnt] = 0;
    }
    for (cnt = 0; cnt < fNumSemiAttr; cnt++)
    {
        fSemiAttrs[cnt] = 0;
    }
    fTemp[0] = 0;
    fTemp[1] = 0;
    fTemp[2] = 0;
    fTemp[3] = 0;
    fTemp[4] = 0;
    fTemp[5] = 0;
    fTemp[6] = 0;
    fTemp[7] = 0;
    signed short mainTreeID = GetTreeID(kOEP_main);
    SetNoMainTreeSim(mainTreeID == 0);
    TreeSim::Reset(GetBehavior(), mainTreeID);
    HierSetSite(&hs);
    PlacementSpec ps(this);
    if (ps.container != NULL)
    {
        SetData(kObjDataContainerID, ps.container->GetID());
    }
    else
    {
        SetData(kObjDataContainerID, 0);
    }
    SetData(kObjDataSlotNum, ps.slotNum);
    UpdateAge();
    SetIdleStatus(-1);
    GetSimulator()->GetPassiveInfluenceSystem()->RemoveObjectFromMap(this);
    GetSimulator()->RemoveAllForListener(fID);
    if (!IsMultiTile())
    {
        RunTree(kOEP_init, 0, NULL);
        if (simonce && !_gd.IsAuthorMode() && HasMainTreeSim())
        {
            Simulate(0);
        }
        UpdateSimFlags();
    }
}

void cXObject::JustBorn()
{
    cSimulator* s = GetSimulator();
    SetData(kObjDataBirthYear, s->GetGlobal(cSimulator::kSimGlobalYear));
    SetData(kObjDataBirthMonth, s->GetGlobal(cSimulator::kSimGlobalMonth));
    SetData(kObjDataBirthDay, s->GetGlobal(cSimulator::kSimGlobalDay));
    SetData(kObjDataBirthHour, s->GetGlobal(cSimulator::kSimGlobalHour));
    SetData(kObjDataBirthMinute, s->GetGlobal(cSimulator::kSimGlobalMinute));
}

void cXObject::PostLoad(int, Globs::TransitionType transitionType)
{
    signed short loadParams[4];
    if (fLevel == 0)
        SetLevel(1);
    SetLocation(fLocation, fLevel);
    loadParams[0] = transitionType;
    loadParams[1] = 0;
    loadParams[2] = 0;
    loadParams[3] = 0;
    bool needsReset = fObjSel->GetNeedsReset();
    bool isPlaceholder = fObjSel == GetObjectFolder()->GetPlaceholder();
    if (needsReset || isPlaceholder)
    {
        fModule->CleanupPeople(this);
        Cleanup(NULL);
        if (needsReset)
        {
            RunTree(kOEP_init, 0, NULL);
        }
    }
    if (!_gd.IsAuthorMode())
    {
        RunTree(kOEP_load, 0, loadParams);
    }
    UpdateSimFlags();
}

void cXObject::Cleanup(cXObject* other)
{
    signed short val;
    int level;
    cXObject* container;
    signed short slotNum;
    bool inWorld;
    if (other == NULL)
    {
        if (GetTreeID(kOEP_cleanup) != 0)
        {
            if (IsMultiTile())
            {
                cXMTObject* pMTObj = GetMTObject();
                if (pMTObj == NULL)
                    return;
                for (cXMTObject* pSearch = pMTObj->GetFirstMultiTileObject(); pSearch != NULL;
                     pSearch = pSearch->GetNextMultiTileObject())
                {
                    if (pSearch->GetTreeID(kOEP_cleanup) != 0)
                    {
                        pSearch->RunTree(kOEP_cleanup, 0, NULL);
                        pSearch->SetData(kObjDataUseCount, 0);
                        val = pSearch->GetData(kObjDataFlags) & ~kObjFlagOccupied;
                        pSearch->SetData(kObjDataFlags, val);
                        pSearch->TreeSim::Reset(GetBehavior(), GetTreeID(kOEP_main));
                    }
                }
            }
            else
            {
                RunTree(kOEP_cleanup, 0, NULL);
                SetData(kObjDataUseCount, 0);
                val = GetData(kObjDataFlags) & ~kObjFlagOccupied;
                SetData(kObjDataFlags, val);
                TreeSim::Reset(GetBehavior(), GetTreeID(kOEP_main));
            }
        }
        else
        {
            FTilePt loc;
            GetPlacementInfo(&loc, &level, &container, &slotNum, &inWorld);
            Pickup();
            if (!GetMiscFlag(kMF_Dead))
            {
                Reset(true);
                if (inWorld)
                {
                    Place(loc, level, container, slotNum);
                }
            }
        }
        fModule->SetIdleStatus(GetID(), -1);
        cSoundPlayer* sndPlayer = GetSoundPlayer();
        if (sndPlayer)
        {
            sndPlayer->QuietBySourceID(fID);
        }
        if (fModule->GetTutorialObject() == this)
        {
            fModule->SetTutorialObject(NULL);
        }
    }
}

void cXObject::SetHilite(int newHilite)
{
    newHilite &= HILITE_MASK;
    if (IsMultiTile())
    {
        cXMTObject* me = GetMTObject();
        if (me->IsDynamic())
        {
            if ((fMiscFlags & HILITE_MASK) != newHilite)
            {
                fMiscFlags &= ~HILITE_MASK;
                fMiscFlags |= newHilite;
            }
        }
        else
        {
            for (cXMTObject* srch = me->GetFirstMultiTileObject(); srch != NULL; srch = srch->GetNextMultiTileObject())
            {
                if ((srch->fMiscFlags & HILITE_MASK) != newHilite)
                {
                    srch->fMiscFlags &= ~HILITE_MASK;
                    srch->fMiscFlags |= newHilite;
                }
            }
        }
    }
    else
    {
        if ((fMiscFlags & HILITE_MASK) != newHilite)
        {
            fMiscFlags &= ~HILITE_MASK;
            fMiscFlags |= newHilite;
        }
    }
}

signed short cXObject::GetCurrentValue()
{
    signed short value;
    bool broken = false;
    if (IsMultiTile())
    {
        cXMTObject* mtobj = GetMTObject();
        if (mtobj == NULL)
            return 0;
        for (cXMTObject* srch = mtobj->GetFirstMultiTileObject(); srch != NULL; srch = srch->GetNextMultiTileObject())
        {
            broken = broken || srch->GetData(kObjDataRepairState) != 0;
        }
        value = mtobj->GetFirstMultiTileObject()->fData[kObjDataCurrentValue];
    }
    else if (!GuidIsOk(GetSelector()->GetGUID()))
    {
        value = 0;
    }
    else
    {
        value = fData[kObjDataCurrentValue];
        broken = fData[kObjDataRepairState] != 0;
    }
    if (broken)
    {
        value = value / 2;
    }
    return value;
}

bool cXObject::IsBuilt()
{
    signed short builtState = GetSemiAttr(kSemiAttrCurrentGraphicState);
    switch (builtState)
    {
        case kBuildStateCompleted:
            break;
        case kBuildStateUnknown1:
        case kBuildStateBeginning:
            return false;
        case kBuildStateRepair1:
        case kBuildStateRepair2:
            break;
    }
    return true;
}

void cXObject::SetFreeWill(bool b)
{
    sFreeWill = b;
    if (GetSimulator())
    {
        GetSimulator()->SetGlobal(cSimulator::kSimGlobalFreeWill, sFreeWill);
    }
}

void cXObject::SetFreeWillClassic(bool b)
{
    sFreeWillClassic = b;
    if (GetSimulator())
    {
        GetSimulator()->SetGlobal(cSimulator::kSimGlobalFreeWillClassic, sFreeWillClassic);
    }
}

void cXObject::DayPassed()
{
    UpdateAge();
    ApplyDepreciation();
}

void cXObject::ApplyDepreciation()
{
    const ObjDefinition* def;
    if (IsMultiTile())
    {
        cXMTObject* mtobj = GetMTObject();
        if (mtobj == NULL)
            return;
        if (mtobj->GetFirstMultiTileObject() != mtobj)
            return;
        ObjSelector* master = GetFolder()->GetMasterSelector(fObjSel);
        if (master == NULL)
            return;
        def = master->GetDefinition();
    }
    else
    {
        def = fDef;
    }
    if (def->selfDepreciating == 0)
    {
        if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalDepreciationOff) == 0)
        {
            signed short value = fData[kObjDataCurrentValue];
            if (value == def->price && def->initialDepreciation != 0)
            {
                value = value - def->initialDepreciation;
            }
            else
            {
                value = value - def->dailyDepreciation;
            }
            if (value < def->depreciationLimit)
                value = def->depreciationLimit;
            SetData(kObjDataCurrentValue, value);
        }
    }
}

void cXObject::UpdateAge()
{
    cSimulator* sim = GetSimulator();
    signed short age = sim->GetGlobal(cSimulator::kSimGlobalYear) - fData[kObjDataBirthYear];
    signed short monthAge = sim->GetGlobal(cSimulator::kSimGlobalMonth) - fData[kObjDataBirthMonth];
    signed short dayAge = sim->GetGlobal(cSimulator::kSimGlobalDay) - fData[kObjDataBirthDay];
    if (dayAge < 0)
        monthAge--;
    if (monthAge < 0)
    {
        monthAge += 12;
        age--;
    }
    SetData(kObjDataAge, age);
    SetData(kObjDataAgeInMonths, monthAge + age * 12);
}

cXObject* cXObject::GetObstacleAtLocation(FTilePt& loc, int level, bool findPortal)
{
    cXObject* obj = GetRootObject(loc, level);
    cXObject* door = NULL;
    while (obj != NULL && obj->CanIntersectPeople())
    {
        if (findPortal && obj->IsDoor())
            door = obj;
        obj = obj->GetNextObjectSibling();
    }
    if (obj == NULL && door != NULL)
        return door;
    return obj;
}

cXObject* cXObject::GetRootObject(FTilePt& loc, int level)
{
    CTilePt pt(loc, level);
    short objectID = GetObjectModule()->GetTileObjectID(pt);
    if (objectID == 0)
    {
        return NULL;
    }
    return GetObjectFromID(objectID);
}

void cXObject::GetPlacementInfo(FTilePt* loc, int* level, cXObject** container, short* slotNum, bool* inWorld)
{
    PlacementSpec ps(this);
    *loc = ps.location;
    *level = ps.level;
    *slotNum = ps.slotNum;
    *container = ps.container;
    *inWorld = ps.inWorld;
}

bool cXObject::IsInWorld() const
{
    if (fLocation.x.Integer() < 1 || fLocation.y.Integer() < 1)
    {
        return false;
    }
    return true;
}

void cXObject::GetPlacementSpec(PlacementSpec* ps)
{
    if (GetFixedWorld()->OutOfBounds(CTilePt(fLocation, 0)))
    {
        ps->inWorld = false;
        ps->location.Set(-1, -1);
    }
    else
    {
        ps->inWorld = true;
        ps->location = fLocation;
    }
    ps->level = fLevel;
    cXObject* sibRoot = this;
    while (sibRoot->GetPrevObjectSibling() != NULL)
    {
        sibRoot = sibRoot->GetPrevObjectSibling();
    }
    short id = sibRoot->fData[kObjDataHierContainerID];
    ps->container = GetObjectFromID(id);
    ps->slotNum = sibRoot->fData[kObjDataHierSlotNum];
    if (ps->slotNum != -1)
    {
        ps->slotNum -= 1;
        if (ps->slotNum == -1)
        {
            sibRoot->SetData(kObjDataHierSlotNum, -1);
        }
        else
        {
            E_ASSERT(ps->container != NULL && ps->slotNum >= 0 && ps->slotNum < ps->container->CountObjectSlots());
        }
    }
}

cXObject* cXObject::GetNextObjectSibling() { return HierGetChild(0); }

cXObject* cXObject::GetPrevObjectSibling()
{
    if (fData[kObjDataHierSlotNum] == 0)
    {
        return HierGetParent();
    }
    return NULL;
}

cXObject* cXObject::HierGetParent()
{
    short id = fData[kObjDataHierContainerID];
    return GetObjectFromID(id);
}

void cXObject::HierSetSite(const HierarchySite* newsite)
{
    if (!newsite->inWorld)
    {
        HierSever();
    }
    CTilePt pt(newsite->location, newsite->level);
    if (newsite->container == NULL)
    {
        if (newsite->inWorld)
        {
            GetObjectModule()->GetTileObjectID(pt);
            GetObjectModule()->SetTileObjectID(pt, fID);
            SetData(kObjDataHierSlotNum, -1);
            SetData(kObjDataHierContainerID, 0);
            SetLevel(newsite->level);
        }
    }
    else
    {
        eastl::vector<ObjectSlot, eastl::allocator>& slots = newsite->container->fHierSlots;
        int slotNum = newsite->slotNum;
        E_ASSERT(slotNum >= 0 && slotNum < slots.size());
        slots[slotNum].GetObjectID();
        slots[slotNum].SetObjectID(fID);
        SetData(kObjDataHierSlotNum, slotNum);
        SetData(kObjDataHierContainerID, newsite->container->fID);
        SetLevel(newsite->level);
    }
}

cXObject* cXObject::HierGetChild(int number)
{
    E_ASSERT(number >= 0 && number < fHierSlots.size());
    return GetObjectFromID(fHierSlots[number].GetObjectID());
}

void cXObject::HierGetSite(HierarchySite* site)
{
    short id = fData[kObjDataHierContainerID];
    site->container = GetObjectFromID(id);
    CTilePt pt = GetCTilePt();
    site->inWorld = !GetFixedWorld()->OutOfBounds(pt);
    site->slotNum = fData[kObjDataHierSlotNum];
    site->location = fLocation;
    site->level = fLevel;
}

void cXObject::HierSever()
{
    HierarchySite hs(this);
    if (hs.container != NULL)
    {
        E_ASSERT(hs.slotNum >= 0 && hs.slotNum < hs.container->fHierSlots.size());
        hs.container->fHierSlots[hs.slotNum].SetObjectID(0);
    }
    else if (hs.inWorld)
    {
        CTilePt pt(hs.location, hs.level);
        GetObjectModule()->SetTileObjectID(pt, 0);
    }
    SetData(kObjDataHierContainerID, 0);
    SetData(kObjDataHierSlotNum, -1);
}

cXObject* cXObject::HierGetObject(const HierarchySite* site)
{
    if (!site->inWorld)
    {
        return NULL;
    }
    if (site->container != NULL)
    {
        return site->container->HierGetChild(site->slotNum);
    }
    if (site->level < 1 || site->level > 3)
    {
        return NULL;
    }
    CTilePt pt(site->location, site->level);
    return GetObjectFromID(GetObjectModule()->GetTileObjectID(pt));
}

bool cXObject::IsContained()
{
    PlacementSpec ps(this);
    return ps.container != NULL;
}

signed short cXObject::GetContainerID()
{
    PlacementSpec ps(this);
    if (ps.container == NULL)
    {
        return 0;
    }
    return ps.container->GetID();
}

signed short cXObject::GetContainedSlotNum()
{
    PlacementSpec ps(this);
    return ps.slotNum;
}

cXObject* cXObject::GetContainer()
{
    cXObject* sibRoot = this;
    while (sibRoot->GetPrevObjectSibling())
    {
        sibRoot = sibRoot->GetPrevObjectSibling();
    }
    return GetObjectFromID(sibRoot->GetData(kObjDataHierContainerID));
}

ObjectSlot* cXObject::GetObjectSlot(int index)
{
    if (index < 0 || index >= CountObjectSlots())
    {
        return NULL;
    }
    return &fHierSlots[index + 1];
}

void cXObject::ExtractContainedSims()
{
    for (int nextSlot = 0; nextSlot < CountObjectSlots(); nextSlot++)
    {
        cXObject* containedItem = GetContainedObject(nextSlot);
        if (containedItem)
        {
            if (containedItem->IsPerson())
            {
                cXPerson* person = containedItem->GetPerson();
                person->Cleanup(NULL);
            }
            else
            {
                containedItem->ExtractContainedSims();
            }
        }
    }
}

bool cXObject::TestPlace(PlacementSpec* ps)
{
    cFixedWorld* world = GetFixedWorld();
    if (world->OutOfBounds(CTilePt(ps->location, 0)))
    {
        gPlacementError = kPlacementErrorOutOfBounds;
        return false;
    }
    cXPerson* person = GetPerson();
    CTilePt curLoc(fLocation, 0);
    int flags = GetFixedWorld()->GetFlags(CTilePt(ps->location, 1));
    bool isPerson = GetType() == kObjTypePerson;
    if (isPerson)
    {
        if ((flags & kTileFlagNotRoutable) && !person->IsGhost() && !m_bDirectControl)
        {
            if (!world->OutOfBounds(curLoc))
            {
                if (!(world->GetFlags(curLoc) & kTileFlagNotRoutable))
                {
                    if (person->IsChimp() || person->IsBoar())
                    {
                        gPlacementError = kPlacementErrorOutOfBounds;
                        return false;
                    }
                    if (_globals._pSelectedSim != person)
                    {
                        gPlacementError = kPlacementErrorOutOfBounds;
                        return false;
                    }
                    if (!CollisionMap::IsLocationGood(ps->location.ToWorldSpace2(), person->IsGhost(), true))
                    {
                        gPlacementError = kPlacementErrorOutOfBounds;
                        return false;
                    }
                }
            }
            else
            {
                gPlacementError = kPlacementErrorOutOfBounds;
                return false;
            }
        }
        else if ((flags & kTileFlagWater) && (person->IsChimp() || person->IsBoar()))
        {
            if (!world->OutOfBounds(curLoc))
            {
                if (!(world->GetFlags(curLoc) & kTileFlagWater))
                {
                    gPlacementError = kPlacementErrorOutOfBounds;
                    return false;
                }
            }
        }
    }
    else if ((flags & kTileFlagNotEditable) && (flags & kTileFlagNotRoutable))
    {
        if (GetDef()->guid != kGUID_cursor_tile)
        {
            gPlacementError = kPlacementErrorOutOfBounds;
            return false;
        }
    }
    if (ps->level < 1 || ps->level > 3)
    {
        gPlacementError = kPlacementErrorBadLevel;
        return false;
    }
    E_ASSERT(fData[kObjDataTurnIncrement] != 4 || (fData[kObjDataDirection] & 1) == 0);
    CTilePt pt(ps->location, ps->level);
    if (IsRoof())
    {
        if (GetFixedWorld()->HasRoof(CTilePt(ps->location, 1)))
        {
            gPlacementError = kPlacementErrorObjectInTheWay;
            return false;
        }
        ObjectIterator begin(CTilePt(ps->location, 0), ObjectIterator::kAll);
        for (ObjectIterator i(begin); !i.finished(); ++i)
        {
            if ((*i)->IsRoof())
            {
                gPlacementError = kPlacementErrorObjectInTheWay;
                return false;
            }
        }
    }
    else if (IsStructure() || IsDoor() || IsGate() || IsWindow())
    {
        cXMTObject* o1 = (cXMTObject*)this;
        ObjectIterator begin(CTilePt(ps->location, 0), ObjectIterator::kAll);
        for (ObjectIterator i(begin); !i.finished(); ++i)
        {
            if ((*i)->IsMultiTile())
            {
                if (IsStructure() || IsDoor() || IsGate() || IsWindow())
                {
                    cXMTObject* o2 = (cXMTObject*)*i;
                    if (o1->IsLeadObject())
                    {
                        if (o2->IsLeadObject())
                        {
                            if (o1->GetDirecion() == o2->GetDirecion())
                            {
                                gPlacementError = kPlacementErrorObjectInTheWay;
                                return false;
                            }
                        }
                        else
                        {
                            if (o1->GetDirecion() == o2->GetReverseDirecion())
                            {
                                gPlacementError = kPlacementErrorObjectInTheWay;
                                return false;
                            }
                        }
                    }
                }
            }
        }
    }
    if (PlacementSpec::sLookingForRoof)
    {
        if (!GetFixedWorld()->HasRoof(CTilePt(ps->location, 1)))
        {
            gPlacementError = kPlacementErrorMustBeInside;
            return false;
        }
    }
    if (!GetSelector()->GetIsPerson() && GetDef()->guid != kGUID_cursor_tile)
    {
        if (GetEORGlobals()->CheckForZeroExtentOverride(pt, this))
        {
            gPlacementError = kPlacementErrorObjectInTheWay;
            return false;
        }
    }
    else if (GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask)
    {
        bool bHasObjects = false;
        ObjectIterator objitr(pt, ObjectIterator::kAll);
        for (; !objitr.finished(); ++objitr)
        {
            cXObject* pTempOb = *objitr;
            if (pTempOb != this && !pTempOb->IsWindow() && pTempOb->GetDef()->guid != kGUID_cursor_tile)
            {
                bHasObjects = true;
                break;
            }
        }
        if (bHasObjects)
        {
            gPlacementError = kPlacementErrorObjectInTheWay;
            return false;
        }
    }
    signed short pflags = fData[kObjDataPlacementFlags];
    signed short wflags = fData[kObjDataWallPlacementFlags];
    if (!isPerson && !CheckWallFlags(ps->location, ps->level, fData[kObjDataDirection], wflags))
    {
        return false;
    }
    if (!isPerson && ps->container == NULL)
    {
        if (flags & kTileFlagWater)
        {
            if (!(pflags & kPlacementFlagAllowOnWater) && !(pflags & kPlacementFlagWaterSurface) &&
                !(pflags & kPlacementFlagAllowInWater) && !(pflags & kPlacementFlagRequireWater))
            {
                gPlacementError = kPlacementErrorCannotBeOnWater;
                return false;
            }
        }
        else if (pflags & kPlacementFlagRequireWater)
        {
            gPlacementError = kPlacementErrorMustBeOnWater;
            return false;
        }
    }
    if (!(pflags & kPlacementFlagAllowOnFloor))
    {
        if (!world->IsGrassAt(pt))
        {
            gPlacementError = kPlacementErrorCannotBeOnFloor;
            return false;
        }
    }
    if (!(pflags & kPlacementFlagAllowOnGrass))
    {
        if (ps->level == 1 && world->IsGrassAt(pt))
        {
            gPlacementError = kPlacementErrorCannotBeOnGrass;
            return false;
        }
    }
    signed short rmplValue = fData[kObjDataRoomPlacement];
    if (rmplValue != 0)
    {
        CTilePt pt(ps->location, ps->level);
        int isOutside = world->IsOutside(pt);
        if (rmplValue == 1 && !isOutside)
        {
            gPlacementError = kPlacementErrorMustBeOutside;
            return false;
        }
        if (rmplValue == 2 && isOutside)
        {
            gPlacementError = kPlacementErrorMustBeInside;
            return false;
        }
    }
    signed short allowedHeightFlags = fData[kObjDataAllowedHeightFlags];
    StdHeight height;
    if (ps->container == NULL)
    {
        if (!TestIntersection(ps->location, ps->level))
        {
            return false;
        }
        height = kHeightGround;
    }
    else
    {
        ObjectSlot* theSlot = ps->container->GetObjectSlot(ps->slotNum);
        if (theSlot == NULL)
        {
            gPlacementError = kPlacementErrorNoSuchSlot;
            return false;
        }
        if (theSlot->GetObjectID() != 0 && theSlot->GetObjectID() != GetID())
        {
            gPlacementError = kPlacementErrorObjectInTheWay;
            return false;
        }
        height = theSlot->GetHeight();
        for (int slotCount = ps->container->CountObjectSlots() - 1; slotCount >= 0; slotCount--)
        {
            ObjectSlot* otherSlot = ps->container->GetObjectSlot(slotCount);
            if (height == otherSlot->GetHeight() && otherSlot->GetObjectID() != 0 &&
                otherSlot->GetObjectID() != GetID() &&
                ((otherSlot->GetXOffset() == 0.0f && otherSlot->GetYOffset() == 0.0f) ||
                 (theSlot->GetXOffset() == 0.0f && theSlot->GetYOffset() == 0.0f)))
            {
                gPlacementError = kPlacementErrorObjectInTheWay;
                return false;
            }
        }
        if (ps->container->fData[kObjDataSupportStrength] < fData[kObjDataWeight])
        {
            gPlacementError = kPlacementErrorTooHeavy;
            return false;
        }
        cXObject* selfCheck = ps->container;
        while (selfCheck)
        {
            if (selfCheck == this)
            {
                gPlacementError = kPlacementErrorObjectInTheWay;
                return false;
            }
            selfCheck = selfCheck->GetContainer();
        }
    }
    if (height == kHeightUndefined || allowedHeightFlags == 0)
    {
        gPlacementError = kPlacementErrorBadHeight;
        return false;
    }
    if (!(allowedHeightFlags & ObjectSlot::GetHeightMask(height)))
    {
        gPlacementError = kPlacementErrorBadHeight;
        return false;
    }
    return true;
}

void cXObject::Place(PlacementSpec* ps)
{
    if (!ps->inWorld)
    {
        HierarchySite hs(this);
        HierSever();
        cXObject* sib = HierGetChild(0);
        if (sib)
        {
            sib->HierSever();
            sib->HierSetSite(&hs);
        }
    }
    else
    {
        HierarchySite hs(ps);
        cXObject* prior = HierGetObject(&hs);
        if (prior != this)
        {
            if (prior)
            {
                prior->HierSever();
            }
            HierSetSite(&hs);
            if (prior)
            {
                HierarchySite onTopOfMe(this, hs.location, 0);
                prior->HierSetSite(&onTopOfMe);
            }
        }
    }
}

void cXObject::Pickup()
{
    if (!IsMultiTile())
    {
        RunTree(kOEP_pickup, 0, NULL);
    }
    int x = fLocation.x.Integer();
    int y = fLocation.y.Integer();
    int dir = fData[kObjDataDirection];
    PlacementSpec newPs(true);
    cXObject* container = GetContainer();
    Place(&newPs);
    SetData(kObjDataContainerID, 0);
    SetData(kObjDataSlotNum, -1);
    FTilePt outOfBounds;
    outOfBounds.Set(-1, -1);
    SetLocation(outOfBounds, 1);
    SetData(kObjDataFlags, GetData(kObjDataFlags) & ~kObjFlagChairFacing);
    if (IsChair())
    {
        UpdateChairFacing(fModule, x + sXDirTable[dir], y + sYDirTable[dir], fLevel);
    }
    if (container)
    {
        container->RunTree(kOEP_placement, 0, NULL);
    }
}

bool cXObject::CanPlace(const FTilePt& loc, int level, cXObject* container, int slotNum)
{ return CanPlaceSingleTile(loc, level, container, slotNum); }

bool cXObject::CanPlaceSingleTile(const FTilePt& loc, int level, cXObject* container, int slotNum)
{
    PlacementSpec newPs(loc, level, container, slotNum);
    return TestPlace(&newPs);
}

void cXObject::Place(const FTilePt& loc, int level, cXObject* container, int slotNum)
{
    int newLevel = level;
    if (container)
    {
        newLevel = container->GetLevel();
    }
    int x = fLocation.x.Integer();
    int y = fLocation.y.Integer();
    int dir = fData[kObjDataDirection];
    PlacementSpec ps(true);
    Place(&ps);
    if (IsChair())
    {
        UpdateChairFacing(fModule, x + sXDirTable[dir], y + sYDirTable[dir], fLevel);
    }
    PlacementSpec newPs(loc, newLevel, container, slotNum);
    Place(&newPs);
    if (newPs.container)
    {
        SetData(kObjDataContainerID, newPs.container->GetID());
    }
    else
    {
        SetData(kObjDataContainerID, 0);
    }
    SetData(kObjDataSlotNum, newPs.slotNum);
    SetLocation(newPs.location, newPs.level);
    x = fLocation.x.Integer();
    y = fLocation.y.Integer();
    UpdateChairFacing(fModule, x, y, fLevel);
    if (IsChair())
    {
        UpdateChairFacing(fModule, x + sXDirTable[fData[kObjDataDirection]], y + sYDirTable[fData[kObjDataDirection]],
                          fLevel);
    }
    UpdateWallAdjacency();
    if (!IsMultiTile())
    {
        RunTree(kOEP_placement, 0, NULL);
    }
    if (container)
    {
        container->RunTree(kOEP_placement, 0, NULL);
    }
    if (!IsMultiTile())
    {
        SimObjectPlaced(GetISimInstance());
    }
}

SpriteSlot& cXObject::GetSpriteSlot()
{
    SpriteSlot* i = fSpriteSlots.begin();
    return *i;
}

SpriteSlot& cXObject::GetSpriteSlot(unsigned int index) { return fSpriteSlots[index]; }

void cXObject::UpdateChairFacing()
{
    CTilePt objPos = GetCTilePt();
    CTilePt pt = GetCTilePt();
    int x = objPos.GetX();
    int y = objPos.GetY();
    bool facingChairFound = false;
    cFixedWorld* world = GetFixedWorld();
    ObjectModule* module = GetObjectModule();
    for (int dirCnt = 0; dirCnt < kTileDirectionCount; dirCnt += 2)
    {
        pt.SetX(x + sXDirTable[dirCnt]);
        pt.SetY(y + sYDirTable[dirCnt]);
        if (!world->OutOfBounds(pt))
        {
            cXObject* obj = module->GetObjectFromID(module->GetTileObjectID(pt));
            while (obj && obj->HasZeroExtent())
            {
                obj = obj->GetNextObjectSibling();
            }
            if (obj)
            {
                int opposingDir = (dirCnt + 4) & TILE_DIRECTION_MASK;
                if (obj->IsChair() && opposingDir == obj->fData[kObjDataDirection])
                {
                    facingChairFound = true;
                    break;
                }
            }
        }
    }
    for (ObjectIterator i(this, ObjectIterator::kAll); !i.finished(); ++i)
    {
        cXObject* aboveObj = *i;
        unsigned char wasBitSet = (aboveObj->fData[kObjDataFlags] >> 8) & 1;
        signed short val = aboveObj->GetData(kObjDataFlags);
        if (facingChairFound)
        {
            aboveObj->SetData(kObjDataFlags, val | kObjFlagChairFacing);
        }
        else
        {
            aboveObj->SetData(kObjDataFlags, val & ~kObjFlagChairFacing);
        }
        if ((wasBitSet && !facingChairFound) || (!wasBitSet && facingChairFound))
        {
            if (aboveObj->GetTreeID(kOEP_eatingSurface))
            {
                aboveObj->RunTree(kOEP_placement, 0, NULL);
            }
        }
    }
}

void cXObject::UpdateChairFacing(ObjectModule* module, int x, int y, int level)
{
    CTilePt pt(x, y, level);
    if (GetFixedWorld()->OutOfBounds(pt))
    {
        return;
    }
    cXObject* baseObject = module->GetObjectFromID(module->GetTileObjectID(pt));
    if (baseObject == NULL)
    {
        return;
    }
    baseObject->UpdateChairFacing();
}

bool cXObject::TestIntersection(FTilePt& loc, int inLevel)
{
    int dirCnt;
    if (IsPerson() && GetPerson()->IsGhost())
    {
        return true;
    }
    int x = loc.x.Integer();
    int y = loc.y.Integer();
    cFixedWorld* const world = GetFixedWorld();
    ObjectModule* const module = GetObjectModule();
    FTileRect newRect;
    int iHaveZeroExtent = HasZeroExtent();
    int myExclusivePlacementFlags = GetData(kObjDataExclusivePlacementFlags);
    ComputeRect(loc, &newRect);
    for (dirCnt = 0; dirCnt < kTileDirectionCount + 1; dirCnt++)
    {
        CTilePt pt(x + sXDirTable[dirCnt], y + sYDirTable[dirCnt], inLevel);
        if (world->OutOfBounds(pt))
        {
            continue;
        }
        cXObject* obj = GetObjectFromID(module->GetTileObjectID(pt));
        for (; obj; obj = obj->GetNextObjectSibling())
        {
            if (IsPartOfMe(obj))
            {
                continue;
            }
            if (GetType() == kObjTypePerson)
            {
                if (obj->CanIntersectPeople())
                {
                    continue;
                }
                if (GetPerson()->IgnoringObject() == obj)
                {
                    continue;
                }
            }
            else if (obj->GetType() == kObjTypePerson)
            {
                if (obj->GetPerson()->IsGhost())
                {
                    continue;
                }
                if (CanIntersectPeople())
                {
                    continue;
                }
            }
            else
            {
                int itHasZeroExtent = obj->HasZeroExtent();
                if (iHaveZeroExtent || itHasZeroExtent)
                {
                    if (dirCnt != 8)
                    {
                        continue;
                    }
                    int flagsInCommon = myExclusivePlacementFlags & obj->GetData(kObjDataExclusivePlacementFlags);
                    if (flagsInCommon & kExclusivePlacementFlagFloor)
                    {
                        gPlacementError = kPlacementErrorObjectInTheWay;
                        return false;
                    }
                    if (iHaveZeroExtent && itHasZeroExtent)
                    {
                        TileWallsSegment seg1 = GetRequiredSegment();
                        TileWallsSegment seg2 = obj->GetRequiredSegment();
                        if (seg1 == seg2 && seg1 != kNoWalls)
                        {
                            if (IsStructure() || !obj->IsStructure())
                            {
                                gPlacementError = kPlacementErrorWallSegmentUnavailable;
                                return false;
                            }
                        }
                        continue;
                    }
                    if (flagsInCommon & kExclusivePlacementFlagWall)
                    {
                        gPlacementError = kPlacementErrorObjectInTheWay;
                        return false;
                    }
                    continue;
                }
            }
            if (!RunTree(kOEP_allowIntersection, obj->GetID(), NULL))
            {
                if (!obj->RunTree(kOEP_allowIntersection, GetID(), NULL))
                {
                    if (obj->fRect.Sect(newRect))
                    {
                        gPlacementError = kPlacementErrorObjectInTheWay;
                        gPlacementConflict = obj;
                        return false;
                    }
                }
            }
        }
    }
    if (!(GetData(kObjDataPlacementFlags) & kPlacementFlagAllowIntersectWall))
    {
        if (SectWall(&newRect, inLevel))
        {
            gPlacementError = kPlacementErrorWallInTheWay;
            return false;
        }
    }
    return true;
}

bool cXObject::IsPartOfMe(cXObject* obj) { return obj == this; }

void cXObject::ForceLocation() {}

void cXObject::ComputeRect(const FTilePt& inCenter, FTileRect* _outRect)
{
    GetTileWidth();
    int hwid = GetTileWidth() / 2;
    _outRect->SetWhole(inCenter.x.whole - hwid, inCenter.y.whole - hwid, inCenter.x.whole + hwid,
                       inCenter.y.whole + hwid);
    signed short footprintInsets = fDef->footprintInsetMask;
    signed short footprintExtensions = 0;
    if (GetType() == kObjTypePerson)
    {
        cXPerson* p = GetPerson();
        if (!(GetData(kObjDataDirection) & 1))
        {
            footprintExtensions = p->GetPersonData(cXPerson::kPersonDataFootprintExtensions);
        }
    }
    if (footprintInsets != 0 || footprintExtensions != 0)
    {
        int insets[4];
        insets[0] = footprintInsets & 0xf;
        insets[1] = (footprintInsets >> 4) & 0xf;
        insets[2] = (footprintInsets >> 8) & 0xf;
        insets[3] = (footprintInsets >> 12) & 0xf;
        if (footprintExtensions != 0)
        {
            insets[0] -= footprintExtensions & 0xf;
            insets[1] -= (footprintExtensions >> 4) & 0xf;
            insets[2] -= (footprintExtensions >> 8) & 0xf;
            insets[3] -= (footprintExtensions >> 12) & 0xf;
        }
        E_ASSERT(fData[kObjDataDirection] >= 0);
        E_ASSERT(fData[kObjDataDirection] < kTileDirectionCount);
        int dir = (kTileDirectionCount - fData[kObjDataDirection] % kTileDirectionCount) / 2;
        _outRect->top.whole += insets[dir % 4];
        _outRect->right.whole -= insets[(dir + 1) % 4];
        _outRect->bottom.whole -= insets[(dir + 2) % 4];
        _outRect->left.whole += insets[(dir + 3) % 4];
    }
}

void cXObject::SetLocation(const FTilePt& loc, int inLevel)
{
    FTilePt oldLoc = fLocation;
    if (!IsPerson())
    {
        GetFixedWorld()->GetInfluenceMap()->RemoveObjectFromMap(this);
    }
    fLocation.Set(loc);
    SetLevel(inLevel);
    bool skipUpdate = IsPerson();
    cXObject* container = GetContainer();
    while (!skipUpdate && container)
    {
        skipUpdate = container->IsPerson();
        container = container->GetContainer();
    }
    if (!skipUpdate)
    {
        GetFixedWorld()->GetInfluenceMap()->AddObjectToMap(this);
    }
    ComputeRect(fLocation, &fRect);
    signed short newRoom = GetFixedWorld()->ResolveRoomID(loc, inLevel);
    signed short oldRoom = fData[kObjDataRoom];
    SetData(kObjDataRoom, newRoom);
    if (oldRoom != newRoom && fData[kObjDataRoomImpact] != 0)
    {
        GlobalDispatch(kCommandRoomScoreChanged, oldRoom);
        GlobalDispatch(kCommandRoomScoreChanged, newRoom);
    }
    int numSlots = CountObjectSlots();
    for (int slotCnt = 0; slotCnt < numSlots; slotCnt++)
    {
        ObjectSlot* slot;
        cXObject* anObject = GetContainedObject(slotCnt);
        if (anObject)
        {
            slot = GetObjectSlot(slotCnt);
            if (slot)
            {
                EMat4 rotate = ObjectRotationTf(fData[kObjDataDirection]);
                FTilePt newLoc = WorldToIso(rotate * IsoFracsToWorld(slot->GetXOffset(), slot->GetYOffset()));
                newLoc += loc;
                anObject->SetLocation(newLoc, inLevel);
            }
            else
            {
                anObject->SetLocation(loc, inLevel);
            }
        }
    }
    if (oldLoc != fLocation)
    {
        if (fLocation.x.whole < 0 && fLocation.y.whole < 0)
        {
            if (_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget->NotifyMenuRemoveObj(this);
            }
        }
        GetSimulator()->GetPassiveInfluenceSystem()->MoveObjectInWorld(this);
    }
}

void cXObject::Turn(int notches)
{
    if (notches == 0 || fData[kObjDataTurnIncrement] == 0)
    {
        return;
    }

    int oldDir = fData[kObjDataDirection];
    signed short val = GetData(kObjDataDirection) + notches * GetData(kObjDataTurnIncrement);
    SetData(kObjDataDirection, val & TILE_DIRECTION_MASK);
    if (IsChair())
    {
        UpdateChairFacing(fModule, sXDirTable[oldDir] + fLocation.x.Integer(),
                          sYDirTable[oldDir] + fLocation.y.Integer(), fLevel);
        UpdateChairFacing(fModule, sXDirTable[fData[kObjDataDirection]] + fLocation.x.Integer(),
                          sYDirTable[fData[kObjDataDirection]] + fLocation.y.Integer(), fLevel);
    }
    UpdateWallAdjacency();
}

static float ApproxSqrt(float x)
{
    if (x <= 0.0f)
    {
        return 0.0f;
    }
    float s1 = 1.0f + 0.05f * x;
    s1 = 0.5f * (s1 + x / s1);
    float s2 = 0.5f * (s1 + x / s1);
    return s2;
}

float cXObject::CalcShortDistance(cXObject* to) const
{
    float fracIncs = 16.0f;
    float rsfracIncs = 1.0f / (fracIncs * fracIncs);
    float sdist = rsfracIncs * to->fLocation.SquareDist(fLocation);
    sdist = ApproxSqrt(sdist);
    return sdist;
}

float cXObject::CalcShortDistanceIn16thsOfTiles(cXObject* to)
{
    FTilePt location1 = fLocation;
    cXObject* container1 = GetContainer();
    if (container1)
    {
        if (container1->GetType() != kObjTypePerson)
        {
            location1.x.whole += 8;
            location1.y.whole += 8;
        }
    }
    else if (GetType() != kObjTypePerson)
    {
        location1.x.whole += 8;
        location1.y.whole += 8;
    }
    FTilePt location2 = to->GetLocation();
    cXObject* container2 = to->GetContainer();
    if (container2)
    {
        if (container2->GetType() != kObjTypePerson)
        {
            location2.x.whole += 8;
            location2.y.whole += 8;
        }
    }
    else if (to->GetType() != kObjTypePerson)
    {
        location2.x.whole += 8;
        location2.y.whole += 8;
    }
    float sdist = location2.SquareDist(location1);
    sdist = ApproxSqrt(sdist);
    return sdist;
}

float cXObject::CalcDistanceWithPentalties(cXObject* to) const
{
    static float sImpassiblePenalty = 5.0f;
    static float sOtherRoomPenalty = 10.0f;
    static float sShortDistanceCutoff = 5.0f;
    static float sTileDeltaToCheck = 2.0f;
    float shortDistance = CalcShortDistance(to);
    if (shortDistance < sShortDistanceCutoff)
    {
        return shortDistance;
    }
    float penalty = 0.0f;
    FTilePt toPoint;
    to->GetLocation(&toPoint);
    unsigned short startRoom = fData[kObjDataRoom];
    float deltaX = sTileDeltaToCheck * (toPoint.x.whole - fLocation.x.whole) / shortDistance;
    float deltaY = sTileDeltaToCheck * (toPoint.y.whole - fLocation.y.whole) / shortDistance;
    float testX = fLocation.x.whole + deltaX;
    float testY = fLocation.y.whole + deltaY;
    cFixedWorld* fixedWorld = GetFixedWorld();
    bool goingUp = false;
    bool bTestingY = false;
    if (fLocation.x.whole == toPoint.x.whole)
    {
        bTestingY = true;
        if (fLocation.y.whole < toPoint.y.whole)
        {
            goingUp = true;
        }
    }
    else if (fLocation.x.whole < toPoint.x.whole)
    {
        goingUp = true;
    }
    bool done = false;
    do
    {
        CTilePt test((int)testX >> 4, (int)testY >> 4, 1);
        if (fixedWorld->GetFlags(test) & kTileFlagNotRoutable)
        {
            penalty += sImpassiblePenalty;
        }
        else
        {
            unsigned short thisRoom = fixedWorld->GetRoom(test);
            if (thisRoom != startRoom)
            {
                penalty += sOtherRoomPenalty;
            }
        }
        testX += deltaX;
        testY += deltaY;
        if (bTestingY)
        {
            if (goingUp && testY > toPoint.y.whole)
            {
                done = true;
            }
            else if (!goingUp && testY < toPoint.y.whole)
            {
                done = true;
            }
        }
        else if (goingUp && testX > toPoint.x.whole)
        {
            done = true;
        }
        else if (!goingUp && testX < toPoint.x.whole)
        {
            done = true;
        }
    } while (!done);
    return shortDistance + penalty;
}

void cXObject::ReconHeader(ReconBuffer* r, int version)
{
    r->Recon32(&fRect.top.whole, 1);
    r->Recon32(&fRect.left.whole, 1);
    r->Recon32(&fRect.bottom.whole, 1);
    r->Recon32(&fRect.right.whole, 1);
    r->Recon32(&fLocation.x.whole, 1);
    r->Recon32(&fLocation.y.whole, 1);
    if (version >= 25)
    {
        r->ReconInt(&fLevel, 1);
    }
    if (version < 47)
    {
        r->Recon16(&fID, 1);
    }
    signed short simOn = 1;
    r->Recon16(&simOn, 1);
    if (version == 55)
    {
        r->ReconInt(&fMiscFlags, 1);
    }
}

void cXObject::ReconStream(ReconBuffer* r, int version, bool placeHolder)
{
    ReconHeader(r, version);
    if (version < 1)
    {
        r->Recon16(fAttrs, 8);
        r->Recon16(fTemp, 0x20);
    }
    signed short numAttrs = fNumAttr;
    r->Recon16(&numAttrs, 1);
    if (numAttrs > fNumAttr)
    {
        if (placeHolder)
        {
            delete[] fAttrs;
            fNumAttr = numAttrs;
            fAttrs = new signed short[numAttrs];
            r->Recon16(fAttrs, numAttrs);
        }
        else
        {
            signed short* pTempData = new signed short[numAttrs];
            r->Recon16(pTempData, numAttrs);
            for (int i = 0; i < fNumAttr; i++)
            {
                fAttrs[i] = pTempData[i];
            }
            delete[] pTempData;
        }
    }
    else
    {
        r->Recon16(fAttrs, numAttrs);
    }
    if (version >= 99)
    {
        signed short numSemiAttrs = fNumSemiAttr;
        r->Recon16(&numSemiAttrs, 1);
        if (numSemiAttrs > fNumSemiAttr)
        {
            if (placeHolder)
            {
                SAFE_DELETE_ARR(fSemiAttrs);
                fNumSemiAttr = numSemiAttrs;
                if (numSemiAttrs > 0)
                {
                    fSemiAttrs = new signed short[numSemiAttrs];
                    r->Recon16(fSemiAttrs, numSemiAttrs);
                }
            }
            else if (numSemiAttrs > 0)
            {
                signed short* pTempData = new signed short[numSemiAttrs];
                r->Recon16(pTempData, numSemiAttrs);
                for (int i = 0; i < fNumSemiAttr; i++)
                {
                    fSemiAttrs[i] = pTempData[i];
                }
                delete[] pTempData;
            }
            else
            {
                SAFE_DELETE_ARR(fSemiAttrs);
            }
        }
        else if (numSemiAttrs > 0)
        {
            r->Recon16(fSemiAttrs, numSemiAttrs);
        }
    }
    if (version >= 118)
    {
        signed short numStaticAttrs = fNumStaticAttr;
        r->Recon16(&numStaticAttrs, 1);
        if (numStaticAttrs > fNumStaticAttr)
        {
            if (placeHolder)
            {
                SAFE_DELETE_ARR(fStaticAttrs);
                fNumStaticAttr = numStaticAttrs;
                if (numStaticAttrs > 0)
                {
                    fStaticAttrs = new signed short[numStaticAttrs];
                    r->Recon16(fStaticAttrs, numStaticAttrs);
                }
            }
            else if (numStaticAttrs > 0)
            {
                signed short* pTempData = new signed short[numStaticAttrs];
                r->Recon16(pTempData, numStaticAttrs);
                for (int i = 0; i < fNumStaticAttr; i++)
                {
                    fStaticAttrs[i] = pTempData[i];
                }
                delete[] pTempData;
            }
            else
            {
                SAFE_DELETE_ARR(fStaticAttrs);
            }
        }
        else if (numStaticAttrs > 0)
        {
            r->Recon16(fStaticAttrs, numStaticAttrs);
        }
    }
    r->Recon16(fTemp, kNumTemps);
    fData.ReconStream(r, version);
    if (version <= 105)
    {
        signed short wasDirInc = 0;
        r->Recon16(&wasDirInc, 1);
    }
    fStack.ReconStream(r, version, GetFolder()->GetBehaviorFinder());
    fInstMatrix->DoStream(r, version);
    ReconSlots(r, version);
    signed short numDynSprites = fNumDynSprites;
    r->Recon16(&numDynSprites, 1);
    if (numDynSprites > fNumDynSprites)
    {
        if (placeHolder)
        {
            delete[] fDynSpriteFlags;
            fNumDynSprites = numDynSprites;
            fDynSpriteFlags = new signed short[fNumDynSprites];
        }
    }
    r->Recon16(fDynSpriteFlags, numDynSprites);
    if (placeHolder)
    {
        SetData(kObjDataDirection, 0);
    }
    if (GetISimInstance())
    {
        if (GetColorIndex())
        {
            GetISimInstance()->ModifyColor(GetColorIndex());
        }
    }
}

void cXObject::ReconSlots(ReconBuffer* r, int version)
{
    signed short objectID;
    signed short slotID;
    signed short reconSlotCount;
    if (version >= 5)
    {
        reconSlotCount = fHierSlots.size();
        r->Recon16(&reconSlotCount, 1);
        for (int n = 0; n < reconSlotCount; n++)
        {
            slotID = 0;
            objectID = 0;
            while (n >= (int)fHierSlots.size())
            {
                E_ASSERT(r->IsReading());
                fHierSlots.push_back(ObjectSlot());
            }
            slotID = 0;
            objectID = fHierSlots[n].GetObjectID();
            r->Recon16(&slotID, 1);
            r->Recon16(&objectID, 1);
            fHierSlots[n].SetObjectID(objectID);
        }
    }
}

int cXObject::ReconType() { return 'XOBJ'; }

bool cXObject::FindGoodLocation(const FindGoodLocationParams& fglp, FTilePt* outLoc)
{
    int directionToSelect = 0;
    if (!fglp.GetDirectionVector(&directionToSelect))
    {
        directionToSelect = -1;
    }
    cFixedWorld* const world = GetFixedWorld();
    ObjectModule* module = GetObjectModule();
    int xoff = 0;
    int yoff = 0;
    int outTiles = 0;
    int perimeter = world->GetXSize() * 4 + world->GetYSize() * 4;
    FTilePt startLoc;
    int level = fglp.GetLevel();
    if (!fglp.GetStartLocation(&startLoc))
    {
        GetEORGlobals()->GetCursorPosAsFtile(startLoc);
        if (GetFixedWorld()->OutOfBounds(CTilePt(startLoc, 0)))
        {
            int xMiddle = GetFixedWorld()->GetXSize() / 2;
            int yMiddle = GetFixedWorld()->GetYSize() / 2;
            CTilePt temp(xMiddle, yMiddle, 1);
            startLoc = temp.ToFTilePt();
        }
    }
    CTilePt center(startLoc, level);
    if (center.GetX() >= world->GetXSize() - 1)
    {
        center.SetX(world->GetXSize() - 2);
    }
    if (center.GetX() < 1)
    {
        center.SetX(1);
    }
    if (center.GetY() >= world->GetYSize() - 1)
    {
        center.SetY(world->GetYSize() - 2);
    }
    if (center.GetY() < 1)
    {
        center.SetY(1);
    }
    unsigned short origRoom = world->GetRoom(center);
    while (outTiles < perimeter)
    {
        CTilePt newLoc(center);
        newLoc += CTilePt(xoff, yoff, 0);
        bool goodSpot = true;
        if (world->OutOfBounds(newLoc))
        {
            goodSpot = false;
            outTiles++;
        }
        else
        {
            outTiles = 0;
        }
        if (goodSpot)
        {
            if (fglp.GetEditableTilesOnly() && !world->MayEditTile(newLoc))
            {
                goodSpot = false;
            }
            if (goodSpot && (fglp.GetPreferEmptyTiles() || fglp.GetPreferUnderRoof()))
            {
                signed short id = module->GetTileObjectID(newLoc);
                cXObject* tileObject = NULL;
                if (id)
                {
                    tileObject = module->GetObjectFromID(id);
                }
                if (goodSpot && fglp.GetPreferEmptyTiles() && id && !tileObject->IsWindow() &&
                    !tileObject->IsStructure() && !tileObject->IsRoof())
                {
                    goodSpot = false;
                }
            }
            if (goodSpot)
            {
                TileWalls tw = world->GetWall(newLoc);
                if (tw.HasDiagonal())
                {
                    goodSpot = false;
                }
                else if (fglp.GetStayInRoom() && origRoom != world->GetRoom(newLoc))
                {
                    goodSpot = false;
                }
                else if (!CanPlace(newLoc.ToFTilePt(), level, NULL, 0))
                {
                    goodSpot = false;
                }
            }
        }
        if (goodSpot)
        {
            *outLoc = newLoc.ToFTilePt();
            return true;
        }
        if (yoff < -0x40 || xoff < -0x40)
        {
            return false;
        }
        if (directionToSelect == -1)
        {
            if (yoff <= -xoff && yoff <= xoff)
            {
                xoff -= 1;
            }
            else if (yoff <= xoff && yoff > -xoff)
            {
                yoff -= 1;
            }
            else if (yoff > xoff && yoff >= -xoff)
            {
                xoff += 1;
            }
            else if (yoff > xoff && yoff < -xoff)
            {
                yoff += 1;
            }
        }
        else
        {
            switch (directionToSelect)
            {
                case 1:
                case 3:
                case 5:
                    break;
                case 0:
                case 4:
                    if (yoff > 0)
                    {
                        yoff = -yoff;
                    }
                    else
                    {
                        yoff = 1 - yoff;
                    }
                    break;
                case 2:
                case 6:
                    if (xoff > 0)
                    {
                        xoff = -xoff;
                    }
                    else
                    {
                        xoff = 1 - xoff;
                    }
                    break;
            }
        }
    }
    return false;
}

void cXObject::UpdateWallAdjacency()
{
    if (RequiresWallAdjacency())
    {
        cFixedWorld* world = GetFixedWorld();
        short newWallAdj = fData[kObjDataWallAdjacencyFlags];
        newWallAdj &= ~0x3F;
        CTilePt myLoc = GetCTilePt();
        if (!world->OutOfBounds(myLoc))
        {
            int rot = (-fData[kObjDataDirection] / 2) & 3;
            TileWalls tw = world->GetWall(myLoc);
            tw.Rotate(rot);
            if (tw.HasWall(kTopLeft))
            {
                newWallAdj |= 1;
            }
            if (tw.HasWall(kTopRight))
            {
                newWallAdj |= 4;
            }
            if (tw.HasWall(kBottomRight))
            {
                newWallAdj |= 2;
            }
            if (tw.HasWall(kBottomLeft))
            {
                newWallAdj |= 8;
            }
        }
        if (newWallAdj != fData[kObjDataWallAdjacencyFlags])
        {
            SetData(kObjDataWallAdjacencyFlags, newWallAdj);
            RunTree(kOEP_wallAdjacencyChanged, 0, NULL);
        }
    }
}

int cXObject::GetTileWidth()
{
    if (GetType() == kObjTypePerson)
    {
        cXPerson* person = GetPerson();
        if (person && person->IsGhost())
        {
            return 0;
        }
        return GetPersonWidth();
    }
    if (fDef->tileWidth == 0)
    {
        return 16;
    }
    return fDef->tileWidth;
}

bool cXObject::IsInteractionLeader()
{
    if (IsMultiTile() && GetDef()->interactionGroup > 0)
    {
        return false;
    }
    return true;
}

cXObject* cXObject::GetInteractionLeader()
{
    if (!IsInteractionLeader())
    {
        ObjDefinition* def = GetDef();
        signed short intGrp = -def->interactionGroup;
        cXMTObject* mt = GetMTObject();
        if (mt)
        {
            cXMTObject* srch = mt->GetFirstMultiTileObject();
            while (srch)
            {
                if (intGrp == srch->GetDef()->interactionGroup)
                {
                    return srch;
                }
                srch = srch->GetNextMultiTileObject();
            }
        }
    }
    return this;
}

bool cXObject::UserCanPickup()
{
    gPlacementError = kPlacementErrorNone;
    gPlacementConflict = NULL;
    if (GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
    {
        return true;
    }
    if (!(fData[kObjDataMovementFlags] & kMovementFlagUserCanMove))
    {
        gPlacementError = kPlacementErrorNotMovable;
        return false;
    }
    if (fData[kObjDataUseCount] > 0)
    {
        gPlacementError = kPlacementErrorInUse;
        return false;
    }
    if (IsOccupied())
    {
        gPlacementError = kPlacementErrorInUse;
        return false;
    }
    cXObject* pContainer = GetContainer();
    if (pContainer && pContainer->IsPerson())
    {
        gPlacementError = kPlacementErrorInUse;
        return false;
    }
    int guid = fObjSel ? fObjSel->GetGUID() : 0;
    switch (guid)
    {
        case kGUID_puppy_kitten_basket:
        case kGUID_Unknown0D4BA4C8:
            break;
        default:
            for (int n = CountObjectSlots() - 1; n >= 0; n--)
            {
                cXObject* obj = GetContainedObject(n);
                if (obj)
                {
                    if (!obj->UserCanPickup())
                    {
                        return false;
                    }
                }
            }
            break;
    }
    CTilePt loc = GetCTilePt();
    if (!GetFixedWorld()->OutOfGrid(loc) && !GetFixedWorld()->MayEditTile(loc))
    {
        gPlacementError = kPlacementErrorCannotEditTile;
        return false;
    }
    return true;
}

bool cXObject::UserCanDelete()
{
    if (GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
    {
        return true;
    }
    if (!cXObject::UserCanPickup())
    {
        return false;
    }
    if (!(fData[kObjDataMovementFlags] & kMovementFlagUserCanDelete))
    {
        return false;
    }
    for (int i = CountObjectSlots() - 1; i >= 0; i--)
    {
        if (GetContainedObject(i))
        {
            return false;
        }
    }
    return true;
}

bool cXObject::IsDeletedByEvict() { return HoodManager::ShouldObjectBeDeletedOnEvict(GetSelector()); }

bool cXObject::UserCanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum)
{
    gPlacementError = kPlacementErrorNone;
    gPlacementConflict = NULL;
    if (GetFixedWorld()->OutOfBounds(CTilePt(newLoc, 1)) || !GetFixedWorld()->MayEditTile(CTilePt(newLoc, 1)))
    {
        gPlacementError = kPlacementErrorOutOfBounds;
        return false;
    }
    if (!CanPlaceSingleTile(newLoc, inLevel, ontop, slotNum))
    {
        return false;
    }
    if (newLoc.x.Frac() != 8 || newLoc.y.Frac() != 8)
    {
        return false;
    }
    if (GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
    {
        return true;
    }
    if (ontop)
    {
        ObjectSlot* slot = ontop->GetObjectSlot(slotNum);
        if (slot)
        {
            switch (slot->GetHeight())
            {
                case kHeightNonStandard:
                case kHeightHand:
                case kHeightSitting:
                    gPlacementError = kPlacementErrorObjectInTheWay;
                    return false;
            }
        }
    }
    return true;
}

void cXObject::UserPlace(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum)
{
    Place(loc, inLevel, ontop, slotNum);
    if (!IsMultiTile())
    {
        RunTree(kOEP_userPlacement, 0, NULL);
        int N = CountObjectSlots();
        for (int i = 0; i < N; i++)
        {
            if (GetContainedObject(i))
            {
                GetContainedObject(i)->RunTree(kOEP_userPlacement, 0, NULL);
            }
        }
    }
}

void cXObject::UserPickup(bool)
{
    if (!IsMultiTile())
    {
        RunTree(kOEP_userPickup, 0, NULL);
        int N = CountObjectSlots();
        for (int i = 0; i < N; i++)
        {
            if (GetContainedObject(i))
            {
                GetContainedObject(i)->RunTree(kOEP_userPickup, 0, NULL);
            }
        }
    }
    Pickup();
}

bool cXObject::IsFromCatalog()
{
    ObjDefinition* def = GetDef();
    if (def->roomFlags != 0 || def->functionFlags != 0 || def->buildModeType != kBuildModeTypeNone)
    {
        return true;
    }
    return false;
}

bool cXObject::GetWasPlacedByPlayer() const { return (fData[kObjDataFlags] & kObjFlagPlacedByPlayer) != 0; }

void cXObject::SetWasPlacedByPlayer(bool value)
{
    short currflags = fData[kObjDataFlags];
    SetData(kObjDataFlags, value ? (currflags | kObjFlagPlacedByPlayer) : (currflags & ~kObjFlagPlacedByPlayer));
}

void cXObject::SetBeingKilled(bool value)
{
    short currflags = fData[kObjDataFlags];
    SetData(kObjDataFlags, value ? (currflags | kObjFlagBeingKilled) : (currflags & ~kObjFlagBeingKilled));
}

TileWallsSegment cXObject::GetRequiredSegment()
{
    TileWallsSegment seg = kNoWalls;
    switch (GetWallPlacementFlags() & (kWallPlacementFlagRequireTopRight | kWallPlacementFlagRequireBottomLeft))
    {
        case 0:
            break;
        case kWallPlacementFlagRequireTopRight:
            seg = kTopRight;
            break;
        case kWallPlacementFlagRequireBottomLeft:
            seg = kBottomLeft;
            break;
    }
    if (seg != kNoWalls && fData[kObjDataDirection] != 0)
    {
        seg = TileWalls::RotateSegment(seg, fData[kObjDataDirection] / 2);
    }
    return seg;
}

bool cXObject::CanChooseAutonomously()
{
    if (GetType() == kObjTypeSimType || !IsInteractionLeader())
    {
        return false;
    }
    const ITreeTable* treeTab = GetTreeTab();
    if (!treeTab)
    {
        return false;
    }
    for (int i = 0; i < treeTab->CountEntries(); i++)
    {
        const ITreeTableEntry* entry = treeTab->GetNthEntry(i);
        if (!entry->GetManualOnly() && !entry->GetDebugOnly())
        {
            return true;
        }
    }
    return false;
}

void cXObject::UpdateSimFlags()
{
    fModule->SetSimFlag(GetID(), ObjectModule::kSF_Independent, SimIndependent());
    fModule->SetSimFlag(GetID(), ObjectModule::kSF_HasAutonomous, CanChooseAutonomously());
}

int cXObject::GetWallBlockFlags()
{
    int flags = fData[kObjDataWallBlockFlags];
    if (flags)
    {
        int objDirection = fData[kObjDataDirection];
        flags <<= objDirection;
        flags |= flags >> kTileDirectionCount;
        flags &= (1 << kTileDirectionCount) - 1;
    }
    return flags;
}

int cXObject::GetWallBlockFlagsAtTile(const CTilePt& pt, int direction)
{
    cFixedWorld* const world = GetFixedWorld();
    ObjectModule* const module = GetObjectModule();
    if (world->OutOfBounds(pt))
    {
        return 0;
    }
    const TileWallStorage& tws = world->GetWallStorage(pt);
    int flags = 0;
    if (tws.mSegments & kTopLeft)
    {
        flags |= 1 << kTileDirectionWest;
    }
    if (tws.mSegments & kTopRight)
    {
        flags |= 1 << kTileDirectionNorth;
    }
    if (tws.mSegments & kBottomRight)
    {
        flags |= 1 << kTileDirectionEast;
    }
    if (tws.mSegments & kBottomLeft)
    {
        flags |= 1 << kTileDirectionSouth;
    }
    ObjectIterator oi(module->GetObjectFromID(module->GetTileObjectID(pt)), ObjectIterator::kAll);
    while (!oi.finished())
    {
        if ((*oi)->GetData(kObjDataWallBlockFlags))
        {
            int blockFlags = (*oi)->GetWallBlockFlags();
            flags |= blockFlags;
        }
        ++oi;
    }
    if (direction)
    {
        flags <<= (kTileDirectionCount - direction);
        flags |= flags >> kTileDirectionCount;
        flags &= (1 << kTileDirectionCount) - 1;
    }
    return flags;
}

FTilePt cXObject::GetAverageLocation() const
{
    FTilePt loc;
    GetLocation(&loc);
    return loc;
}

int cXObject::GetLevel() const { return fLevel; }

void cXObject::SetLevel(int level) { fLevel = level; }

CTilePt cXObject::GetCTilePt() const { return CTilePt(fLocation.x.Integer(), fLocation.y.Integer(), fLevel); }

TreeReturnCode cXObject::SyncObjectIsReady(signed char data_arg, float* animPosOverrideSecs)
{
    short id;
    short data;
    short owner;
    if (animPosOverrideSecs)
    {
        *animPosOverrideSecs = 0.0f;
    }
    id = 0;
    GetShortComboValue(data_arg, &owner, &data);
    InterpValue(owner, data, NULL, NULL, &id, NULL);
    cXObject* newSyncObject = GetObjectModule()->GetObjectFromID(id);
    if (!newSyncObject || newSyncObject == this)
    {
        m_SyncObject = NULL;
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = false;
        m_SyncAnimStartFrame = _framecount;
        return kError;
    }
    if (m_SyncObject != newSyncObject)
    {
        m_SyncObject = newSyncObject;
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = true;
        m_SyncAnimStartFrame = _framecount;
    }
    else
    {
        m_SyncTimeOut += _dt;
    }
    if (m_SyncObject->GetSyncObject() == this)
    {
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = false;
        if (!m_SyncObject->WaitingForSync())
        {
            m_SyncObject->ClearSyncObject();
            ClearSyncObject();
            if (animPosOverrideSecs)
            {
                if (_framecount != m_SyncAnimStartFrame)
                {
                    *animPosOverrideSecs = _dt * (_framecount - m_SyncAnimStartFrame);
                }
            }
        }
        else
        {
            m_SyncObject->SetSyncAnimStartFrame(_framecount);
        }
        return kTrueComplete;
    }
    if (m_SyncTimeOut >= 3.0f)
    {
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = false;
        return kTrueComplete;
    }
    return kEngaged;
}

bool cXObject::SetSyncObject(signed char data_arg, cXObject* owner_object)
{
    short id = 0;
    short data;
    short owner;
    GetShortComboValue(data_arg, &owner, &data);
    owner_object->InterpValue(owner, data, NULL, NULL, &id, NULL);
    cXObject* newSyncObject = GetObjectModule()->GetObjectFromID(id);
    if (!newSyncObject || newSyncObject == this)
    {
        m_SyncObject = NULL;
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = false;
        return false;
    }
    if (m_SyncObject != newSyncObject)
    {
        m_SyncObject = newSyncObject;
        m_SyncTimeOut = 0.0f;
        m_WaitingForSync = true;
    }
    return true;
}

bool cXObject::SyncObjectIsReady(float* animPosOverrideSecs)
{
    if (animPosOverrideSecs)
    {
        *animPosOverrideSecs = 0.0f;
    }
    m_SyncTimeOut += _dt;
    if (m_SyncObject->GetSyncObject() == this)
    {
        m_WaitingForSync = false;
        m_SyncTimeOut = 0.0f;
        if (!m_SyncObject->WaitingForSync())
        {
            m_SyncObject->ClearSyncObject();
            ClearSyncObject();
            if (animPosOverrideSecs)
            {
                if (_framecount != m_SyncAnimStartFrame)
                {
                    *animPosOverrideSecs = _dt * (_framecount - m_SyncAnimStartFrame);
                }
            }
        }
        else
        {
            m_SyncObject->SetSyncAnimStartFrame(_framecount);
        }
        return true;
    }
    if (m_SyncTimeOut >= 3.0f)
    {
        m_WaitingForSync = false;
        m_SyncTimeOut = 0.0f;
        return true;
    }
    return false;
}

bool cXObject::RunTree(ObjEntryPoint ep, short stackObjectID, short* locals)
{
    short treeID = GetFnTable()->GetTreeID(ep);
    if (treeID == 0)
    {
        return false;
    }
    return RunCheckTree(GetBehavior(), stackObjectID, treeID, locals);
}

bool cXObject::IsVehicle() { return GetType() == kObjTypeVehicle; }

bool cXObject::IsPerson() { return GetType() == kObjTypePerson; }

unsigned char cXObject::GetColorIndex() const { return const_cast<cXObject*>(this)->GetData(kObjDataColorIndex); }

unsigned char cXObject::SetColorIndex(unsigned char index)
{
    const unsigned char prev = GetColorIndex();
    SetData(kObjDataColorIndex, index);
    return prev;
}

bool cXObject::IsInteractionTile(bool inWorldOnly)
{
    if (inWorldOnly && !IsInWorld())
    {
        return false;
    }
    if (fDef->buildModeType == kBuildModeTypeWindow)
    {
        return false;
    }
    if (fDef->type == kObjTypePerson)
    {
        return true;
    }
    if (fDef->IsSingleTile())
    {
        return true;
    }
    if (fDef->interactionGroup < 0)
    {
        return true;
    }
    if (fDef->buildModeType == kBuildModeTypeDoor)
    {
        return false;
    }
    return GetTreeID(kOEP_mtAdjUpdate) != 0;
}

void cXObject::GetNumTiles(int& x, int& y)
{
    x = 1;
    y = 1;
}

bool cXObject::ContainsData(int index) { return fData.Contains(index); }

void cXObject::ClearAttributes()
{
    if (fAttrs)
        delete[] fAttrs;
    fNumAttr = GetDef()->numAttributes;
    if (fNumAttr == 0)
        fNumAttr = 8;
    fAttrs = new signed short[fNumAttr];
}

EdithVariableSet::EdithVariableSet()
{
    m_FastArray[0] = 0;
    m_FastArray[1] = 0;
    m_FastArray[2] = 0;
    m_FastArray[4] = 0;
    m_FastArray[5] = 0;
    m_FastArray[3] = 0;
    m_FastArray[6] = 0;
    m_FastArray[7] = 0;
}

EdithVariableSet::EdithVariableSet(const EdithVariableSet& edithVarSet)
    : m_InstanceVariableMap(edithVarSet.m_InstanceVariableMap), m_Category(edithVarSet.m_Category)
{
    for (int i = 0; i < kFastArraySize; i++)
    {
        m_FastArray[i] = edithVarSet.m_FastArray[i];
    }
}

void EdithVariableSet::Initialize(cXObject* pObject)
{
    s_serializing = 1;
    s_CategoryVariableMapSet.reserve(18);
    m_Category = pObject->GetType();
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* pCatVariableMap = GetCategoryVariableMap(m_Category);
    if (pCatVariableMap == NULL)
    {
        pCatVariableMap = CreateCategoryVariableMap(m_Category);
        pCatVariableMap->reserve(46);
    }
    m_InstanceVariableMap.reserve(s_ForcedInstanceVarsCount);
    eastl::pair<unsigned long, short> elem;
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* map;
    for (int i = 0; i < kNumVariables; i++)
    {
        if (s_VariablesUsed[i])
        {
            elem.first = i;
            switch (i)
            {
                case cXObject::kObjDataLastSlotNum:
                    elem.second = pObject->fHierSlots.size() - 1;
                    map = &m_InstanceVariableMap;
                    break;
                case cXObject::kObjDataRoom:
                case cXObject::kObjDataCategory:
                    elem.second = 0;
                    map = &m_InstanceVariableMap;
                    break;
                case cXObject::kObjDataSlotNum:
                case cXObject::kObjDataHierSlotNum:
                    elem.second = -1;
                    map = &m_InstanceVariableMap;
                    break;
                case cXObject::kObjDataObjectID:
                    elem.second = pObject->fID;
                    map = &m_InstanceVariableMap;
                    break;
                case cXObject::kObjDataRoomImpact:
                    elem.second = 0;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataBirthYear:
                    elem.second = GameTime::GameStartYear;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataBirthMonth:
                    elem.second = GameTime::GameStartMonth;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataBirthDay:
                    elem.second = GameTime::GameStartDay;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataBirthHour:
                    elem.second = GameTime::GameStartHour;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataTurnIncrement:
                    elem.second = 2;
                    map = pCatVariableMap;
                    break;
                case cXObject::kObjDataUnknown49:
                    elem.second = 50;
                    map = pCatVariableMap;
                    break;
                default:
                    elem.second = 0;
                    if (s_IsForcedInstanceVariable[i])
                    {
                        map = &m_InstanceVariableMap;
                    }
                    else
                    {
                        map = pCatVariableMap;
                    }
                    break;
            }
            map->insert(elem);
        }
    }
    m_FastArray[0] = (*this)[cXObject::kObjDataFlags];
    m_FastArray[1] = (*this)[cXObject::kObjDataLockoutCount];
    m_FastArray[2] = (*this)[cXObject::kObjDataRoom];
    m_FastArray[3] = (*this)[cXObject::kObjDataHidden];
    m_FastArray[4] = (*this)[cXObject::kObjDataDirection];
    m_FastArray[5] = (*this)[cXObject::kObjDataGraphic];
    m_FastArray[6] = (*this)[cXObject::kObjDataScore];
    m_FastArray[7] = (*this)[cXObject::kObjDataDirtyLevel];
    s_serializing = 0;
}

EdithVariableSet::~EdithVariableSet() {}

signed char EdithVariableSet::s_indexLookup[kNumVariables] = {
    5,  4,  -1, -1, -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 1,  -1, -1, -1, 2,  -1, -1, -1, -1, 3,  -1, -1, -1, -1, 7,  -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6,  -1, -1, -1, -1, -1
};

const short EdithVariableSet::s_InvalidReference = 0;

const signed short& EdithVariableSet::operator[](int index) const
{
    if (!s_serializing)
    {
        int remap_index = s_indexLookup[index];
        if (remap_index >= 0)
        {
            return const_cast<signed short&>(m_FastArray[remap_index]);
        }
    }
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::const_iterator searchIter =
        m_InstanceVariableMap.find(index);
    if (searchIter != m_InstanceVariableMap.end())
    {
        return searchIter.value();
    }
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* pCatVariableMap = GetCategoryVariableMap(m_Category);
    searchIter = pCatVariableMap->find(index);
    if (searchIter != pCatVariableMap->end())
    {
        return searchIter.value();
    }
    return const_cast<short&>(s_InvalidReference);
}

signed short& EdithVariableSet::WriteVar(int index, short val)
{
    if (!s_serializing)
    {
        int remap_index = s_indexLookup[index];
        if (remap_index >= 0)
        {
            m_FastArray[remap_index] = val;
            return m_FastArray[remap_index];
        }
    }
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator searchIter = m_InstanceVariableMap.end();
    if (s_IsForcedInstanceVariable[index])
    {
        searchIter = m_InstanceVariableMap.find(index);
        if (searchIter != m_InstanceVariableMap.end())
        {
            if (val != searchIter.value())
            {
                searchIter.value() = val;
            }
            return searchIter.value();
        }
    }
    else if (s_VariablesUsed[index])
    {
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* pCatVariableMap =
            GetCategoryVariableMap(m_Category);
        searchIter = pCatVariableMap->find(index);
        if (searchIter != pCatVariableMap->end())
        {
            if (val == searchIter.value())
            {
                RemoveInstanceVariable(index);
                return searchIter.value();
            }
            searchIter = m_InstanceVariableMap.find(index);
            if (searchIter != m_InstanceVariableMap.end())
            {
                if (val != searchIter.value())
                {
                    searchIter.value() = val;
                }
                return searchIter.value();
            }
            eastl::pair<unsigned long, short> newElem(index, val);
            m_InstanceVariableMap.insert(newElem);
            return m_InstanceVariableMap[index];
        }
    }
    return const_cast<short&>(s_InvalidReference);
}

void EdithVariableSet::ReconStream(ReconBuffer* r, int)
{
    s_serializing = 1;
    if (r->IsWriting() || r->IsCounting())
    {
        WriteVar(cXObject::kObjDataFlags, m_FastArray[0]);
        WriteVar(cXObject::kObjDataLockoutCount, m_FastArray[1]);
        WriteVar(cXObject::kObjDataRoom, m_FastArray[2]);
        WriteVar(cXObject::kObjDataHidden, m_FastArray[3]);
        WriteVar(cXObject::kObjDataDirection, m_FastArray[4]);
        WriteVar(cXObject::kObjDataGraphic, m_FastArray[5]);
        WriteVar(cXObject::kObjDataScore, m_FastArray[6]);
        WriteVar(cXObject::kObjDataDirtyLevel, m_FastArray[7]);
        ReconKeyBitSet(r, m_InstanceVariableMap.begin());
        for (simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator itor =
                 m_InstanceVariableMap.begin();
             itor != m_InstanceVariableMap.end(); ++itor)
        {
            r->Recon16(&itor.value(), 1);
        }
    }
    else
    {
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short> tmpSet;
        signed char variableCount = ReconKeyBitSet(r, tmpSet.begin());
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator iter = tmpSet.begin();
        for (int i = 0; i < variableCount; i++, ++iter)
        {
            eastl::pair<unsigned long, short> dataPair;
            dataPair.first = iter.key();
            r->Recon16(&dataPair.second, 1);
            Insert(dataPair);
        }
        ShrinkToExactSize(m_InstanceVariableMap);
        m_FastArray[0] = (*this)[cXObject::kObjDataFlags];
        m_FastArray[1] = (*this)[cXObject::kObjDataLockoutCount];
        m_FastArray[2] = (*this)[cXObject::kObjDataRoom];
        m_FastArray[4] = (*this)[cXObject::kObjDataDirection];
        m_FastArray[5] = (*this)[cXObject::kObjDataGraphic];
        m_FastArray[3] = (*this)[cXObject::kObjDataHidden];
        m_FastArray[6] = (*this)[cXObject::kObjDataScore];
        m_FastArray[7] = (*this)[cXObject::kObjDataDirtyLevel];
    }
    s_serializing = 0;
}

signed short& EdithVariableSet::Insert(const eastl::pair<unsigned long, short>& v)
{
    eastl::pair<simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator, bool> insertResult(
        m_InstanceVariableMap.end(), false);
    if (s_VariablesUsed[v.first])
    {
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* pCatVariableMap =
            GetCategoryVariableMap(m_Category);
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator iter = pCatVariableMap->find(v.first);
        if (iter == pCatVariableMap->end() && !s_IsForcedInstanceVariable[v.first])
        {
            insertResult = pCatVariableMap->insert(v);
        }
        else if ((iter == pCatVariableMap->end() && s_IsForcedInstanceVariable[v.first]) || v.second != iter.value())
        {
            iter = m_InstanceVariableMap.find(v.first);
            if (iter == m_InstanceVariableMap.end() ||
                (iter != m_InstanceVariableMap.end() && v.second != iter.value()))
            {
                insertResult = m_InstanceVariableMap.insert(v);
            }
            else if (v.second == iter.value())
            {
                insertResult.first = iter;
            }
        }
        else if (iter != pCatVariableMap->end() && v.second == iter.value())
        {
            RemoveInstanceVariable(v.first);
            insertResult.first = iter;
        }
        else if (iter == pCatVariableMap->end()) {}
        return insertResult.first.value();
    }
    return const_cast<short&>(s_InvalidReference);
}

bool EdithVariableSet::RemoveInstanceVariable(unsigned char index)
{
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator iter = m_InstanceVariableMap.find(index);
    if (iter != m_InstanceVariableMap.end())
    {
        m_InstanceVariableMap.erase(iter);
        ShrinkToExactSize(m_InstanceVariableMap);
        return true;
    }
    return false;
}

void EdithVariableSet::ShrinkToExactSize(simstd::byte_key_map<EdithVariableSet::kNumVariables, short>& mapToShrink)
{
    if (mapToShrink.size() < mapToShrink.capacity())
    {
        simstd::byte_key_map<EdithVariableSet::kNumVariables, short> temp(mapToShrink);
        mapToShrink.swap(temp);
    }
}

int EdithVariableSet::ReconKeyBitSet(ReconBuffer* r,
                                     simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator it)
{
    eastl::bitset<kNumVariables>* pBitSet = it._M_base_bitset;
    int curWord = 0;
    signed char* pFirstByte = (signed char*)pBitSet;
    if (r->IsWriting() || r->IsCounting())
    {
        while (curWord < 3)
        {
            if (curWord + 1 == 3)
            {
                r->Recon8(pFirstByte + 3, 1);
            }
            else
            {
                r->Recon32((int*)pFirstByte, 1);
            }
            curWord++;
            pFirstByte = (signed char*)&pBitSet->mWord[curWord];
        }
    }
    else
    {
        pBitSet->reset();
        while (curWord < 3)
        {
            if (curWord + 1 == 3)
            {
                r->Recon8(pFirstByte + 3, 1);
            }
            else
            {
                r->Recon32((int*)pFirstByte, 1);
            }
            curWord++;
            pFirstByte = (signed char*)&pBitSet->mWord[curWord];
        }
    }
    return pBitSet->count();
}

void EdithVariableSet::Reset()
{
    for (simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator iter = m_InstanceVariableMap.begin();
         iter != m_InstanceVariableMap.end(); ++iter)
    {
        iter.value() = 0;
    }
}

bool EdithVariableSet::Contains(int index)
{
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>::iterator iter = m_InstanceVariableMap.find(index);
    if (iter != m_InstanceVariableMap.end())
    {
        return true;
    }
    simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* pCatVariableMap = GetCategoryVariableMap(m_Category);
    iter = pCatVariableMap->find(index);
    return iter != pCatVariableMap->end();
}

simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* EdithVariableSet::GetCategoryVariableMap(
    unsigned short categoryIndex)
{
    simstd::byte_key_map<18, simstd::byte_key_map<EdithVariableSet::kNumVariables, short> >::iterator iter;
    iter = s_CategoryVariableMapSet.find(categoryIndex);
    if (iter != s_CategoryVariableMapSet.end())
    {
        return &iter.value();
    }
    return NULL;
}
simstd::byte_key_map<EdithVariableSet::kNumVariables, short>* EdithVariableSet::CreateCategoryVariableMap(
    unsigned short categoryIndex)
{
    simstd::byte_key_map<18, simstd::byte_key_map<EdithVariableSet::kNumVariables, short> >::iterator iter;
    iter = s_CategoryVariableMapSet.find(categoryIndex);
    if (iter != s_CategoryVariableMapSet.end())
    {
        return &iter.value();
    }
    eastl::pair<unsigned long, simstd::byte_key_map<EdithVariableSet::kNumVariables, short> > newEntry;
    newEntry.first = categoryIndex;
    s_CategoryVariableMapSet.insert(newEntry);
    return &s_CategoryVariableMapSet[categoryIndex];
}

void cXObject::SimObjectPlaced(ISimInstance* pInstance)
{
    if (pInstance)
    {
        cXObject* obj = pInstance->GetXOb();
        if (!pInstance->GetIsPerson())
        {
            ISimInstance* pISim = pInstance;
            if (pISim)
            {
                pISim->SetCursFlags(pInstance->GetCursFlags() & ~(kCursFlagHeld | kCursFlagFollowsContainer));
                pISim->SetObjOrient();
                cXObject* pContained = obj->GetContainedObject(0);
                while (pContained)
                {
                    ISimInstance* pISimContained = pContained->GetISimInstance();
                    if (pISimContained)
                    {
                        pISimContained->SetCursFlags(pInstance->GetCursFlags() &
                                                     ~(kCursFlagHeld | kCursFlagFollowsContainer));
                        pISimContained->SetObjOrient();
                    }
                    pContained = pContained->GetContainedObject(0);
                }
            }
        }
    }
}

bool cXObject::IsOwnedBy(Neighbor* n)
{
    int maxValue = 0x80000000;
    int maxKey = -1;
    for (int i = 0; i < fInstMatrix->CountKeys(); i++)
    {
        int key = fInstMatrix->GetNthKey(i);
        int value = fInstMatrix->GetValue(key, 0);
        if (value > maxValue)
        {
            maxValue = value;
            maxKey = key;
        }
    }
    if (maxValue > (int)0x80000000 && maxKey == n->GetID())
        return true;
    return false;
}

CatalogResource* cXObject::GetObjectCatalogResource()
{
    signed short catalogID = GetData(kObjDataCatalogID);
    ObjSelector* master = GetSelector()->GetMasterSelector();
    if (catalogID >= 2000 && catalogID <= 2063)
    {
        CatalogResource* cr = CatalogResource::CreateInstance();
        cr->Load(master, catalogID, master->GetIsPerson());
        fCatalogResource = cr;
    }
    else
    {
        fCatalogResource = master->GetSelectorCatalogResource();
    }
    return fCatalogResource;
}

ELocString cXObject::GetObjectCatalogName()
{
    CatalogResource* cr = GetObjectCatalogResource();
    return cr->GetName();
}

ELocString cXObject::GetObjectCatalogShortName()
{
    CatalogResource* cr = GetObjectCatalogResource();
    return cr->GetShortName();
}

void cXObject::SetObjAnimFlag(cXObject::ObjAnimFlags flag, bool on)
{
    signed short tempFlags = GetData(kObjDataObjAnimFlags);
    if (on)
        tempFlags |= flag;
    else
        tempFlags &= ~flag;
    SetData(kObjDataObjAnimFlags, tempFlags);
}

void cXObject::ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier)
{
    if (GetTreeID(kOEP_weatherEffects))
    {
        Weather::Armor armor;
        CalcArmorAgainstDamage(damage, armor);
        signed short params[8];

        memset(params, 0, sizeof(params));
        for (int i = 0; i < 3; i++)
        {
            if (armor.nAmount[i] < nArmorMultiplier * 255)
            {
                int v = params[0] + damage.nAmount[i] - armor.nAmount[i];
                params[0] = v < 0 ? 0 : v;
            }
        }
        if (params[0] > 0)
            RunTree(kOEP_weatherEffects, 0, params);
    }
}

void cXObject::CalcArmorAgainstDamage(const Weather::DamageEvent& damage, Weather::Armor& armor)
{
    int roomWall = kStyleNone;
    int roomRoof = kStyleNone;
    if (!IsRoof())
    {
        if (IsStructure() || IsPortal())
        {
            cXMTObject* pMTObject = GetMTObject()->GetFirstMultiTileObject();
            roomWall = kStyleMakeshift;
            if (pMTObject->GetData(kObjDataRoom) == 0)
                roomWall = kStyleNone;
            if (roomWall > 0)
            {
                if (pMTObject->GetNextMultiTileObject()->GetData(kObjDataRoom) == 0)
                    roomWall = kStyleNone;
            }
        }
        else
        {
            Room* room = GetRoomManager()->GetRoom(fData[kObjDataRoom]);
            if (room)
            {
                roomWall = room->m_LowestWallStyle;
                roomRoof = room->m_LowestRoofStyle;
            }
            if (roomRoof == kStyleNone)
            {
                CTilePt pt = GetCTilePt();
                if (!GetFixedWorld()->OutOfBounds(pt) && GetFixedWorld()->HasRoof(pt))
                    roomRoof = kStyleMakeshift;
            }
        }
    }
    armor.nAmount[0] = 0;
    armor.nAmount[1] = 0;
    armor.nAmount[2] = 0;
    armor.nAmount[3] = 0;
    if (roomWall > 0 && roomRoof > 0)
    {
        armor.nAmount[0] = damage.nAmount[0];
        armor.nAmount[1] = damage.nAmount[1];
        armor.nAmount[3] = damage.nAmount[3];
    }
    else if (roomWall > 0)
    {
        armor.nAmount[0] = damage.nAmount[0] / 2;
    }
    else if (roomRoof > 0)
    {
        armor.nAmount[1] = damage.nAmount[1];
        armor.nAmount[3] = damage.nAmount[3];
    }
}

void cXObject::CalcRoomScoreImpact()
{
    if (IsMultiTile())
    {
        if (!GetMTObject()->IsLeadObject())
        {
            return;
        }
    }

    if (GetData(kObjDataRoomImpact) == 0)
    {
        float impact = GetStyle();
        if (IsStructure() || IsPortal() || IsRoof())
        {
            impact *= 0.5f;
        }
        else if (IsPerson())
        {
            impact = 0.0f;
        }
        else if (GetDef()->buildModeType == kBuildModeTypeDecor)
        {
            impact *= 1.25f;
        }
        short realImpact = 0.5f + impact;
        SetData(kObjDataRoomImpact, realImpact);
    }
}
