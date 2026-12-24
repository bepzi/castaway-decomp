#ifndef TARGET_GAME_CAS_CASSIMSTATE_H
#define TARGET_GAME_CAS_CASSIMSTATE_H

#include "target/game/cas/caslistener.h"

class CasEventChangeCharacter;
class CasEventInitCharacter;
class CasEventMorphCharacter;
class CasEventResetCharacter;
class CasEventStoreCharacter;
class CasSimDescription;

class CasSimState : public CasListener
{
public:
    virtual ~CasSimState();
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter& event);
    virtual void HandleEventInitCharacter(const CasEventInitCharacter& event);
    virtual void HandleEventResetCharacter(const CasEventResetCharacter& event);
    virtual void HandleEventStoreCharacter(const CasEventStoreCharacter&);
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter& event);
    CasSimState();
    CasSimState(const CasSimDescription& description, int charId);
    void SetSimDescription(const CasSimDescription& description, int charId);
    CasSimDescription* GetSimDescription();

private:
    CasSimDescription* m_pDescription;
    CasSimDescription* m_pStoredDescription;
    int m_CharId;
};

#endif
