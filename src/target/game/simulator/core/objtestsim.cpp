#include "target/game/simulator/core/objtestsim.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/treetab.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/motive_enums.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/person.h"
#include "target/game/global.h"
#include "target/game/influencemap.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/interactor/interactormanager.h"

TTabScratchEntry sCheckTreeAds;
TTabScratchEntry* ObjTestSim::sCheckTreeModEntry = (&sCheckTreeAds);
ObjTestSim* ObjTestSim::sMenuBuilder;
InteractionList* ObjTestSim::sMenu;
Interaction* ObjTestSim::sInteraction;

ObjTestSim::ObjTestSim(cXPerson* p0)
{
    fPerson = p0;
    fStackObject = NULL;
    fStashed = NULL;
}

ObjTestSim::ObjTestSim(cXPerson* p0, cXObject* obj)
{
    fPerson = p0;
    fStackObject = NULL;
    fStashed = NULL;
    SetStackObject(obj);
}

ObjTestSim::~ObjTestSim()
{
    if (fStashed)
    {
        for (int cnt = 0; cnt < cXObject::kNumTemps; cnt++)
        {
            fStashed->SetTemp(cnt, fTempStash[cnt]);
        }
        fStashed = NULL;
    }
}

void ObjTestSim::SetStackObject(cXObject* obj)
{
    if (obj)
    {
        obj = obj->GetInteractionLeader();
    }
    fStackObject = obj;
}

void ObjTestSim::TestInteraction(Interaction* interaction,
                                 bool autonomous,
                                 bool bRunPrefixTree,
                                 bool bRunCheckTree,
                                 TTabScratchEntry** modifiedEntry)
{
    interaction->SetAvailable(false);
    interaction->SetChecked(true);
    cXObject* stackObj = interaction->GetStackObject();
    const ITreeTableEntry* entry = interaction->GetEntry();
    if (entry)
    {
        if (bRunPrefixTree && entry->GetIgnorePrefixTree())
        {
            bRunPrefixTree = false;
        }
        signed short stackLocals[4] = { 0, 0, 0, 0 };
        if (autonomous)
        {
            stackLocals[0] = 1;
        }
        if (interaction->IsJoin())
        {
            stackLocals[1] = 1;
        }
        cXPerson* person = interaction->GetPerson();
        person->SetData(cXObject::kObjDataCheckTreeResult, 0);
        bool avail = true;
        if (stackObj->IsBurning())
        {
            avail = false;
        }
        else if (autonomous && stackObj->GetData(cXObject::kObjDataLockoutCount) > 0)
        {
            avail = false;
        }
        switch (person->GetSimType())
        {
            case PersistentData::kAdult:
                if (!entry->GetAvailableToAdults())
                {
                    avail = false;
                }
                break;
            case PersistentData::kCat:
                if (!entry->GetAvailableToCats())
                {
                    avail = false;
                }
                break;
            case PersistentData::kLargeDog:
                if (!entry->GetAvailableToLargeDogs())
                {
                    avail = false;
                }
                break;
            case PersistentData::kSmallDog:
                if (!entry->GetAvailableToSmallDogs())
                {
                    avail = false;
                }
                break;
            case PersistentData::kChimp:
                if (!entry->GetAvailableToChimps())
                {
                    avail = false;
                }
                break;
            case PersistentData::kBoar:
                if (!entry->GetAvailableToBoars())
                {
                    avail = false;
                }
                break;
            default:
                avail = false;
                break;
        }
        if (avail)
        {
            if (modifiedEntry)
            {
                (*modifiedEntry = sCheckTreeModEntry)->CopyFrom(entry);
            }
            signed short checkTreeID;
            if (!bRunCheckTree)
            {
                checkTreeID = 0;
            }
            else
            {
                checkTreeID = entry->GetCheckTreeID();
                if (!checkTreeID)
                {
                    bRunCheckTree = false;
                }
            }
            if (checkTreeID || bRunPrefixTree)
            {
                if (!fStashed)
                {
                    fStashed = person;
                    for (int cnt = 0; cnt < cXObject::kNumTemps; cnt++)
                    {
                        fTempStash[cnt] = person->GetTemp(cnt);
                    }
                }
                if (bRunPrefixTree)
                {
                    signed short prefixCheckTreeID = stackObj->GetTreeTab()->GetPrefixCheckTreeID();
                    if (prefixCheckTreeID)
                    {
                        avail = person->RunCheckTree(stackObj->GetBehavior(), stackObj->GetID(), prefixCheckTreeID,
                                                     stackLocals);
                    }
                }
                if (avail && checkTreeID && bRunCheckTree)
                {
                    avail = person->RunCheckTree(stackObj->GetBehavior(), stackObj->GetID(), checkTreeID, stackLocals);
                }
                if (interaction->GetDebugOverride())
                {
                    avail = true;
                    person->GetData(cXObject::kObjDataCheckTreeResult);
                    person->SetData(cXObject::kObjDataCheckTreeResult, 0);
                }
            }
            else
            {
                avail = true;
            }
            if (modifiedEntry)
            {
                if (stackObj->GetRoom() != person->GetRoom())
                {
                    ITreeTableAd* roomAd = (*modifiedEntry)->GetAd(kMotiveRoom);
                    roomAd->SetMax(0);
                }
            }
        }
        interaction->SetAvailable(avail);
        if (bRunCheckTree)
        {
            signed short checkTreeResult = person->GetData(cXObject::kObjDataCheckTreeResult);
            SetupInteractionColors(interaction, checkTreeResult);
        }
    }
}

void ObjTestSim::SetupInteractionColors(Interaction* pInteraction, short checkTreeResult)
{
    pInteraction->SetHidden(checkTreeResult == cXObject::kCheckTreeResultHidden);
    pInteraction->SetDisabled(checkTreeResult == cXObject::kCheckTreeResultGrey);
}

void ObjTestSim::AppendInteractionsForMenu(InteractionList& interactions, int numToAdd, bool bSameTileOnlyInDC)
{
    if (fStackObject->IsMultiTile() && fStackObject->GetDef()->interactionGroup > 0)
    {
        return;
    }
    const ITreeTable* treeTab = fStackObject->GetTreeTab();
    if (!treeTab)
    {
        return;
    }
    signed short prefixTree = treeTab->GetPrefixCheckTreeID();
    bool bExcludeFunctions = false;
    if (prefixTree && fStackObject && fPerson)
    {
        bExcludeFunctions =
            !fPerson->RunCheckTree(fStackObject->GetBehavior(), fStackObject->GetID(), prefixTree, NULL);
    }
    sMenuBuilder = this;
    sMenu = &interactions;
    const ITreeTableEntry* entry = fPerson->GetCurrentAction().GetEntry();
    if (entry && entry->GetCanJoin())
    {
        cXPerson* targetPerson = fStackObject->GetPerson();
        if (targetPerson && targetPerson != fPerson)
        {
            Interaction join(targetPerson, fPerson);
            numToAdd -= RunMenuCheckTree(interactions, join);
        }
    }
    bool requireLocation = false;
    if (_globals._pSelectedSim == fPerson &&
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0,
                                                                                 InteractorModule::DIRECT_INTERACTOR) &&
        bSameTileOnlyInDC)
    {
        requireLocation = true;
    }
    int count = treeTab->CountEntries();
    for (int cnt = 0; cnt < count; cnt++)
    {
        if (numToAdd <= 0)
        {
            break;
        }
        const ITreeTableEntry* entry = treeTab->GetNthOrderedEntry(cnt);
        if (bExcludeFunctions && !entry->GetIgnorePrefixTree())
        {
            continue;
        }
        if (entry->GetDebugOnly())
        {
            continue;
        }
        if (requireLocation)
        {
            FTileRect activationArea;
            GetFixedWorld()->GetInfluenceMap()->CalculateAffectedArea(fStackObject, entry, activationArea);
            if (!activationArea.ContainsPt(fPerson->GetLocation()))
            {
                continue;
            }
        }
        Interaction newInteraction(fPerson, fStackObject, entry->GetIndex(), 0x32);
        newInteraction.SetDebugOverride(entry->GetDebugOnly());
        numToAdd -= RunMenuCheckTree(interactions, newInteraction);
    }
    sMenuBuilder = NULL;
}

int ObjTestSim::RunMenuCheckTree(InteractionList& interactions, Interaction& interaction)
{
    sInteraction = &interaction;
    size_t size = interactions.size();
    TestInteraction(&interaction, false, false, true, NULL);
    if (size == interactions.size())
    {
        if (!interaction.GetHidden() && interaction.GetAvailable())
        {
            interactions.push_back(interaction);
        }
    }
    return interactions.size() - size;
}

bool ObjTestSim::IsMenuInProgress() { return sMenuBuilder && sMenu && sInteraction; }

void ObjTestSim::MakeNewMenuItem(const unsigned short* name,
                                 const short* stackVars,
                                 StackElem* elem,
                                 short interactionResult)
{
    if (IsMenuInProgress())
    {
        Interaction newInteraction(*sInteraction);
        SetupInteractionColors(&newInteraction, interactionResult);
        newInteraction.fName = name;
        newInteraction.fStackVars[0] = stackVars[0];
        newInteraction.fStackVars[1] = stackVars[1];
        newInteraction.fStackVars[2] = stackVars[2];
        newInteraction.fStackVars[3] = stackVars[3];
        newInteraction.SetChecked(true);
        if (elem->fNumLocalVars)
        {
            newInteraction.SetLocalVars(elem->GetLocals(), elem->fNumLocalVars);
        }
        sMenu->push_back(newInteraction);
    }
}

void ObjTestSim::AppendInteractionsForAuto(InteractionList& intVector)
{
    if (fStackObject->IsMultiTile() && fStackObject->GetDef()->interactionGroup > 0)
    {
        return;
    }
    const ITreeTable* treeTab = fStackObject->GetTreeTab();
    if (!treeTab)
    {
        return;
    }
    int numEntries = treeTab->CountEntries();
    bool visitor = fPerson->IsVisitor();
    signed short autonomy = fPerson->GetPersonData(cXPerson::kPersonDataAutonomy);
    for (int i = numEntries - 1; i >= 0; i--)
    {
        const ITreeTableEntry* entry = treeTab->GetNthOrderedEntry(i);
        if (fPerson == fStackObject && !entry->GetAllowOnSelf())
        {
            continue;
        }
        bool allowedForType;
        switch (fPerson->GetSimType())
        {
            case PersistentData::kAdult:
                allowedForType = entry->GetAvailableToAdults();
                break;
            case PersistentData::kChimp:
                allowedForType = entry->GetAvailableToChimps();
                break;
            case PersistentData::kCat:
                allowedForType = entry->GetAvailableToCats();
                break;
            case PersistentData::kLargeDog:
                allowedForType = entry->GetAvailableToLargeDogs();
                break;
            case PersistentData::kSmallDog:
                allowedForType = entry->GetAvailableToSmallDogs();
                break;
            case PersistentData::kBoar:
                allowedForType = entry->GetAvailableToBoars();
                break;
            default:
                allowedForType = false;
                break;
        }
        if ((!visitor || entry->GetAvailableToVisitors()) && allowedForType && !entry->GetDebugOnly() &&
            autonomy >= entry->GetAutonomyThreshold())
        {
            intVector.push_back(fPerson, fStackObject, entry->GetIndex(), 0);
        }
    }
    if (fStackObject->GetType() == kObjTypePerson)
    {
        cXPerson* otherPerson = fStackObject->GetPerson();
        const ITreeTableEntry* entry = otherPerson->GetCurrentAction().GetEntry();
        if (entry && entry->GetCanJoin() && !entry->GetDebugOnly() && autonomy >= entry->GetAutonomyThreshold())
        {
            intVector.push_back(fPerson, otherPerson);
        }
    }
}

InteractionList::InteractionList()
{
    m_pFirst = NULL;
    m_pLast = NULL;
}

InteractionList::~InteractionList() { clear(); }

size_t InteractionList::size() const
{
    size_t result = 0;
    for (Interaction* node = m_pFirst; node; node = node->m_pNextItem)
    {
        result++;
    }
    return result;
}

void InteractionList::push_back(const Interaction& x) { push_back(new Interaction(x)); }

inline void InteractionList::push_back(Interaction* node)
{
    node->m_pNextItem = NULL;
    if (m_pLast)
    {
        m_pLast->m_pNextItem = node;
        m_pLast = node;
    }
    else
    {
        m_pFirst = node;
        m_pLast = node;
    }
}

void InteractionList::push_back(cXPerson* person, cXObject* obj, int treeTabEntryIndex, int priority)
{ push_back(new Interaction(person, obj, treeTabEntryIndex, priority)); }

void InteractionList::push_back(cXPerson* person, cXPerson* otherPerson)
{ push_back(new Interaction(person, otherPerson)); }

void InteractionList::remove(const InteractionList::iterator& removeEntry)
{
    Interaction* newHead;
    Interaction* node = m_pFirst;
    if (node == (Interaction*)removeEntry)
    {
        newHead = m_pFirst->m_pNextItem;
        delete m_pFirst;
        m_pFirst = newHead;
        if (m_pLast == (Interaction*)removeEntry)
        {
            m_pLast = NULL;
        }
        return;
    }
    while (node && node->m_pNextItem != (Interaction*)removeEntry)
    {
        node = node->m_pNextItem;
    }
    if (node)
    {
        Interaction* newNext = node->m_pNextItem;
        if (newNext)
        {
            newNext = newNext->m_pNextItem;
        }
        delete node->m_pNextItem;
        node->m_pNextItem = newNext;
        if (m_pLast == (Interaction*)removeEntry)
        {
            m_pLast = node;
        }
    }
}

void InteractionList::clear()
{
    Interaction* node = m_pFirst;
    while (node)
    {
        Interaction* tmp = node;
        node = node->m_pNextItem;
        delete tmp;
    }
    m_pLast = NULL;
    m_pFirst = NULL;
}

void InteractionList::increment(InteractionList::iterator& it)
{
    if (it.m_pInteraction)
    {
        it.m_pInteraction = it.m_pInteraction->m_pNextItem;
    }
}

Interaction* InteractionList::iterator::operator++()
{
    Interaction* result = m_pInteraction;
    InteractionList::increment(*this);
    return result;
}
