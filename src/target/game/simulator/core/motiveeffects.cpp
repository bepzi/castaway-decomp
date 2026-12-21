#include "target/game/simulator/core/motivecurve.h"

#include "target/game/simulator/core/motiveeffects.h"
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
static const PersonalityAdMap sAdMap[26] = {
    { 0, -1, 0 },  { 1, 1, 0 },   { 2, 1, 1 },   { 3, 2, 0 },   { 4, 2, 1 },   { 5, 3, 0 },   { 6, 3, 1 },
    { 7, 4, 0 },   { 8, 4, 1 },   { 9, 5, 0 },   { 10, 5, 1 },  { 11, 6, 0 },  { 12, 6, 1 },  { 13, 8, 0 },
    { 14, 9, 0 },  { 15, 10, 0 }, { 16, 11, 0 }, { 17, 12, 0 }, { 18, 13, 0 }, { 19, 14, 0 }, { 20, 15, 0 },
    { 21, 16, 0 }, { 22, 17, 0 }, { 0, 0, 0 },   { 0, 0, 0 },   { 0, 0, 0 },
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
        float score;
        int motive = c->GetMotive();
        const ITreeTableAd* ad = pEntry->GetAd(motive);
        float baseValue = fMotives->Motive[motive];
        int personalityAd = ad->GetPersonalityAd();
        numAds++;
        if (!pGoals->IsMotiveUnlocked(motive) && fPerson->IsPerson())
        {
            score = 0.0f;
        }
        else if (!ad->GetMin() && !ad->GetMax())
        {
            score = 0.0f;
        }
        else if (personalityAd >= 23 && personalityAd <= 25)
        {
            score = CalcRelationshipModifier(pObject, ad, relationshipFlags);
        }
        else if (personalityAd != 0)
        {
            const PersonalityAdMap* map = &sAdMap[personalityAd];
            int persValue = fPerson->GetNeighbor()->GetNeighborPersonData(map->persVar);
            if (map->inverted)
            {
                persValue = 1000 - persValue;
            }
            score = ad->GetMin() + (persValue * (float)ad->GetRange()) / 1000.0f;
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
        case 23:
            if ((relationshipFlags & Neighbor::kMasterBit) && fPerson->IsDog())
            {
                score = ad->GetMax();
            }
            break;
        case 24:
            if ((relationshipFlags & Neighbor::kMineBit) && fPerson->IsCat())
            {
                score = ad->GetMax();
            }
            break;
        case 25:
            if ((relationshipFlags & Neighbor::kPackBit) && fPerson->IsDog())
            {
                score = ad->GetMax();
            }
            break;
    }
    return score;
}
