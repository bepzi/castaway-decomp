#ifndef MOTIVEEFFECTS_H
#define MOTIVEEFFECTS_H

#include "target/game/simulator/core/motivecurve.h"
#include "target/game/simulator/core/motive_enums.h"

class ITreeTableAd;
class ITreeTableEntry;
class Motives;
class cXObject;
class cXPerson;

class MotiveEffects : public MotiveCurveArray<kNumMotiveCurves>
{
public:
    MotiveEffects(cXPerson* person);
    float GetCurrentScore();
    float GetInteractionScore(const ITreeTableEntry* pEntry, cXObject* pObject, int relationshipFlags);
    float CalcRelationshipModifier(cXObject*, const ITreeTableAd* ad, int relationshipFlags);

private:
    cXPerson* fPerson;
    Motives* fMotives;
};

#endif
