#ifndef TARGET_GAME_UI_TARGETS_RMDTARGET_H
#define TARGET_GAME_UI_TARGETS_RMDTARGET_H

#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/utility/bstring2.h"

enum eState
{
    eState_Default = 0,
    eState_ShowTween = 1,
    eState_Visible = 2,
    eState_HideTween = 3,
    eState_Unloading = 4
};

class RMDTarget : public UIObjectBase
{
public:
    static const int kNumRewardTypes = 6;
    static const int kFadeDurationMS = 250;

public:
    virtual ~RMDTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    RMDTarget(int type, int goalIndex);
    void SetupWidgets();
    void UnloadDialog();
    void StartShowTween();
    void StartHideTween();

private:
    bool m_RMDLoaded;
    eState m_rmdState;
    unsigned int m_controllerFilterID;
    bool m_pausedSimulator;
    int m_type;
    int m_goalIndex;
    BString2 m_title;
    BString2 m_buttonText;
    float m_nDialogTimer;
    bool m_timeoutOccured;
};

#endif
