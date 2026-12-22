#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_ITREETABLEAD_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_ITREETABLEAD_H

#include "target/game/simulator/core/iconsoleunknown.h"

static const unsigned int kIID_ITreeTableAd = 0x6BF32227;

enum PersonalityAd
{
    kPersonalityAdNone = 0,
    kPersonalityAdNice = 1,
    kPersonalityAdGrouchy = 2,
    kPersonalityAdActive = 3,
    kPersonalityAdLazy = 4,
    kPersonalityAdGenerous = 5,
    kPersonalityAdNotGenerous = 6,
    kPersonalityAdPlayful = 7,
    kPersonalityAdSerious = 8,
    kPersonalityAdOutgoing = 9,
    kPersonalityAdShy = 10,
    kPersonalityAdNeat = 11,
    kPersonalityAdSloppy = 12,
    kPersonalityAdCleaningSkill = 13,
    kPersonalityAdCookingSkill = 14,
    kPersonalityAdSocialSkill = 15,
    kPersonalityAdRepairSkill = 16,
    kPersonalityAdGardeningSkill = 17,
    kPersonalityAdMusicSkill = 18,
    kPersonalityAdCreativitySkill = 19,
    kPersonalityAdLiteracySkill = 20,
    kPersonalityAdPhysicalSkill = 21,
    kPersonalityAdLogicSkill = 22,
    kPersonalityAdMaster = 23,
    kPersonalityAdMine = 24,
    kPersonalityAdPack = 25
};

class ITreeTableAd : public IConsoleUnknown
{
public:
    virtual ITreeTableAd& operator=(const ITreeTableAd& ad) = 0;

    virtual int GetPersonalityAd() const = 0;
    virtual void SetPersonalityAd(int) = 0;
    virtual int GetMin() const = 0;
    virtual void SetMin(int) = 0;
    virtual int GetMax() const = 0;
    virtual void SetMax(int) = 0;
    virtual int GetRange() const = 0;
    virtual void SetRange(int) = 0;
};

#endif
