#ifndef TARGET_GAME_CAS_CASEVENTRESETCHARACTERDRAW_H
#define TARGET_GAME_CAS_CASEVENTRESETCHARACTERDRAW_H

#include "target/game/cas/casevent.h"

class CasEventResetCharacterDraw : public CasEvent
{
public:
    virtual ~CasEventResetCharacterDraw() {}
    virtual void Log() const {}
    CasEventResetCharacterDraw(bool bSpeciesChanged, bool bRenderCharacter, int iCharID, bool bBlockOnLoad)
    {
        SetCategory(CATEGORY_RESET_CHAR_DRAW);
        m_bSpeciesChanged = bSpeciesChanged;
        m_bRenderCharacter = bRenderCharacter;
        m_CharID = iCharID;
        m_bBlockOnLoad = bBlockOnLoad;
    }
    bool DidSpeciesChange() const { return m_bSpeciesChanged; }
    bool GetRenderCharacter() const { return m_bRenderCharacter; }
    bool GetBlockOnLoad() const { return m_bBlockOnLoad; }
    int GetCharID() const { return m_CharID; }

private:
    bool m_bSpeciesChanged;
    bool m_bRenderCharacter;
    bool m_bBlockOnLoad;
    int m_CharID;
};

#endif
