#ifndef TARGET_GAME_CAS_CASEVENTMORPHCHARACTER_H
#define TARGET_GAME_CAS_CASEVENTMORPHCHARACTER_H

#include "target/game/cas/casevent.h"

class CasEventMorphCharacter : public CasEvent
{
public:
    enum eMorphRegion
    {
        SIM_TORSO = 0,
        SIM_ARMS = 1,
        SIM_HEAD = 2,
        SIM_LEGS = 3,
        SIM_EYES = 4,
        SIM_NOSE = 5,
        SIM_LIPS = 6,
        SIM_CHIN = 7,
        SIM_NONE = 8,
        PET_EYES = 9,
        PET_SNOUT = 10,
        PET_JOWLS = 11,
        PET_BODY = 12,
        PET_NONE = 13
    };

public:
    virtual ~CasEventMorphCharacter() {}
    virtual void Log() const {}
    CasEventMorphCharacter(CasEventMorphCharacter::eMorphRegion morphRegion, float morphValue)
    {
        SetCategory(CATEGORY_MORPH_CHAR);
        m_morphRegion = morphRegion;
        m_morphValue = morphValue;
    }
    CasEventMorphCharacter::eMorphRegion GetMorphRegion() const { return m_morphRegion; }

    float GetMorphValue() const { return m_morphValue; }

private:
    CasEventMorphCharacter::eMorphRegion m_morphRegion;
    float m_morphValue;
};

#endif
