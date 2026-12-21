#ifndef TARGET_GAME_CAS_CASEVENTSTORECHARACTER_H
#define TARGET_GAME_CAS_CASEVENTSTORECHARACTER_H

#include "target/game/cas/casevent.h"

class CasEventStoreCharacter : public CasEvent
{
public:
    virtual ~CasEventStoreCharacter() {}
    virtual void Log() const {}
    CasEventStoreCharacter() { SetCategory(CasEvent::CATEGORY_STORE_CHAR); }
};

#endif
