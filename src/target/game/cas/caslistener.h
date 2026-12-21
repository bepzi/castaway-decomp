#ifndef TARGET_GAME_CAS_CASLISTENER_H
#define TARGET_GAME_CAS_CASLISTENER_H

class CasEvent;
class CasEventChangeCharacter;
class CasEventChangeFocus;
class CasEventInitCharacter;
class CasEventMorphCharacter;
class CasEventResetCharacter;
class CasEventResetCharacterDraw;
class CasEventSetMorphRegion;
class CasEventStoreCharacter;
class CasMediator;

class CasListener
{
public:
    virtual ~CasListener() {}
    virtual void HandleEvent(const CasEvent& event);
    virtual void SetMediator(CasMediator* mediator) { m_pMediator = mediator; }
    virtual void HandleEventChangeFocus(const CasEventChangeFocus&) {}
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter&) {}
    virtual void HandleEventInitCharacter(const CasEventInitCharacter&) {}
    virtual void HandleEventResetCharacter(const CasEventResetCharacter&) {}
    virtual void HandleEventStoreCharacter(const CasEventStoreCharacter&) {}
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter&) {}
    virtual void HandleEventResetCharacterDraw(const CasEventResetCharacterDraw&) {}
    virtual void HandleEventSetMorphRegion(const CasEventSetMorphRegion&) {}
    CasListener() { m_pMediator = 0; }
    CasMediator* GetMediator() const { return m_pMediator; }

private:
    CasMediator* m_pMediator;
};

#endif
