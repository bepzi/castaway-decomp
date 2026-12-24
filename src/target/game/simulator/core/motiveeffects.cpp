#include "target/game/simulator/core/motivecurve.h"

#include "target/game/simulator/core/motiveeffects.h"
#include "target/game/simulator/core/motivecurvemap.h"
#include "target/game/simulator/objectdata/itreetablead.h"
#include "igoalunlock.h"
#include "motive.h"
#include "person.h"
#include "itreetableentry.h"
#include "neighborhood.h"
#include "globs.h"
#include "neighbor.h"
#include "object.h"

struct PersonalityAdMap
{
    int persAd;
    int persVar;
    int inverted;
};

static const int kNumPersonalityAds = 26;
static const int kMaxTraitValue = 1000;

static const PersonalityAdMap sAdMap[kNumPersonalityAds] = {
    { kPersonalityAdNone, -1, 0 },
    { kPersonalityAdNice, Neighbor::kNeighborDataNice, 0 },
    { kPersonalityAdGrouchy, Neighbor::kNeighborDataNice, 1 },
    { kPersonalityAdActive, Neighbor::kNeighborDataActive, 0 },
    { kPersonalityAdLazy, Neighbor::kNeighborDataActive, 1 },
    { kPersonalityAdGenerous, Neighbor::kNeighborDataGenerous, 0 },
    { kPersonalityAdNotGenerous, Neighbor::kNeighborDataGenerous, 1 },
    { kPersonalityAdPlayful, Neighbor::kNeighborDataPlayful, 0 },
    { kPersonalityAdSerious, Neighbor::kNeighborDataPlayful, 1 },
    { kPersonalityAdOutgoing, Neighbor::kNeighborDataOutgoing, 0 },
    { kPersonalityAdShy, Neighbor::kNeighborDataOutgoing, 1 },
    { kPersonalityAdNeat, Neighbor::kNeighborDataNeat, 0 },
    { kPersonalityAdSloppy, Neighbor::kNeighborDataNeat, 1 },
    { kPersonalityAdCleaningSkill, Neighbor::kNeighborDataCleaningSkill, 0 },
    { kPersonalityAdCookingSkill, Neighbor::kNeighborDataCookingSkill, 0 },
    { kPersonalityAdSocialSkill, Neighbor::kNeighborDataSocialSkill, 0 },
    { kPersonalityAdRepairSkill, Neighbor::kNeighborDataRepairSkill, 0 },
    { kPersonalityAdGardeningSkill, Neighbor::kNeighborDataGardeningSkill, 0 },
    { kPersonalityAdMusicSkill, Neighbor::kNeighborDataMusicSkill, 0 },
    { kPersonalityAdCreativitySkill, Neighbor::kNeighborDataCreativitySkill, 0 },
    { kPersonalityAdLiteracySkill, Neighbor::kNeighborDataLiteracySkill, 0 },
    { kPersonalityAdPhysicalSkill, Neighbor::kNeighborDataPhysicalSkill, 0 },
    { kPersonalityAdLogicSkill, Neighbor::kNeighborDataLogicSkill, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};

MotiveEffects::MotiveEffects(cXPerson* person)
{
    fPerson = person;
    fMotives = person->GetMotives();

    PiecewisePt low;
    PiecewisePt high;
    low.fX = -100.0f;
    low.fY = -100.0f;
    high.fX = 100.0f;
    high.fY = 100.0f;

    for (int c = 0; c < size(); c++)
    {
        (*this)[c].SetMotive(sMotiveCurveMap[c]);
        (*this)[c].SetMaxPoints(4);
        (*this)[c].AddPoint(low);
        (*this)[c].AddPoint(high);
    }
}

float MotiveEffects::GetCurrentScore()
{
    float result = 0.0f;
    for (MotiveCurve* c = begin(); c != end(); c++)
    {
        result += c->GetValue(fMotives->Motive[c->GetMotive()]);
    }
    return result / size();
}

float MotiveEffects::GetInteractionScore(const ITreeTableEntry* pEntry, cXObject* pObject, int relationshipFlags)
{
    float result = 0.0f;
    IGoalUnlock* pGoals = GetNeighborhood()->GetGoalAndUnlockData();
    int numAds = 0;
    for (MotiveCurve* c = begin(); c != end(); c++)
    {
        int motive = c->GetMotive();
        const ITreeTableAd* ad = pEntry->GetAd(motive);
        float baseValue = fMotives->Motive[motive];
        int personalityAd = ad->GetPersonalityAd();
        numAds++;

        float score = 0.0f;
        if (!pGoals->IsMotiveUnlocked(motive) && fPerson->IsPerson())
        {
            score = 0.0f;
        }
        else if (!ad->GetMin() && !ad->GetMax())
        {
            score = 0.0f;
        }
        else if (personalityAd >= kPersonalityAdMaster && personalityAd <= kPersonalityAdPack)
        {
            score = CalcRelationshipModifier(pObject, ad, relationshipFlags);
        }
        else if (personalityAd != kPersonalityAdNone)
        {
            const PersonalityAdMap* map = &sAdMap[personalityAd];
            int persValue = fPerson->GetNeighbor()->GetNeighborPersonData(map->persVar);
            if (map->inverted)
            {
                persValue = kMaxTraitValue - persValue;
            }
            score = ad->GetMin() + ((float)ad->GetRange() * persValue) / (float)kMaxTraitValue;
        }
        else
        {
            score = ad->GetMax();
        }

        score *= 0.001f;
        result += c->GetValue(baseValue + score);
    }

    if (numAds)
    {
        return result / numAds;
    }

    return 0.0f;
}

float MotiveEffects::CalcRelationshipModifier(cXObject*, const ITreeTableAd* ad, int relationshipFlags)
{
    float score = ad->GetMin();
    if (relationshipFlags == 0)
    {
        return score;
    }

    switch (ad->GetPersonalityAd())
    {
        case kPersonalityAdMaster:
            if ((relationshipFlags & Neighbor::kMasterBit) && fPerson->IsDog())
            {
                score = ad->GetMax();
            }
            break;
        case kPersonalityAdMine:
            if ((relationshipFlags & Neighbor::kMineBit) && fPerson->IsCat())
            {
                score = ad->GetMax();
            }
            break;
        case kPersonalityAdPack:
            if ((relationshipFlags & Neighbor::kPackBit) && fPerson->IsDog())
            {
                score = ad->GetMax();
            }
            break;
    }

    return score;
}
