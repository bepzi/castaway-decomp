#ifndef TARGET_GAME_CAS_CASEVENTINITCHARACTER_H
#define TARGET_GAME_CAS_CASEVENTINITCHARACTER_H

#include "target/game/cas/casevent.h"
#include "target/game/cas/cassimdescription.h"

class CasSimDescription;

class CasEventInitCharacter : public CasEvent
{
public:
    virtual ~CasEventInitCharacter() {}
    virtual void Log() const {}
    CasEventInitCharacter(CasSimDescription& simDesc, bool bRenderCharacter, int charId, bool bBlockOnLoad)
        : m_pDescription(NULL), m_bRenderCharacter(bRenderCharacter), m_CharId(charId), m_bBlockOnLoad(bBlockOnLoad)
    {
        SetCategory(CATEGORY_INIT_CHAR);
        m_pDescription = new CasSimDescription(simDesc);
    }
    CasSimDescription& GetSimDescription() const { return *m_pDescription; }
    bool GetRenderCharacter() const { return m_bRenderCharacter; }
    bool GetBlockOnLoad() const { return m_bBlockOnLoad; }
    int getId() const { return m_CharId; }

private:
    CasSimDescription* m_pDescription;
    bool m_bRenderCharacter;
    int m_CharId;
    bool m_bBlockOnLoad;
};

#endif
