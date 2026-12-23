#ifndef TARGET_GAME_SIMULATOR_QDATA_TREETABDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_TREETABDATA_H

#include "common/base/core/e_vector.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/core/itreetableentry.h"
#include "target/game/simulator/core/motive_enums.h"

class ELocString;
class TreeTableAd;
class TreeTableEntry;

class TreeTable
{
public:
    TreeTableEntry* GetNthEntry(int index) const;
    int GetIndexOfResource(short resID) const;
    int GetIndexByTreeID(short checkTreeID, short actionTreeID) const;
    int GetIndexOfNthOrderedEntry(int num) const;
    signed short GetID() const { return resID; }
    signed short GetPrefixCheckTreeID() const { return mPrefixCheckTreeID; }

    int CountMotiveAds() const { return fNumAds; }

    int CountEntries() const { return fEntries.size(); }

    VECTOR<TreeTableEntry> fEntries;
    signed short fNumAds;
    signed short resID;
    signed short mPrefixCheckTreeID;
};

class TreeTableAd
{
public:
    TreeTableAd() : fPersonalityAd(0), fMin(0), fRange(0), fAdID(0) {}
    int GetPersonalityAd() const { return fPersonalityAd; }
    int GetMin() const { return fMin; }
    int GetMax() const { return fMin + fRange; }
    int GetRange() const { return fRange; }

    int GetAdID() const { return fAdID; }

    signed short fPersonalityAd;
    signed short fMin;
    signed short fRange;
    signed short fAdID;
};

class TreeTableEntry
{
public:
    static const int kAvailableToVisitors = 1 << 0;
    static const int kCanJoin = 1 << 1;
    static const int kImmediate = 1 << 2;
    static const int kAllowConsecutive = 1 << 3;
    static const int kAvailableToGhosts = 1 << 4;
    static const int kAvailableToLargeDogs = 1 << 5;
    static const int kAvailableToAdults = 1 << 6;
    static const int kDebugOnly = 1 << 7;
    static const int kAutoFirstSelect = 1 << 8;
    static const int kAvailableToVisitingPlayers = 1 << 9;
    static const int kIgnorePrefixTree = 1 << 10;
    static const int kMustRun = 1 << 11;
    static const int kUseCustomActivation = 1 << 12;
    static const int kAvailableToCats = 1 << 13;
    static const int kAvailableToSmallDogs = 1 << 14;
    static const int kAvailableInDemo = 1 << 15;
    static const int kAllowOnSelf = 1 << 16;
    static const int kPermitDynamicAds = 1 << 17;
    static const int kAvailableToChimps = 1 << 18;
    static const int kAvailableToBoars = 1 << 19;

    static const int kManualOnlyAutonomy = 100;
    static const unsigned int kActivationSubtileMask = 0xF;
    static const unsigned int kActivationExtentMask = 0x3F;

public:
    float GetAttenuationValue(bool visitor) const;
    int GetOrderIndex() const { return fOrderIndex; }
    int GetIndex() const { return resID; }
    bool GetAvailableToVisitors() const { return (fFlags & kAvailableToVisitors) != 0; }
    bool GetCanJoin() const { return (fFlags & kCanJoin) != 0; }
    bool GetImmediate() const { return (fFlags & kImmediate) != 0; }
    bool GetAllowConsecutive() const { return (fFlags & kAllowConsecutive) != 0; }
    bool GetAvailableToGhosts() const { return (fFlags & kAvailableToGhosts) != 0; }
    bool GetAvailableToAdults() const { return !(fFlags & kAvailableToAdults); }
    bool GetAvailableToCats() const { return (fFlags & kAvailableToCats) != 0; }
    bool GetAvailableToLargeDogs() const { return (fFlags & kAvailableToLargeDogs) != 0; }
    bool GetAvailableToSmallDogs() const { return (fFlags & kAvailableToSmallDogs) != 0; }
    bool GetAvailableToChimps() const { return (fFlags & kAvailableToChimps) != 0; }
    bool GetAvailableToBoars() const { return (fFlags & kAvailableToBoars) != 0; }
    bool GetAvailableInDemo() const { return (fFlags & kAvailableInDemo) != 0; }
    bool GetAllowOnSelf() const { return (fFlags & kAllowOnSelf) != 0; }
    int GetJoinIndex() const { return fJoinIndex; }
    bool GetDebugOnly() const
    {
        bool r = false;
        if ((fFlags & kDebugOnly) || (int)*fName == '!')
            r = true;
        return r;
    }
    bool GetAutoFirstSelect() const { return (fFlags & kAutoFirstSelect) != 0; }
    bool GetAvailableToVisitingPlayers() const { return (fFlags & kAvailableToVisitingPlayers) != 0; }
    bool GetIgnorePrefixTree() const { return (fFlags & kIgnorePrefixTree) != 0; }
    bool GetMustRun() const { return (fFlags & kMustRun) != 0; }
    bool GetAllowDynamicAds() const { return (fFlags & kPermitDynamicAds) != 0; }
    bool GetUseCustomActivation() const { return (fFlags & kUseCustomActivation) != 0; }
    bool GetManualOnly() const { return fMinAutonomy >= kManualOnlyAutonomy; }
    int CountAds() const { return kMotiveCount; }
    const TreeTableAd* GetAdByID(int id) const
    {
        static TreeTableAd ZERO_AD;
        for (int i = 0; i < fAds.size(); i++)
        {
            if (fAds[i].GetAdID() == id)
                return &fAds[i];
        }
        return &ZERO_AD;
    }
    signed short* GetRangeRef(int i) const { return (signed short*)&fAds[i].fRange; }
    signed short* GetMinRef(int i) const { return (signed short*)&fAds[i].fMin; }
    signed short* GetPersonalityVarRef(int i) const { return (signed short*)&fAds[i].fPersonalityAd; }
    signed short GetActionTreeID() const { return fActionTreeID; }
    signed short GetCheckTreeID() const { return fCheckTreeID; }
    ITreeTableEntry::Attenuation GetAttenuation() const { return fAttenuation; }
    signed short GetAutonomyThreshold() const { return fMinAutonomy; }
    const ELocString& GetName() const { return fName; }
    float GetCustomAttenuationValue() const { return fAttenuationVal; }
    int GetFlags() const { return fFlags; }
    void GetActivationSubtile(unsigned char& x, unsigned char& y) const
    {
        x = activationInfo & kActivationSubtileMask;
        y = (activationInfo >> 4) & kActivationSubtileMask;
    }
    void GetActivationExtents(unsigned char& a, unsigned char& b, unsigned char& c, unsigned char& d) const
    {
        a = (activationInfo & (kActivationExtentMask << 8)) >> 8;
        b = (activationInfo & (kActivationExtentMask << 14)) >> 14;
        c = (activationInfo & (kActivationExtentMask << 20)) >> 20;
        d = activationInfo >> 26;
    }

    signed short fCheckTreeID;
    signed short fActionTreeID;
    VECTOR<TreeTableAd> fAds;
    float fAttenuationVal;
    ITreeTableEntry::Attenuation fAttenuation;
    int fFlags;
    signed short resID;
    signed short fMinAutonomy;
    signed short fJoinIndex;
    signed short fOrderIndex;
    ELocString fName;
    unsigned int activationInfo;
};

#endif
