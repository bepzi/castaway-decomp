#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/treetab.h"

int Interaction::sLastUniqueID = 0;

Interaction& Interaction::operator=(const Interaction& interaction)
{
    fName = interaction.fName;
    m_pNextItem = NULL;
    fPerson = interaction.fPerson;
    fStackObject = interaction.fStackObject;
    fIconObject = interaction.fIconObject;
    fTreeTabEntryIndex = interaction.fTreeTabEntryIndex;
    fStackVars[0] = interaction.fStackVars[0];
    fStackVars[1] = interaction.fStackVars[1];
    fStackVars[2] = interaction.fStackVars[2];
    fStackVars[3] = interaction.fStackVars[3];

    if (interaction.fNumLocalVars)
    {
        SetLocalVars(interaction.fLocalVars, interaction.fNumLocalVars);
    }
    else
    {
        fLocalVars = NULL;
        fNumLocalVars = 0;
    }

    fPriority = interaction.fPriority;
    fAttenuation = interaction.fAttenuation;
    fID = interaction.fID;
    fFlags = interaction.fFlags;
    fTreeID = interaction.fTreeID;

    return *this;
}

Interaction::Interaction()
    : m_pNextItem(NULL)
    , fPerson(NULL)
    , fStackObject(NULL)
    , fIconObject(NULL)
    , fTreeTabEntryIndex(-1)
    , fNumLocalVars(0)
    , fLocalVars(NULL)
    , fPriority(0)
    , fAttenuation(0.0f)
    , fID(0)
    , fFlags(0)
    , fTreeID(0)
{
    fStackVars[0] = 0;
    fStackVars[1] = 0;
    fStackVars[2] = 0;
    fStackVars[3] = 0;
}

Interaction::Interaction(const Interaction& other)
    : fName(other.fName)
    , m_pNextItem(NULL)
    , fPerson(other.fPerson)
    , fStackObject(other.fStackObject)
    , fIconObject(other.fIconObject)
    , fTreeTabEntryIndex(other.fTreeTabEntryIndex)
    , fNumLocalVars(0)
    , fLocalVars(NULL)
    , fPriority(other.fPriority)
    , fAttenuation(other.fAttenuation)
    , fID(other.fID)
    , fFlags(other.fFlags)
    , fTreeID(other.fTreeID)
{
    fStackVars[0] = other.fStackVars[0];
    fStackVars[1] = other.fStackVars[1];
    fStackVars[2] = other.fStackVars[2];
    fStackVars[3] = other.fStackVars[3];

    if (other.fNumLocalVars)
    {
        SetLocalVars(other.fLocalVars, other.fNumLocalVars);
    }
}

Interaction::Interaction(cXPerson* person, cXPerson* personToJoin)
    : m_pNextItem(NULL)
    , fPerson(person)
    , fStackObject(NULL)
    , fNumLocalVars(0)
    , fLocalVars(NULL)
    , fPriority(kPriorityMedium)
    , fAttenuation(0.0f)
    , fID(0)
    , fTreeID(0)
{
    const Interaction& join = personToJoin->GetCurrentAction();
    fIconObject = join.fIconObject;
    fTreeTabEntryIndex = join.fTreeTabEntryIndex;
    fFlags = join.fFlags;
    fStackVars[0] = 0;
    fStackVars[1] = 0;
    fStackVars[2] = 0;
    fStackVars[3] = 0;

    SetJoin(true);
    fFlags &= ~(kInteractionFlagAutoFirstSelect | kInteractionFlagContinuation | kInteractionFlagChecked);

    if (join.fStackObject)
    {
        const ITreeTable* joinTreeTable = join.fStackObject->GetTreeTab();
        const ITreeTableEntry* joinEntry = joinTreeTable->GetEntryByIndex(join.fTreeTabEntryIndex);
        if (joinEntry)
        {
            int joinIndex = joinEntry->GetJoinIndex();
            const ITreeTableEntry* entry = joinTreeTable->GetEntryByIndex(joinIndex);
            if (entry)
            {
                fStackObject = join.fStackObject;
                fTreeTabEntryIndex = joinIndex;
                fName = entry->GetName();
                fAttenuation = entry->GetAttenuationValue(fPerson->IsVisitor());
                SetAutoFirstSelect(entry->GetAutoFirstSelect());
                fTreeID = entry->GetActionTreeID();
            }
        }
    }

    if (fStackObject == NULL)
    {
        fName = (const unsigned short*)L"???";
    }
}

Interaction::Interaction(cXPerson* person, cXObject* obj, int treeTabEntryIndex, int priority)
    : m_pNextItem(NULL)
    , fPerson(person)
    , fStackObject(obj)
    , fIconObject(obj)
    , fTreeTabEntryIndex(-1)
    , fNumLocalVars(0)
    , fLocalVars(NULL)
    , fPriority(priority)
    , fAttenuation(0.0f)
    , fID(0)
    , fFlags(0)
    , fTreeID(0)
{
    if (obj)
    {
        fTreeTabEntryIndex = treeTabEntryIndex;
    }

    fStackVars[0] = 0;
    fStackVars[1] = 0;
    fStackVars[2] = 0;
    fStackVars[3] = 0;

    const ITreeTableEntry* entry = GetEntry();
    if (entry)
    {
        fAttenuation = entry->GetAttenuationValue(fPerson->IsVisitor());
        fTreeID = entry->GetActionTreeID();
        SetAutoFirstSelect(entry->GetAutoFirstSelect());
        SetMustRun(entry->GetMustRun());
    }
}

Interaction::~Interaction()
{
    if (fLocalVars)
    {
        delete[] fLocalVars;
    }
}

void Interaction::SetStackVars(short* stackVars)
{
    fStackVars[0] = stackVars[0];
    fStackVars[1] = stackVars[1];
    fStackVars[2] = stackVars[2];
    fStackVars[3] = stackVars[3];
}

void Interaction::SetLocalVars(short* localVars, int numLocalVars)
{
    if (fLocalVars)
    {
        delete[] fLocalVars;
    }

    fNumLocalVars = numLocalVars;
    fLocalVars = new short[(numLocalVars + 3) & ~3];
    for (int i = 0; i < fNumLocalVars; i++)
    {
        fLocalVars[i] = localVars[i];
    }
}

ITreeTableEntry* Interaction::GetEntry() const
{
    if (fStackObject == NULL)
    {
        return NULL;
    }

    const ITreeTable* ttab = fStackObject->GetTreeTab();
    return ttab->GetEntryByIndex(fTreeTabEntryIndex);
}

void Interaction::SetUniqueID() { fID = ++sLastUniqueID; }

const BString2& Interaction::GetName() const
{
    BString2& name = const_cast<BString2&>(fName);
    if (name.length() == 0)
    {
        const ITreeTableEntry* entry = GetEntry();
        if (entry)
        {
            if (entry->GetDebugOnly())
            {
                name = (const unsigned short*)L"*";
            }
            name += entry->GetName();
        }
    }

    const_cast<Interaction*>(this)->SetNameChanged(false);
    return name;
}

void Interaction::SetName(const BString2& name)
{
    fName = name;
    SetNameChanged(true);
}

void Interaction::DoStream(ReconBuffer* r, int version)
{
    ObjectModule* om = GetObjectModule();
    bool isJoin = false;

    if (version < 116)
    {
        int type = IsJoin() ? 1 : 0;
        r->ReconInt(&type, 1);
        if (type == 1)
        {
            isJoin = true;
        }
    }

    r->Recon32(&fID, 1);
    om->DoReconPerson(r, &fPerson);
    om->DoReconObject(r, &fStackObject);
    om->DoReconObject(r, &fIconObject);
    r->ReconInt(&fTreeTabEntryIndex, 1);
    r->Recon16(fStackVars, kNumNodeParams);
    r->ReconInt(&fPriority, 1);
    r->Recon16(&fTreeID, 1);
    r->ReconFloat(&fAttenuation, 1);
    r->ReconInt(&fFlags, 1);

    if (version < 116)
    {
        SetJoin(isJoin);
    }

    if (fID > sLastUniqueID)
    {
        sLastUniqueID = fID;
    }
}

cXObject* Interaction::GetStackObject() const { return fStackObject; }

cXPerson* Interaction::GetPerson() const { return fPerson; }

cXObject* Interaction::GetIconObject() const { return fIconObject; }

void Interaction::SetIconObject(cXObject* iconObject) { fIconObject = iconObject; }

CTilePt* Interaction::GetCTilePt() const
{
    static CTilePt stat = GetStackObject()->GetCTilePt();
    return &stat;
}

static const int kTextColorShift = 12;
static const int kTextColorMask = 7;

Interaction::tColor Interaction::GetTextColor() const
{ return (Interaction::tColor)((fFlags & (kTextColorMask << kTextColorShift)) >> kTextColorShift); }

void Interaction::SetTextColor(Interaction::tColor color)
{
    fFlags &= ~(kTextColorMask << kTextColorShift);
    fFlags |= color << kTextColorShift;
}
