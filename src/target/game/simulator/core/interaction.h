#ifndef TARGET_GAME_SIMULATOR_CORE_INTERACTION_H
#define TARGET_GAME_SIMULATOR_CORE_INTERACTION_H

#include "target/game/simulator/objectdata/behaviornode.h"
#include "target/game/simulator/utility/bstring2.h"

class EActionIcon;
class BString2;
class CTilePt;
class ITreeTableEntry;
class ReconBuffer;
class cXObject;
class cXPerson;

enum InteractionFlag
{
    kInteractionFlagAutoFirstSelect = 1 << 0,
    kInteractionFlagContinuation = 1 << 1,
    kInteractionFlagChecked = 1 << 2,
    kInteractionFlagAvailable = 1 << 3,
    kInteractionFlagHidden = 1 << 4,
    kInteractionFlagPushToHead = 1 << 5,
    kInteractionFlagCarryNameOver = 1 << 6,
    kInteractionFlagNameChanged = 1 << 7,
    kInteractionFlagCancelled = 1 << 8,
    kInteractionFlagDebugOverride = 1 << 9,
    kInteractionFlagMustRun = 1 << 10,
    kInteractionFlagDisabled = 1 << 11,
    kInteractionFlagRunAsSub = 1 << 15,
    kInteractionFlagJoin = 1 << 16
};

class Interaction
{
public:
    enum tColor
    {
        kColorNormal = 0,
        kColorGreen = 1,
        kColorYellow = 2,
        kColorRed = 3,
        kColorGray = 4,
        kFirstColor = 1,
        kLastColor = 4,
        kNumColors = 4
    };

    enum Priority
    {
        kPriorityLow = 2,
        kPriorityMedium = 50,
        kPriorityHigh = 100
    };

private:
    friend class InteractionList;
    friend class ObjTestSim;

    BString2 fName;
    Interaction* m_pNextItem;
    cXPerson* fPerson;
    cXObject* fStackObject;
    cXObject* fIconObject;
    int fTreeTabEntryIndex;
    signed short fStackVars[kNumNodeParams];
    int fNumLocalVars;
    signed short* fLocalVars;
    int fPriority;
    float fAttenuation;
    int fID;
    int fFlags;
    signed short fTreeID;

public:
    virtual ~Interaction();
    virtual CTilePt* GetCTilePt() const;
    float GetAttenuation() const { return fAttenuation; }
    signed short GetTreeID() const { return fTreeID; }
    signed short* GetStackVars() { return fStackVars; }
    int GetTreeTabEntryIndex() const { return fTreeTabEntryIndex; }
    int GetPriority() const { return fPriority; }
    bool HasID() const { return fID != 0; }
    int GetID() const { return fID; }
    bool GetAutoFirstSelect() const { return (fFlags & kInteractionFlagAutoFirstSelect) != 0; }
    void SetAutoFirstSelect(bool b)
    {
        fFlags &= ~kInteractionFlagAutoFirstSelect;
        if (b)
        {
            fFlags |= kInteractionFlagAutoFirstSelect;
        }
    }
    bool GetContinuation() const { return (fFlags & kInteractionFlagContinuation) != 0; }
    void SetContinuation(bool b)
    {
        fFlags &= ~kInteractionFlagContinuation;
        if (b)
        {
            fFlags |= kInteractionFlagContinuation;
        }
    }
    void SetChecked(bool b)
    {
        fFlags &= ~kInteractionFlagChecked;
        if (b)
        {
            fFlags |= kInteractionFlagChecked;
        }
    }
    bool GetAvailable() const { return (fFlags & kInteractionFlagAvailable) != 0; }
    void SetAvailable(bool b)
    {
        fFlags &= ~kInteractionFlagAvailable;
        if (b)
        {
            fFlags |= kInteractionFlagAvailable;
        }
    }
    bool GetHidden() const { return (fFlags & kInteractionFlagHidden) != 0; }
    void SetHidden(bool b)
    {
        fFlags &= ~kInteractionFlagHidden;
        if (b)
        {
            fFlags |= kInteractionFlagHidden;
        }
    }
    bool GetPushToHead() const { return (fFlags & kInteractionFlagPushToHead) != 0; }

    Interaction& operator=(const Interaction& interaction);

    Interaction();
    Interaction(const Interaction& other);
    Interaction(cXPerson* person, cXPerson* personToJoin);
    Interaction(cXPerson* person, cXObject* obj, int treeTabEntryIndex, int priority);
    void SetStackVars(short* stackVars);
    void SetLocalVars(short* localVars, int numLocalVars);
    ITreeTableEntry* GetEntry() const;
    void SetUniqueID();
    const BString2& GetName() const;
    void SetName(const BString2& name);
    void DoStream(ReconBuffer* r, int version);
    cXObject* GetStackObject() const;
    cXPerson* GetPerson() const;
    cXObject* GetIconObject() const;
    void SetIconObject(cXObject* iconObject);
    Interaction::tColor GetTextColor() const;
    void SetTextColor(Interaction::tColor color);
    void SetPushToHead(bool b)
    {
        fFlags &= ~kInteractionFlagPushToHead;
        if (b)
        {
            fFlags |= kInteractionFlagPushToHead;
        }
    }
    bool GetCarryNameOver() const { return (fFlags & kInteractionFlagCarryNameOver) != 0; }
    void SetCarryNameOver(bool b)
    {
        fFlags &= ~kInteractionFlagCarryNameOver;
        if (b)
        {
            fFlags |= kInteractionFlagCarryNameOver;
        }
    }
    void SetNameChanged(bool b)
    {
        fFlags &= ~kInteractionFlagNameChanged;
        if (b)
        {
            fFlags |= kInteractionFlagNameChanged;
        }
    }
    bool GetCancelled() const { return (fFlags & kInteractionFlagCancelled) != 0; }
    void SetCancelled(bool b)
    {
        fFlags &= ~kInteractionFlagCancelled;
        if (b)
        {
            fFlags |= kInteractionFlagCancelled;
        }
    }
    bool GetDebugOverride() const { return (fFlags & kInteractionFlagDebugOverride) != 0; }
    void SetDebugOverride(bool b)
    {
        fFlags &= ~kInteractionFlagDebugOverride;
        if (b)
        {
            fFlags |= kInteractionFlagDebugOverride;
        }
    }
    bool GetMustRun() const { return (fFlags & kInteractionFlagMustRun) != 0; }
    void SetMustRun(bool b)
    {
        fFlags &= ~kInteractionFlagMustRun;
        if (b)
        {
            fFlags |= kInteractionFlagMustRun;
        }
    }
    bool GetDisabled() const { return (fFlags & kInteractionFlagDisabled) != 0; }

    void SetDisabled(bool b)
    {
        fFlags &= ~kInteractionFlagDisabled;
        if (b)
        {
            fFlags |= kInteractionFlagDisabled;
        }
    }

    bool GetRunAsSub() const { return (fFlags & kInteractionFlagRunAsSub) != 0; }

    void SetRunAsSub(bool b)
    {
        fFlags &= ~kInteractionFlagRunAsSub;
        if (b)
        {
            fFlags |= kInteractionFlagRunAsSub;
        }
    }

    bool IsJoin() const { return (fFlags & kInteractionFlagJoin) != 0; }

    void SetJoin(bool b)
    {
        fFlags &= ~kInteractionFlagJoin;
        if (b)
        {
            fFlags |= kInteractionFlagJoin;
        }
    }

    virtual bool SetShader(EActionIcon*) const { return false; }

    static int sLastUniqueID;
};

#endif
