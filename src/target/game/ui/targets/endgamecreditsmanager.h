#ifndef TARGET_GAME_UI_TARGETS_ENDGAMECREDITSMANAGER_H
#define TARGET_GAME_UI_TARGETS_ENDGAMECREDITSMANAGER_H

#include "target/game/ui/core/uibase.h"

class CRDTarget;

class EndGameCreditsManager : public UIObjectBase
{
public:
    virtual ~EndGameCreditsManager();
    virtual void SetVariable(const char* szVar, const char*);
    virtual char* GetVariable(const char*) { return NULL; }
    EndGameCreditsManager();
    void StartCredits();

private:
    CRDTarget* m_pCRDTarget;
    bool m_bCreditsShowing;
};

#endif
