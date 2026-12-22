#include "target/game/simulator/core/person.h"
#include "common/base/core/e_debug.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/flashpimenu.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/esim.h"
#include "target/game/simulator/core/floatconstants.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/queue.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/motivecurve.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/buckets.h"
#include "target/game/simulator/core/motive.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/xprimparam.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/xrouting.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/portal.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/simulator/core/reconvector.h"
#include "target/game/simulator/core/piecewise.h"
#include "target/game/simulator/utility/tautoptr.h"
#include "target/game/interactor/directinteractor.h"
#include "target/game/statemachine/livemode.h"
#include "target/game/simulator/core/newarray2d.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/passiveinfluencemap.h"
#include "target/game/simulator/core/treetab.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/animation/animatorfactory.h"
#include "target/game/simulator/core/motiveeffects.h"
#include "target/game/simulator/core/neighborhood.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/global.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/xlingo.h"
#include "target/game/simulator/core/proptable.h"
#include "family.h"
#include "house.h"
#include "findgoodlocationparams.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/globalconstantsclient.h"
#include "target/game/simulator/utility/coordconversions.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/core/bomb.h"

#define TREE_ERROR(n)  \
    g_bTreeAssert = 1; \
    fError = n;        \
    Error(n);
#define TREE_ERROR_IF(cond, n) \
    do                         \
    {                          \
        if (cond)              \
        {                      \
            TREE_ERROR(n)      \
            return kError;     \
        }                      \
    } while (0)

void World_StrippedNames(eastl::vector<StackString<64>, eastl::allocator>& names);

class AutonomyConstantsClient : public GlobalConstantsClient
{
public:
    virtual void UpdateConstants();
    AutonomyConstantsClient();
};


eastl::vector<TilePt, eastl::allocator> PassiveInfluenceMovable::m_TileVector;
eastl::vector<TilePt, eastl::allocator> PassiveInfluencePortal::m_TileVector;
Queue<cXPerson*, cXPerson::ROUTING_QUEUE_MAX_SIZE> cXPerson::s_RoutingQueue;
Queue<cXPerson*, cXPerson::ROUTING_QUEUE_MAX_SIZE> cXPerson::s_TrappedQueue;
MotiveCurveArray<kNumMoodWeightCurves> cXPerson::sAdultMoodWeightCurves;
MotiveCurveArray<kNumMoodWeightCurves> cXPerson::sChimpMoodWeightCurves;
MotiveCurveArray<kNumMoodWeightCurves> cXPerson::sBoarMoodWeightCurves;
float gMinAutonomyFamilyScore = 0.2f;
float gMinAutonomyVisitorScore = 0.05f;
float gMinAutonomySittingScore = 0.1f;
int gInteractionRandCount = 5;
float gFunctionalScoreDistanceAttenuation = 3.0f;
bool cXPerson::sUseScalingInteractionRange = true;
short cXPerson::sDumpTFBACount = 10;
int cXPerson::s_nNumRoutedThisFrame;
int cXPerson::s_nNumTrappedThisFrame;
CCollisionGrid* cXPerson::m_sCollisionGrid;
bool cXPerson::sDumpTFBA;
bool cXPerson::sbAllowingCheckTreeAds;
bool cXPerson::sMoodCurvesSetup;
static AutonomyConstantsClient sTheAutonomyClient;
static bool sAutonomyConstantsLoaded;
static const float kMaxCheckTreesToRunInOneTick = 10;

enum tCheckTreeStatus
{
    kCheckTreeNotTested = 0,
    kCheckTreePassed = 1,
    kCheckTreeFailed = 2
};

ActionQueue::ActionQueue() { m_hudAccessLock = true; }

unsigned int ActionQueue::CountVisible() const
{
    unsigned int visibleInteractionCount = 0;
    short previousActionID = 0;
    for (int i = 0; i < (int)Count(); i++)
    {
        const Interaction& action = m_queue.Peek(i);
        if (IsVisibleAction(action))
        {
            if (previousActionID != action.GetID())
            {
                visibleInteractionCount++;
                previousActionID = action.GetID();
            }
        }
    }
    return visibleInteractionCount;
}

void ActionQueue::AddActionToHUD(int index)
{
    if (_gd.m_pH2DTarget)
    {
        m_hudAccessLock = false;
    }
    if (!m_hudAccessLock)
    {
        const Interaction& action = m_queue.Peek(index);
        if (IsVisibleAction(action))
        {
            ERShader* pShader;
            int shaderID = GetShaderForObject(action.GetIconObject(), &pShader);
            if (shaderID != 0 || pShader != NULL)
            {
                int insertGUID = FindVisualInsertGUID(index);
                if (_gd.m_pH2DTarget)
                {
                    _gd.m_pH2DTarget->AddAction(&action, action.GetName(), shaderID, pShader, insertGUID);
                }
                if (pShader)
                {
                    pShader->DelRef();
                }
            }
        }
    }
}

void ActionQueue::SendActionToSimSwitcher(int index)
{
    if (_gd.m_pH2DTarget)
    {
        const Interaction& action = m_queue.Peek(index);
        if (IsVisibleAction(action))
        {
            ERShader* pShader;
            int shaderID = GetShaderForObject(action.GetIconObject(), &pShader);
            if (shaderID != 0 || pShader != NULL)
            {
                int insertGUID = FindVisualInsertGUID(index);
                _gd.m_pH2DTarget->AddActionSimSwitcher(&action, action.GetName(), shaderID, pShader, insertGUID);
                if (pShader)
                {
                    pShader->DelRef();
                }
            }
        }
    }
}

void ActionQueue::RemoveActionFromHUD(int index)
{
    if (!m_hudAccessLock)
    {
        if (index < (int)m_queue.Count())
        {
            const Interaction& action = m_queue.Peek(index);
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->RemoveAction(&action);
            }
        }
    }
}

bool ActionQueue::SetActionText(const BString2& text, unsigned int depth)
{
    if (depth >= m_queue.Count())
    {
        return false;
    }
    m_queue.Peek(depth).SetName(text);
    return true;
}

bool ActionQueue::SetIconObject(cXObject* iconObject, unsigned int depth)
{
    if (depth >= m_queue.Count())
    {
        return false;
    }
    Interaction& action = m_queue.Peek(depth);
    if (action.GetIconObject() != iconObject)
    {
        action.SetIconObject(iconObject);
        if (!IsVisibleAction(action))
        {
            RemoveActionFromHUD(depth);
        }
        else
        {
            AddActionToHUD(depth);
        }
    }
    return true;
}

bool ActionQueue::IsVisibleAction(const Interaction& action) const
{
    bool bActionVisible = false;
    if (action.GetIconObject() && !action.GetHidden())
    {
        bActionVisible = true;
    }
    if (bActionVisible && action.GetContinuation())
    {
        if (Count() == 0)
        {
            return false;
        }
        if (&action != &m_queue.Peek(0))
        {
            bActionVisible = false;
        }
    }
    return bActionVisible;
}

unsigned int ActionQueue::FindVisualInsertGUID(unsigned int index) const
{
    unsigned int searchIndex = index;
    while (searchIndex < Count())
    {
        const Interaction& action = m_queue.Peek(searchIndex);
        if (IsVisibleAction(action))
        {
            return action.GetID();
        }
        searchIndex++;
    }
    return 0;
}

bool ActionQueue::UpdateAction(unsigned int depth)
{
    if (depth >= Count())
    {
        return false;
    }
    Interaction& queueAction = m_queue.Peek(depth);
    if (!IsVisibleAction(queueAction))
    {
        RemoveActionFromHUD(depth);
    }
    else
    {
        AddActionToHUD(depth);
    }
    return true;
}

bool ActionQueue::Insert(const Interaction& action, unsigned int depth)
{
    if (!m_queue.Insert(action, depth))
    {
        return false;
    }
    if (m_queue.Peek(depth).GetID() == 0)
    {
        m_queue.Peek(depth).SetUniqueID();
    }
    AddActionToHUD(depth);
    return true;
}

bool ActionQueue::Remove(unsigned int depth)
{
    if (depth >= Count())
    {
        return false;
    }
    RemoveActionFromHUD(depth);
    bool bVisible = IsVisibleAction(m_queue.Peek(depth));
    if (!m_queue.Remove(depth, 1))
    {
        return false;
    }
    if (depth == 0 && m_queue.Count() != 0 && m_queue.Peek(0).GetContinuation() && bVisible)
    {
        m_queue.Peek(0).SetHidden(false);
        AddActionToHUD(0);
    }
    return true;
}

bool ActionQueue::Enqueue(const Interaction& action) { return Insert(action, Count()); }

void ActionQueue::DisableHUDAccess()
{
    if (!m_hudAccessLock)
    {
        if (_gd.m_pH2DTarget)
        {
            _gd.m_pH2DTarget->RemoveAllActions();
        }
        m_hudAccessLock = true;
        m_hudNum = 0xff;
    }
}

void ActionQueue::EnableHUDAccess()
{
    bool go = false;
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionQueueAvailable())
    {
        go = true;
    }
    if (go)
    {
        m_hudAccessLock = false;
        if (_gd.m_pH2DTarget)
        {
            _gd.m_pH2DTarget->RemoveAllActions();
        }
        for (unsigned int depth = 0; depth < Count(); depth++)
        {
            AddActionToHUD(depth);
        }
    }
}

void ActionQueue::SendAllActionsToSimSwitcher()
{
    for (unsigned int depth = 0; depth < Count(); depth++)
    {
        SendActionToSimSwitcher(depth);
    }
}

void cXPerson::InitializeMotiveStatics()
{
    if (!sMoodCurvesSetup)
    {
        {
            MotiveCurveSet& curves = sAdultMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMotive(sMotiveCurveMap[c]);
                curves[c].SetMaxPoints(kMaxMotiveCurvePoints);
            }
            curves.LoadFromFile(ObjectFolder::GetGlobNamespaceID(), kAdultMoodWeightCurvesID);
        }
        {
            MotiveCurveSet& curves = sChimpMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMotive(sMotiveCurveMap[c]);
                curves[c].SetMaxPoints(kMaxMotiveCurvePoints);
            }
            curves.LoadFromFile(ObjectFolder::GetGlobNamespaceID(), kChimpMoodWeightCurvesID);
        }
        {
            MotiveCurveSet& curves = sBoarMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMotive(sMotiveCurveMap[c]);
                curves[c].SetMaxPoints(kMaxMotiveCurvePoints);
            }
            curves.LoadFromFile(ObjectFolder::GetGlobNamespaceID(), kCatMoodWeightCurvesID);
        }
        sMoodCurvesSetup = true;
    }
}

void cXPerson::CleanupMotiveStatics()
{
    if (sMoodCurvesSetup)
    {
        {
            MotiveCurveSet& curves = sAdultMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMaxPoints(0);
            }
        }
        {
            MotiveCurveSet& curves = sChimpMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMaxPoints(0);
            }
        }
        sMoodCurvesSetup = false;
        {
            MotiveCurveSet& curves = sBoarMoodWeightCurves;
            for (int c = 0; c < curves.size(); c++)
            {
                curves[c].SetMaxPoints(0);
            }
        }
        sMoodCurvesSetup = false;
    }
}

void cXPerson::LoadMotiveEffects()
{
    signed short AdWeightCurveFileID;
    if (GetDef()->motiveEffectsID != 0)
    {
        fMotiveEffects->LoadFromFile(GetBehavior()->GetNamespaceID(), GetDef()->motiveEffectsID);
    }
    else
    {
        switch (GetSimType())
        {
            case PersistentData::kAdult:
                AdWeightCurveFileID = kAdultAdWeightCurvesID;
                break;
            case PersistentData::kCat:
                AdWeightCurveFileID = kCatAdWeightCurvesID;
                break;
            case PersistentData::kLargeDog:
            case PersistentData::kSmallDog:
                AdWeightCurveFileID = kDogAdWeightCurvesID;
                break;
            case PersistentData::kChimp:
                AdWeightCurveFileID = kChimpAdWeightCurvesID;
                break;
            case PersistentData::kBoar:
                AdWeightCurveFileID = kCatAdWeightCurvesID;
                break;
            default:
                return;
        }
        fMotiveEffects->LoadFromFile(GetBehavior()->GetGlobNamespaceID(), AdWeightCurveFileID);
    }
}

void MotiveInc::DoStream(ReconBuffer* r, int)
{
    r->ReconInt(&whichMotive, 1);
    r->ReconFloat(&incPerTick, 1);
    r->ReconFloat(&limit, 1);
}

bool TypedMotiveInc::ShouldMotiveBeApplied(cXPerson* person)
{
    if (person->IsSleeping() && !GetAffectSleepingSims())
    {
        return false;
    }
    if (((person->IsAdult() || person->IsChild()) && GetAfffectPerson()) || (person->IsDog() && GetAffectDog()) ||
        (person->IsCat() && GetAffectCat()))
    {
        return true;
    }
    return false;
}

ConstantsClient* GetAutonomyConstantsClient() { return &sTheAutonomyClient; }

void AutonomyConstantsClient::UpdateConstants()
{
    unsigned int fileID = GetFileID();
    signed short id = GetID();
    ConsoleAutoRefCount<FloatConstants> mc(FloatConstants::CreateInstance());
    mc->Load(fileID, id);
    gMinAutonomyFamilyScore = mc->Get("min autonomy score for family", 0.2f, true);
    gMinAutonomyVisitorScore = mc->Get("min autonomy score for visitors", 0.05f, true);
    gLowAttenuation = mc->Get("low attenuation", 0.002f, true);
    gModerateAttenuation = mc->Get("moderate attenuation", 0.02f, true);
    gHighAttenuation = mc->Get("high attenuation", 0.1f, true);
    gVisLowAttenuation = mc->Get("visitor low attenuation", 0.002f, true);
    gVisModerateAttenuation = mc->Get("visitor moderate attenuation", 0.02f, true);
    gVisHighAttenuation = mc->Get("visitor high attenuation", 0.1f, true);
    gMinAutonomySittingScore = mc->Get("min autonomy score for sitting", 0.2f, true);
    mc->Get("random selection count", 10.0f, true);
    gInteractionRandCount = 10;
    gFunctionalScoreDistanceAttenuation = mc->Get("functional distance attenuation", 3.0f, true);
    sAutonomyConstantsLoaded = true;
}

void ObjectRecord::DoStream(ReconBuffer* r, int)
{
    GetObjectModule()->DoReconObject(r, &fObject);
    r->ReconInt(&fStackLevel, 1);
    r->ReconBool(&fHasIcon);
}

cXPerson::cXPerson(ObjSelector* selector, ObjectModule* module) : cXObject(selector, module)
{
    setPerson(this);
    selector->SetSimulatorPerson(this);
    mNeighbor = NULL;
    fMotives.SetPerson(this);
    fLastMotiveTick = 0;
    fMotiveEffects = NULL;
    m_rainItem = 0;
    memset(fPersonData, 0, sizeof(fPersonData));
    fAnimator = NULL;
    fCurrentRoom = Room::kInvalidRoomID;
    lastCensorshipState = 0;
    bChangingOutfit = false;
    m_bActionExecuting = false;
    m_ignoringThisObjectWhenRouting = NULL;
    m_bInRoutingQueue = false;
    m_bInTrappedQueue = false;
    if (!m_sCollisionGrid)
    {
        GetStaticCollisionGrid();
    }
    if (!m_sCollisionGrid->IsInitialized())
    {
        m_sCollisionGrid->Initialize(g_CollisionBucketSize, g_CollisionGridSize);
    }
}

cXPerson::~cXPerson()
{
    RemoveAllFromRoutingQueue(this);
    RemoveAllFromTrappedQueue(this);
    unsigned short id;
    for (cXPerson* pAwarePerson = GetObjectModule()->GetNextPerson(0); pAwarePerson != NULL;
         pAwarePerson = GetObjectModule()->GetNextPerson(id))
    {
        if (pAwarePerson->fAnimator->GetAwareOfObject() == this)
        {
            pAwarePerson->fAnimator->ClearAwareOfObject(this);
        }
        id = pAwarePerson->GetID();
    }
    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(GetPersonData(kPersonDataNeighborID));
    if (pNeighbor->GetPerson() == this)
    {
        cXPerson* newPerson = NULL;
        for (int i = 0; i < GetObjectModule()->GetNumPeople(); i++)
        {
            cXPerson* currentPerson = GetObjectModule()->GetPeople(i);
            if (currentPerson != this && currentPerson->GetSelector()->GetGUID() == pNeighbor->GetGUID())
            {
                newPerson = currentPerson;
            }
        }
        SetNeighbor(pNeighbor);
        pNeighbor->SetPerson(newPerson);
    }
    delete fAnimator;
    GetEORGlobals()->DestroyInstance(&m_pEoRInstance);
    m_pEoRInstance = NULL;
    GetEORGlobals()->FreeSpriteRenderer(this);
    delete fMotiveEffects;
    if (fObjSel)
    {
        if (fObjSel->GetSimulatorPerson() == this)
        {
            fObjSel->SetSimulatorPerson(NULL);
        }
    }
}

void cXPerson::Initialize()
{
    cXObject::Initialize();
    fHierSlots.size();
    ObjectSlot rightHandSlot;
    rightHandSlot.SetXOffset(1e-8f);
    rightHandSlot.SetHeight(kHeightHand);
    fHierSlots.push_back(rightHandSlot);
    ObjectSlot leftHandSlot;
    leftHandSlot.SetXOffset(1e-8f);
    leftHandSlot.SetHeight(kHeightHand);
    fHierSlots.push_back(leftHandSlot);
    SetData(kObjDataLastSlotNum, fHierSlots.size() - 1);
    GetNeighborhood()->LoadPersistentData(this);
    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(GetPersonData(kPersonDataNeighborID));
    if (pNeighbor->GetPerson() == NULL)
    {
        SetNeighbor(pNeighbor);
        pNeighbor->SetPerson(this);
    }
    GetEORGlobals()->AllocPersonInstance(this);
    if (m_pEoRInstance == NULL || m_pEoRPerson == NULL)
    {
        fAnimator = NULL;
        return;
    }
    if (IsChimp())
    {
        fAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kAnimatorChimp);
    }
    else if (IsBoar())
    {
        fAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kAnimatorBoar);
    }
    else if (IsMale())
    {
        fAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kAnimatorAdultMale);
    }
    else
    {
        fAnimator = AnimatorFactory::GetSingleton()->CreateAnimator(AnimatorFactory::kAnimatorAdultFemale);
    }
    fAnimator->Initialize(this);
    SpriteSlot headSlot(this);
    headSlot.SetAltOffset(0.0f);
    fSpriteSlots.push_back(headSlot);
    GetEORGlobals()->AllocSpriteRenderer(this);
    fMotiveIncs.reserve(2);
    fMotiveEffects = new MotiveEffects(this);
    if (!sMoodCurvesSetup)
    {
        InitializeMotiveStatics();
    }
    if (!sAutonomyConstantsLoaded)
    {
        GetAutonomyConstantsClient()->UpdateConstants();
    }
    ClearIgnoringObject();
    m_idleLoopCount = -32768;
}

void cXPerson::Reset(bool simonce)
{
    signed short visitorStatus = GetPersonData(kPersonDataVisitorStatus);
    signed short visitorType = GetPersonData(kPersonDataPersonType);
    signed short visitorSchedule = GetPersonData(kPersonDataVisitorSchedule);
    memset(fPersonData, 0, sizeof(fPersonData));
    SetPersonData(kPersonDataVisitorStatus, visitorStatus);
    SetPersonData(kPersonDataPersonType, visitorType);
    SetPersonData(kPersonDataVisitorSchedule, visitorSchedule);
    GetNeighborhood()->LoadPersistentData(this);
    fAnimator->ResetSuits();
    cXObject::Reset(simonce);
    fAnimator->Reset();
    m_rainItem = 0;
    m_idleLoopCount = -32768;
    ClearIgnoringObject();
    LoadMotiveEffects();
}

void cXPerson::PostLoad(int version, Globs::TransitionType transitionType)
{
    GetNeighborhood()->LoadPersistentData(this);
    cXObject::PostLoad(version, transitionType);
    UpdateCurrentRoom();
    fAnimator->ForceLocation();
    bool isPlaceholder = fObjSel == GetObjectFolder()->GetPlaceholder();
    if (isPlaceholder)
    {
        fModule->CleanupPeople(this);
        Cleanup(NULL);
        fModule->AddToKillQueue(GetID(), true);
    }
    LoadMotiveEffects();
    if (IsGhost())
    {
        GetESimPerson()->DrawSim(false);
        fModule->CleanupPeople(this);
        Cleanup(NULL);
        fModule->AddToKillQueue(GetID(), true);
    }
    else if (!IsPersonDying())
    {
        fAnimator->SetIdleInitialized(false);
        GetESimPerson()->DrawSim(true);
    }
    else
    {
        GetESimPerson()->DrawSim(false);
    }
}

void cXPerson::PreSave()
{
    cXObject::PreSave();
    GetNeighborhood()->SavePersistentData(this);
}

TreeReturnCode cXPerson::TrySetMotiveDelta(StackElem* elem, XPrimParam* param)
{
    signed short incPerHour;
    signed short maxValue;
    size_t size;
    MotiveInc motiveInc;
    SetMotiveDeltaParam* smd = &param->setMotiveDelta;
    if (smd->IsInfluence())
    {
        return cXObject::TrySetMotiveDelta(elem, param);
    }
    if (smd->GetClearAll())
    {
        fMotiveIncs.clear();
        return kTrueComplete;
    }
    switch (smd->motiveNum)
    {
        case kMotiveEnergy:
        case kMotiveComfort:
        case kMotiveHunger:
        case kMotiveHygiene:
        case kMotiveBladder:
        case kMotiveScratch:
        case kMotiveChew:
        case kMotiveSocial:
        case kMotiveFun:
            break;
        default:
            TREE_ERROR(kTreeErrorBadMotive) return kError;
    }
    if (InterpValue(smd->deltaOwner, smd->deltaData, NULL, NULL, &incPerHour, NULL) == kError)
    {
        return kError;
    }
    if (InterpValue(smd->maxOwner, smd->maxData, NULL, NULL, &maxValue, NULL) == kError)
    {
        return kError;
    }
    size = fMotiveIncs.size();
    if (size >= 16)
    {
        return kTrueComplete;
    }
    motiveInc.whichMotive = smd->motiveNum;
    motiveInc.incPerTick = incPerHour / 60.0f / 30.0f;
    motiveInc.limit = maxValue;
    fMotiveIncs.push_back(motiveInc);
    return kTrueComplete;
}

TreeReturnCode cXPerson::TryGosubFoundAction(StackElem* elem)
{
    cXObject* theObject;
    const ITreeTable* theTable;
    int entryIndex;
    TREE_ERROR_IF(elem->fObjectID == 0, kTreeErrorBadStackObject);
    theObject = GetObjectFromID(elem->fObjectID);
    if (theObject == NULL)
    {
        return kFalseComplete;
    }
    theTable = theObject->GetTreeTab();
    if (theTable == NULL)
    {
        return kFalseComplete;
    }
    entryIndex = fData[kObjDataActionIndex];
    const ITreeTableEntry* entry = theTable->GetEntryByIndex(entryIndex);
    TREE_ERROR_IF(entry == NULL, kTreeErrorBadInteraction);
    signed short treeID = entry->GetActionTreeID();
    signed short stackVars[4] = { 0, 0, 0, 0 };
    if (GosubObjectTree(theObject, stackVars, treeID, false))
    {
        Interaction temp(this, theObject, entryIndex, 2);
        temp.SetStackVars(stackVars);
        SetCurrentAction(temp);
        return kStackLoaded;
    }
    return kError;
}

TreeReturnCode cXPerson::TryLookTowards(StackElem* elem, XPrimParam* param)
{
    if (!IsModelLoaded())
    {
        return kEngaged;
    }
    switch (param->lookTowards.typeOfLook)
    {
        case 0:
            return kTrueComplete;
        case 1:
        {
            if (elem->fPrimState == 0)
            {
                if (!IsIdling())
                {
                    return kFalseComplete;
                }
                fDestList.erase(fDestList.begin(), fDestList.end());
                FTilePt pt0(fLocation);
                EGlobal& Globals = *GetEORGlobals();
                float Angle = ANGLE_DTOR(45.0f + Globals.m_vCameraRotDegrees);
                EVec3 vTemp;
                vTemp.y = 100.0f * -cosf(Angle);
                vTemp.x = 100.0f * -sinf(Angle);
                FTilePt pt2(vTemp.x, vTemp.y);
                pt2 += pt0;
                fDestList.push_back(pt0);
                fDestList.push_back(pt0);
                fDestList.push_back(pt2);
                SetData(kObjDataUnknown9, 0);
                fAnimator->BeginFollow(0.0f);
                elem->fPrimState = 1;
            }
            TreeReturnCode result = fAnimator->FollowOneStep();
            if (result != kEngaged && !fAnimator->EndFollow())
            {
                result = kEngaged;
            }
            return result;
        }
        case 2:
        case 3:
        {
            if (elem->fPrimState == 0)
            {
                if (!IsIdling())
                {
                    return kFalseComplete;
                }
                cXObject* stackObj = GetObjectFromID(elem->fObjectID);
                TREE_ERROR_IF(stackObj == NULL, kTreeErrorBadStackObject);
                fDestList.erase(fDestList.begin(), fDestList.end());
                FTilePt pt1(fLocation);
                FTilePt pt2(stackObj->GetLocation());
                if (param->lookTowards.typeOfLook == 3)
                {
                    FTilePt delta(pt2);
                    delta -= pt1;
                    delta *= 2;
                    pt2 -= delta;
                }
                fDestList.push_back(pt1);
                fDestList.push_back(pt1);
                fDestList.push_back(pt2);
                SetData(kObjDataUnknown9, 0);
                fAnimator->BeginFollow(0.0f);
                elem->fPrimState = 1;
            }
            TreeReturnCode result = fAnimator->FollowOneStep();
            if (result != kEngaged && !fAnimator->EndFollow())
            {
                result = kEngaged;
            }
            return result;
        }
        default:
            TREE_ERROR(kTreeErrorBadLookTowardsType) return kError;
    }
}

TreeReturnCode cXPerson::TryGotoRoutingSlot(StackElem* elem, XPrimParam* param)
{
    cXObject* to;
    RoutingSlot* rs;
    if (!IsModelLoaded())
    {
        return kEngaged;
    }
    to = GetObjectFromID(elem->fObjectID);
    if (elem->fPrimState == 0)
    {
        fAnimator->EnableSmoothRoute();
        TREE_ERROR_IF(!to, kTreeErrorNoRouteTarget);
        if (param->gotoRoutingSlot.paramType == 0)
        {
            if (param->gotoRoutingSlot.paramValue < 0 && param->gotoRoutingSlot.paramValue >= elem->fNumParams)
            {
                TREE_ERROR(kTreeErrorBadParam) return kError;
            }
            int slotNum = elem->GetParams()[param->gotoRoutingSlot.paramValue];
            if (slotNum < 0 || slotNum >= to->GetNumRoutingSlots())
            {
                TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
            }
            rs = to->GetRoutingSlot(slotNum);
        }
        else if (param->gotoRoutingSlot.paramType == 1)
        {
            int slotNum = param->gotoRoutingSlot.paramValue;
            if (slotNum < 0 || slotNum >= to->GetNumRoutingSlots())
            {
                TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
            }
            rs = to->GetRoutingSlot(slotNum);
        }
        else if (param->gotoRoutingSlot.paramType != 2)
        {
            TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
        }
        else
        {
            int slotNum = param->gotoRoutingSlot.paramValue;
            if (slotNum < 0 || slotNum >= fModule->GetNumGlobalRoutingSlots())
            {
                TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
            }
            rs = &fModule->GetGlobalRoutingSlot(slotNum);
        }
        rs->SetAllowFailureTrees(param->gotoRoutingSlot.GetAllowFailureTrees());
        TreeReturnCode ret_val = GotoRoutingSlot(to, rs, elem->fPrimState);
        return ret_val;
    }
    TreeReturnCode ret_val = GotoRoutingSlot(to, NULL, elem->fPrimState);
    return ret_val;
}

TreeReturnCode cXPerson::FollowGetRoutingSlot(StackElem* elem, XPrimParam* param, cXObject* to, RoutingSlot** rs)
{
    if (param->followSims.paramType == 0)
    {
        if (param->followSims.paramValue < 0 && param->followSims.paramValue >= elem->fNumParams)
        {
            TREE_ERROR(kTreeErrorBadParam) return kError;
        }
        int slotNum = elem->GetParams()[param->followSims.paramValue];
        if (slotNum < 0 || slotNum >= to->GetNumRoutingSlots())
        {
            TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
        }
        *rs = to->GetRoutingSlot(slotNum);
    }
    else if (param->followSims.paramType == 1)
    {
        int slotNum = param->followSims.paramValue;
        if (slotNum < 0 || slotNum >= to->GetNumRoutingSlots())
        {
            TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
        }
        *rs = to->GetRoutingSlot(slotNum);
    }
    else if (param->followSims.paramType != 2)
    {
        TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
    }
    else
    {
        int slotNum = param->followSims.paramValue;
        if (slotNum < 0 || slotNum >= fModule->GetNumGlobalRoutingSlots())
        {
            TREE_ERROR(kTreeErrorBadRoutingSlot) return kError;
        }
        *rs = &fModule->GetGlobalRoutingSlot(slotNum);
    }
    (*rs)->SetAllowFailureTrees(param->followSims.GetAllowFailureTrees());
    return kEngaged;
}

bool cXPerson::FollowIsPathUpdated(cXObject* to)
{
    int last_room = GetFixedWorld()->ResolveRoomID(m_TargetLastLoc, 1);
    int cur_room = to->GetRoom();
    if (last_room != cur_room)
    {
        return true;
    }
    int tar_dist = to->GetLocation().SquareDist(GetLocation());
    int target_delta = m_TargetLastLoc.SquareDist(to->GetLocation());
    if (tar_dist > 128 * 128)
    {
        if (target_delta > 48 * 48)
        {
            return true;
        }
    }
    if (tar_dist > 96 * 96)
    {
        if (target_delta > 32 * 32)
        {
            return true;
        }
    }
    if (tar_dist > 64 * 64)
    {
        if (target_delta > 16 * 16)
        {
            return true;
        }
    }
    if (tar_dist > 32 * 32)
    {
        if (target_delta > 128)
        {
            return true;
        }
    }
    if (tar_dist > 16 * 16)
    {
        if (target_delta > 0)
        {
            return true;
        }
    }
    return false;
}

TreeReturnCode cXPerson::TryFollowSims(StackElem* elem, XPrimParam* param)
{
    GetPerson()->GetSAnimator()->SetWalkRunStyle(SAnimator2::kImmediateRunStyle);
    if (!IsModelLoaded())
    {
        return kEngaged;
    }
    if (elem->fPrimState == 0)
    {
        m_tick_counter = 0;
        m_error_count = 0;
        m_time = 0;
        m_time_to_end = false;
        fTemp[0] = 0;
    }
    if (++m_tick_counter & 8)
    {
        signed short locals[2];
        locals[0] = 0;
        locals[1] = m_time;
        XRoute* route = GetCurrentRoute();
        if (route)
        {
            int oldTargetIndex = fAnimator->GetCurDestNode();
            int size = fDestList.size() - 1;
            FTilePt start_point(GetLocation());
            float distance = 0.0f;
            for (int i = oldTargetIndex; i < size; i++)
            {
                FTilePt end_point(fDestList[i]);
                float x1 = start_point.x.ToFloat();
                float x2 = end_point.x.ToFloat();
                float dx = x2 - x1;
                float y1 = start_point.y.ToFloat();
                float y2 = end_point.y.ToFloat();
                float dy = y2 - y1;
                float dist = dx * dx + dy * dy;
                dist = fastsqrtf(dist);
                distance += dist;
                start_point = end_point;
            }
            locals[0] = distance;
        }
        signed short temp = fTemp[0];
        if (!RunCheckTree(elem->fBehavior, elem->fObjectID, param->followSims.callbackValue, locals))
        {
            m_time_to_end = true;
        }
        fTemp[0] = temp;
    }
    if (m_tick_counter > 24)
    {
        m_tick_counter = 0;
        m_time++;
    }
    cXObject* to = GetObjectFromID(elem->fObjectID);
    TREE_ERROR_IF(!to, kTreeErrorNoRouteTarget);
    if (elem->fPrimState == 0 || elem->fPrimState == 21)
    {
        if (m_time_to_end)
        {
            return kTrueComplete;
        }
        int dist = to->GetLocation().SquareDist(GetLocation());
        fTemp[0]++;
        if (dist < 32 * 32 && fTemp[0] < 8)
        {
            elem->fPrimState = 21;
            return kEngaged;
        }
        if (dist < 16 * 16 && fTemp[0] < 16)
        {
            elem->fPrimState = 21;
            return kEngaged;
        }
        fTemp[0] = 0;
        to->GetLocation(&m_TargetLastLoc);
        RoutingSlot* rs = NULL;
        if (!FollowGetRoutingSlot(elem, param, to, &rs))
        {
            return kFalseComplete;
        }
        TreeReturnCode ret = GotoRoutingSlot(to, rs, elem->fPrimState);
        if (ret == kTrueComplete)
        {
            return kEngaged;
        }
        return ret;
    }
    if (!m_time_to_end)
    {
        XRoute* route = GetCurrentRoute();
        if (!route)
        {
            to->GetLocation(&m_TargetLastLoc);
            elem->fPrimState = 21;
            return kEngaged;
        }
        bool need_to_route = FollowIsPathUpdated(to);
        if (need_to_route && fAnimator->GetFollowMode() == SAnimator2::kFollowMiddle)
        {
            int dist = to->GetLocation().SquareDist(GetLocation());
            if (dist < 384)
            {
                int oldTargetIndex = fAnimator->GetCurDestNode();
                fDestList.resize(oldTargetIndex);
                fDestList.push_back(GetLocation());
                fDestList.push_back(to->GetLocation());
            }
            else
            {
                route->BuildGoalList();
                int oldTargetIndex = fAnimator->GetCurDestNode();
                int dist = fDestList[oldTargetIndex].SquareDist(GetLocation());
                if (dist < 16 * 16)
                {
                    route->SetStartPt(fDestList[oldTargetIndex]);
                }
                else
                {
                    float x1 = GetLocation().x.ToFloat();
                    float x2 = fDestList[oldTargetIndex].x.ToFloat();
                    float dx = x2 - x1;
                    float y1 = GetLocation().y.ToFloat();
                    float y2 = fDestList[oldTargetIndex].y.ToFloat();
                    float dy = y2 - y1;
                    float dist = dx * dx + dy * dy;
                    dist = fastsqrtf(dist);
                    float stepX = dx / dist;
                    float stepY = dy / dist;
                    x1 += stepX;
                    y1 += stepY;
                    FTilePt new_point;
                    new_point.x.SetFromFloat(x1);
                    new_point.y.SetFromFloat(y1);
                    route->SetStartPt(new_point);
                }
                if (route->FindPath(fTempList, 1000))
                {
                    fTempList.push_back(to->GetLocation());
                    int fdestsize = fDestList.size();
                    int ftempsize = fTempList.size();
                    if (oldTargetIndex + ftempsize < fdestsize)
                    {
                        int i;
                        int j;
                        for (i = oldTargetIndex, j = 0; i < oldTargetIndex + ftempsize; j++, i++)
                        {
                            fDestList[i] = fTempList[j];
                        }
                        fDestList.resize(oldTargetIndex + ftempsize);
                    }
                    else
                    {
                        int j = 0;
                        for (int i = oldTargetIndex; i < fdestsize; j++, i++)
                        {
                            fDestList[i] = fTempList[j];
                        }
                        for (int i = fdestsize; i < oldTargetIndex + ftempsize; j++, i++)
                        {
                            fDestList.push_back(fTempList[j]);
                        }
                    }
                    fTempList.resize(0);
                    to->GetLocation(&m_TargetLastLoc);
                }
            }
        }
    }
    else if (fAnimator->GetFollowMode() == SAnimator2::kFollowMiddle)
    {
        int oldTargetIndex = fAnimator->GetCurDestNode();
        FTilePt old_point(fDestList[oldTargetIndex]);
        fDestList.resize(oldTargetIndex);
        fDestList.push_back(GetLocation());
        fDestList.push_back(old_point);
    }
    else
    {
        XRoute* route = GetCurrentRoute();
        if (!route)
        {
            return kTrueComplete;
        }
    }
    TreeReturnCode ret = GotoRoutingSlot(to, NULL, elem->fPrimState);
    if (m_time_to_end)
    {
        return ret;
    }
    if (ret == kTrueComplete)
    {
        return kEngaged;
    }
    if (ret == kFalseComplete)
    {
        if (m_error_count > 10)
        {
            return ret;
        }
        m_error_count++;
    }
    return ret;
}

void cXPerson::RemoveAllFromRoutingQueue(cXPerson* pPerson)
{
    if (!pPerson)
    {
        return;
    }
    while (s_RoutingQueue.Contains(pPerson))
    {
        s_RoutingQueue.Remove(pPerson);
    }
}

void cXPerson::RemoveAllFromTrappedQueue(cXPerson* pPerson)
{
    if (!pPerson)
    {
        return;
    }
    while (s_TrappedQueue.Contains(pPerson))
    {
        s_TrappedQueue.Remove(pPerson);
    }
}

bool cXPerson::PopFromRoutingQueue(cXPerson* pPerson)
{
    if (!pPerson)
    {
        return false;
    }
    if (pPerson->IsRoutingQueueEmpty())
    {
        return true;
    }
    if (s_RoutingQueue.Peek(0) == pPerson)
    {
        s_RoutingQueue.Dequeue(pPerson);
        if (!s_RoutingQueue.Contains(pPerson))
        {
            pPerson->m_bInRoutingQueue = false;
        }
        return true;
    }
    return false;
}

bool cXPerson::CanRouteThisFrame()
{
    if (s_nNumRoutedThisFrame < MAX_ROUTING_CALLS_PER_FRAME)
    {
        if (IsRoutingQueueEmpty() || this == s_RoutingQueue.Peek(0))
        {
            return true;
        }
    }
    return false;
}

bool cXPerson::CanAskOthersToMoveThisFrame()
{
    if (s_nNumRoutedThisFrame < MAX_ASK_OTHERS_TO_MOVE_CALLS_PER_FRAME)
    {
        if (IsRoutingQueueEmpty() || this == s_RoutingQueue.Peek(0))
        {
            return true;
        }
    }
    return false;
}

TreeReturnCode cXPerson::GotoRoutingSlot(cXObject* to, const RoutingSlot* const rs, int& primState)
{
    if (primState == RoutingState_None || primState == RoutingState_ReRoute)
    {
        if (rs && rs->IsTS2RoutingSlot())
        {
            if (to->IsMultiTile())
            {
                cXMTObject* pCurrent = to->GetMTObject();
                while (pCurrent)
                {
                    ObjDefinition* pObjDefinition = pCurrent->GetDef();
                    if (pObjDefinition && pObjDefinition->multiTileLeadObject > 0)
                    {
                        to = pCurrent;
                        pCurrent = NULL;
                    }
                    else
                    {
                        pCurrent = pCurrent->fMultiNext;
                    }
                }
            }
        }
        if (!to || !to->IsInWorld() ? true : false)
        {
            if (to)
            {
                E_ASSERT(to->IsPortal());
            }
            return kFalseComplete;
        }
        XRoute temp(this, to, rs);
        if (IsGhost())
        {
            temp.GetRoutingSlot()->SetIgnoreRooms(true);
        }
        if (fRouteStack.size() != 0 && !fRouteStack[0].GetRoutingSlot()->GetAllowFailureTrees())
        {
            temp.GetRoutingSlot()->SetAllowFailureTrees(false);
        }
        else if (fRouteStack.size() == 0)
        {
            if (GetData(kObjDataWalkRunStyle) == 0)
            {
                if (temp.GetDest() == temp.GetStart() && temp.GetRoutingSlot()->IsFacingTowardsObject())
                {
                    CalcShortDistance(temp.GetDest());
                    return kTrueComplete;
                }
            }
        }
        if (fRouteStack.size() == 0)
        {
            fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
        }
        fRouteStack.push_back(temp);
        primState = RoutingState_Initial;
    }
    XRoute* route = GetCurrentRoute();
    if (!route)
    {
        return kFalseComplete;
    }
    if (route->GetDest() == NULL)
    {
        E_ASSERT(fAnimator->IsFollowing());
        primState = RoutingState_None;
        fRouteStack.pop_back();
        return kEngaged;
    }
    if (!route->GetDest() || !route->GetDest()->IsInWorld() ? true : false)
    {
        switch (primState)
        {
            case RoutingState_Walking:
                primState = RoutingState_ObjectDeletedWhileWalking;
                break;
            default:
                primState = RoutingState_ObjectDeleted;
                break;
        }
    }
    if (!route->GetValid())
    {
        switch (primState)
        {
            case RoutingState_None:
            case RoutingState_WaitingForStand:
            case RoutingState_WalkingSucceeded:
            case RoutingState_Waiting:
            case RoutingState_WaitingForFailureFeedback:
                break;
            case RoutingState_WaitingForPortal:
                route->SetCurPortal(NULL);
                break;
            case RoutingState_Walking:
                primState = RoutingState_RouteInvalidatedWhileWalking;
                break;
        }
        route->SetValid(true);
    }
    TreeReturnCode result = kEngaged;
    bool bYieldPrimitive = false;
    while (!bYieldPrimitive)
    {
        switch (primState)
        {
            case RoutingState_None:
                break;
            case RoutingState_Failed:
                primState = Routing_Failed(bYieldPrimitive, result);
                break;
            case RoutingState_Succeeded:
                primState = Routing_Succeeded(bYieldPrimitive, result);
                break;
            case RoutingState_NeedFailureFeedback:
                primState = Routing_NeedFailureFeedback(bYieldPrimitive, result);
                break;
            case RoutingState_WaitingForFailureFeedback:
                primState = Routing_WaitingForFailureFeedback(bYieldPrimitive, result);
                break;
            case RoutingState_WaitingForPortal:
                primState = Routing_WaitingForPortal(bYieldPrimitive, result);
                break;
            case RoutingState_Trapped:
                primState = Routing_Trapped(bYieldPrimitive, result);
                break;
            case RoutingState_Initial:
                primState = Routing_Initial(bYieldPrimitive, result);
                break;
            case RoutingState_FoundGoals:
                primState = Routing_FoundGoals(bYieldPrimitive, result);
                break;
            case RoutingState_FoundPath:
                primState = Routing_FoundPath(bYieldPrimitive, result);
                break;
            case RoutingState_Walking:
                primState = Routing_Walking(bYieldPrimitive, result);
                break;
            case RoutingState_ObjectDeleted:
                primState = Routing_ObjectDeleted(bYieldPrimitive, result);
                break;
            case RoutingState_ObjectDeletedWhileWalking:
                primState = Routing_ObjectDeletedWhileWalking(bYieldPrimitive, result);
                break;
            case RoutingState_WalkingFailed:
                primState = Routing_WalkingFailed(bYieldPrimitive, result);
                break;
            case RoutingState_RouteInvalidatedWhileWalking:
                primState = Routing_RouteInvalidatedWhileWalking(bYieldPrimitive, result);
                break;
            case RoutingState_WalkTerminated:
                primState = Routing_WalkTerminated(bYieldPrimitive, result);
                break;
            case RoutingState_WalkingSucceeded:
                primState = Routing_WalkingSucceeded(bYieldPrimitive, result);
                break;
            case RoutingState_WaitingForSit:
                primState = Routing_WaitingForSit(bYieldPrimitive, result);
                break;
            case RoutingState_WaitingForStand:
                primState = Routing_WaitingForStand(bYieldPrimitive, result);
                break;
            case RoutingState_WaitingForPersonToMove:
                primState = Routing_WaitingForPersonToMove(bYieldPrimitive, result);
                break;
            case RoutingState_Waiting:
                primState = Routing_Waiting(bYieldPrimitive, result);
                break;
            default:
                primState = RoutingState_Failed;
                break;
        }
    }
    if (result != kEngaged)
    {
        ClearIgnoringObject();
    }
    return result;
}

cXPerson::RoutingState cXPerson::Routing_Initial(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route;
    XRoute* i;
    if (!(GetData(kObjDataFlags) & kObjFlagCanWalk))
    {
        return RoutingState_Failed;
    }
    route = GetCurrentRoute();
    cXObject* dest = route->GetDest();
    if (!IsGhost())
    {
        if (dest->GetData(kObjDataRoom) != GetData(kObjDataRoom))
        {
            signed short obj_type = dest->GetType();
            if (obj_type == kObjTypePortal)
            {
                for (i = fRouteStack.begin(); i != fRouteStack.end(); i++)
                {
                    if ((cXObject*)i->GetCurPortal() == dest)
                    {
                        return RoutingState_Failed;
                    }
                }
            }
            return RoutingState_WaitingForPortal;
        }
    }
    if (ShouldInterrupt() && fAnimator->IsInterruptable())
    {
        route->SetResult(kRouteResultInterrupted);
        return RoutingState_Failed;
    }
    route->BuildGoalList();
    if (GetIdleState() == kIdleStateChairSitting)
    {
        if (route->IsPersonSittingOnChairGoal(this))
        {
            return RoutingState_Succeeded;
        }
        cXObject* chair = GetContainer();
        if (chair && chair->IsChair())
        {
            signed short standTreeID = chair->GetTreeID(kOEP_stand);
            if (standTreeID != 0)
            {
                signed short stck[4] = { 0, 0, 0, 0 };
                stck[0] = route->GetExitDirFlag();
                if (GosubObjectTree(chair, stck, standTreeID, false))
                {
                    SetPersonData(kPersonDataRouteDirFlag, route->GetExitDirFlag());
                    SetPersonData(kPersonDataFootprintMask, 0);
                    result = kStackLoaded;
                    bYieldPrimitive = true;
                    return RoutingState_WaitingForStand;
                }
            }
        }
        else
        {
            TREE_ERROR(kTreeErrorNoRouteTarget)
            result = kError;
            bYieldPrimitive = true;
        }
        return RoutingState_Failed;
    }
    bYieldPrimitive = true;
    return RoutingState_FoundGoals;
}

cXPerson::RoutingState cXPerson::Routing_WaitingForPortal(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (ShouldInterrupt() && fAnimator->IsInterruptable())
    {
        route->SetResult(kRouteResultInterrupted);
        return RoutingState_Failed;
    }
    cXObject* dest = route->GetDest();
    if (dest->GetData(kObjDataRoom) != GetData(kObjDataRoom))
    {
        cXPortal* lastPortal = route->GetCurPortal();
        if (lastPortal)
        {
            if (!GetLastResult())
            {
                cXPortal::FailedPortalTree(fModule, this, lastPortal);
            }
        }
        if (TryRoomRouting(route))
        {
            SetPersonData(kPersonDataFootprintMask, 0);
            result = kStackLoaded;
            bYieldPrimitive = true;
            return RoutingState_WaitingForPortal;
        }
        route->SetResult(kRouteResultRoomNotFound);
        return RoutingState_NeedFailureFeedback;
    }
    SetPersonData(kPersonDataFootprintMask, route->GetFootprintMask());
    return RoutingState_Initial;
}

cXPerson::RoutingState cXPerson::Routing_Walking(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (ShouldInterrupt() && fAnimator->IsInterruptable())
    {
        route->SetResult(kRouteResultInterrupted);
        return RoutingState_WalkTerminated;
    }
    if (fRouteStack.size() == 0)
    {
        return RoutingState_WalkTerminated;
    }
    if (fDestList.size() == 0)
    {
        return RoutingState_WalkTerminated;
    }
    result = fAnimator->FollowOneStep();
    switch (result)
    {
        case kEngaged:
            bYieldPrimitive = true;
            return RoutingState_Walking;
        case kTrueComplete:
            return RoutingState_WalkingSucceeded;
        case kFalseComplete:
            return RoutingState_WalkingFailed;
        default:
            return RoutingState_WalkingFailed;
    }
}

cXPerson::RoutingState cXPerson::Routing_WaitingForSit(bool&, TreeReturnCode&)
{
    XRoute* route = GetCurrentRoute();
    if (GetLastTransition())
    {
        return RoutingState_Succeeded;
    }
    signed short chairResult = GetPersonData(kPersonDataRouteResult);
    if (chairResult == kRouteResultSuccess)
    {
        route->SetResult(kRouteResultCouldntSit);
    }
    else
    {
        route->SetResult(chairResult);
    }
    return RoutingState_NeedFailureFeedback;
}

cXPerson::RoutingState cXPerson::Routing_WaitingForStand(bool&, TreeReturnCode&)
{
    XRoute* route = GetCurrentRoute();
    SetPersonData(kPersonDataFootprintMask, route->GetFootprintMask());
    if (GetLastTransition())
    {
        if (IsIdling())
        {
            return RoutingState_Initial;
        }
    }
    else
    {
        GetIdleState();
    }
    route->SetResult(kRouteResultCouldntStand);
    return RoutingState_NeedFailureFeedback;
}

cXPerson::RoutingState cXPerson::Routing_Trapped(bool& bYieldPrimitive, TreeReturnCode& result)
{
    if (!CanAskOthersToMoveThisFrame())
    {
        if (!m_bInRoutingQueue)
        {
            s_RoutingQueue.Enqueue(this);
            m_bInRoutingQueue = true;
        }
        result = kEngaged;
        bYieldPrimitive = true;
        return RoutingState_Trapped;
    }
    s_nNumRoutedThisFrame++;
    PopFromRoutingQueue(this);
    result = kEngaged;
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    XRoute* route = GetCurrentRoute();
    if (route->GetTrapCount() == 0)
    {
        FTilePt lastLoc(route->GetLastLocation());
        int sdist = lastLoc.SquareDist(fLocation);
        lastLoc = fLocation;
        route->SetLastLocation(lastLoc);
        if (sdist > 8 * 8)
        {
            route->SetTrapCount(0);
            return RoutingState_Initial;
        }
        route->SetTrapCount(1);
        return RoutingState_Trapped;
    }
    if (route->GetTrapCount() == 1)
    {
        route->SetTrapCount(2);
        if (route->GetMovingPerson() == NULL && AskOthersToMove(route))
        {
            E_ASSERT(route->GetMovingPerson());
            return RoutingState_WaitingForPersonToMove;
        }
        return RoutingState_NeedFailureFeedback;
    }
    if (route->GetTrapCount() == 2)
    {
        route->SetTrapCount(3);
        return RoutingState_Initial;
    }
    if (route->GetTrapCount() == 3)
    {
        return RoutingState_NeedFailureFeedback;
    }
    return RoutingState_Failed;
}

cXPerson::RoutingState cXPerson::Routing_Failed(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (route->GetResult() == kRouteResultSuccess)
    {
        route->SetResult(kRouteResultCantRoute);
    }
    CleanUpAfterFinishingRoute(RoutingState_Failed);
    result = kFalseComplete;
    bYieldPrimitive = true;
    return RoutingState_Failed;
}

cXPerson::RoutingState cXPerson::Routing_Succeeded(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    bool canPlace;
    if (GetPersonData(kPersonDataFootprintMask) != 0)
    {
        SetPersonData(kPersonDataFootprintExtensions, GetPersonData(kPersonDataFootprintMask));
        canPlace = CanPlace(fLocation, fLevel, NULL, 0);
        if (!canPlace)
        {
            SetPersonData(kPersonDataFootprintExtensions, 0);
        }
    }
    else
    {
        canPlace = CanPlace(fLocation, fLevel, NULL, 0);
    }
    if (canPlace)
    {
        Place(fLocation, fLevel, NULL, 0);
        if (fDestList.size() >= 2 && fData[kObjDataUnknown9] == 0)
        {
            FTilePt final(fDestList[fDestList.size() - 2]);
            SetData(kObjDataDirection, final.GetApproximateDirection(fDestList[fDestList.size() - 1]));
            ForceLocation();
        }
        route->SetResult(kRouteResultSuccess);
        result = kTrueComplete;
        bYieldPrimitive = true;
    }
    else
    {
        if (GetPersonData(kPersonDataIdleState) == kIdleStateStanding)
        {
            route->SetResult(kRouteResultCantRoute);
            bYieldPrimitive = false;
            return RoutingState_Failed;
        }
        route->SetResult(kRouteResultSuccess);
        bYieldPrimitive = true;
        result = kTrueComplete;
    }
    CleanUpAfterFinishingRoute(RoutingState_Succeeded);
    return RoutingState_Succeeded;
}

cXPerson::RoutingState cXPerson::Routing_WalkingSucceeded(bool& bYieldPrimitive, TreeReturnCode&)
{
    if (fAnimator->EndFollow())
    {
        return RoutingState_Succeeded;
    }
    bYieldPrimitive = true;
    return RoutingState_WalkingSucceeded;
}

cXPerson::RoutingState cXPerson::Routing_WalkingFailed(bool& bYieldPrimitive, TreeReturnCode&)
{
    if (fAnimator->EndFollow())
    {
        return RoutingState_Trapped;
    }
    bYieldPrimitive = true;
    return RoutingState_WalkingFailed;
}

cXPerson::RoutingState cXPerson::Routing_WalkTerminated(bool& bYieldPrimitive, TreeReturnCode&)
{
    if (fAnimator->EndFollow())
    {
        return RoutingState_Failed;
    }
    bYieldPrimitive = true;
    return RoutingState_WalkTerminated;
}

cXPerson::RoutingState cXPerson::Routing_FoundPath(bool& bYieldPrimitive, TreeReturnCode&)
{
    XRoute* route = GetCurrentRoute();
    float distAccurate = CalcShortDistance(route->GetDest());
    fAnimator->BeginFollow(distAccurate);
    bYieldPrimitive = true;
    return RoutingState_Walking;
}

cXPerson::RoutingState cXPerson::Routing_Waiting(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (ShouldInterrupt() && fAnimator->IsInterruptable())
    {
        route->SetResult(kRouteResultInterrupted);
        return RoutingState_Failed;
    }
    int waitStartTicks = route->GetWaitStartTicks();
    if (waitStartTicks == 0)
    {
        waitStartTicks = GetSimulator()->GetTicks();
    }
    int ticksPassed = GetSimulator()->GetTicks() - waitStartTicks;
    if (ticksPassed < kWaitLimitTicks)
    {
        signed short treeID = GetBehavior()->GetTreeIDByName("sg_route waiting animation");
        if (treeID != 0 && GosubObjectTree(this, NULL, treeID, false))
        {
            result = kStackLoaded;
            bYieldPrimitive = true;
            return RoutingState_Waiting;
        }
    }
    route->SetWaitStartTicks(0);
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    return RoutingState_Initial;
}

cXPerson::RoutingState cXPerson::Routing_WaitingForPersonToMove(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (ShouldInterrupt() && fAnimator->IsInterruptable())
    {
        route->SetResult(kRouteResultInterrupted);
        return RoutingState_Failed;
    }
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    if (route->GetMovingPerson() == NULL)
    {
        route->SetWaitStartTicks(0);
        if (route->GetMoveSuccess())
        {
            route->SetTrapCount(0);
        }
        return RoutingState_Initial;
    }
    if (route->GetWaitStartTicks() == 0)
    {
        signed short treeID = GetBehavior()->GetTreeIDByName("sg_route ask to move animation");
        if (treeID != 0 && GosubObjectTree(this, NULL, treeID, false))
        {
            GetCurElem()->fObjectID = route->GetMovingPerson()->GetID();
            result = kStackLoaded;
            bYieldPrimitive = true;
            route->SetWaitStartTicks(GetSimulator()->GetTicks());
            return RoutingState_WaitingForPersonToMove;
        }
        return RoutingState_Trapped;
    }
    int ticksPassed = GetSimulator()->GetTicks() - route->GetWaitStartTicks();
    if (ticksPassed < kMoveRequestWaitLimitTicks)
    {
        signed short treeID = GetBehavior()->GetTreeIDByName("sg_route waiting animation");
        if (treeID != 0 && GosubObjectTree(this, NULL, treeID, false))
        {
            result = kStackLoaded;
            bYieldPrimitive = true;
            return RoutingState_WaitingForPersonToMove;
        }
    }
    route->SetWaitStartTicks(0);
    return RoutingState_Trapped;
}

cXPerson::RoutingState cXPerson::Routing_RouteInvalidatedWhileWalking(bool& bYieldPrimitive, TreeReturnCode&)
{
    if (fAnimator->EndFollow())
    {
        return RoutingState_Initial;
    }
    bYieldPrimitive = true;
    return RoutingState_RouteInvalidatedWhileWalking;
}

cXPerson::RoutingState cXPerson::Routing_NeedFailureFeedback(bool& bYieldPrimitive, TreeReturnCode& result)
{
    XRoute* route = GetCurrentRoute();
    if (route->GetResult() == kRouteResultSuccess)
    {
        route->SetResult(kRouteResultCantRoute);
    }
    SetPersonData(kPersonDataRouteResult, route->GetResult());
    RoutingSlot* slot = route->GetRoutingSlot();
    if (slot->GetAllowFailureTrees())
    {
        signed short treeID = route->GetDest()->GetBehavior()->GetTreeIDByName("gl_route failure feedback");
        signed short params[4] = { 0, 0, 0, 0 };
        params[0] = route->GetResult();
        params[1] = route->GetBlockingObjectID();
        if (treeID != 0 && GosubObjectTree(route->GetDest(), params, treeID, false))
        {
            SetPersonData(kPersonDataFootprintMask, 0);
            result = kStackLoaded;
            bYieldPrimitive = true;
            return RoutingState_WaitingForFailureFeedback;
        }
    }
    else if (!fAnimator->EndFollow())
    {
        bYieldPrimitive = true;
    }
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    return RoutingState_Failed;
}

cXPerson::RoutingState cXPerson::Routing_WaitingForFailureFeedback(bool&, TreeReturnCode&)
{
    XRoute* route = GetCurrentRoute();
    SetPersonData(kPersonDataRouteResult, route->GetResult());
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    return RoutingState_Failed;
}

cXPerson::RoutingState cXPerson::Routing_FoundGoals(bool& bYieldPrimitive, TreeReturnCode& result)
{
    if (!CanRouteThisFrame())
    {
        if (!m_bInRoutingQueue)
        {
            s_RoutingQueue.Enqueue(this);
            m_bInRoutingQueue = true;
        }
        result = kEngaged;
        bYieldPrimitive = true;
        return RoutingState_FoundGoals;
    }
    s_nNumRoutedThisFrame++;
    XRoute* route = GetCurrentRoute();
    result = InitRoute(route);
    PopFromRoutingQueue(this);
    switch (result)
    {
        case kEngaged:
            return RoutingState_FoundPath;
        case kStackLoaded:
            SetPersonData(kPersonDataFootprintMask, 0);
            bYieldPrimitive = true;
            return RoutingState_WaitingForSit;
        case kFalseComplete:
            return RoutingState_Trapped;
        case kTrueComplete:
            return RoutingState_Succeeded;
        default:
            return RoutingState_Failed;
    }
}

cXPerson::RoutingState cXPerson::Routing_ObjectDeleted(bool&, TreeReturnCode&)
{
    fAnimator->m_PortalWalkMode = SAnimator2::kPortalWalkNone;
    return cXPerson::RoutingState_Failed;
}

cXPerson::RoutingState cXPerson::Routing_ObjectDeletedWhileWalking(bool& bYieldPrimitive, TreeReturnCode&)
{
    if (fAnimator->EndFollow())
    {
        return RoutingState_ObjectDeleted;
    }
    bYieldPrimitive = true;
    return RoutingState_ObjectDeletedWhileWalking;
}

void cXPerson::CleanUpAfterFinishingRoute(cXPerson::RoutingState currentState)
{
    XRoute* route = GetCurrentRoute();
    if (fAnimator->IsFollowing())
    {
        fAnimator->EndFollow();
    }
    SetPersonData(kPersonDataRouteResult, route->GetResult());
    if (fRouteStack.size() == 1 && GetPersonData(kPersonDataUnknown19) == 0)
    {
        SetPersonData(kPersonDataUnknown20, 1);
    }
    SetData(kObjDataUnknown9, 0);
    int interactionID = GetCurrentAction().GetID();
    if (interactionID)
    {
        int iNumPeople = GetModule()->GetNumPeople();
        for (int i = 0; i < iNumPeople; i++)
        {
            cXPerson* person = GetModule()->GetPeople(i);
            if (person != this)
            {
                XRoute* hisRoute = person->GetCurrentRoute();
                if (hisRoute && hisRoute->GetMovingPerson() == this &&
                    interactionID == hisRoute->GetMovingInteractionID())
                {
                    hisRoute->SetMoveSuccess(currentState == RoutingState_Succeeded);
                    hisRoute->SetMovingPerson(NULL, 0);
                }
            }
        }
    }
    if (route->GetMovingPerson())
    {
        route->GetMovingPerson()->RemoveAction(route->GetMovingInteractionID());
    }
    if (fRouteStack.size())
    {
        fRouteStack.erase(fRouteStack.end() - 1);
    }
}

bool cXPerson::AskOthersToMove(XRoute* inRoute)
{
    if (inRoute == NULL)
    {
        return false;
    }
    static eastl::vector<cXPerson*, eastl::allocator> consider;
    consider.clear();
    int iNumPeople = GetModule()->GetNumPeople();
    int i;
    int j;
    for (i = 0; i < iNumPeople; i++)
    {
        cXPerson* consideredPerson = GetModule()->GetPeople(i);
        if (_globals._pSelectedSim == consideredPerson)
        {
            InteractorModule::Interactor* interactor =
                InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                    0, InteractorModule::DIRECT_INTERACTOR);
            if (interactor)
            {
                SAnimator2* sanim = _globals._pSelectedSim->GetSAnimator();
                if (sanim && !sanim->IsSimulatorControlled())
                {
                    break;
                }
            }
        }
        if (consideredPerson != this)
        {
            if (GetPersonData(kPersonDataIdleState) == kIdleStateStanding)
            {
                for (j = 0; j < iNumPeople; j++)
                {
                    cXPerson* p2 = GetModule()->GetPeople(j);
                    eastl::vector<XRoute, eastl::allocator>& rtStack = p2->fRouteStack;
                    XRoute* rt;
                    for (rt = rtStack.begin(); rt != rtStack.end(); rt++)
                    {
                        if (rt->GetMovingPerson() == consideredPerson)
                        {
                            break;
                        }
                    }
                    if (rt != rtStack.end())
                    {
                        break;
                    }
                }
                if (j == iNumPeople)
                {
                    consider.push_back(consideredPerson);
                }
            }
        }
    }
    if (consider.size() == 0)
    {
        return false;
    }
    XRoute testRoute(this, inRoute->GetDest(), inRoute->GetRoutingSlot());
    TileList destList;
    destList.clear();
    testRoute.SetPersonToIgnore(NULL);
    testRoute.SetIgnoreAllPeople(true);
    testRoute.BuildGoalList();
    bool bTestRoutePathFound = testRoute.FindPath(destList, ASK_OTHERS_TO_MOVE_ITERATION_LIMIT_CAP);
    if (bTestRoutePathFound && destList.size() >= 2)
    {
        FTilePt* pt;
        FTilePt* nextPt;
        cXPerson* found = NULL;
        pt = destList.begin();
        nextPt = pt + 1;
        while (nextPt != destList.end() && found == NULL)
        {
            int xinc = nextPt->GetWholeXDelta(*pt);
            int yinc = nextPt->GetWholeYDelta(*pt);
            float tinc;
            if (xinc > yinc)
            {
                tinc = 1.0f / (xinc + 1);
            }
            else
            {
                tinc = 1.0f / (yinc + 1);
            }
            for (float t = 0.0f; t < 1.0f && found == NULL; t += tinc)
            {
                FTilePt curPt(*pt, *nextPt, t);
                for (cXPerson** i = consider.begin(); i != consider.end(); i++)
                {
                    if ((*i)->fRect.ContainsPt(curPt))
                    {
                        found = *i;
                        break;
                    }
                }
            }
            pt = nextPt;
            nextPt++;
        }
        if (found && found->MoveOutOfWay(inRoute, destList))
        {
            return true;
        }
    }
    return false;
}

static bool IsMoveOutOfWay(const Interaction* action)
{
    if (!action->GetStackObject())
    {
        return false;
    }
    if (action->GetStackObject()->GetSelector()->GetGUID() != kGUID_destination_gohereandshow)
    {
        return false;
    }
    return action->GetTreeTabEntryIndex() == 3;
}

static bool IsAskedToMove(cXPerson* p)
{
    unsigned int qsize = p->CountActions(true);
    while (qsize != 0)
    {
        qsize--;
        if (IsMoveOutOfWay(p->GetIndAction(qsize, true)))
        {
            return true;
        }
    }
    return false;
}

bool cXPerson::MoveOutOfWay(int priority)
{
    if (IsAskedToMove(this))
    {
        return false;
    }
    ObjSelector* destSel = GetObjectFolder()->GetSelectorByGUID(kGUID_destination_gohereandshow);
    if (!destSel)
    {
        return false;
    }
    short newDestID = GetModule()->MakeNewOutOfWorldObject(destSel, NULL);
    if (newDestID == 0)
    {
        return false;
    }
    cXObject* destObj = GetModule()->GetObjectFromID(newDestID);
    if (!destObj->CanPlace(fLocation, fLevel, NULL, 0))
    {
        return false;
    }
    destObj->Place(fLocation, fLevel, NULL, 0);
    RoutingSlot rs;
    rs.AllowDirection(kTileDirectionNorth);
    rs.AllowDirection(kTileDirectionEast);
    rs.AllowDirection(kTileDirectionSouth);
    rs.AllowDirection(kTileDirectionWest);
    rs.AllowAnyRotation();
    rs.SetDistances(16, 80, 16);
    rs.AllowAnyFacing();
    rs.SetMultiplier(RoutingSlot::kVerticalPositionStanding, 1);
    rs.SetHasRandomScoring(true);
    E_ASSERT(destObj->GetNumRoutingSlots());
    destObj->SetRoutingSlot(0, rs);
    Interaction moveOutOfWay(this, destObj, 3, priority);
    if (!AddAction(&moveOutOfWay))
    {
        GetModule()->KillObject(newDestID);
        return false;
    }
    SetPersonData(kPersonDataMovingOutOfWay, GetPersonData(kPersonDataMovingOutOfWay) | 1);
    return true;
}

bool cXPerson::MoveOutOfWay(XRoute* inRoute, TileList& desiredPath)
{
    if (IsAskedToMove(this))
    {
        return false;
    }
    if (desiredPath.size() < 2)
    {
        desiredPath.size();
        return false;
    }
    XRoute* myRoute = GetCurrentRoute();
    if (myRoute && myRoute->GetMovingPerson())
    {
        return false;
    }
    FTilePt x0(0, 0);
    FTilePt x1(0, 0);
    FTilePt* pt;
    FTilePt* nextPt;
    FTileRect rect(fRect);
    int state = 0;
    pt = desiredPath.begin();
    nextPt = pt + 1;
    while (nextPt != desiredPath.end() && state < 2)
    {
        int xinc = nextPt->GetWholeXDelta(*pt);
        int yinc = nextPt->GetWholeYDelta(*pt);
        float tinc;
        if (xinc > yinc)
        {
            tinc = 1.0f / (xinc + 1);
        }
        else
        {
            tinc = 1.0f / (yinc + 1);
        }
        for (float t = 0.0f; t < 1.0f; t += tinc)
        {
            FTilePt curPt(*pt, *nextPt, t);
            if (rect.ContainsPt(curPt))
            {
                if (state == 0)
                {
                    x0 = curPt;
                    state = 1;
                }
            }
            else if (state == 1)
            {
                x1 = curPt;
                state = 2;
                break;
            }
        }
        pt = nextPt;
        nextPt++;
    }
    if (state < 1)
    {
        x0 = desiredPath[0];
        x1 = fLocation;
    }
    else if (state < 2)
    {
        x1 = *pt;
    }
    ObjSelector* destSel = GetObjectFolder()->GetSelectorByGUID(kGUID_destination_gohereandshow);
    if (!destSel)
    {
        return false;
    }
    short newDestID = GetModule()->MakeNewOutOfWorldObject(destSel, NULL);
    if (newDestID == 0)
    {
        return false;
    }
    cXObject* destObj = GetModule()->GetObjectFromID(newDestID);
    if (!destObj->CanPlace(fLocation, fLevel, NULL, 0))
    {
        return false;
    }
    destObj->Place(fLocation, fLevel, NULL, 0);
    RoutingSlot rs;
    FTilePt delta(x1);
    delta -= x0;
    if (delta == FTilePt(0, 0))
    {
        return false;
    }
    int dir = delta.GetApproximateDirection();
    rs.AllowDirection((dir + 2) % kTileDirectionCount);
    rs.AllowDirection((dir + 6) % kTileDirectionCount);
    rs.AllowAnyRotation();
    rs.SetDistances(16, 80, 16);
    rs.SetResolution(8);
    rs.AllowAnyFacing();
    rs.SetMultiplier(RoutingSlot::kVerticalPositionStanding, 1);
    rs.SetHasRandomScoring(true);
    {
        XRoute testRoute(this, destObj, &rs);
        testRoute.BuildGoalList();
        TileList destList;
        bool bTestRoutePathFound = testRoute.FindPath(destList, ASK_OTHERS_TO_MOVE_ITERATION_LIMIT_CAP);
        if (!bTestRoutePathFound)
        {
            rs.AllowDirection(dir % kTileDirectionCount);
            rs.SetDistances(16, 80, 80);
        }
    }
    E_ASSERT(destObj->GetNumRoutingSlots());
    destObj->SetRoutingSlot(0, rs);
    cXPerson* router = inRoute->GetStart()->GetPerson();
    int priority = router->GetPersonData(kPersonDataPriority);
    Interaction moveOutOfWay(this, destObj, 3, priority);
    if (!AddAction(&moveOutOfWay))
    {
        GetModule()->KillObject(newDestID);
        return false;
    }
    SetPersonData(kPersonDataMovingOutOfWay, GetPersonData(kPersonDataMovingOutOfWay) | 1);
    inRoute->SetMovingPerson(this, moveOutOfWay.GetID());
    inRoute->SetMoveSuccess(false);
    return true;
}

XRoute* cXPerson::GetCurrentRoute()
{
    XRoute* temp;
    if (fRouteStack.empty())
    {
        temp = NULL;
    }
    else
    {
        temp = &fRouteStack.back();
    }
    return temp;
}

TreeReturnCode cXPerson::InitRoute(XRoute* route)
{
    if (route == NULL)
    {
        return kFalseComplete;
    }
    cXObject* to = route->GetDest();
    RoutingSlot* rs = route->GetRoutingSlot();
    unsigned short myRoomId = GetRoom();
    Room* myRoom = RoomManager::GetRoomManager()->GetRoom(myRoomId);
    bool success = false;
    if (myRoom)
    {
        fDestList.erase(fDestList.begin(), fDestList.end());
        success = route->FindPath(fDestList, INIT_ROUTE_ITERATION_LIMIT_CAP);
    }
    TreeReturnCode result;
    if (success)
    {
        result = kEngaged;
        E_ASSERT(route->HasCurrentGoal());
        RouteGoal& goal = route->GetCurrentGoal();
        SetPersonData(kPersonDataRouteDirFlag, goal.entryDirFlag);
        if (goal.chairID != 0)
        {
            result = kFalseComplete;
            cXObject* obj = GetObjectFromID(goal.chairID);
            if (obj && obj->IsChair())
            {
                if (GetContainer() == obj)
                {
                    result = kTrueComplete;
                }
                else
                {
                    bool gosubSucceeded = GosubObjectTree(obj, NULL, obj->GetTreeID(kOEP_sit), false);
                    if (gosubSucceeded)
                    {
                        result = kStackLoaded;
                    }
                }
            }
            if (result == kFalseComplete)
            {
                route->SetResult(kRouteResultCouldntSit);
            }
        }
    }
    else
    {
        route->IsPersonSittingOnChairGoal(this);
        result = kFalseComplete;
    }
    if (result == kEngaged && fDestList.size() < 2)
    {
        result = kFalseComplete;
    }
    if (result != kEngaged)
    {
        route->ResetGoals();
        return result;
    }
    FTilePt finalPoint(fDestList[fDestList.size() - 1]);
    FTilePt toLoc;
    if (rs->GetUseAverageObjectLocation())
    {
        if (to->GetMTObject())
        {
            toLoc = to->GetMTObject()->GetAverageLocation();
        }
        else
        {
            toLoc = to->GetLocation();
        }
    }
    else
    {
        toLoc = to->GetLocation();
    }
    FTilePt dirFinderPoint(finalPoint);
    if (rs->IsAnyFacingAllowed())
    {
        fDestList.size();
        FTilePt nextToLastPoint(fDestList[fDestList.size() - 2]);
        FTilePt delta(finalPoint);
        delta -= nextToLastPoint;
        if (delta == FTilePt(0, 0))
        {
            dirFinderPoint += FTilePt(fData[kObjDataDirection]);
        }
        else
        {
            dirFinderPoint += delta;
        }
    }
    else if (rs->IsFacingAwayFromObject() || rs->IsFacingTowardsObject())
    {
        if (rs->IsOnTopOfObject())
        {
            int dir;
            if (toLoc != finalPoint)
            {
                dir = finalPoint.GetApproximateDirection(toLoc);
            }
            else
            {
                dir = to->GetData(kObjDataDirection);
            }
            if (rs->IsFacingAwayFromObject())
            {
                dir = (dir + 4) % kTileDirectionCount;
            }
            dirFinderPoint += FTilePt(dir);
        }
        else if (rs->IsAnyRotationAllowed())
        {
            dirFinderPoint = toLoc;
        }
        else
        {
            int dir = finalPoint.GetApproximateDirection(toLoc);
            if (rs->IsFacingAwayFromObject())
            {
                dir = (dir + 4) % kTileDirectionCount;
            }
            dirFinderPoint += FTilePt(dir);
        }
    }
    else
    {
        int dir = (to->GetData(kObjDataDirection) + rs->GetFacingDirection()) % kTileDirectionCount;
        dirFinderPoint = finalPoint;
        dirFinderPoint += FTilePt(dir);
    }
    if (dirFinderPoint == finalPoint)
    {
        return kFalseComplete;
    }
    fDestList.push_back(dirFinderPoint);
    return kEngaged;
}

TreeReturnCode cXPerson::TryGotoRelative(StackElem* elem, XPrimParam* param)
{
    if (!IsModelLoaded())
    {
        return kEngaged;
    }
    cXObject* to = GetObjectFromID(elem->fObjectID);
    if (elem->fPrimState != 0)
    {
        fAnimator->EnableSmoothRoute();
        return GotoRoutingSlot(to, NULL, elem->fPrimState);
    }
    GotoRelativeParam* gp = &param->gotoRelative;
    RoutingSlot rs;
    rs.SetMultiplier(RoutingSlot::kVerticalPositionStanding, 1);
    rs.SetTileDistances(1.0f, 1.0f, 1.0f);
    rs.SetAllowFailureTrees(gp->GetAllowFailureTrees());
    rs.SetAllowDifferentAlts(gp->GetAllowDifferentAlts());
    switch (gp->relLocation)
    {
        case kGotoRelLocationOnTop:
            rs.SetIsOnTopOfObject();
            break;
        case kGotoRelLocationAnySide:
            rs.AllowDirection(kTileDirectionNorth);
            rs.AllowDirection(kTileDirectionEast);
            rs.AllowDirection(kTileDirectionSouth);
            rs.AllowDirection(kTileDirectionWest);
            rs.SetTileDistances(1.0f, 2.0f, 1.0f);
            break;
        case kTileDirectionNorth:
        case kTileDirectionEast:
        case kTileDirectionSouth:
        case kTileDirectionWest:
            rs.AllowDirection(gp->relLocation);
            break;
        case kTileDirectionNorthEast:
            rs.AllowDirection(kTileDirectionNorth);
            rs.AllowDirection(kTileDirectionEast);
            break;
        case kTileDirectionSouthEast:
            rs.AllowDirection(kTileDirectionEast);
            rs.AllowDirection(kTileDirectionSouth);
            break;
        case kTileDirectionSouthWest:
            rs.AllowDirection(kTileDirectionSouth);
            rs.AllowDirection(kTileDirectionWest);
            break;
        case kTileDirectionNorthWest:
            rs.AllowDirection(kTileDirectionWest);
            rs.AllowDirection(kTileDirectionNorth);
            break;
        default:
            rs.AllowDirection(kTileDirectionNorth);
            rs.AllowDirection(kTileDirectionEast);
            rs.AllowDirection(kTileDirectionSouth);
            rs.AllowDirection(kTileDirectionWest);
            rs.SetTileDistances(1.0f, 2.0f, 1.0f);
            break;
    }
    switch (gp->relDirection)
    {
        case kGotoRelDirectionTowardsObject:
            rs.FaceTowardsObject();
            break;
        case kGotoRelDirectionAny:
            rs.AllowAnyFacing();
            break;
        case kTileDirectionNorth:
        case kTileDirectionNorthEast:
        case kTileDirectionEast:
        case kTileDirectionSouthEast:
        case kTileDirectionSouth:
        case kTileDirectionSouthWest:
        case kTileDirectionWest:
        case kTileDirectionNorthWest:
            rs.SetFacingDirection(gp->relDirection);
            break;
        default:
            return kFalseComplete;
    }
    return GotoRoutingSlot(to, &rs, elem->fPrimState);
}

float cXPerson::GetMaxGotoDistance() { return 1000.0f; }

bool cXPerson::TryRoomRouting(XRoute* route)
{
    if (!route->GetCurPortal())
    {
        if (!cXPortal::InitPortalRoute(fModule, this, route->GetDest()))
        {
            return false;
        }
    }
    cXPortal* best = cXPortal::FindBestPortal(fModule, this, route->GetDest());
    if (!best)
    {
        return false;
    }
    short treeID = best->GetTreeID(kOEP_portal);
    if (treeID == 0 || !GosubObjectTree(best, NULL, treeID, false))
    {
        return false;
    }
    cXPortal::BeginningPortalTree(fModule, this, best);
    route->SetCurPortal(best);
    return true;
}

TreeReturnCode cXPerson::TryElement(StackElem* elem, short id, XPrimParam* param)
{
    TreeReturnCode result = kError;
    switch (id)
    {
        case kSetMotiveDelta:
            result = TrySetMotiveDelta(elem, param);
            break;
        case kChangeSuit:
            result = TryChangeSuit(elem, param);
            break;
        case kGosubFoundAction:
            result = TryGosubFoundAction(elem);
            break;
        case kLookTowards:
            result = TryLookTowards(elem, param);
            break;
        case kGotoRoutingSlot:
            result = TryGotoRoutingSlot(elem, param);
            break;
        case kFindBestAction:
            result = TryFindBestAction(elem, param);
            break;
        case kIdleForInput:
            result = TryIdleForInput(elem, param);
            break;
        case kIdleAnimate:
            result = TryIdleAnimate(elem, param);
            break;
        case kAnimateNew:
        {
            int beh = param->animateNew.GetBehavior();
            if (beh == kAnimateBehaviorPassiveInfluenceSelf || beh == kAnimateBehaviorPassiveInfluenceStackObject)
            {
                result = TryAnimate(elem, &param->animateNew);
            }
            else
            {
                result = fAnimator->TryAnimate(elem, &param->animateNew);
            }
            break;
        }
        case kGotoRelative:
            result = TryGotoRelative(elem, param);
            break;
        case kTestInteractingWith:
            result = TryTestInteractingWith(elem, param);
            break;
        case kSocialMode:
            result = TrySocialMode(elem, param);
            break;
        case kFollowSims:
            result = TryFollowSims(elem, param);
            break;
        case kTwitchOMaticCommand:
            break;
        default:
            result = cXObject::TryElement(elem, id, param);
            break;
    }
    return result;
}

bool cXPerson::Simulate(int ticks)
{
    bool engaged = cXObject::Simulate(ticks);
    if (bChangingOutfit)
    {
        if (fAnimator->TryChangeSuit() == kTrueComplete)
        {
            bChangingOutfit = false;
        }
    }
    if (engaged)
    {
        if (ticks >= fLastMotiveTick + kSimTicksPerMotiveTick)
        {
            fLastMotiveTick = ticks;
            SimMotives();
        }
        if ((GetPersonData(kPersonDataTickCount) + 1) & 0x8000)
        {
            SetPersonData(kPersonDataTickCount, 0);
        }
        else
        {
            SetPersonData(kPersonDataTickCount, GetPersonData(kPersonDataTickCount) + 1);
        }
        for (MotiveInc* i = fMotiveIncs.begin(); i != fMotiveIncs.end(); i++)
        {
            float& motive = fMotives.Motive[i->whichMotive];
            float inc = i->incPerTick;
            float limit = i->limit;
            if (inc < 0.0f)
            {
                if (motive > limit)
                {
                    motive += inc;
                    if (motive < limit)
                    {
                        motive = limit;
                    }
                }
            }
            else if (inc > 0.0f)
            {
                if (motive < limit)
                {
                    motive += inc;
                    if (motive > limit)
                    {
                        motive = limit;
                    }
                }
            }
        }
        for (unsigned int i = Neighbor::kNeighborDataCleaningSkill; i <= Neighbor::kNeighborDataLogicSkill; i++)
        {
            if (GetNeighbor()->GetNeighborPersonData(i) > 1000)
            {
                GetNeighbor()->SetNeighborPersonData(i, 1000);
            }
        }
        if (GetPersonData(kPersonDataMoneyBalloonAmount) != 0)
        {
            RunTree("display money balloon");
            SetPersonData(kPersonDataMoneyBalloonAmount, 0);
        }
    }
    return engaged;
}

int cXPerson::ReconType() { return 'PERS'; }

void cXPerson::ReconStream(ReconBuffer* r, int version, bool placeHolder)
{
    cXObject::ReconStream(r, version, placeHolder);
    fAnimator->ReconStream(r, version);
    r->ReconFloat(fMotives.Motive, kMotiveCount);
    r->ReconFloat(fMotives.oldMotive, kMotiveCount);
    if (version < 98)
    {
        short* buf = (short*)MainHeap()->MallocWrapper(kNumOldPersonDataFields * sizeof(*buf), 0);
        if (r->IsWriting())
        {
            UpdatetoNewPersonData(buf, false);
        }
        r->Recon16(buf, kNumOldPersonDataFields);
        if (r->IsReading())
        {
            UpdatetoNewPersonData(buf, true);
        }
        MainHeap()->Free(buf);
    }
    else if (version < 114)
    {
        r->Recon16(fPersonData, kPersonDataUserCancel);
        SetPersonData(kPersonDataUserCancel, 0);
    }
    else
    {
        r->Recon16(fPersonData, kPersonDataCount);
    }
    DoContainerStream(fRouteStack, fRouteStack.begin(), r, version);
    int actionCount = fTreeQueue.Count();
    r->ReconInt(&actionCount, 1);
    for (int cnt = 0; cnt < actionCount; cnt++)
    {
        if (r->IsReading())
        {
            fTreeQueue.Enqueue(Interaction());
        }
        E_ASSERT(cnt < fTreeQueue.Count());
        Interaction& actionInQueue = fTreeQueue.Peek(cnt);
        actionInQueue.DoStream(r, version);
    }
    DoContainerStream(fObjectRecords, fObjectRecords.begin(), r, version);
    DoContainerStream(fMotiveIncs, fMotiveIncs.begin(), r, version);
    r->ReconBool(&m_bActionExecuting);
}

float cXPerson::GetMotive(int i) { return fMotives.Motive[i]; }

float* cXPerson::GetMotiveRef(int i) { return &fMotives.Motive[i]; }

void cXPerson::SetMotive(int i, float v) { fMotives.Motive[i] = v; }

void cXPerson::SimMotives()
{
    if (fData[kObjDataHidden] == 0 && IsInWorld())
    {
        if (GetPersonData(kPersonDataMotivesLocked) != 0)
        {
            fMotives.Cleanup();
        }
        else
        {
            fMotives.Sim();
        }
        IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
        if (!IsChimp() && !IsBoar())
        {
            if (unlocks->AreAnyMotivesLocked())
            {
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockEnergy))
                {
                    SetMotive(kMotiveEnergy, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockComfort))
                {
                    SetMotive(kMotiveComfort, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockHunger))
                {
                    SetMotive(kMotiveHunger, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockBladder))
                {
                    SetMotive(kMotiveBladder, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockHygiene))
                {
                    SetMotive(kMotiveHygiene, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockFun))
                {
                    SetMotive(kMotiveFun, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockSocial))
                {
                    SetMotive(kMotiveSocial, 0.0f);
                }
                if (unlocks->IsLocked(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockRoom))
                {
                    SetMotive(kMotiveRoom, 0.0f);
                }
            }
        }
        CalcHappy();
    }
}

void cXPerson::CalcHappy()
{
    float motSum = 0.0f;
    float wghtSum = 0.0f;
    MotiveCurveSet* curves = NULL;
    switch (GetSimType())
    {
        case PersistentData::kAdult:
            curves = &sAdultMoodWeightCurves;
            break;
        case PersistentData::kChimp:
            curves = &sChimpMoodWeightCurves;
            break;
        case PersistentData::kBoar:
            curves = &sBoarMoodWeightCurves;
            break;
        case PersistentData::kCat:
        case PersistentData::kLargeDog:
        case PersistentData::kSmallDog:
            break;
        default:
            return;
    }
    for (MotiveCurve* c = curves->begin(); c != curves->end(); c++)
    {
        float mot = fMotives.Motive[c->GetMotive()];
        float wght = c->GetValue(mot);
        wghtSum += wght;
        motSum += mot * wght;
    }
    fMotives.Motive[kMotiveMood] = motSum / wghtSum;
}

static Interaction* sImmediateAction;
static cXPerson* sImmediatePerson;
static int checkTreeCount;

bool cXPerson::RunImmediateAction(Interaction* interaction)
{
    cXObject* obj = interaction->GetStackObject();
    ObjTestSim check(this, obj);
    check.TestInteraction(interaction, false, true, true, NULL);
    if (!interaction->GetAvailable())
    {
        return false;
    }
    if (sImmediateAction)
    {
        return false;
    }
    sImmediateAction = interaction;
    sImmediatePerson = this;
    short oldPri = GetPersonData(kPersonDataPriority);
    SetPersonData(kPersonDataPriority, interaction->GetPriority());
    RunOneTickTree(obj->GetBehavior(), obj->GetID(), interaction->GetTreeID(), interaction->GetStackVars());
    sImmediateAction = NULL;
    sImmediatePerson = NULL;
    if (GetPersonData(kPersonDataPriority) == -100)
    {
        SetPersonData(kPersonDataPriority, 0);
    }
    else
    {
        SetPersonData(kPersonDataPriority, oldPri);
    }
    if (!interaction->HasID())
    {
        interaction->SetUniqueID();
    }
    return true;
}

bool cXPerson::IsIdle() { return !m_bActionExecuting; }

bool cXPerson::AddAction(Interaction* interaction)
{
    const ITreeTableEntry* entry = interaction->GetEntry();
    if (!entry)
    {
        return false;
    }
    if (entry->GetImmediate())
    {
        return RunImmediateAction(interaction);
    }
    if (!entry->GetAllowConsecutive() && fTreeQueue.Count() != 0)
    {
        const Interaction* last = &fTreeQueue.Peek(fTreeQueue.Count() - 1);
        if (last->GetIconObject() == interaction->GetIconObject() &&
            last->GetTreeTabEntryIndex() == interaction->GetTreeTabEntryIndex())
        {
            return false;
        }
    }
    int priority = interaction->GetPriority();
    interaction->SetUniqueID();
    bool bRunAsSub = interaction->GetContinuation() || interaction->GetPushToHead() || interaction->GetRunAsSub();
    if (interaction->GetContinuation())
    {
        if (interaction->GetCarryNameOver())
        {
            interaction->SetName(GetCurrentAction().GetName());
        }
    }
    int interactionCount = fTreeQueue.CountVisible();
    if (interactionCount >= kMaxVisibleInteractions)
    {
        bool bQueueTooBig = true;
        if (!bRunAsSub)
        {
            int lowPriorityInteractions = 0;
            for (int depth = GetPendingAction(); depth < fTreeQueue.Count(); depth++)
            {
                const Interaction& queuedInteraction = fTreeQueue.Peek(depth);
                int curPriority = queuedInteraction.GetPriority();
                if (curPriority < priority && !queuedInteraction.GetMustRun() &&
                    fTreeQueue.IsVisibleAction(queuedInteraction))
                {
                    lowPriorityInteractions++;
                }
            }
            if (interactionCount - lowPriorityInteractions < kMaxVisibleInteractions)
            {
                bQueueTooBig = false;
            }
        }
        if (bQueueTooBig)
        {
            if (!interaction->GetMustRun())
            {
                return false;
            }
            interaction->SetHidden(true);
        }
    }
    if (interaction->GetRunAsSub())
    {
        return fTreeQueue.Insert(*interaction, 0);
    }
    if (bRunAsSub)
    {
        return fTreeQueue.Insert(*interaction, GetPendingAction());
    }
    for (int depth = GetPendingAction(); depth < fTreeQueue.Count();)
    {
        const Interaction& queuedInteraction = fTreeQueue.Peek(depth);
        int curPriority = queuedInteraction.GetPriority();
        if (curPriority < priority && !queuedInteraction.GetMustRun())
        {
            ActionSkipped(queuedInteraction);
        }
        else
        {
            depth++;
        }
    }
    if (sImmediateAction && this == sImmediatePerson)
    {
        if (interaction->GetCarryNameOver())
        {
            interaction->SetName(sImmediateAction->GetName());
        }
        *sImmediateAction = *interaction;
    }
    return fTreeQueue.Enqueue(*interaction);
}

bool cXPerson::RemoveAction(int actionID)
{
    Interaction* interaction = NULL;
    unsigned int depth = 0;
    for (; depth < fTreeQueue.Count(); depth++)
    {
        interaction = &fTreeQueue.PeekNC(depth);
        if (actionID == interaction->GetID())
        {
            break;
        }
    }
    if (depth == fTreeQueue.Count())
    {
        return false;
    }
    if (depth == 0 && m_bActionExecuting)
    {
        interaction->SetCancelled(true);
        if (!interaction->GetMustRun())
        {
            SetPersonData(kPersonDataPriority, 0);
            if (!ShouldInterrupt())
            {
                Interaction newAction(this, this, 33, 50);
                newAction.SetIconObject(NULL);
                AddAction(&newAction);
            }
        }
    }
    else
    {
        if (interaction->GetMustRun())
        {
            interaction->SetCancelled(true);
            return true;
        }
        ActionSkipped(*interaction);
    }
    return true;
}

bool cXPerson::CancelLastAction()
{
    int numQueuedActions = CountActions(false);
    int interactionID;
    int subInteractionID = -1;
    if (numQueuedActions > 0)
    {
        const Interaction* queueAction = GetIndAction(numQueuedActions - 1, false);
        interactionID = queueAction->GetID();
        const Interaction* prevAction;
        if (numQueuedActions > 1)
        {
            prevAction = GetIndAction(numQueuedActions - 2, false);
        }
        else
        {
            prevAction = &GetCurrentAction();
        }
        if (prevAction->GetRunAsSub())
        {
            subInteractionID = prevAction->GetID();
        }
    }
    else
    {
        const Interaction& curAction = GetCurrentAction();
        interactionID = curAction.GetID();
    }
    bool retcode = false;
    if (subInteractionID == -1)
    {
        retcode = RemoveAction(interactionID);
    }
    return retcode;
}

bool cXPerson::CancelAllActions()
{
    int numActions = CountActions(false);
    int nextAction = numActions - 1;
    while (nextAction >= 0)
    {
        const Interaction* pAction = GetIndAction(nextAction, false);
        if (!RemoveAction(pAction->GetID()))
        {
            return false;
        }
        nextAction--;
    }
    Interaction pAction(GetCurrentAction());
    if (!RemoveAction(pAction.GetID()))
    {
        return false;
    }
    return true;
}

bool cXPerson::CancelAllButLastActions()
{
    int numActions = CountActions(false);
    int nextAction = numActions - 1;
    while (nextAction >= 0)
    {
        const Interaction* pAction = GetIndAction(nextAction, false);
        if (!RemoveAction(pAction->GetID()))
        {
            return false;
        }
        nextAction--;
    }
    return true;
}

Interaction* cXPerson::GetIndAction(int index, bool bIncludeCurrent)
{
    if (!bIncludeCurrent && m_bActionExecuting)
    {
        index++;
    }
    if (index < 0 || index >= fTreeQueue.Count())
    {
        return NULL;
    }
    return &fTreeQueue.Peek(index);
}

static Interaction s_emptyCurrentInteraction;

Interaction& cXPerson::GetCurrentAction()
{
    if (m_bActionExecuting)
    {
        return fTreeQueue.Peek(0);
    }
    return s_emptyCurrentInteraction;
}

cXObject* cXPerson::GetCurrentInteractionStackObject()
{
    if (m_bActionExecuting)
    {
        return fTreeQueue.Peek(0).GetStackObject();
    }
    return NULL;
}

cXPerson* cXPerson::GetInteractionPerson()
{
    cXObject* obj = GetCurrentAction().GetIconObject();
    if (obj)
    {
        return obj->GetPerson();
    }
    return NULL;
}

bool cXPerson::ShouldInterrupt()
{
    if (GetPersonData(kPersonDataNonInterruptible) != 0)
    {
        return false;
    }
    bool interrupt = false;
    if (m_bActionExecuting)
    {
        const Interaction& currentActionRef = GetCurrentAction();
        if (currentActionRef.GetCancelled() && !currentActionRef.GetMustRun())
        {
            interrupt = true;
        }
    }
    if (!interrupt)
    {
        unsigned int firstPendingAction = GetPendingAction();
        if (fTreeQueue.Count() > firstPendingAction)
        {
            const Interaction& pendingActionRef = fTreeQueue.Peek(firstPendingAction);
            interrupt = false;
            if (pendingActionRef.GetPriority() > GetPersonData(kPersonDataPriority) ||
                pendingActionRef.GetContinuation())
            {
                interrupt = true;
            }
        }
    }
    if (!interrupt)
    {
        if (fMotives.Motive[kMotiveHunger] < -99.0f)
        {
            interrupt = true;
        }
        else if (fMotives.Motive[kMotiveBladder] < -99.0f)
        {
            interrupt = true;
        }
        else if (fMotives.Motive[kMotiveEnergy] < -99.0f)
        {
            interrupt = true;
        }
    }
    if (!interrupt && fTreeQueue.Count() != 0)
    {
        Interaction& interaction = fTreeQueue.PeekNC(0);
        interrupt = interaction.GetRunAsSub();
    }
    return interrupt;
}

TreeReturnCode cXPerson::TryTestInteractingWith(StackElem* elem, XPrimParam* param)
{
    short objectID = elem->fObjectID;
    for (ObjectRecord* i = fObjectRecords.begin(); i != fObjectRecords.end(); i++)
    {
        if (objectID == i->fObject->GetID())
        {
            return kTrueComplete;
        }
    }
    return kFalseComplete;
}

TreeReturnCode cXPerson::TryChangeSuit(StackElem* elem, XPrimParam* param)
{
    unsigned int fileID;
    switch (param->changeSuit.suitLocation)
    {
        case 2:
            fileID = elem->fBehavior->GetNamespaceID();
            break;
        case 0:
            fileID = elem->fBehavior->GetGlobNamespaceID();
            break;
        case 1:
            break;
        default:
            TREE_ERROR(kTreeErrorBadSuitType) return kError;
    }
    if (param->changeSuit.suitLocation == 1)
    {
        if (param->changeSuit.GetPreloadOnly())
        {
            return kTrueComplete;
        }
        const Sim::NPC* pServiceNPC = GetServiceNPC();
        if (pServiceNPC)
        {
            return kTrueComplete;
        }
        SAnimator::OutfitS2C newOutfit = (SAnimator::OutfitS2C)param->changeSuit.suitIndex;
        if (newOutfit != GetPersonData(kPersonDataOutfit))
        {
            SetPersonData(kPersonDataOutfit, newOutfit);
        }
        return fAnimator->TryChangeSuit();
    }
    AUTOPTR<PropTable> propTable;
    propTable.CreateInstance();
    switch (param->changeSuit.suitLocation)
    {
        case 2:
            fileID = elem->fBehavior->GetNamespaceID();
            break;
        case 0:
            fileID = elem->fBehavior->GetGlobNamespaceID();
            break;
        default:
            TREE_ERROR(kTreeErrorBadSuitType) return kError;
    }
    propTable->Load(fileID, kSuitNamesID);
    const PropRef* suitName = propTable->GetEntry(param->changeSuit.suitIndex);
    TREE_ERROR_IF(!suitName, kTreeErrorNoSuit);
    if (param->changeSuit.GetUndress())
    {
        fAnimator->Undress(suitName);
    }
    else if (param->changeSuit.GetPreloadOnly())
    {
        if (fAnimator->PreloadDress(suitName))
        {
            return kTrueComplete;
        }
        return kFalseComplete;
    }
    else
    {
        fAnimator->Dress(suitName);
        return kTrueComplete;
    }
    return kTrueComplete;
}

TreeReturnCode cXPerson::TryIdleForInput(StackElem* elem, XPrimParam* param)
{
    IdleForInputParam* p = &param->idleForInput;
    bool interrupt = ShouldInterrupt();
    TREE_ERROR_IF(p->decParam < 0 || p->decParam >= elem->fNumParams, kTreeErrorBadParam);
    short* dec = elem->GetParams() + p->decParam;
    if (!interrupt)
    {
        if (*dec == 0)
        {
            SetData(kObjDataFlags, GetData(kObjDataFlags) & ~kObjFlagNotified);
            return kTrueComplete;
        }
        *dec = *dec - 1;
        return kEngaged;
    }
    return executeInterruptOnIdlePrimitve(elem, dec, p->interruptable != 0);
}

TreeReturnCode cXPerson::executeInterruptOnIdlePrimitve(StackElem* elem, short* dec, bool interruptable)
{
    SetData(kObjDataFlags, GetData(kObjDataFlags) | kObjFlagNotified);
    if (fTreeQueue.Count() == 0)
    {
        return kTrueComplete;
    }
    if (elem->fPrimState == 1)
    {
        if (!fTreeQueue.Peek(0).GetContinuation())
        {
            return kTrueComplete;
        }
    }
    Interaction& interaction = fTreeQueue.PeekNC(0);
    if (!interaction.GetRunAsSub())
    {
        if (!interruptable)
        {
            return kTrueComplete;
        }
        if (m_bActionExecuting)
        {
            TREE_ERROR(kTreeErrorIdleWhileActionExecuting) return kError;
        }
        else if (m_bActionExecuting)
        {
            return kTrueComplete;
        }
    }
    cXObject* obj = interaction.GetStackObject();
    if (!obj)
    {
        fTreeQueue.Remove(0);
        return kEngaged;
    }
    bool wasVisible = fTreeQueue.IsVisibleAction(interaction);
    ObjTestSim check(this, obj);
    check.TestInteraction(&interaction, false, true, true, NULL);
    if (!interaction.GetAvailable())
    {
        ActionSkipped(interaction);
        return kEngaged;
    }
    short treeID = interaction.GetTreeID();
    if (treeID == 0)
    {
        ActionSkipped(interaction);
        return kEngaged;
    }
    if (!GosubObjectTree(obj, interaction.GetStackVars(), treeID, false))
    {
        ActionSkipped(interaction);
        return kEngaged;
    }
    if (!interaction.GetContinuation() && !wasVisible)
    {
        if (wasVisible != fTreeQueue.IsVisibleAction(interaction))
        {
            fTreeQueue.UpdateAction(0);
        }
    }
    m_bActionExecuting = true;
    UpdateCurrentAction();
    *dec = 0;
    elem->fPrimState = 1;
    GetCurElem()->fObjectID = obj->GetID();
    SetData(kObjDataFlags, GetData(kObjDataFlags) | kObjFlagNotified);
    return kStackLoaded;
}

TreeReturnCode cXPerson::TryIdleAnimate(StackElem* elem, XPrimParam* param)
{
    signed char beh = param->idleAnimateParam.GetBehavior();
    if (!IsModelLoaded())
    {
        return kEngaged;
    }
    if (fAnimator->GetPlayerControl())
    {
        if (_globals._pSelectedSim == this)
        {
            InteractorModule::DirectInteractor* dc_interactor =
                (InteractorModule::DirectInteractor*)InteractorModule::InteractorManager::GetSingleton()
                    ->GetPlayerInteractor(0, InteractorModule::DIRECT_INTERACTOR);
            if (dc_interactor && dc_interactor->GetControlStatus() == kDCStatusFreeMove)
            {
                return kTrueComplete;
            }
        }
    }
    TreeReturnCode retCode = fAnimator->TryIdleAnimate(elem, (&param->idleAnimateParam));
    if (retCode == kEngaged)
    {
        return kEngaged;
    }
    if (retCode == kError)
    {
        return kError;
    }
    if (beh == kIdleAnimateDontWait)
    {
        return kTrueComplete;
    }
    if (m_idleLoopCount == -32768)
    {
        if (param->idleAnimateParam.GetLoopsStoredInLiteralField())
        {
            m_idleLoopCount = param->idleAnimateParam.GetLiteralLoopCount();
        }
        else
        {
            int usesStack = param->idleAnimateParam.GetUsesStackVarForAnimID();
            TREE_ERROR_IF(param->idleAnimateParam.GetDecParam() < usesStack ||
                              param->idleAnimateParam.GetDecParam() >= elem->fNumParams,
                          kTreeErrorBadParam);
            m_idleLoopCount = elem->GetParams()[param->idleAnimateParam.GetDecParam()];
        }
    }
    if (m_idleLoopCount == 0)
    {
        SetData(kObjDataFlags, GetData(kObjDataFlags) & ~kObjFlagNotified);
        m_idleLoopCount = -32768;
        return kTrueComplete;
    }
    if (beh == kIdleAnimateCountTicks)
    {
        m_idleLoopCount -= 1;
    }
    else if (beh == kIdleAnimateCountLoops)
    {
        if (GetESimPerson())
        {
            EAnimController* pAC = GetESimPerson()->GetAnimController();
            if (pAC)
            {
                if (pAC->IsTrackAnimComplete(E_AC_MAIN_TRACK))
                {
                    m_idleLoopCount -= 1;
                    pAC->RestartTrack(E_AC_MAIN_TRACK);
                }
            }
        }
    }
    return kEngaged;
}

TreeReturnCode cXPerson::TryFindBestAction(StackElem* elem, XPrimParam* param)
{
    short room;
    short owner;
    short data;
    FindBestActionParam* pb = &param->findBestAction;
    checkTreeCount = 0;
    if (elem->fPrimState == 0 || m_Interactions.empty())
    {
        bool runFBA = false;
        TreeReturnCode result = TestAutonomy(runFBA);
        if (!runFBA)
        {
            return result;
        }
        ObjTestSim testSim(this);
        int arraySize = fModule->GetNumObjects();
        int startingObject = rand() % arraySize;
        room = -1;
        if (pb->searchRoom)
        {
            GetShortComboValue(pb->roomLoc, &owner, &data);
            if (InterpValue(owner, data, NULL, NULL, &room, NULL) == kError)
            {
                return kError;
            }
        }
        bool bIsPrimarySim = IsPrimarySim(-1);
        float baseHappy = fMotiveEffects->GetCurrentScore();
        for (int index = 0; index < arraySize; index++)
        {
            cXObject* obj = fModule->GetObjectFromID((startingObject + index) % arraySize + 1);
            if (obj)
            {
                if (room == -1 || room == obj->GetRoom())
                {
                    InteractionList unscoredInteractions;
                    GatherInteractions(obj, unscoredInteractions, testSim, bIsPrimarySim);
                    if (unscoredInteractions.size() == 0)
                    {
                        continue;
                    }
                    ScoreInteractions(obj, unscoredInteractions, m_Interactions, testSim, baseHappy);
                }
            }
        }
    }
    bool bYield = false;
    ScoredInteraction* chosenInteraction = SelectInteraction(m_Interactions, bYield);
    if (bYield)
    {
        elem->fPrimState = 1;
        return kEngaged;
    }
    if (chosenInteraction)
    {
        SetData(kObjDataActionIndex, chosenInteraction->m_ActionIndex);
        elem->fObjectID = chosenInteraction->m_StackObjectID;
        m_Interactions.clear();
        return kTrueComplete;
    }
    m_Interactions.clear();
    return kFalseComplete;
}

TreeReturnCode cXPerson::TestAutonomy(bool& runFBA)
{
    runFBA = false;
    if (!IsInWorld())
    {
        return kFalseComplete;
    }
    if (_gd.m_pLiveMode->IsRunningIntroCamera())
    {
        return kEngaged;
    }
    if (GetPersonData(kPersonDataAutonomy) == 0)
    {
        return kFalseComplete;
    }
    signed short nFreeWillOverride = GetSimulator()->GetGlobal(cSimulator::kSimGlobalFreeWillOverride);
    if (nFreeWillOverride == 0)
    {
        return kFalseComplete;
    }
    if (nFreeWillOverride == 1)
    {
        runFBA = true;
        return kTrueComplete;
    }
    if (!IsPet() || _globals.Cheats.m_enablePlayerSelectablePets)
    {
        InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
        if (!interactorManager->IsInitialized())
        {
            return kFalseComplete;
        }
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (dc_interactor && _globals._pSelectedSim == this)
        {
            if (!dc_interactor->IsAutonomous())
            {
                return kFalseComplete;
            }
        }
        else
        {
            bool bAuto = GetSimulator()->GetGlobal(cSimulator::kSimGlobalFreeWillClassic);
            if (!bAuto && IsSelectableByPlayer())
            {
                return kFalseComplete;
            }
        }
    }
    runFBA = true;
    return kTrueComplete;
}

void cXPerson::GatherInteractions(cXObject* obj,
                                  InteractionList& unscoredInteractions,
                                  ObjTestSim& testSim,
                                  bool bIsPrimarySim)
{
    if (fModule->GetSimFlag(obj->GetID(), ObjectModule::kSF_HasAutonomous))
    {
        if (obj->GetData(kObjDataLockoutCount) <= 0)
        {
            if (obj->IsMultiTile() && obj->GetDef()->interactionGroup >= 0)
            {
                if (!(obj->GetMTObject())->IsDynamic() || obj != (obj->GetMTObject())->GetFirstMultiTileObject())
                {
                    return;
                }
            }
            cFixedWorld* pWorld = GetFixedWorld();
            CTilePt objectLocation = obj->GetCTilePt();
            if (!bIsPrimarySim && !pWorld->OutOfBounds(objectLocation))
            {
                bool bSuppressNPCAdvertisement =
                    (pWorld->GetFlags(objectLocation) & kTileFlagSuppressNPCAdvertisement) != 0;
                if (bSuppressNPCAdvertisement)
                {
                    return;
                }
            }
            testSim.SetStackObject(obj);
            testSim.AppendInteractionsForAuto(unscoredInteractions);
        }
    }
}

void cXPerson::ScoreInteractions(cXObject* obj,
                                 InteractionList& unscoredInteractions,
                                 eastl::list<ScoredInteraction, eastl::allocator>& fInteractions,
                                 ObjTestSim& testSim,
                                 float baseHappy)
{
    int relationshipFlags = 0;
    if (obj->GetPerson())
    {
        relationshipFlags = mNeighbor->GetMiscRelFlags((obj->GetPerson())->GetNeighborID());
    }
    bool owned = obj->IsOwnedBy(mNeighbor);
    tCheckTreeStatus prefixTreeStatus = kCheckTreeNotTested;
    float distance = CalcShortDistance(obj);
    const ITreeTable* pTreeTable = obj->GetTreeTab();
    short prefixCheckTreeID = 0;
    if (pTreeTable)
    {
        prefixCheckTreeID = obj->GetTreeTab()->GetPrefixCheckTreeID();
    }
    ScoredInteraction scoredInteraction;
    InteractionList::iterator i;
    for (i = unscoredInteractions.begin(); i != unscoredInteractions.end(); ++i)
    {
        scoredInteraction.m_Flags.clearFlag(ScoredInteraction::kFlagCheckTreePassed);
        switch (prefixTreeStatus)
        {
            case kCheckTreeNotTested:
                scoredInteraction.m_Flags.clearFlag(ScoredInteraction::kFlagPrefixTreePassed);
                break;
            case kCheckTreePassed:
                scoredInteraction.m_Flags.setFlag(ScoredInteraction::kFlagPrefixTreePassed);
                break;
            case kCheckTreeFailed:
                if (!i->GetEntry()->GetIgnorePrefixTree())
                    continue;
                break;
        }
        bool allowingCheckTreeAds = i->GetEntry()->GetAllowDynamicAds();
        if (allowingCheckTreeAds)
        {
            if (prefixCheckTreeID != 0 && prefixTreeStatus == kCheckTreeNotTested &&
                !i->GetEntry()->GetIgnorePrefixTree())
            {
                checkTreeCount++;
                bool goAhead = RunCheckTree(obj->GetBehavior(), obj->GetID(), prefixCheckTreeID, NULL);
                if (goAhead)
                {
                    prefixTreeStatus = kCheckTreePassed;
                    scoredInteraction.m_Flags.setFlag(ScoredInteraction::kFlagPrefixTreePassed);
                }
                else
                {
                    prefixTreeStatus = kCheckTreeFailed;
                    continue;
                }
            }
            TTabScratchEntry* pScratchEntry = testSim.GetCheckTreeAds();
            sbAllowingCheckTreeAds = true;
            testSim.TestInteraction(i, true, false, true, &pScratchEntry);
            sbAllowingCheckTreeAds = false;
            if (i->GetAvailable())
                scoredInteraction.m_Flags.setFlag(ScoredInteraction::kFlagCheckTreePassed);
        }
        else
        {
            testSim.TestInteraction(i, true, false, false, NULL);
        }
        if (!i->GetAvailable())
            continue;
        const ITreeTableEntry* pEntry;
        if (allowingCheckTreeAds)
            pEntry = ObjTestSim::GetCheckTreeAds();
        else
            pEntry = i->GetEntry();
        float attenuation = 1.0f / (1.0f + distance * i->GetAttenuation());
        float totalHappy = fMotiveEffects->GetInteractionScore(pEntry, obj, relationshipFlags) - baseHappy;
        scoredInteraction.m_AttenScore = attenuation * totalHappy;
        if (owned)
            scoredInteraction.m_AttenScore *= 1.2f;
        scoredInteraction.m_Flags.setFlag(ScoredInteraction::kFlagAutoFirstSelect, i->GetAutoFirstSelect());
        scoredInteraction.m_StackObjGuid = i->GetStackObject()->GetDef()->guid;
        scoredInteraction.m_StackObjectID = i->GetStackObject()->GetID();
        scoredInteraction.m_ActionIndex = pEntry->GetIndex();
        scoredInteraction.m_Behavior = i->GetStackObject()->GetBehavior();
        scoredInteraction.m_CheckTreeID = pEntry->GetCheckTreeID();
        scoredInteraction.m_PrefixTreeID = 0;
        scoredInteraction.m_Flags.setFlag(ScoredInteraction::kFlagJoin, i->IsJoin());
        if (!pEntry->GetIgnorePrefixTree())
        {
            if (!scoredInteraction.m_Flags.testFlag(ScoredInteraction::kFlagJoin))
            {
                scoredInteraction.m_PrefixTreeID = prefixCheckTreeID;
            }
            else
            {
                const ITreeTable* pTreeTable = i->GetStackObject()->GetTreeTab();
                if (pTreeTable)
                    scoredInteraction.m_PrefixTreeID = pTreeTable->GetPrefixCheckTreeID();
            }
        }
        fInteractions.push_back(scoredInteraction);
    }
}

int cXPerson::CalcInteractionRandCount()
{
    if (sUseScalingInteractionRange)
    {
        float lowestMotive = 100.0f;
        for (int i = 0; i < kNumMoodWeightCurves; i++)
        {
            int motiveId = sMotiveCurveMap[i];
            if (motiveId != kMotiveRoom && (motiveId != kMotiveScratch || GetSimType() == PersistentData::kCat) &&
                (motiveId != kMotiveChew || IsDog()))
            {
                if (fMotives.Motive[motiveId] < lowestMotive)
                {
                    lowestMotive = fMotives.Motive[motiveId];
                }
            }
        }
        lowestMotive += 100.0f;
        lowestMotive *= 0.005f * gInteractionRandCount;
        lowestMotive += 0.75f;
        int result = lowestMotive;
        if (result <= 0)
        {
            result = 1;
        }
        return result;
    }
    return gInteractionRandCount;
}

ScoredInteraction* cXPerson::SelectInteraction(eastl::list<ScoredInteraction, eastl::allocator>& fInteractions,
                                               bool& bYield)
{
    bYield = false;
    int sciSize = fInteractions.size();
    if (sciSize > 0)
    {
        fInteractions.sort();
        eastl::map<short, bool> prefixTestMap;
        int interactionRandCount = CalcInteractionRandCount();
        eastl::ListIterator<ScoredInteraction, ScoredInteraction*, ScoredInteraction&> sci;
        if (sDumpTFBA)
        {
            sci = fInteractions.begin();
            int count = sDumpTFBACount;
            if (count == 0xff)
                count = 1000;
            for (int i = 0; i < count && sci != fInteractions.end(); i++)
            {
                *sci;
                sci++;
            }
        }
        bool goAhead;
        int listSize = sciSize;
        do
        {
            if (checkTreeCount >= kMaxCheckTreesToRunInOneTick)
            {
                bYield = true;
                return NULL;
            }
            goAhead = true;
            sci = fInteractions.begin();
            int pick;
            if ((*sci).m_Flags.testFlag(ScoredInteraction::kFlagAutoFirstSelect))
            {
                pick = 0;
            }
            else if (interactionRandCount > listSize)
            {
                pick = SRand(listSize);
            }
            else
            {
                pick = SRand(interactionRandCount);
            }
            for (int i = 0; i < pick; i++)
            {
                sci++;
            }
            ScoredInteraction& interactionCandidate = *sci;
            cXObject* supposedStackObject = GetObjectFromID(interactionCandidate.m_StackObjectID);
            if (!supposedStackObject)
            {
                goAhead = false;
            }
            else if (interactionCandidate.m_StackObjGuid != supposedStackObject->GetDef()->guid)
            {
                goAhead = false;
            }
            short stackLocals[4] = { 1, 0, 0, 0 };
            if (goAhead)
            {
                if (interactionCandidate.m_Flags.testFlag(ScoredInteraction::kFlagJoin))
                    stackLocals[1] = 1;
                if (interactionCandidate.m_PrefixTreeID != 0 &&
                    !interactionCandidate.m_Flags.testFlag(ScoredInteraction::kFlagPrefixTreePassed))
                {
                    eastl::map<short, bool>::iterator it = prefixTestMap.find(interactionCandidate.m_StackObjectID);
                    if (it != prefixTestMap.end())
                    {
                        goAhead = (*it).second;
                    }
                    else
                    {
                        checkTreeCount++;
                        goAhead = RunCheckTree(interactionCandidate.m_Behavior, interactionCandidate.m_StackObjectID,
                                               interactionCandidate.m_PrefixTreeID, NULL);
                        prefixTestMap[interactionCandidate.m_StackObjectID] = goAhead;
                    }
                }
            }
            if (goAhead)
            {
                bool avail = true;
                if (!interactionCandidate.m_Flags.testFlag(ScoredInteraction::kFlagCheckTreePassed))
                {
                    checkTreeCount++;
                    avail = RunCheckTree(interactionCandidate.m_Behavior, interactionCandidate.m_StackObjectID,
                                         interactionCandidate.m_CheckTreeID, stackLocals);
                }
                if (avail)
                {
                    if (!IsIdling())
                    {
                        if (interactionCandidate.m_AttenScore < gMinAutonomySittingScore)
                        {
                            goAhead = false;
                        }
                    }
                }
                else
                {
                    goAhead = false;
                }
            }
            if (!goAhead)
            {
                fInteractions.erase(sci);
                listSize--;
            }
        } while (!goAhead && listSize > 0);
        if (sDumpTFBA)
        {
            if (goAhead)
            {
                *sci;
            }
        }
        if (goAhead)
            return &(*sci);
    }
    return NULL;
}

bool operator<(const ScoredInteraction& a, const ScoredInteraction& b) { return a.m_AttenScore > b.m_AttenScore; }

void cXPerson::UpdateCurrentRoom()
{
    unsigned short newRoomID = GetRoom();
    if (newRoomID != fCurrentRoom)
    {
        RoomManager* room_mgr = RoomManager::GetRoomManager();
        Room* oldRoom = NULL;
        Room* newRoom = NULL;
        if (VALIDROOMID(fCurrentRoom))
        {
            oldRoom = room_mgr->GetRoom(fCurrentRoom);
        }
        if (VALIDROOMID(newRoomID))
        {
            newRoom = room_mgr->GetRoom(newRoomID);
        }
        fCurrentRoom = newRoomID;
        if (oldRoom && oldRoom->GetPeopleCount() == 0)
        {
            oldRoom->SetOverheadLights(false);
        }
        if (newRoom)
        {
            newRoom->SetOverheadLights(true);
        }
    }
}

void cXPerson::Place(const FTilePt& pt, int level, cXObject* obj, int flags)
{
    cXObject::Place(pt, level, obj, flags);
    UpdateCurrentRoom();
}

TreeReturnCode cXPerson::TrySocialMode(StackElem* elem, XPrimParam* param)
{
    TREE_ERROR(kTreeErrorUnknown99)
    return kError;
}

void cXPerson::SetHilite(int newMask)
{
    newMask &= HILITE_MASK;
    if (newMask)
    {
        if (!(fMiscFlags & HILITE_MASK))
        {
            AttachToHUD(true);
        }
    }
    else if (fMiscFlags & HILITE_MASK)
    {
        AttachToHUD(false);
    }
    cXObject::SetHilite(newMask);
}

bool cXPerson::IsSelected() { return (fMiscFlags & kMF_HiliteSelected) != 0; }

bool cXPerson::IsSelectableByPlayer()
{
    if (!IsInWorld())
    {
        return false;
    }
    if (!(GetPersonData(kPersonDataSelectionRestriction) & 1))
    {
        return false;
    }
    if (_globals._pSelectedSim)
    {
        if (_globals._pSelectedSim->GetNeighbor()->GetFamily())
        {
            int whichFamilyId = _globals._pSelectedSim->GetNeighbor()->GetFamily()->GetNumber();
            if (whichFamilyId == GetNeighbor()->GetFamily()->GetNumber())
            {
                return true;
            }
        }
    }
    else
    {
        bool rc = GetHouse()->IsResident(this);
        if (rc)
        {
            return true;
        }
    }
    return false;
}

bool cXPerson::IsPrimarySim(int player)
{
    Neighbor* p1Neighbor = _gd.GetPlayer()->GetPrimaryNeighbor();
    if (player == -1 || player == 0)
    {
        if (p1Neighbor)
        {
            if (GetNeighborID() == p1Neighbor->GetID())
            {
                return true;
            }
        }
    }
    return false;
}

void cXPerson::AttachToHUD(bool b)
{
    if (this != _globals._pSelectedSim)
    {
        b = false;
    }
    if (b)
    {
        fTreeQueue.EnableHUDAccess();
    }
    else
    {
        fTreeQueue.DisableHUDAccess();
    }
}

void cXPerson::SendActionQueueToSimSwitcher() { fTreeQueue.SendAllActionsToSimSwitcher(); }

void cXPerson::ForceLocation()
{
    fAnimator->ForceLocation();
    SetPersonData(kPersonDataLocomotionState, SAnimator2::SANIMATOR2_LOCOMOTION_LAND);
}

int cXPerson::SetSpriteShowOverInactivePeople(int i, bool show)
{
    SpriteSlot& slot = fSpriteSlots[i];
    int priority = slot.GetPriority();
    slot.SetShowOverInactivePeople(show);
    return priority;
}

bool cXPerson::GosubObjectTree(cXObject* obj, short* locals, short stackObjectID, bool hasIcon)
{
    if (cXObject::GosubObjectTree(obj, locals, stackObjectID, hasIcon))
    {
        ObjectRecord newRec;
        newRec.fObject = obj;
        newRec.fStackLevel = GetStackSize();
        newRec.fHasIcon = hasIcon;
        if (newRec.fHasIcon && m_bActionExecuting)
        {
            fTreeQueue.SetIconObject(obj, 0);
        }
        fObjectRecords.push_back(newRec);
        obj->SetData(kObjDataUseCount, obj->GetData(kObjDataUseCount) + 1);
        return true;
    }
    return false;
}

void cXPerson::StackJustPopped()
{
    bool bPoppedObject = false;
    int newStackSize = GetStackSize();
    if (fObjectRecords.size() != 0)
    {
        ObjectRecord* last = &fObjectRecords.end()[-1];
        if (newStackSize == last->fStackLevel - 1)
        {
            last->fObject->SetData(kObjDataUseCount, last->fObject->GetData(kObjDataUseCount) - 1);
            for (ObjectRecord* i = fObjectRecords.begin(); i != fObjectRecords.end(); i++)
            {
                if (i->fHasIcon && m_bActionExecuting)
                {
                    fTreeQueue.SetIconObject(i->fObject, 0);
                }
            }
            fObjectRecords.erase(last);
            bPoppedObject = true;
        }
        else if (newStackSize < last->fStackLevel)
        {
            last->fObject->SetData(kObjDataUseCount, last->fObject->GetData(kObjDataUseCount) - 1);
            fObjectRecords.erase(last);
            bPoppedObject = true;
        }
        if (fObjectRecords.size() == 0)
        {
            CompleteCurrentAction();
        }
        else if (bPoppedObject && fTreeQueue.Count() != 0 && fTreeQueue.Peek(0).GetRunAsSub())
        {
            CompleteCurrentAction();
        }
    }
}

void cXPerson::SetCurrentAction(const Interaction& action)
{
    m_bActionExecuting = true;
    fTreeQueue.Insert(action, 0);
    UpdateCurrentAction();
}

void cXPerson::UpdateCurrentAction()
{
    Interaction blankInterationToClearCurrent;
    Interaction& currentActionRef = blankInterationToClearCurrent;
    if (m_bActionExecuting)
    {
        if (fTreeQueue.Count() == 0)
        {
            currentActionRef = blankInterationToClearCurrent;
        }
        else
        {
            currentActionRef = fTreeQueue.PeekNC(0);
        }
    }
    else
    {
        currentActionRef = blankInterationToClearCurrent;
    }
    if (currentActionRef.GetStackObject())
    {
        SetPersonData(kPersonDataUnknown19, 0);
        SetPersonData(kPersonDataUnknown20, 0);
    }
    SetPersonData(kPersonDataPriority, currentActionRef.GetPriority());
    fMotiveIncs.clear();
    if (GetPersonData(kPersonDataFootprintExtensions))
    {
        SetPersonData(kPersonDataFootprintExtensions, 0);
        ComputeRect(fLocation, &fRect);
    }
    SetPersonData(kPersonDataFootprintMask, 0);
    SetPersonData(kPersonDataNonInterruptible, 0);
}

void cXPerson::Cleanup(cXObject* respect)
{
    if (!GetMiscFlag(kMF_InCleanup))
    {
        SetMiscFlag(kMF_InCleanup, true);
        bool bCleanup = true;
        bool involved = false;
        if (!respect && !GetMiscFlag(kMF_KillNoCleanup))
        {
            involved = true;
        }
        if (!involved)
        {
            involved = false;
            if (respect && !respect->GetMiscFlag(kMF_KillNoCleanup))
            {
                involved = true;
            }
            if (!involved)
            {
                bCleanup = false;
            }
        }
        involved = false;
        if (respect)
        {
            for (ObjectRecord* i = fObjectRecords.begin(); i != fObjectRecords.end(); i++)
            {
                if (i->fObject == respect)
                {
                    involved = true;
                }
            }
            involved = involved || (m_bActionExecuting && GetCurrentAction().GetIconObject() == respect);
            if (!involved)
            {
                for (XRoute* it = fRouteStack.begin(); it != fRouteStack.end(); it++)
                {
                    if (it->GetDest() == respect)
                    {
                        involved = true;
                        break;
                    }
                }
            }
        }
        else
        {
            involved = true;
        }
        if (involved)
        {
            while (fObjectRecords.size() != 0)
            {
                ObjectRecord* last = &fObjectRecords.end()[-1];
                cXObject* obj = last->fObject;
                int targetStackSize = last->fStackLevel - 1;
                while (fStack.GetStackSize() > targetStackSize)
                {
                    fStack.Pop();
                    StackJustPopped();
                }
                if (bCleanup)
                {
                    fModule->CleanupPeople(obj);
                    obj->Cleanup(NULL);
                }
            }
            fAnimator->SetPixelated(0);
            fAnimator->Reset();
            fAnimator->ResetSuits();
            SetPersonData(kPersonDataCensorship, GetPersonData(kPersonDataCensorship) & ~kCensorFlagCurtain);
            if (GetPersonData(kPersonDataOutfit) == 1)
            {
                if (IsFemale())
                {
                    SetPersonData(kPersonDataCensorship, GetPersonData(kPersonDataCensorship) | kCensorFlagChest);
                }
                SetPersonData(kPersonDataCensorship, GetPersonData(kPersonDataCensorship) | kCensorFlagPelvis);
            }
            if (!GetMiscFlag(kMF_Dead))
            {
                m_pEoRPerson->GetAnimController()->StopAllTracks();
            }
            fSpriteSlots[0].Deactivate();
            fRouteStack.clear();
            RemoveAllFromRoutingQueue(this);
            m_bInRoutingQueue = false;
            RemoveAllFromTrappedQueue(this);
            m_bInTrappedQueue = false;
            SetPersonData(kPersonDataFootprintMask, 0);
            SetPersonData(kPersonDataNonInterruptible, 0);
            FTilePt loc = fLocation;
            int lev = fLevel;
            Pickup();
            if (!GetMiscFlag(kMF_Dead))
            {
                if (GetFixedWorld()->OutOfBounds(CTilePt(loc, 0)))
                {
                    loc.x.SetInteger(GetFixedWorld()->GetXSize() / 2);
                    loc.y.SetInteger(GetFixedWorld()->GetYSize() / 2);
                    loc.CenterOnTile();
                }
                if (GetPersonData(kPersonDataIdleState) || GetPersonData(kPersonDataLocomotionState) ||
                    !CanPlace(loc, lev, NULL, 0))
                {
                    FindGoodLocationParams fglp;

                    fglp.SetStartLocation(loc, lev);
                    fglp.SetStayInRoom(true);
                    fglp.SetPreferEmptyTiles(false);
                    if (!FindGoodLocation(fglp, &loc))
                    {
                        fglp.SetStayInRoom(false);
                        FindGoodLocation(fglp, &loc);
                    }
                }
                Place(loc, lev, NULL, 0);
                ForceLocation();
            }
            SetPersonData(kPersonDataIdleState, kIdleStateStanding);
            SetPersonData(kPersonDataUnknown27, 0);
            SetData(kObjDataHidden, 0);
            SetData(kObjDataUnknown9, 0);
            TreeSim::Reset(GetBehavior(), GetTreeID(kOEP_main));
            RunTree(kOEP_cleanup, 0, NULL);
            CompleteCurrentAction();
            ForceLocation();
            if (sImmediateAction && this == sImmediatePerson)
            {
                SetPersonData(kPersonDataPriority, -100);
            }
            else
            {
                SetPersonData(kPersonDataPriority, 0);
            }
        }
        if (respect)
        {
            int interactionIndex = 0;
            if (m_bActionExecuting)
            {
                Interaction& currentActionRef = fTreeQueue.PeekNC(0);
                if (currentActionRef.GetStackObject() == respect)
                {
                    CompleteCurrentAction();
                }
                else
                {
                    if (currentActionRef.GetIconObject() == respect)
                    {
                        fTreeQueue.SetIconObject(NULL, 0);
                    }
                    interactionIndex = 1;
                }
            }
            while (interactionIndex < (int)fTreeQueue.Count())
            {
                const Interaction& inter = fTreeQueue.Peek(interactionIndex);
                if (inter.GetStackObject() == respect || inter.GetIconObject() == respect)
                {
                    fTreeQueue.Remove(interactionIndex);
                }
                else
                {
                    interactionIndex++;
                }
            }
            if (respect->GetType() == kObjTypePerson)
            {
                for (XRoute* rt = fRouteStack.begin(); rt != fRouteStack.end(); rt++)
                {
                    if (rt->GetMovingPerson() == (cXPerson*)respect)
                    {
                        rt->SetMoveSuccess(true);
                        rt->SetMovingPerson(NULL, 0);
                    }
                }
            }
        }
        else
        {
            while (fTreeQueue.Count() != 0)
            {
                DeleteTopAction();
            }
        }
        SetMiscFlag(kMF_InCleanup, false);
    }
}

void cXPerson::CompleteCurrentAction()
{
    if (m_bActionExecuting)
    {
        const Interaction& interaction = fTreeQueue.Peek(0);
        if (interaction.GetRunAsSub())
        {
            m_bActionExecuting = true;
        }
        else
        {
            m_bActionExecuting = false;
        }
        fTreeQueue.Remove(0);
        if (fTreeQueue.Count() == 0 && m_bActionExecuting)
        {
            m_bActionExecuting = false;
        }
        UpdateCurrentAction();
    }
}

void cXPerson::DeleteTopAction()
{
    unsigned int firstPendingAction = GetPendingAction();
    if (fTreeQueue.Count() > firstPendingAction)
    {
        const Interaction& action = fTreeQueue.Peek(firstPendingAction);
        ActionSkipped(action);
    }
}

void cXPerson::ActionSkipped(const Interaction& action)
{
    cXObject* obj = action.GetStackObject();
    for (unsigned int depth = 0; depth < fTreeQueue.Count(); depth++)
    {
        if (&action == &fTreeQueue.Peek(depth))
        {
            fTreeQueue.Remove(depth);
            break;
        }
    }
    if (obj)
    {
        obj->RunTree(kOEP_queueSkipped, GetID(), NULL);
    }
}

void cXPerson::SetNeighbor(Neighbor* neighbor)
{
    mNeighbor = neighbor;
    fMotives.InitDecayRates();
}

bool cXPerson::IsSleeping() { return fMotives.Motive[kMotiveSleepState] < -30.0f; }

bool cXPerson::IsAtWork()
{
    if (GetActionQueue()->CountVisible() != 0 && GetActionQueue()->Peek(0).GetStackObject() != NULL &&
        GetActionQueue()->Peek(0).GetStackObject()->GetSelector()->GetGUID() == kGUID_controller_job)
    {
        return true;
    }
    return false;
}

PersistentData::tSimType cXPerson::GetSimType()
{ return GetNeighbor() ? GetNeighbor()->GetSimType() : PersistentData::kAdult; }

bool cXPerson::IsPet()
{
    if (GetNeighbor())
    {
        return GetNeighbor()->IsPet();
    }
    return false;
}

bool cXPerson::IsBoar()
{
    if (GetSimDescription())
    {
        return false;
    }
    if (GetServiceNPC()->age == Sim::kBoar)
    {
        return true;
    }
    if (GetNeighbor())
    {
        return GetNeighbor()->IsBoar();
    }
    return false;
}

bool cXPerson::IsDog()
{
    if (GetNeighbor())
    {
        return GetNeighbor()->IsDog();
    }
    return false;
}

bool cXPerson::IsCat()
{
    if (GetNeighbor())
    {
        return GetNeighbor()->IsCat();
    }
    return false;
}

bool cXPerson::IsChild()
{
    if (GetSimDescription())
    {
        return false;
    }
    return GetServiceNPC()->age == Sim::kChild;
}

bool cXPerson::IsMale()
{
    if (GetSimDescription())
    {
        return GetSimDescription()->GetFlag(kCharacterFlagMale);
    }
    return GetServiceNPC()->sex == Sim::kMale;
}

bool cXPerson::IsFemale() { return !IsMale(); }

bool cXPerson::IsAdult()
{
    GetSimDescription();
    return true;
}

void cXPerson::InvalidateRoutes()
{
    XRoute* i;
    for (i = fRouteStack.begin(); i != fRouteStack.end(); i++)
    {
        i->SetValid(false);
    }
}

bool cXPerson::UserCanPickup()
{
    if (GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
    {
        gPlacementError = kPlacementErrorNone;
        gPlacementConflict = NULL;
        if (fData[kObjDataDirection] & 1)
        {
            SetData(kObjDataDirection, GetData(kObjDataDirection) & ~1);
            if (GetSAnimator())
            {
                GetSAnimator()->setAnimationDirectionToPersonDirection();
            }
        }
        return cXObject::UserCanPickup();
    }
    return false;
}

void cXPerson::Turn(int notches)
{
    cXObject::Turn(notches);
    if (GetSAnimator())
    {
        GetSAnimator()->setAnimationDirectionToPersonDirection();
    }
}

bool cXPerson::IsModelLoaded()
{
    if (GetESimPerson() && GetESimPerson()->GetIsModelLoaded())
    {
        return true;
    }
    return false;
}

static const int kTreeKillPersonForGood = 0x189;

bool cXPerson::IsPersonDying()
{
    int i;
    StackElem* pFrame;
    for (i = fStack.GetStackSize() - 1; i >= 0; i--)
    {
        pFrame = fStack.GetNthFrame(i);
        if (pFrame->GetTreeID() == kTreeKillPersonForGood)
        {
            GetNeighbor()->SetIsGhost(true);
            return true;
        }
    }
    return false;
}

void cXPerson::SetCurrentActionText(const BString2& text) { fTreeQueue.SetActionText(text, 0); }

void cXPerson::SetIdlePlayerSimAutonomous()
{
    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    InteractorModule::DirectInteractor* dc_interactor = NULL;
    if (this == _globals._pSelectedSim)
    {
        dc_interactor = (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
            0, InteractorModule::DIRECT_INTERACTOR);
    }
    if (dc_interactor)
    {
        dc_interactor->SetAutonomous();
    }
}

bool cXPerson::IsCarryingDCObject()
{
    if (!IsCarrying())
        return false;
    short obj_group = GetObjectFromID(GetObjectSlot(0)->GetObjectID())->GetDef()->objectGroup;
    return obj_group >= kObjGroupFireExtinguisher && obj_group <= kObjGroupVacuumCleaner;
}

CasSimDescription* cXPerson::GetNonCostumedSimDescription()
{
    if (GetSAnimator() && GetSAnimator()->GetNonCostumedSimDescription())
        return GetSAnimator()->GetNonCostumedSimDescription();
    return GetSimDescription();
}

cXObject* cXPerson::GetControllingObject()
{
    int size = fObjectRecords.size();
    if (size > 0)
        return fObjectRecords[size - 1].fObject;
    return this;
}

bool cXPerson::SetAwareOfObject(cXObject* o) { return fAnimator->SetAwareOfObject(o); }

bool cXPerson::SetAwareOfObjectKilled(cXObject* o) { return fAnimator->SetAwareOfObjectKilled(o); }

bool cXPerson::ClearAwareOfObject(cXObject* o) { return fAnimator->ClearAwareOfObject(o); }

void cXPerson::SetPersonData(int idx, short v) { fPersonData[idx] = v; }

signed char cXPerson::sOldPersondataIndexArray[kNumOldPersonDataFields] = {
    0,  1,  -1, -1, -1, -1, -1, -1, 2,  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3,  -1, 4,  5,  6,  -1, 7,  -1,
    8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, 27, -1, -1, 28, -1, 29, -1, 30, -1, -1, -1, -1, 31, 32, 33, -1, 34, -1, -1, -1, -1
};

void cXPerson::UpdatetoNewPersonData(short* oldstyle, bool toNew)
{
    if (toNew)
    {
        // RETAIL BUG: index 35 has no old index (-1), so fPersonData[35] is read from oldstyle[-1]
        for (int i = 0; i < kPersonDataCount; i++)
        {
            fPersonData[i] = oldstyle[TranslasteToOldPersonDataIndex(i, true)];
        }
    }
    else
    {
        // RETAIL BUG: index 35 has no old index (-1), so fPersonData[35] is written to oldstyle[-1]
        for (int i = 0; i < kPersonDataCount; i++)
        {
            oldstyle[TranslasteToOldPersonDataIndex(i, true)] = fPersonData[i];
        }
    }
}

bool cXPerson::isValidPersonDataField(short field) { return TranslasteToNewPersonDataIndex(field, false) != -1; }

int cXPerson::TranslasteToNewPersonDataIndex(int idx, bool) { return sOldPersondataIndexArray[idx]; }

int cXPerson::TranslasteToOldPersonDataIndex(int idx, bool)
{
    switch (idx)
    {
        case kPersonDataIdleState:
            return 0;
        case kPersonDataMoneyBalloonAmount:
            return 1;
        case kPersonDataOutfit:
            return 8;
        case kPersonDataUnknown3:
            return 0x13;
        case kPersonDataUnknown4:
            return 0x15;
        case kPersonDataUnknown5:
            return 0x16;
        case kPersonDataUnknown6:
            return 0x17;
        case kPersonDataUnknown7:
            return 0x19;
        case kPersonDataTickCount:
            return 0x1b;
        case kPersonDataTimer:
            return 0x1c;
        case kPersonDataMotivesLocked:
            return 0x1d;
        case kPersonDataCensorship:
            return 0x1e;
        case kPersonDataNeighborID:
            return 0x1f;
        case kPersonDataPersonType:
            return 0x20;
        case kPersonDataPriority:
            return 0x21;
        case kPersonDataVisitorStatus:
            return 0x22;
        case kPersonDataVisitorSchedule:
            return 0x23;
        case kPersonDataAutonomy:
            return 0x24;
        case kPersonDataRouteDirFlag:
            return 0x25;
        case kPersonDataUnknown19:
            return 0x26;
        case kPersonDataUnknown20:
            return 0x27;
        case kPersonDataSocialTargetID:
            return 0x28;
        case kPersonDataJealousyTargetID:
            return 0x29;
        case kPersonDataMovingOutOfWay:
            return 0x2a;
        case kPersonDataUnknown24:
            return 0x2b;
        case kPersonDataUnknown25:
            return 0x2c;
        case kPersonDataUnknown26:
            return 0x2d;
        case kPersonDataUnknown27:
            return 0x3b;
        case kPersonDataRouteResult:
            return 0x3e;
        case kPersonDataLocomotionState:
            return 0x40;
        case kPersonDataWantsPrivacy:
            return 0x42;
        case kPersonDataNonInterruptible:
            return 0x47;
        case kPersonDataFootprintMask:
            return 0x48;
        case kPersonDataFootprintExtensions:
            return 0x49;
        case kPersonDataSelectionRestriction:
            return 0x4b;
    }
    return -1;
}

CCollisionGrid* cXPerson::GetStaticCollisionGrid()
{
    if (m_sCollisionGrid == NULL)
        m_sCollisionGrid = new CCollisionGrid();
    return m_sCollisionGrid;
}

void cXPerson::DeleteCollisionGrid() { SAFE_DELETE(m_sCollisionGrid); }

void cXPerson::ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier)
{
    if (GetSimDescription() == NULL || GetESimPerson() == NULL)
    {
        return;
    }
    Weather::Armor armor;
    CalcArmorAgainstDamage(damage, armor);
    Weather::DamageEvent actualDamage;
    bool bAnyDamageLeft = false;
    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
    {
        if (armor.nAmount[i] < nArmorMultiplier * 255)
        {
            actualDamage.nAmount[i] =
                damage.nAmount[i] - armor.nAmount[i] < 0 ? 0 : damage.nAmount[i] - armor.nAmount[i];
            if (actualDamage.nAmount[i] > 0)
                bAnyDamageLeft = true;
        }
        else
        {
            actualDamage.nAmount[i] = 0;
        }
    }
    if (bAnyDamageLeft)
    {
        BitFlags<unsigned int> simDamageResult = GetSimDescription()->ApplyDamage(GetNeighborID(), actualDamage, 1);
        if (simDamageResult[1] || simDamageResult[0])
        {
            ESim* pESim = GetESimPerson();
            pESim->UpdateSimModel();
        }
    }
}

void cXPerson::CalcArmorAgainstDamage(const Weather::DamageEvent& damage, Weather::Armor& armor)
{
    cXObject::CalcArmorAgainstDamage(damage, armor);
    if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalIsRaining) != 0)
    {
        InventoryItems* pInventory = InventoryItems::GetInventoryByNeighborID(GetNeighborID());
        if (pInventory)
        {
            if (pInventory->GetTokenItemCount(kTokenUmbrella) > 0)
            {
                armor.nAmount[1] += damage.nAmount[1] / 2;
            }
            else if (pInventory->GetTokenItemCount(kTokenBananaLeaf) != 0)
            {
                armor.nAmount[1] += damage.nAmount[1] / 4;
            }
        }
    }
}

inline AutonomyConstantsClient::AutonomyConstantsClient() : GlobalConstantsClient(kAutonomyConstantsID) {}
