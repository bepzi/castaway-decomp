#ifndef TARGET_GAME_UI_TARGETS_TIRTARGET_H
#define TARGET_GAME_UI_TARGETS_TIRTARGET_H

#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

class TIRTarget : public UIObjectBase
{
public:
    virtual ~TIRTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    bool IsTransitionInDone() { return m_transInDone; }
    bool IsTransitionOutDone() { return m_transOutDone; }
    bool IsInTransition() { return m_transInProgress; }
    TIRTarget();
    bool IsLoaded();
    void TransitionIn();
    void TransitionOut();

private:
    UIReflow m_reflow;
    bool m_transInDone;
    bool m_transOutDone;
    bool m_transInProgress;
    bool m_isLoaded;
    bool m_transPending;
};

#endif
