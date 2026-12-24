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
#include "target/game/simulator/core/objectitem.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/utility/coordconversions.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/walls.h"

const bool EdithVariableSet::s_VariablesUsed[kNumVariables] = {
    true, true, true, true,  true,  true, true, true, true,  true, true, true, true, true, true, true, true, true,
    true, true, true, true,  false, true, true, true, true,  true, true, true, true, true, true, true, true, true,
    true, true, true, true,  true,  true, true, true, false, true, true, true, true, true, true, true, true, true,
    true, true, true, false, true,  true, true, true, true,  true, true, true, true, true, true
};

const unsigned char EdithVariableSet::s_ForcedInstanceVarsCount;

const bool EdithVariableSet::s_IsForcedInstanceVariable[kNumVariables] = {
    false, true,  false, true,  true,  false, false, false, true,  false, false, true, false, true,  true,  false,
    false, false, false, false, false, false, false, false, false, false, false, true, true,  true,  false, false,
    false, false, true,  false, false, false, false, false, true,  true,  true,  true, false, false, false, false,
    false, false, false, false, false, false, false, true,  false, false, false, true, false, false, false, true
};

static const int kDefaultNumAttributes = 8;
static const int kFirstSemiGlobalSlotsID = 1000;
static const int kMinLevel = 1;
static const int kMaxLevel = 3;
static const int kMonthsPerYear = 12;
static const float kSyncTimeout = 3.0f;

int cXObject::sXDirTable[kTileDirectionCount + 1] = { 0, 1, 1, 1, 0, -1, -1, -1 };
int cXObject::sYDirTable[kTileDirectionCount + 1] = { -1, -1, 0, 1, 1, 1, 0, -1 };

int cXObject::gPersonWidth = 6;
bool cXObject::sFreeWill = true;
bool cXObject::sFreeWillClassic = true;
BString2 cXObject::sLastUserTypedName;
EdithVariableSet::CategoryVariableMap EdithVariableSet::s_CategoryVariableMapSet;
unsigned int cXObject::sCameraAnimPending = 0;
int gPlacementError = 0;
cXObject* gPlacementConflict = NULL;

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
    {
        delete[] fAttrs;
    }
    if (fSemiAttrs)
    {
        delete[] fSemiAttrs;
    }
    if (fStaticAttrs)
    {
        delete[] fStaticAttrs;
    }
    if (fDynSpriteFlags)
    {
        delete[] fDynSpriteFlags;
    }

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
    fElevation = 0.0f;
    fLevel = 0;
    fRect.SetWhole(0, 0, 0, 0);
    fNext = NULL;
    SetMiscFlag(kMF_Unknown9, true);

    fNumAttr = GetDef()->numAttributes;
    if (fNumAttr == 0)
    {
        fNumAttr = kDefaultNumAttributes;
    }
    fAttrs = new signed short[fNumAttr];

    fNumSemiAttr = 0;
    fSemiAttrs = NULL;

    fStaticAttrs = NULL;
    fNumStaticAttr = GetDef()->numStaticAttributes;
    if (fNumStaticAttr > 0)
    {
        fStaticAttrs = new signed short[fNumStaticAttr];
    }

    fCatalogResource = NULL;

    unsigned int semiNameSpace = fObjSel->GetSemiNamespaceID();
    if (semiNameSpace != kInvalidNamespaceID)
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
    for (cnt = 0; cnt < kNumTemps; cnt++)
    {
        fTemp[cnt] = 0;
    }

    fDynSpriteFlags = NULL;
    fNumDynSprites = 0;

    m_SyncObject = NULL;
    m_SyncTimeOut = 0.0f;
    m_WaitingForSync = false;
    m_SyncAnimStartFrame = _framecount;
}

void cXObject::Initialize()
{
    unsigned int ns_id = GetSelector()->GetNamespaceID();
    m_SyncObject = NULL;
    m_SyncTimeOut = 0.0f;
    m_WaitingForSync = false;
    m_SyncAnimStartFrame = _framecount;

    E_ASSERT(GetObjectFolder()->GetNamespaceSelector(ns_id));
    TreeSim::Initialize(fObjSel->GetDefinition()->initialStackSize, fTemp);

    ObjectSlot sibSlot;
    fHierSlots.push_back(sibSlot);

    if (GetDef()->slotsID != 0)
    {
        signed short slotsID = GetDef()->slotsID;
        unsigned int fileID;
        if (slotsID < kFirstSemiGlobalSlotsID)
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
    for (cnt = 0; cnt < kNumTemps; cnt++)
    {
        fTemp[cnt] = 0;
    }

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
    SetIdleStatus(ObjectModule::kIdleStatusNone);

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
    signed short loadParams[kNumNodeParams];

    if (fLevel == 0)
    {
        SetLevel(1);
    }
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
    if (other != NULL)
    {
        return;
    }

    if (GetTreeID(kOEP_cleanup) != 0)
    {
        if (IsMultiTile())
        {
            cXMTObject* pMTObj = GetMTObject();
            if (pMTObj == NULL)
            {
                return;
            }

            for (cXMTObject* pSearch = pMTObj->GetFirstMultiTileObject(); pSearch != NULL;
                 pSearch = pSearch->GetNextMultiTileObject())
            {
                if (pSearch->GetTreeID(kOEP_cleanup) == 0)
                {
                    continue;
                }

                pSearch->RunTree(kOEP_cleanup, 0, NULL);
                pSearch->SetData(kObjDataUseCount, 0);
                signed short val = pSearch->GetData(kObjDataFlags) & ~kObjFlagOccupied;
                pSearch->SetData(kObjDataFlags, val);
                pSearch->TreeSim::Reset(GetBehavior(), GetTreeID(kOEP_main));
            }
        }
        else
        {
            RunTree(kOEP_cleanup, 0, NULL);
            SetData(kObjDataUseCount, 0);
            signed short val = GetData(kObjDataFlags) & ~kObjFlagOccupied;
            SetData(kObjDataFlags, val);
            TreeSim::Reset(GetBehavior(), GetTreeID(kOEP_main));
        }
    }
    else
    {
        FTilePt loc;
        int level;
        cXObject* container;
        signed short slotNum;
        bool inWorld;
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

    fModule->SetIdleStatus(GetID(), ObjectModule::kIdleStatusNone);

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
                if ((srch->fMiscFlags & HILITE_MASK) == newHilite)
                {
                    continue;
                }

                srch->fMiscFlags &= ~HILITE_MASK;
                srch->fMiscFlags |= newHilite;
            }
        }
    }
    else if ((fMiscFlags & HILITE_MASK) != newHilite)
    {
        fMiscFlags &= ~HILITE_MASK;
        fMiscFlags |= newHilite;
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
        {
            return 0;
        }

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
        value /= 2;
    }
    return value;
}

bool cXObject::IsBuilt()
{
    signed short builtState = GetSemiAttr(kSemiAttrCurrentGraphicState);
    switch (builtState)
    {
        case kBuildStateUnknown1:
        case kBuildStateBeginning:
            return false;
        case kBuildStateCompleted:
        case kBuildStateRepair1:
        case kBuildStateRepair2:
        case kBuildStateOtherCompletedMin:
        default:
            return true;
    }
}

float cXObject::GetUnknownBuiltFraction()
{
    signed short builtState = GetSemiAttr(kSemiAttrCurrentGraphicState);
    switch (builtState)
    {
        case kBuildStateUnknown1:
        case kBuildStateBeginning:
            return 0.0f;
        case kBuildStateRepair1:
            return 0.66f;
        case kBuildStateRepair2:
            return 0.33f;
        case kBuildStateCompleted:
        case kBuildStateOtherCompletedMin:
        default:
            return 1.0f;
    }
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
        {
            return;
        }
        if (mtobj->GetFirstMultiTileObject() != mtobj)
        {
            return;
        }

        ObjSelector* master = GetFolder()->GetMasterSelector(fObjSel);
        if (master == NULL)
        {
            return;
        }

        def = master->GetDefinition();
    }
    else
    {
        def = fDef;
    }

    if (def->selfDepreciating != 0)
    {
        return;
    }
    if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalDepreciationOff) != 0)
    {
        return;
    }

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
    {
        value = def->depreciationLimit;
    }
    SetData(kObjDataCurrentValue, value);
}

void cXObject::UpdateAge()
{
    cSimulator* sim = GetSimulator();
    signed short age = sim->GetGlobal(cSimulator::kSimGlobalYear) - fData[kObjDataBirthYear];
    signed short monthAge = sim->GetGlobal(cSimulator::kSimGlobalMonth) - fData[kObjDataBirthMonth];
    signed short dayAge = sim->GetGlobal(cSimulator::kSimGlobalDay) - fData[kObjDataBirthDay];

    if (dayAge < 0)
    {
        monthAge--;
    }
    if (monthAge < 0)
    {
        monthAge += kMonthsPerYear;
        age--;
    }

    SetData(kObjDataAge, age);
    SetData(kObjDataAgeInMonths, monthAge + age * kMonthsPerYear);
}

cXObject* cXObject::GetObstacleAtLocation(FTilePt& loc, int level, bool findPortal)
{
    cXObject* obj = GetRootObject(loc, level);
    cXObject* door = NULL;
    while (obj != NULL && obj->CanIntersectPeople())
    {
        if (findPortal && obj->IsDoor())
        {
            door = obj;
        }
        obj = obj->GetNextObjectSibling();
    }

    if (obj == NULL && door != NULL)
    {
        return door;
    }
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
        ps->slotNum--;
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

cXObject* cXObject::HierGetParent() { return GetObjectFromID(fData[kObjDataHierContainerID]); }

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
            E_ASSERT(GetObjectModule()->GetTileObjectID(pt) == 0);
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
        E_ASSERT(slots[slotNum].GetObjectID() == 0);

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

    if (site->level < kMinLevel || site->level > kMaxLevel)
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
        if (!containedItem)
        {
            continue;
        }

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
            if (!world->OutOfBounds(curLoc) && !(world->GetFlags(curLoc) & kTileFlagWater))
            {
                gPlacementError = kPlacementErrorOutOfBounds;
                return false;
            }
        }
    }
    else if ((flags & kTileFlagNotEditable) && (flags & kTileFlagNotRoutable) && GetDef()->guid != kGUID_cursor_tile)
    {
        gPlacementError = kPlacementErrorOutOfBounds;
        return false;
    }

    if (ps->level < kMinLevel || ps->level > kMaxLevel)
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
            if (!(*i)->IsMultiTile())
            {
                continue;
            }
            if (!(IsStructure() || IsDoor() || IsGate() || IsWindow()))
            {
                continue;
            }

            cXMTObject* o2 = (cXMTObject*)*i;
            if (!o1->IsLeadObject())
            {
                continue;
            }

            if (o2->IsLeadObject())
            {
                if (o1->GetDirecion() == o2->GetDirecion())
                {
                    gPlacementError = kPlacementErrorObjectInTheWay;
                    return false;
                }
            }
            else if (o1->GetDirecion() == o2->GetReverseDirecion())
            {
                gPlacementError = kPlacementErrorObjectInTheWay;
                return false;
            }
        }
    }

    if (PlacementSpec::sLookingForRoof)
    {
        if (GetFixedWorld()->HasRoof(CTilePt(ps->location, 1)) == false)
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
        for (ObjectIterator objitr(pt, ObjectIterator::kAll); !objitr.finished(); ++objitr)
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

    if (!(pflags & kPlacementFlagAllowOnFloor) && !world->IsGrassAt(pt))
    {
        gPlacementError = kPlacementErrorCannotBeOnFloor;
        return false;
    }
    if (!(pflags & kPlacementFlagAllowOnGrass) && ps->level == 1 && world->IsGrassAt(pt))
    {
        gPlacementError = kPlacementErrorCannotBeOnGrass;
        return false;
    }

    signed short rmplValue = fData[kObjDataRoomPlacement];
    if (rmplValue != kRoomPlacementAnywhere)
    {
        CTilePt pt(ps->location, ps->level);
        int isOutside = world->IsOutside(pt);
        if (rmplValue == kRoomPlacementOutside && !isOutside)
        {
            gPlacementError = kPlacementErrorMustBeOutside;
            return false;
        }
        if (rmplValue == kRoomPlacementInside && isOutside)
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
            if (otherSlot->GetHeight() == height && otherSlot->GetObjectID() != 0 &&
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

        return;
    }

    HierarchySite hs(ps);
    cXObject* prior = HierGetObject(&hs);
    if (prior == this)
    {
        return;
    }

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
        if (world->OutOfBounds(pt))
        {
            continue;
        }

        cXObject* obj = module->GetObjectFromID(module->GetTileObjectID(pt));
        while (obj && obj->HasZeroExtent())
        {
            obj = obj->GetNextObjectSibling();
        }
        if (!obj)
        {
            continue;
        }

        int opposingDir = (dirCnt + 4) & TILE_DIRECTION_MASK;
        if (obj->IsChair() && obj->fData[kObjDataDirection] == opposingDir)
        {
            facingChairFound = true;
            break;
        }
    }

    for (ObjectIterator i(this, ObjectIterator::kAll); !i.finished(); ++i)
    {
        cXObject* aboveObj = *i;
        bool wasBitSet = (aboveObj->fData[kObjDataFlags] & kObjFlagChairFacing) != 0;
        signed short val = aboveObj->GetData(kObjDataFlags);
        if (facingChairFound)
        {
            aboveObj->SetData(kObjDataFlags, val | kObjFlagChairFacing);
        }
        else
        {
            aboveObj->SetData(kObjDataFlags, val & ~kObjFlagChairFacing);
        }

        if (((wasBitSet && !facingChairFound) || (!wasBitSet && facingChairFound)) &&
            aboveObj->GetTreeID(kOEP_eatingSurface))
        {
            aboveObj->RunTree(kOEP_placement, 0, NULL);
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
                    if (dirCnt != kTileDirectionCount)
                    {
                        continue;
                    }

                    int flagsInCommon = obj->GetData(kObjDataExclusivePlacementFlags) & myExclusivePlacementFlags;
                    if (flagsInCommon & kExclusivePlacementFlagFloor)
                    {
                        gPlacementError = kPlacementErrorObjectInTheWay;
                        return false;
                    }

                    if (iHaveZeroExtent && itHasZeroExtent)
                    {
                        TileWallsSegment seg1 = GetRequiredSegment();
                        TileWallsSegment seg2 = obj->GetRequiredSegment();
                        if (seg1 == seg2 && seg1 != kNoWalls && (IsStructure() || !obj->IsStructure()))
                        {
                            gPlacementError = kPlacementErrorWallSegmentUnavailable;
                            return false;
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

            if (!RunTree(kOEP_allowIntersection, obj->GetID(), NULL) &&
                !obj->RunTree(kOEP_allowIntersection, GetID(), NULL) && obj->fRect.Sect(newRect))
            {
                gPlacementError = kPlacementErrorObjectInTheWay;
                gPlacementConflict = obj;
                return false;
            }
        }
    }

    if (!(GetData(kObjDataPlacementFlags) & kPlacementFlagAllowIntersectWall) && SectWall(&newRect, inLevel))
    {
        gPlacementError = kPlacementErrorWallInTheWay;
        return false;
    }

    return true;
}

bool cXObject::IsPartOfMe(cXObject* obj) { return obj == this; }

void cXObject::ForceLocation() {}

static const int kNumSides = 4;
static const int kInsetBits = 4;
static const int kInsetMask = 0xF;

void cXObject::ComputeRect(const FTilePt& inCenter, FTileRect* _outRect)
{
    E_ASSERT(GetTileWidth());
    int hwid = GetTileWidth() / 2;
    _outRect->SetWhole(inCenter.x.whole - hwid, inCenter.y.whole - hwid, inCenter.x.whole + hwid,
                       inCenter.y.whole + hwid);

    signed short footprintInsets = fDef->footprintInsetMask;
    signed short footprintExtensions = 0;
    if (GetType() == kObjTypePerson)
    {
        cXPerson* p = GetPerson();
        if ((GetData(kObjDataDirection) & 1) == 0)
        {
            footprintExtensions = p->GetPersonData(cXPerson::kPersonDataFootprintExtensions);
        }
    }

    if (footprintInsets == 0 && footprintExtensions == 0)
    {
        return;
    }

    int insets[kNumSides];
    insets[0] = footprintInsets & kInsetMask;
    insets[1] = (footprintInsets >> kInsetBits) & kInsetMask;
    insets[2] = (footprintInsets >> (2 * kInsetBits)) & kInsetMask;
    insets[3] = (footprintInsets >> (3 * kInsetBits)) & kInsetMask;

    if (footprintExtensions != 0)
    {
        insets[0] -= footprintExtensions & kInsetMask;
        insets[1] -= (footprintExtensions >> kInsetBits) & kInsetMask;
        insets[2] -= (footprintExtensions >> (2 * kInsetBits)) & kInsetMask;
        insets[3] -= (footprintExtensions >> (3 * kInsetBits)) & kInsetMask;
    }

    E_ASSERT(fData[kObjDataDirection] >= 0);
    E_ASSERT(fData[kObjDataDirection] < kTileDirectionCount);
    int dir = (kTileDirectionCount - fData[kObjDataDirection] % kTileDirectionCount) / 2;
    _outRect->top.whole += insets[dir % kNumSides];
    _outRect->right.whole -= insets[(dir + 1) % kNumSides];
    _outRect->bottom.whole -= insets[(dir + 2) % kNumSides];
    _outRect->left.whole += insets[(dir + 3) % kNumSides];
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
        if (!anObject)
        {
            continue;
        }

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

    if (oldLoc != fLocation)
    {
        if (fLocation.x.whole < 0 && fLocation.y.whole < 0 && _gd.m_pHUDTarget)
        {
            _gd.m_pHUDTarget->NotifyMenuRemoveObj(this);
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
    signed short val = GetData(kObjDataDirection) + GetData(kObjDataTurnIncrement) * notches;
    SetData(kObjDataDirection, val & TILE_DIRECTION_MASK);

    if (IsChair())
    {
        UpdateChairFacing(fModule, fLocation.x.Integer() + sXDirTable[oldDir],
                          fLocation.y.Integer() + sYDirTable[oldDir], fLevel);
        UpdateChairFacing(fModule, fLocation.x.Integer() + sXDirTable[fData[kObjDataDirection]],
                          fLocation.y.Integer() + sYDirTable[fData[kObjDataDirection]], fLevel);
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
    float s2 = 0.5f * (s1 + x / s1);
    return 0.5f * (s2 + x / s2);
}

float cXObject::CalcShortDistance(cXObject* to) const
{
    const float fracIncs = kFracsPerTile;
    const float rsfracIncs = 1.0f / (fracIncs * fracIncs);
    float sdist = to->fLocation.SquareDist(fLocation) * rsfracIncs;
    return ApproxSqrt(sdist);
}

float cXObject::CalcAverageDistance(cXObject* to) const
{
    const float fracIncs = kFracsPerTile;
    const float rsfracIncs = 1.0f / (fracIncs * fracIncs);
    FTilePt location = GetAverageLocation();
    FTilePt toLocation = to->GetAverageLocation();
    float sdist = toLocation.SquareDist(location) * rsfracIncs;
    return ApproxSqrt(sdist);
}

float cXObject::CalcShortDistanceIn16thsOfTiles(cXObject* to)
{
    FTilePt location1 = fLocation;
    cXObject* container1 = GetContainer();
    if (container1)
    {
        if (container1->GetType() != kObjTypePerson)
        {
            location1.x.whole += kHalfTileFracs;
            location1.y.whole += kHalfTileFracs;
        }
    }
    else if (GetType() != kObjTypePerson)
    {
        location1.x.whole += kHalfTileFracs;
        location1.y.whole += kHalfTileFracs;
    }

    FTilePt location2 = to->GetLocation();
    cXObject* container2 = to->GetContainer();
    if (container2)
    {
        if (container2->GetType() != kObjTypePerson)
        {
            location2.x.whole += kHalfTileFracs;
            location2.y.whole += kHalfTileFracs;
        }
    }
    else if (to->GetType() != kObjTypePerson)
    {
        location2.x.whole += kHalfTileFracs;
        location2.y.whole += kHalfTileFracs;
    }

    float sdist = location2.SquareDist(location1);
    return ApproxSqrt(sdist);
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

    float deltaX = (toPoint.x.whole - fLocation.x.whole) * sTileDeltaToCheck / shortDistance;
    float deltaY = (toPoint.y.whole - fLocation.y.whole) * sTileDeltaToCheck / shortDistance;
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
        CTilePt test((int)testX >> kTileFracBits, (int)testY >> kTileFracBits, 1);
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
        r->Recon16(fAttrs, kDefaultNumAttributes);
        r->Recon16(fTemp, 32); // POTENTIAL RETAIL BUG: fTemp only has 8 elements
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
    if (numDynSprites > fNumDynSprites && placeHolder)
    {
        delete[] fDynSpriteFlags;
        fNumDynSprites = numDynSprites;
        fDynSpriteFlags = new signed short[fNumDynSprites];
    }
    r->Recon16(fDynSpriteFlags, numDynSprites);

    if (placeHolder)
    {
        SetData(kObjDataDirection, 0);
    }

    if (GetISimInstance() && GetColorIndex())
    {
        GetISimInstance()->ModifyColor(GetColorIndex());
    }
}

void cXObject::ReconSlots(ReconBuffer* r, int version)
{
    if (version < 5)
    {
        return;
    }

    signed short objectID;
    signed short slotID;
    signed short reconSlotCount = fHierSlots.size();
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

int cXObject::ReconType() { return 'XOBJ'; }

static const int kNoDirection = -1;

bool cXObject::FindGoodLocation(const FindGoodLocationParams& fglp, FTilePt* outLoc)
{
    int directionToSelect = 0;
    if (!fglp.GetDirectionVector(&directionToSelect))
    {
        directionToSelect = kNoDirection;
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
                else if (fglp.GetStayInRoom() && world->GetRoom(newLoc) != origRoom)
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

        if (yoff < -ObjectModule::kObjectMapSize || xoff < -ObjectModule::kObjectMapSize)
        {
            return false;
        }

        if (directionToSelect == kNoDirection)
        {
            if (yoff <= -xoff && yoff <= xoff)
            {
                xoff--;
            }
            else if (yoff <= xoff && yoff > -xoff)
            {
                yoff--;
            }
            else if (yoff > xoff && yoff >= -xoff)
            {
                xoff++;
            }
            else if (yoff > xoff && yoff < -xoff)
            {
                yoff++;
            }
        }
        else
        {
            switch (directionToSelect)
            {
                case kTileDirectionNorth:
                case kTileDirectionSouth:
                    if (yoff > 0)
                    {
                        yoff = -yoff;
                    }
                    else
                    {
                        yoff = 1 - yoff;
                    }
                    break;

                case kTileDirectionEast:
                case kTileDirectionWest:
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
    if (!RequiresWallAdjacency())
    {
        return;
    }

    cFixedWorld* world = GetFixedWorld();
    short newWallAdj = fData[kObjDataWallAdjacencyFlags];
    newWallAdj &= ~kWallAdjacencyFlagMask;

    CTilePt myLoc = GetCTilePt();
    if (!world->OutOfBounds(myLoc))
    {
        int rot = (-fData[kObjDataDirection] / 2) & (TileWalls::kNumRotations - 1);
        TileWalls tw = world->GetWall(myLoc);
        tw.Rotate(rot);

        if (tw.HasWall(kTopLeft))
        {
            newWallAdj |= kWallAdjacencyFlagTopLeft;
        }
        if (tw.HasWall(kTopRight))
        {
            newWallAdj |= kWallAdjacencyFlagTopRight;
        }
        if (tw.HasWall(kBottomRight))
        {
            newWallAdj |= kWallAdjacencyFlagBottomRight;
        }
        if (tw.HasWall(kBottomLeft))
        {
            newWallAdj |= kWallAdjacencyFlagBottomLeft;
        }
    }

    if (newWallAdj != fData[kObjDataWallAdjacencyFlags])
    {
        SetData(kObjDataWallAdjacencyFlags, newWallAdj);
        RunTree(kOEP_wallAdjacencyChanged, 0, NULL);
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
        return kFracsPerTile;
    }

    return fDef->tileWidth;
}

void cXObject::GetMultiTileSize(int* width, int* height)
{
    int minX = GetCTilePt().GetX();
    int minY = GetCTilePt().GetY();
    int maxX = minX;
    int maxY = minY;

    cXMTObject* mt = GetMTObject();
    if (mt)
    {
        for (cXMTObject* srch = mt->GetFirstMultiTileObject(); srch; srch = srch->GetNextMultiTileObject())
        {
            CTilePt pt = srch->GetCTilePt();
            if (pt.GetX() < minX)
            {
                minX = pt.GetX();
            }
            if (pt.GetY() < minY)
            {
                minY = pt.GetY();
            }
            if (pt.GetX() > maxX)
            {
                maxX = pt.GetX();
            }
            if (pt.GetY() > maxY)
            {
                maxY = pt.GetY();
            }
        }
    }

    *width = maxX - minX + 1;
    *height = maxY - minY + 1;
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
        signed short intGrp = def->interactionGroup;
        intGrp = -intGrp;

        cXMTObject* mt = GetMTObject();
        if (mt)
        {
            for (cXMTObject* srch = mt->GetFirstMultiTileObject(); srch; srch = srch->GetNextMultiTileObject())
            {
                if (srch->GetDef()->interactionGroup == intGrp)
                {
                    return srch;
                }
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
                if (obj && !obj->UserCanPickup())
                {
                    return false;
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
    if (newLoc.x.Frac() != kHalfTileFracs || newLoc.y.Frac() != kHalfTileFracs)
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

    if (IsMultiTile())
    {
        return;
    }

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
    short newflags = value ? (currflags | kObjFlagPlacedByPlayer) : (currflags & ~kObjFlagPlacedByPlayer);
    SetData(kObjDataFlags, newflags);
}

void cXObject::SetBeingKilled(bool value)
{
    short currflags = fData[kObjDataFlags];
    short newflags = value ? (currflags | kObjFlagBeingKilled) : (currflags & ~kObjFlagBeingKilled);
    SetData(kObjDataFlags, newflags);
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
    for (; !oi.finished(); ++oi)
    {
        if ((*oi)->GetData(kObjDataWallBlockFlags))
        {
            int blockFlags = (*oi)->GetWallBlockFlags();
            flags |= blockFlags;
        }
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

TileWalls cXObject::GetWalls() const { return GetFixedWorld()->GetWall(GetCTilePt()); }

TreeReturnCode cXObject::SyncObjectIsReady(signed char data_arg, float* animPosOverrideSecs)
{
    if (animPosOverrideSecs)
    {
        *animPosOverrideSecs = 0.0f;
    }

    short id = 0;
    short data;
    short owner;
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
            if (animPosOverrideSecs && _framecount != m_SyncAnimStartFrame)
            {
                *animPosOverrideSecs = _dt * (_framecount - m_SyncAnimStartFrame);
            }
        }
        else
        {
            m_SyncObject->SetSyncAnimStartFrame(_framecount);
        }

        return kTrueComplete;
    }

    if (m_SyncTimeOut >= kSyncTimeout)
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
            if (animPosOverrideSecs && _framecount != m_SyncAnimStartFrame)
            {
                *animPosOverrideSecs = _dt * (_framecount - m_SyncAnimStartFrame);
            }
        }
        else
        {
            m_SyncObject->SetSyncAnimStartFrame(_framecount);
        }

        return true;
    }

    if (m_SyncTimeOut >= kSyncTimeout)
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

bool cXObject::IsPerson()
{
    if (GetType() == kObjTypePerson)
    {
        return true;
    }
    return false;
}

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

    if (GetTreeID(kOEP_mtAdjUpdate) != 0)
    {
        return true;
    }
    return false;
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
    {
        delete[] fAttrs;
    }

    fNumAttr = GetDef()->numAttributes;
    if (fNumAttr == 0)
    {
        fNumAttr = kDefaultNumAttributes;
    }
    fAttrs = new signed short[fNumAttr];
}

static const short kDefaultTurnIncrement = 2;
static const int kNumCategoryVariables = 46;

const short EdithVariableSet::s_InvalidReference = 0;
bool EdithVariableSet::s_serializing = false;
bool EdithVariableSet::s_bTaggedGraphicField = false;

EdithVariableSet::EdithVariableSet()
{
    m_FastArray[kFastFlags] = 0;
    m_FastArray[kFastLockoutCount] = 0;
    m_FastArray[kFastRoom] = 0;
    m_FastArray[kFastDirection] = 0;
    m_FastArray[kFastGraphic] = 0;
    m_FastArray[kFastHidden] = 0;
    m_FastArray[kFastScore] = 0;
    m_FastArray[kFastDirtyLevel] = 0;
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
    s_serializing = true;
    s_CategoryVariableMapSet.reserve(kMaxCategories);
    m_Category = pObject->GetType();

    VariableMap* pCatVariableMap = GetCategoryVariableMap(m_Category);
    if (pCatVariableMap == NULL)
    {
        pCatVariableMap = CreateCategoryVariableMap(m_Category);
        pCatVariableMap->reserve(kNumCategoryVariables);
    }
    m_InstanceVariableMap.reserve(s_ForcedInstanceVarsCount);

    eastl::pair<size_t, short> elem;
    VariableMap* map;
    for (int i = 0; i < kNumVariables; i++)
    {
        if (!s_VariablesUsed[i])
        {
            continue;
        }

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
                elem.second = kDefaultTurnIncrement;
                map = pCatVariableMap;
                break;
            case cXObject::kObjDataUnknown49:
                elem.second = 50;
                map = pCatVariableMap;
                break;

            default:
                elem.second = 0;
                map = s_IsForcedInstanceVariable[i] ? &m_InstanceVariableMap : pCatVariableMap;
                break;
        }

        map->insert(elem);
    }

    m_FastArray[kFastFlags] = (*this)[cXObject::kObjDataFlags];
    m_FastArray[kFastLockoutCount] = (*this)[cXObject::kObjDataLockoutCount];
    m_FastArray[kFastRoom] = (*this)[cXObject::kObjDataRoom];
    m_FastArray[kFastHidden] = (*this)[cXObject::kObjDataHidden];
    m_FastArray[kFastDirection] = (*this)[cXObject::kObjDataDirection];
    m_FastArray[kFastGraphic] = (*this)[cXObject::kObjDataGraphic];
    m_FastArray[kFastScore] = (*this)[cXObject::kObjDataScore];
    m_FastArray[kFastDirtyLevel] = (*this)[cXObject::kObjDataDirtyLevel];

    s_serializing = false;
}

EdithVariableSet::~EdithVariableSet() {}

signed char EdithVariableSet::s_indexLookup[kNumVariables] = {
    5,  4,  -1, -1, -1, -1, -1, -1, 0,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 1,  -1, -1, -1, 2,  -1, -1, -1, -1, 3,  -1, -1, -1, -1, 7,  -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6,  -1, -1, -1, -1, -1
};

const signed short& EdithVariableSet::operator[](int index) const
{
    if (!s_serializing)
    {
        int remap_index = s_indexLookup[index];
        if (remap_index >= 0)
        {
            return m_FastArray[remap_index];
        }
    }

    VariableMap::const_iterator searchIter = m_InstanceVariableMap.find(index);
    if (searchIter != m_InstanceVariableMap.end())
    {
        return searchIter.value();
    }

    VariableMap* pCatVariableMap = GetCategoryVariableMap(m_Category);
    searchIter = pCatVariableMap->find(index);
    if (searchIter != pCatVariableMap->end())
    {
        return searchIter.value();
    }

    return s_InvalidReference;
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

    VariableMap::iterator searchIter = m_InstanceVariableMap.end();
    if (s_IsForcedInstanceVariable[index])
    {
        searchIter = m_InstanceVariableMap.find(index);
        if (searchIter != m_InstanceVariableMap.end())
        {
            if (searchIter.value() != val)
            {
                searchIter.value() = val;
            }

            return searchIter.value();
        }
    }
    else if (s_VariablesUsed[index])
    {
        VariableMap* pCatVariableMap = GetCategoryVariableMap(m_Category);
        searchIter = pCatVariableMap->find(index);
        if (searchIter != pCatVariableMap->end())
        {
            if (searchIter.value() == val)
            {
                RemoveInstanceVariable(index);
                return searchIter.value();
            }

            searchIter = m_InstanceVariableMap.find(index);
            if (searchIter != m_InstanceVariableMap.end())
            {
                if (searchIter.value() != val)
                {
                    searchIter.value() = val;
                }
                return searchIter.value();
            }
            else
            {
                eastl::pair<size_t, short> newElem(index, val);
                m_InstanceVariableMap.insert(newElem);
                return m_InstanceVariableMap[index];
            }
        }
    }

    return const_cast<short&>(s_InvalidReference);
}

void EdithVariableSet::ReconStream(ReconBuffer* r, int)
{
    s_serializing = true;

    if (r->IsWriting() || r->IsCounting())
    {
        WriteVar(cXObject::kObjDataFlags, m_FastArray[kFastFlags]);
        WriteVar(cXObject::kObjDataLockoutCount, m_FastArray[kFastLockoutCount]);
        WriteVar(cXObject::kObjDataRoom, m_FastArray[kFastRoom]);
        WriteVar(cXObject::kObjDataHidden, m_FastArray[kFastHidden]);
        WriteVar(cXObject::kObjDataDirection, m_FastArray[kFastDirection]);
        WriteVar(cXObject::kObjDataGraphic, m_FastArray[kFastGraphic]);
        WriteVar(cXObject::kObjDataScore, m_FastArray[kFastScore]);
        WriteVar(cXObject::kObjDataDirtyLevel, m_FastArray[kFastDirtyLevel]);

        ReconKeyBitSet(r, m_InstanceVariableMap.begin());
        for (VariableMap::iterator itor = m_InstanceVariableMap.begin(); itor != m_InstanceVariableMap.end(); ++itor)
        {
            r->Recon16(&itor.value(), 1);
        }
    }
    else
    {
        VariableMap tmpSet;
        signed char variableCount = ReconKeyBitSet(r, tmpSet.begin());

        VariableMap::iterator iter = tmpSet.begin();
        for (int i = 0; i < variableCount; i++, ++iter)
        {
            eastl::pair<size_t, short> dataPair;
            dataPair.first = iter.key();
            r->Recon16(&dataPair.second, 1);
            Insert(dataPair);
        }
        ShrinkToExactSize(m_InstanceVariableMap);

        m_FastArray[kFastFlags] = (*this)[cXObject::kObjDataFlags];
        m_FastArray[kFastLockoutCount] = (*this)[cXObject::kObjDataLockoutCount];
        m_FastArray[kFastRoom] = (*this)[cXObject::kObjDataRoom];
        m_FastArray[kFastDirection] = (*this)[cXObject::kObjDataDirection];
        m_FastArray[kFastGraphic] = (*this)[cXObject::kObjDataGraphic];
        m_FastArray[kFastHidden] = (*this)[cXObject::kObjDataHidden];
        m_FastArray[kFastScore] = (*this)[cXObject::kObjDataScore];
        m_FastArray[kFastDirtyLevel] = (*this)[cXObject::kObjDataDirtyLevel];
    }

    s_serializing = false;
}

signed short& EdithVariableSet::Insert(const eastl::pair<size_t, short>& v)
{
    eastl::pair<VariableMap::iterator, bool> insertResult(m_InstanceVariableMap.end(), false);

    if (s_VariablesUsed[v.first])
    {
        VariableMap* pCatVariableMap = GetCategoryVariableMap(m_Category);
        VariableMap::iterator iter = pCatVariableMap->find(v.first);
        if (iter == pCatVariableMap->end() && !s_IsForcedInstanceVariable[v.first])
        {
            insertResult = pCatVariableMap->insert(v);
        }
        else if ((iter == pCatVariableMap->end() && s_IsForcedInstanceVariable[v.first]) || iter.value() != v.second)
        {
            iter = m_InstanceVariableMap.find(v.first);
            if (iter == m_InstanceVariableMap.end() ||
                (iter != m_InstanceVariableMap.end() && iter.value() != v.second))
            {
                insertResult = m_InstanceVariableMap.insert(v);
            }
            else if (iter.value() == v.second)
            {
                insertResult.first = iter;
            }
        }
        else if (iter != pCatVariableMap->end() && iter.value() == v.second)
        {
            RemoveInstanceVariable(v.first);
            insertResult.first = iter;
        }
        else if (iter == pCatVariableMap->end())
        {
            E_ASSERT(false);
        }

        return insertResult.first.value();
    }

    return const_cast<short&>(s_InvalidReference);
}

bool EdithVariableSet::RemoveInstanceVariable(unsigned char index)
{
    VariableMap::iterator iter = m_InstanceVariableMap.find(index);
    if (iter != m_InstanceVariableMap.end())
    {
        m_InstanceVariableMap.erase(iter);
        ShrinkToExactSize(m_InstanceVariableMap);
        return true;
    }
    return false;
}

void EdithVariableSet::ShrinkToExactSize(VariableMap& mapToShrink)
{
    if (mapToShrink.size() < mapToShrink.capacity())
    {
        VariableMap temp(mapToShrink);
        mapToShrink.swap(temp);
    }
}

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
static const int kLastWordByteOffset = 0;
#else
static const int kLastWordByteOffset = 3;
#endif

int EdithVariableSet::ReconKeyBitSet(ReconBuffer* r, VariableMap::iterator it)
{
    eastl::bitset<kNumVariables>* pBitSet = it._M_base_bitset;
    int curWord = 0;
    int numWords = eastl::bitset<kNumVariables>::kNW;
    signed char* pFirstByte = (signed char*)pBitSet;

    if (r->IsWriting() || r->IsCounting())
    {
        do
        {
            if (curWord + 1 == numWords)
            {
                r->Recon8(pFirstByte + kLastWordByteOffset, 1);
            }
            else
            {
                r->Recon32((int*)pFirstByte, 1);
            }

            curWord++;
            pFirstByte = (signed char*)&pBitSet->mWord[curWord];
        } while (curWord < numWords);
    }
    else
    {
        pBitSet->reset();
        do
        {
            if (curWord + 1 == numWords)
            {
                r->Recon8(pFirstByte + kLastWordByteOffset, 1);
            }
            else
            {
                r->Recon32((int*)pFirstByte, 1);
            }

            curWord++;
            pFirstByte = (signed char*)&pBitSet->mWord[curWord];
        } while (curWord < numWords);
    }

    return pBitSet->count();
}

void EdithVariableSet::Reset()
{
    for (VariableMap::iterator iter = m_InstanceVariableMap.begin(); iter != m_InstanceVariableMap.end(); ++iter)
    {
        iter.value() = 0;
    }
}

bool EdithVariableSet::Contains(int index)
{
    VariableMap::iterator iter = m_InstanceVariableMap.find(index);
    if (iter != m_InstanceVariableMap.end())
    {
        return true;
    }

    VariableMap* pCatVariableMap = GetCategoryVariableMap(m_Category);
    iter = pCatVariableMap->find(index);
    return iter != pCatVariableMap->end();
}

EdithVariableSet::VariableMap* EdithVariableSet::GetCategoryVariableMap(unsigned short categoryIndex)
{
    CategoryVariableMap::iterator iter;
    iter = s_CategoryVariableMapSet.find(categoryIndex);
    if (iter != s_CategoryVariableMapSet.end())
    {
        return &iter.value();
    }
    return NULL;
}

EdithVariableSet::VariableMap* EdithVariableSet::CreateCategoryVariableMap(unsigned short categoryIndex)
{
    CategoryVariableMap::iterator iter;
    iter = s_CategoryVariableMapSet.find(categoryIndex);
    if (iter != s_CategoryVariableMapSet.end())
    {
        return &iter.value();
    }

    eastl::pair<size_t, VariableMap> newEntry;
    newEntry.first = categoryIndex;
    s_CategoryVariableMapSet.insert(newEntry);
    return &s_CategoryVariableMapSet[categoryIndex];
}

void cXObject::SimObjectPlaced(ISimInstance* pInstance)
{
    if (!pInstance)
    {
        return;
    }

    cXObject* obj = pInstance->GetXOb();
    if (pInstance->GetIsPerson())
    {
        return;
    }

    ISimInstance* pISim = pInstance;
    if (!pISim)
    {
        return;
    }

    pISim->SetCursFlags(pISim->GetCursFlags() & ~(kCursFlagHeld | kCursFlagFollowsContainer));
    pISim->SetObjOrient();

    for (cXObject* pContained = obj->GetContainedObject(0); pContained; pContained = pContained->GetContainedObject(0))
    {
        ISimInstance* pISimContained = pContained->GetISimInstance();
        if (!pISimContained)
        {
            continue;
        }

        pISimContained->SetCursFlags(pISim->GetCursFlags() & ~(kCursFlagHeld | kCursFlagFollowsContainer));
        pISimContained->SetObjOrient();
    }
}

bool cXObject::IsOwnedBy(Neighbor* n)
{
    int maxValue = INT32_MIN;
    int maxKey = -1;
    for (int i = 0; i < fInstMatrix->CountKeys(); i++)
    {
        int key = fInstMatrix->GetNthKey(i);
        int value = fInstMatrix->GetValue(key, OwnableItem::kPetOwnershipMatrixIndex);
        if (value > maxValue)
        {
            maxValue = value;
            maxKey = key;
        }
    }

    if (maxValue > INT32_MIN && maxKey == n->GetID())
    {
        return true;
    }
    return false;
}

CatalogResource* cXObject::GetObjectCatalogResource()
{
    signed short catalogID = GetData(kObjDataCatalogID);
    ObjSelector* master = GetSelector()->GetMasterSelector();
    if (catalogID >= CatalogResource::kFirstObjectCatalogID && catalogID <= CatalogResource::kLastObjectCatalogID)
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
    {
        tempFlags |= flag;
    }
    else
    {
        tempFlags &= ~flag;
    }
    SetData(kObjDataObjAnimFlags, tempFlags);
}

void cXObject::ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier)
{
    if (!GetTreeID(kOEP_weatherEffects))
    {
        return;
    }

    Weather::Armor armor;
    CalcArmorAgainstDamage(damage, armor);

    signed short params[kNumTemps];
    memset(params, 0, sizeof(params));
    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES_NORMAL; i++)
    {
        if (armor.nAmount[i] < nArmorMultiplier * SimBodyPart::kMaxArmorValue)
        {
            int v = params[0] + damage.nAmount[i] - armor.nAmount[i];
            params[0] = v < 0 ? 0 : v;
        }
    }

    if (params[0] > 0)
    {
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
            {
                roomWall = kStyleNone;
            }

            if (roomWall > kStyleNone && pMTObject->GetNextMultiTileObject()->GetData(kObjDataRoom) == 0)
            {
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
                {
                    roomRoof = kStyleMakeshift;
                }
            }
        }
    }

    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
    {
        armor.nAmount[i] = 0;
    }

    if (roomWall > kStyleNone && roomRoof > kStyleNone)
    {
        armor.nAmount[Weather::kDAMAGE_TYPE_CUTTING] = damage.nAmount[Weather::kDAMAGE_TYPE_CUTTING];
        armor.nAmount[Weather::kDAMAGE_TYPE_CORROSION] = damage.nAmount[Weather::kDAMAGE_TYPE_CORROSION];
        armor.nAmount[Weather::kDAMAGE_TYPE_SUN] = damage.nAmount[Weather::kDAMAGE_TYPE_SUN];
    }
    else if (roomWall > kStyleNone)
    {
        armor.nAmount[Weather::kDAMAGE_TYPE_CUTTING] = damage.nAmount[Weather::kDAMAGE_TYPE_CUTTING] / 2;
    }
    else if (roomRoof > kStyleNone)
    {
        armor.nAmount[Weather::kDAMAGE_TYPE_CORROSION] = damage.nAmount[Weather::kDAMAGE_TYPE_CORROSION];
        armor.nAmount[Weather::kDAMAGE_TYPE_SUN] = damage.nAmount[Weather::kDAMAGE_TYPE_SUN];
    }
}

void cXObject::CalcRoomScoreImpact()
{
    if (IsMultiTile() && !GetMTObject()->IsLeadObject())
    {
        return;
    }

    if (GetData(kObjDataRoomImpact) != 0)
    {
        return;
    }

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
