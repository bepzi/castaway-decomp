#ifndef TARGET_GAME_UI_TARGETS_SWSTARGET_H
#define TARGET_GAME_UI_TARGETS_SWSTARGET_H

#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"

class BString2;
class ERShader;
class Interaction;
class cXPerson;

class SWSTarget : public UIObjectBase
{
public:
    static const int kNumColumns = 6;
    static const int kNumRows = 9;

public:
    class SWSRecord;
    class SWSRecord
    {
    public:
        SWSRecord(cXPerson* in_pPerson,
                  const Interaction* in_pAction,
                  const BString2& in_strName,
                  unsigned int in_shaderID,
                  ERShader* in_pShader,
                  bool in_fake);
        ~SWSRecord();

        cXPerson* pPerson;
        const Interaction* pAction;
        int actionID;
        BString2 strName;
        unsigned int shaderID;
        ERShader* pShader;
        const char* shaderName;
        bool deleted;
        bool fake;
    };

    virtual ~SWSTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    SWSTarget();
    void ActivateSimSwitcher();
    void DeactivateSimSwitcher();
    cXPerson* GetSimSwitcherPlayer();
    bool IsSimSwitcherActive();
    void AddAction(const Interaction* pAction,
                   const BString2& strName,
                   unsigned int shaderID,
                   ERShader* pShader,
                   unsigned int);
    void AddFakeAction(const BString2& strName, unsigned int shaderID, ERShader* pShader);
    void InitSimSwitcher();
    void CleanupSimSwitcherAllocations();
    void PushControllerButtonFilter();
    void PopControllerButtonFilter();
    const Interaction* GetInteractionFromID(cXPerson* pPerson, int id) const;

private:
    bool m_SWSLoaded;
    bool m_SWSActive;
    bool m_displayState;
    unsigned int m_filterId;
    cXPerson* m_cameraPerson;
    bool m_loadUnloadPending;
    int m_column;
    int m_row;
    int m_highlighted_column;
    int m_highlighted_row;
    int m_displayRows[kNumColumns];
    int m_displayColumns;
    int m_startColumn;
    SWSRecord* m_array[kNumColumns][kNumRows];
    cXPerson* m_currentPerson;
    bool m_SWSFlashLoaded;
    float m_timer;
    BString2 m_fakeNameArray[kNumColumns];
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif

    static char* s_SWSShaderNames[kNumColumns][kNumRows];
};

#endif
