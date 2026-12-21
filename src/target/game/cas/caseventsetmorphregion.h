#ifndef TARGET_GAME_CAS_CASEVENTSETMORPHREGION_H
#define TARGET_GAME_CAS_CASEVENTSETMORPHREGION_H

#include "target/game/cas/casevent.h"
#include "target/game/cas/caseventmorphcharacter.h"

class CasEventSetMorphRegion : public CasEvent
{
public:
    virtual ~CasEventSetMorphRegion() {}
    virtual void Log() const {}
    CasEventSetMorphRegion(CasEventMorphCharacter::eMorphRegion morphRegion)
    {
        SetCategory(CATEGORY_SET_MORPH_REGION);
        m_morphRegion = morphRegion;
    }

    CasEventMorphCharacter::eMorphRegion GetMorphRegion() const { return m_morphRegion; }

private:
    CasEventMorphCharacter::eMorphRegion m_morphRegion;
};

#endif
