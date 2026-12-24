#ifndef TARGET_GAME_SIMULATOR_CORE_TREETAB_H
#define TARGET_GAME_SIMULATOR_CORE_TREETAB_H

#include "target/game/simulator/objectdata/itreetablead.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/qdata/treetabdata.h"
#include "target/game/simulator/utility/bstring2.h"

class BString2;
class ITreeTableAd;
class ITreeTableEntry;

class TreeTableAdScratch : public ITreeTableAd
{
public:
    TreeTableAdScratch()
    {
        fPersonalityAd = 0;
        fMin = 0;
        fRange = 0;
        mRefCount = 0;
    }

    virtual ~TreeTableAdScratch() {}

    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();

    virtual ITreeTableAd& operator=(const ITreeTableAd& ad)
    {
        SetPersonalityAd(ad.GetPersonalityAd());
        SetMin(ad.GetMin());
        SetRange(ad.GetRange());
        return *this;
    }

    virtual int GetPersonalityAd() const { return fPersonalityAd; }
    virtual void SetPersonalityAd(int personalityAd) { fPersonalityAd = personalityAd; }
    virtual int GetMin() const { return fMin; }
    virtual void SetMin(int min) { fMin = min; }
    virtual int GetMax() const { return fMin + fRange; }
    virtual void SetMax(int max) { fRange = max - fMin; }
    virtual int GetRange() const { return fRange; }
    virtual void SetRange(int range) { fRange = range; }

    friend class TTabScratchEntry;

private:
    signed short fPersonalityAd;
    signed short fMin;
    signed short fRange;
    unsigned int mRefCount;
};

class TTabScratchEntry : public ITreeTableEntry
{
public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject);
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual int GetIndex() const { return fIndex; }
    virtual bool GetAvailableToVisitors() const { return (fFlags & TreeTableEntry::kAvailableToVisitors) != 0; }
    virtual void SetAvailableToVisitors(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToVisitors;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToVisitors;
        }
    }
    virtual bool GetCanJoin() const { return (fFlags & TreeTableEntry::kCanJoin) != 0; }
    virtual void SetCanJoin(bool b)
    {
        fFlags &= ~TreeTableEntry::kCanJoin;
        if (b)
        {
            fFlags |= TreeTableEntry::kCanJoin;
        }
    }
    virtual bool GetImmediate() const { return (fFlags & TreeTableEntry::kImmediate) != 0; }
    virtual void SetImmediate(bool b)
    {
        fFlags &= ~TreeTableEntry::kImmediate;
        if (b)
        {
            fFlags |= TreeTableEntry::kImmediate;
        }
    }
    virtual bool GetAllowConsecutive() const { return (fFlags & TreeTableEntry::kAllowConsecutive) != 0; }
    virtual void SetAllowConsecutive(bool b)
    {
        fFlags &= ~TreeTableEntry::kAllowConsecutive;
        if (b)
        {
            fFlags |= TreeTableEntry::kAllowConsecutive;
        }
    }
    virtual bool GetAvailableToGhosts() const { return (fFlags & TreeTableEntry::kAvailableToGhosts) != 0; }
    virtual void SetAvailableToGhosts(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToGhosts;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToGhosts;
        }
    }
    virtual bool GetAvailableToAdults() const { return !(fFlags & TreeTableEntry::kAvailableToAdults); }
    virtual void SetAvailableToAdults(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToAdults;
        if (!b)
        {
            fFlags |= TreeTableEntry::kAvailableToAdults;
        }
    }
    virtual bool GetAvailableToCats() const { return (fFlags & TreeTableEntry::kAvailableToCats) != 0; }
    virtual void SetAvailableToCats(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToCats;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToCats;
        }
    }
    virtual bool GetAvailableToLargeDogs() const { return (fFlags & TreeTableEntry::kAvailableToLargeDogs) != 0; }
    virtual void SetAvailableToLargeDogs(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToLargeDogs;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToLargeDogs;
        }
    }
    virtual bool GetAvailableToSmallDogs() const { return (fFlags & TreeTableEntry::kAvailableToSmallDogs) != 0; }
    virtual void SetAvailableToSmallDogs(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToSmallDogs;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToSmallDogs;
        }
    }
    virtual bool GetAvailableToChimps() const { return (fFlags & TreeTableEntry::kAvailableToChimps) != 0; }
    virtual void SetAvailableToChimps(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToChimps;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToChimps;
        }
    }
    virtual bool GetAvailableToBoars() const { return (fFlags & TreeTableEntry::kAvailableToBoars) != 0; }
    virtual void SetAvailableToBoars(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToBoars;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToBoars;
        }
    }
    virtual bool GetAvailableInDemo() const { return (fFlags & TreeTableEntry::kAvailableInDemo) != 0; }
    virtual void SetAvailableInDemo(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableInDemo;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableInDemo;
        }
    }
    virtual bool GetAllowOnSelf() const { return (fFlags & TreeTableEntry::kAllowOnSelf) != 0; }
    virtual void SetAllowOnSelf(bool b)
    {
        fFlags &= ~TreeTableEntry::kAllowOnSelf;
        if (b)
        {
            fFlags |= TreeTableEntry::kAllowOnSelf;
        }
    }
    virtual int GetJoinIndex() const { return fJoinIndex; }
    virtual void SetJoinIndex(int joinIndex) { fJoinIndex = joinIndex; }
    virtual bool GetDebugOnly() const { return (fFlags & TreeTableEntry::kDebugOnly) != 0; }
    virtual void SetDebugOnly(bool b)
    {
        fFlags &= ~TreeTableEntry::kDebugOnly;
        if (b)
        {
            fFlags |= TreeTableEntry::kDebugOnly;
        }
    }
    virtual bool GetAutoFirstSelect() const { return (fFlags & TreeTableEntry::kAutoFirstSelect) != 0; }
    virtual void SetAutoFirstSelect(bool b)
    {
        fFlags &= ~TreeTableEntry::kAutoFirstSelect;
        if (b)
        {
            fFlags |= TreeTableEntry::kAutoFirstSelect;
        }
    }
    virtual bool GetAvailableToVisitingPlayers() const
    { return (fFlags & TreeTableEntry::kAvailableToVisitingPlayers) != 0; }
    virtual void SetAvailableToVisitingPlayers(bool b)
    {
        fFlags &= ~TreeTableEntry::kAvailableToVisitingPlayers;
        if (b)
        {
            fFlags |= TreeTableEntry::kAvailableToVisitingPlayers;
        }
    }
    virtual bool GetIgnorePrefixTree() const { return (fFlags & TreeTableEntry::kIgnorePrefixTree) != 0; }
    virtual void SetIgnorePrefixTree(bool b)
    {
        fFlags &= ~TreeTableEntry::kIgnorePrefixTree;
        if (b)
        {
            fFlags |= TreeTableEntry::kIgnorePrefixTree;
        }
    }
    virtual bool GetMustRun() const { return (fFlags & TreeTableEntry::kMustRun) != 0; }
    virtual void SetMustRun(bool b)
    {
        fFlags &= ~TreeTableEntry::kMustRun;
        if (b)
        {
            fFlags |= TreeTableEntry::kMustRun;
        }
    }
    virtual bool GetAllowDynamicAds() const { return (fFlags & TreeTableEntry::kPermitDynamicAds) != 0; }
    virtual void SetAllowDynamicAds(bool b)
    {
        fFlags &= ~TreeTableEntry::kPermitDynamicAds;
        if (b)
        {
            fFlags |= TreeTableEntry::kPermitDynamicAds;
        }
    }
    virtual bool GetManualOnly() const { return fMinAutonomy >= TreeTableEntry::kManualOnlyAutonomy; }
    virtual int CountAds() const { return kMotiveCount; }
    virtual signed short* GetRangeRef(int i) const { return (signed short*)&fAds[i].fRange; }
    virtual signed short* GetMinRef(int i) const { return (signed short*)&fAds[i].fMin; }
    virtual signed short* GetPersonalityVarRef(int i) const { return (signed short*)&fAds[i].fPersonalityAd; }
    signed short* GetRangeRef(int i) { return &fAds[i].fRange; }
    signed short* GetMinRef(int i) { return &fAds[i].fMin; }
    signed short* GetPersonalityVarRef(int i) { return &fAds[i].fPersonalityAd; }
    virtual const ITreeTableAd* GetAd(int i) const { return &fAds[i]; }
    virtual ITreeTableAd* GetAd(int i) { return &fAds[i]; }
    virtual void SetAd(int motiveNum, const ITreeTableAd& ad) { fAds[motiveNum] = ad; }
    virtual signed short GetActionTreeID() const { return fActionTreeID; }
    virtual void SetActionTreeID(short actionTreeID) { fActionTreeID = actionTreeID; }
    virtual signed short GetCheckTreeID() const { return fCheckTreeID; }
    virtual void SetCheckTreeID(short checkTreeID) { fCheckTreeID = checkTreeID; }
    virtual ITreeTableEntry::Attenuation GetAttenuation() const { return fAttenuation; }
    virtual void SetAttenuation(ITreeTableEntry::Attenuation attenuation) { fAttenuation = attenuation; }
    virtual float GetAttenuationValue(bool visitor) const;
    virtual float GetCustomAttenuationValue() const { return fAttenuationVal; }
    virtual void SetCustomAttenuation(float value)
    {
        fAttenuationVal = value;
        fAttenuation = ITreeTableEntry::kCustom;
    }
    virtual signed short GetAutonomyThreshold() const { return fMinAutonomy; }
    virtual void SetAutonomyThreshold(short minAutonomy) { fMinAutonomy = minAutonomy; }
    virtual const unsigned short* GetName() const
    {
        static BString2 s;
        return s.c_str();
    }
    virtual void SetName(const BString2&) {}
    virtual int GetFlags() const { return fFlags; }
    virtual int GetOrderIndex() const { return 0; }
    virtual void SetOrderIndex(int) {}
    virtual bool GetUseCustomActivation() const { return false; }
    virtual void SetUseCustomActivation(bool) {}
    virtual void GetActivationSubtile(unsigned char&, unsigned char&) const {}
    virtual void SetActivationSubtile(unsigned char, unsigned char) {}
    virtual void GetActivationExtents(unsigned char&, unsigned char&, unsigned char&, unsigned char&) const {}
    virtual void SetActivationExtents(unsigned char, unsigned char, unsigned char, unsigned char) {}
    virtual ~TTabScratchEntry();
    TTabScratchEntry();
    void CopyFrom(const ITreeTableEntry* other);

private:
    signed short fCheckTreeID;
    signed short fActionTreeID;
    TreeTableAdScratch fAds[kMotiveCount];
    ITreeTableEntry::Attenuation fAttenuation;
    float fAttenuationVal;

    // RETAIL BUG: 16 bits, so the flags from TreeTableEntry::kAllowOnSelf up are lost (retail-bugs.md 33)
    signed short fFlags;
    signed short fIndex;
    signed short fMinAutonomy;
    signed short fJoinIndex;
    unsigned int mRefCount;
};

float CalculateAttenuationValue(bool visitor, int attenuation, float customValue);

#endif
