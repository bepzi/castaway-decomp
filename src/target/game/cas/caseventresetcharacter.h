#ifndef TARGET_GAME_CAS_CASEVENTRESETCHARACTER_H
#define TARGET_GAME_CAS_CASEVENTRESETCHARACTER_H

#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/casevent.h"

class CasEventResetCharacter : public CasEvent
{
public:
    virtual ~CasEventResetCharacter() {}
    virtual void Log() const {}
    CasEventResetCharacter(Character::eSpecies nSpecies)
    {
        SetCategory(CasEvent::CATEGORY_RESET_CHAR);
        m_nSpecies = nSpecies;
    }

    Character::eSpecies GetSpecies() const { return m_nSpecies; }

private:
    Character::eSpecies m_nSpecies;
};

#endif
