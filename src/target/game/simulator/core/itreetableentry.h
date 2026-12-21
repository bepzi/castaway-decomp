#ifndef TARGET_GAME_SIMULATOR_CORE_ITREETABLEENTRY_H
#define TARGET_GAME_SIMULATOR_CORE_ITREETABLEENTRY_H

#include "target/game/simulator/core/iconsoleunknown.h"

class BString2;
class ITreeTableAd;

static const unsigned int kIID_ITreeTableEntry = 0x6BF3222B;

class ITreeTableEntry : public IConsoleUnknown
{
public:
    enum Attenuation
    {
        kCustom = 0,
        kNone = 1,
        kLow = 2,
        kModerate = 3,
        kHigh = 4
    };

public:
    virtual int GetOrderIndex() const = 0;
    virtual void SetOrderIndex(int) = 0;
    virtual int GetIndex() const = 0;
    virtual bool GetAvailableToVisitors() const = 0;
    virtual void SetAvailableToVisitors(bool) = 0;
    virtual bool GetCanJoin() const = 0;
    virtual void SetCanJoin(bool) = 0;
    virtual bool GetImmediate() const = 0;
    virtual void SetImmediate(bool) = 0;
    virtual bool GetAllowConsecutive() const = 0;
    virtual void SetAllowConsecutive(bool) = 0;
    virtual bool GetAvailableToGhosts() const = 0;
    virtual void SetAvailableToGhosts(bool) = 0;
    virtual bool GetAvailableToAdults() const = 0;
    virtual void SetAvailableToAdults(bool) = 0;
    virtual bool GetAvailableToVisitingPlayers() const = 0;
    virtual void SetAvailableToVisitingPlayers(bool) = 0;
    virtual bool GetAvailableToCats() const = 0;
    virtual void SetAvailableToCats(bool) = 0;
    virtual bool GetAvailableToLargeDogs() const = 0;
    virtual void SetAvailableToLargeDogs(bool) = 0;
    virtual bool GetAvailableToSmallDogs() const = 0;
    virtual void SetAvailableToSmallDogs(bool) = 0;
    virtual bool GetAvailableToChimps() const = 0;
    virtual void SetAvailableToChimps(bool) = 0;
    virtual bool GetAvailableToBoars() const = 0;
    virtual void SetAvailableToBoars(bool) = 0;
    virtual bool GetAvailableInDemo() const = 0;
    virtual void SetAvailableInDemo(bool) = 0;
    virtual bool GetAllowOnSelf() const = 0;
    virtual void SetAllowOnSelf(bool) = 0;
    virtual int GetJoinIndex() const = 0;
    virtual void SetJoinIndex(int) = 0;
    virtual bool GetDebugOnly() const = 0;
    virtual void SetDebugOnly(bool) = 0;
    virtual bool GetAllowDynamicAds() const = 0;
    virtual void SetAllowDynamicAds(bool) = 0;
    virtual bool GetAutoFirstSelect() const = 0;
    virtual void SetAutoFirstSelect(bool) = 0;
    virtual bool GetManualOnly() const = 0;
    virtual int CountAds() const = 0;
    virtual signed short* GetRangeRef(int) const = 0;
    virtual signed short* GetMinRef(int) const = 0;
    virtual signed short* GetPersonalityVarRef(int) const = 0;
    virtual const ITreeTableAd* GetAd(int) const = 0;
    virtual ITreeTableAd* GetAd(int) = 0;
    virtual void SetAd(int, const ITreeTableAd&) = 0;
    virtual signed short GetActionTreeID() const = 0;
    virtual void SetActionTreeID(short) = 0;
    virtual signed short GetCheckTreeID() const = 0;
    virtual void SetCheckTreeID(short) = 0;
    virtual ITreeTableEntry::Attenuation GetAttenuation() const = 0;
    virtual void SetAttenuation(ITreeTableEntry::Attenuation) = 0;
    virtual float GetAttenuationValue(bool) const = 0;
    virtual float GetCustomAttenuationValue() const = 0;
    virtual void SetCustomAttenuation(float) = 0;
    virtual signed short GetAutonomyThreshold() const = 0;
    virtual void SetAutonomyThreshold(short) = 0;
    virtual bool GetIgnorePrefixTree() const = 0;
    virtual void SetIgnorePrefixTree(bool) = 0;
    virtual bool GetMustRun() const = 0;
    virtual void SetMustRun(bool) = 0;
    virtual const unsigned short* GetName() const = 0;
    virtual void SetName(const BString2&) = 0;
    virtual bool GetUseCustomActivation() const = 0;
    virtual void SetUseCustomActivation(bool) = 0;
    virtual void GetActivationSubtile(unsigned char&, unsigned char&) const = 0;
    virtual void SetActivationSubtile(unsigned char, unsigned char) = 0;
    virtual void GetActivationExtents(unsigned char&, unsigned char&, unsigned char&, unsigned char&) const = 0;
    virtual void SetActivationExtents(unsigned char, unsigned char, unsigned char, unsigned char) = 0;
    virtual int GetFlags() const = 0;
};

#endif
